#include "IslandSakura.h"
#include "IslandPond.h"
#include "IslandCanopy.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace OD::Aurora::Sakura
{
struct FGarden
{
    TSharedPtr<FPond> Pond;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Instances;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Wind;
    TArray<FTransform> Flutter;
    float Last=-100.f;
};

namespace
{
constexpr int32 PetalCount=2460;
constexpr int32 Palette=3;
using FFlowers=TArray<FTransform>[Palette];

// The same sculpted petal is used in the five-fold rosettes and for
// drifting singles. Runtime mesh descriptions keep this cook independent
// of editor content, CPU access to source geometry or importer plugins.
UStaticMesh* FlowerMesh(bool Single)
{
    UStaticMesh* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    FMeshDescription Description;
    FStaticMeshAttributes Attr(Description);
    Attr.Register();
    Attr.GetVertexInstanceUVs().SetNumChannels(1);
    const FPolygonGroupID Group=Description.CreatePolygonGroup();
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=Mesh->AddMaterial(Material(EMat::Blossom));
    const auto Point=[&](FVector P,FVector N,FVector Tangent)
    {
        const FVertexID ID=Description.CreateVertex();
        Attr.GetVertexPositions()[ID]=FVector3f(P*100.);
        const FVertexInstanceID Instance=Description.CreateVertexInstance(ID);
        Attr.GetVertexInstanceNormals()[Instance]=FVector3f(N);
        Attr.GetVertexInstanceTangents()[Instance]=FVector3f(Tangent);
        Attr.GetVertexInstanceBinormalSigns()[Instance]=1.f;
        Attr.GetVertexInstanceUVs().Set(Instance,0,FVector2f(float(P.X+.5),float(P.Y+.5)));
        Attr.GetVertexInstanceColors()[Instance]=FVector4f(1.f,1.f,1.f,1.f);
        return Instance;
    };
    // Falling petals pass close to the lens. Use a rounded, cupped
    // silhouette with a notch at the tip instead of the distant fan.
    if(Single)
    {
        constexpr int32 Segments=16;
        const FVector N=Up(1.),R=FVector::RightVector;
        const FVertexInstanceID Centre=Point(FVector::ZeroVector,N,R);
        FVertexInstanceID Edge[Segments];
        for(int32 K=0;K<Segments;++K)
        {
            const FVector D=Az(K*2.*PI/Segments);
            const double X=.269*D.X-(K==0?.06:0.);
            const double Y=.178*D.Y*(1.+.38*D.X);
            Edge[K]=Point({X,Y,.054+.027*D.X+.018*D.Y*D.Y},N,R);
        }
        for(int32 K=0;K<Segments;++K)
        {
            const FVertexInstanceID Face[]={Centre,Edge[(K+1)%Segments],Edge[K]};
            Description.CreateTriangle(Group,Face);
        }
    }
    // Three offset, differently tilted blossoms form a single draw
    // instance. The outer florets break the silhouette of each bough.
    else for(int32 Petal=0;Petal<15;++Petal)
    {
        const int32 Layer=Petal/5;
        const FQuat Tilt(FVector::ForwardVector,Layer==0?0.:Layer==1?.71:-.91);
        const FVector Along=Az(2.*PI*Petal/5.+Layer*.54);
        const FVector F=Tilt.RotateVector(Along),R=Tilt.RotateVector(Right(Along));
        const FVector Offset=Layer==0?FVector::ZeroVector:Layer==1?FVector(-.13,.46,.04):FVector(.34,-.35,.07);
        const FVector O=Offset-F*.038;
        const FVector N=Tilt.GetUpVector();
        const FVector Normal=(N-F*.29).GetSafeNormal();
        const FVertexInstanceID Base=Point(O,Normal,R);
        const auto Tip=[&](double X,double Y,double Z)
        {
            return Point(O+(F*X+R*Y+N*Z)*(Layer?.72:1.),Normal,R);
        };
        FVertexInstanceID Rim[]={Tip(.34,-.189,.04),Tip(.504,-.134,.138),Tip(.471,0.,.104),
                                  Tip(.504,.134,.138),Tip(.34,.189,.04)};
        for(int32 K=0;K<4;++K)
        {
            const FVertexInstanceID Face[]={Base,Rim[K+1],Rim[K]};
            Description.CreateTriangle(Group,Face);
        }
    }
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bCommitMeshDescription=false;
    Params.bMarkPackageDirty=false;
    return Mesh->BuildFromMeshDescriptions({&Description},Params)?Mesh:nullptr;
}

UInstancedStaticMeshComponent* Batch(FCity& City,UStaticMesh* Mesh,const TArray<FTransform>& Transforms,
                                     FColor Hue,bool Moving=false)
{
    if(!Mesh||Transforms.IsEmpty()) return nullptr;
    UInstancedStaticMeshComponent* Part=NewObject<UInstancedStaticMeshComponent>(City.Owner);
    Part->SetupAttachment(City.Owner->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetAbsolute(true,true,true);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    Part->SetStaticMesh(Mesh);
    UMaterialInstanceDynamic* Shader=UMaterialInstanceDynamic::Create(Material(EMat::Blossom),Part);
    Shader->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(Hue));
    Part->SetMaterial(0,Shader);
    Part->SetCullDistances(7500,11200);
    Part->AddInstances(Transforms,false,false,false);
    if(Moving) Part->SetVisibility(false);
    Part->RegisterComponent();
    City.D.Garden->Instances.Add(Part);
    return Part;
}

struct FShoot
{
    FVector P;
    int32 Parent;
    int32 Load=1;
    FVector Pull=FVector::ZeroVector;
    int32 Count=0;
};

// Grow toward the nearest unreached points of the crown envelope. Each
// attractor influences only one branch at a time and disappears once
// reached. Reverse accumulation sizes limbs by their downstream load.
void Colonize(TArray<FShoot>& Tree,FRandomStream& Random)
{
    const FVector Lean=Az(Random.FRand()*6.28);
    Tree.Add({Up(-.27),-1});
    Tree.Add({Lean*.29+Up(1.96),0});
    Tree.Add({Lean*.49+Up(3.31),1});
    TArray<FVector> Attractors;
    for(int32 I=0;I<48;++I)
    {
        const double Arc=Random.FRand()*6.283,Dist=FMath::Sqrt(Random.FRand())*6.24;
        const double Level=Random.FRandRange(6.8f,10.5f)-Dist*.29;
        Attractors.Add(Az(Arc)*Dist+Up(Level)+Lean*1.16);
    }
    for(int32 Step=0;Step<13&&!Attractors.IsEmpty();++Step)
    {
        for(int32 K=Attractors.Num()-1;K>=0;--K)
        {
            int32 Closest=2;
            double Best=DBL_MAX;
            for(int32 J=2;J<Tree.Num();++J)
            {
                const double D2=FVector::DistSquared(Tree[J].P,Attractors[K]);
                if(D2<Best) { Best=D2; Closest=J; }
            }
            if(Best<1.88) { Attractors.RemoveAtSwap(K,1,EAllowShrinking::No); continue; }
            Tree[Closest].Pull+=(Attractors[K]-Tree[Closest].P).GetSafeNormal();
            ++Tree[Closest].Count;
        }
        const int32 Last=Tree.Num();
        for(int32 J=2;J<Last&&Tree.Num()<100;++J)
        {
            auto& Tip=Tree[J];
            if(!Tip.Count) continue;
            const FVector Drift=Az(Random.FRand()*6.283)*.13+Up(.045);
            const FVector Next=Tip.P+(Tip.Pull/Tip.Count+Drift).GetSafeNormal()*1.13;
            Tip.Pull=FVector::ZeroVector;
            Tip.Count=0;
            bool Duplicate=false;
            for(int32 K=J+1;K<Tree.Num();++K)
                if(FVector::DistSquared(Next,Tree[K].P)<.52) { Duplicate=true; break; }
            if(!Duplicate) Tree.Add({Next,J});
        }
        if(Tree.Num()==Last||Tree.Num()>=100) break;
    }
    for(int32 I=Tree.Num()-1;I>0;--I) Tree[Tree[I].Parent].Load+=Tree[I].Load;
}

void Rosette(FCity& City,FVector P,double Size,FColor Hue,FRandomStream& Random,FFlowers& Flowers)
{
    // Irregular shared-vertex canopy hulls remain visible when individual
    // flowers cull out. A dark underside gives each cloud a soft core.
    auto& Mesh=City.Section(P,EMat::Crown);
    constexpr int32 Sides=10;
    uint32 Low[Sides],High[Sides];
    FVector Leaves[Sides];
    const uint32 Bottom=City.Vertex(Mesh,P-Up(Size*.51),-Up(1.),Shade(Hue,.79));
    const uint32 Top=City.Vertex(Mesh,P+Up(Size*.72),Up(1.),Mix(Hue,FColor::White,.47));
    const double Twist=Random.FRand()*6.283;
    for(int32 K=0;K<Sides;++K)
    {
        const FVector F=Az(Twist+K*2.*PI/Sides),R=Right(F);
        const double Jitter=Random.FRandRange(-.25f,.25f);
        const FVector A=P+(F*(.77+Jitter)-Up(.12+Jitter*.88))*Size;
        const FVector B=P+(F*(.69-Jitter*.89)+R*.23+Up(.35+Jitter))*Size;
        Low[K]=City.Vertex(Mesh,A,(F-Up(.33)).GetSafeNormal(),Shade(Hue,.92+.55*Jitter));
        High[K]=City.Vertex(Mesh,B,(F+Up(.72)).GetSafeNormal(),Mix(Hue,FColor::White,.22+Jitter));
        Leaves[K]=A;
        for(int32 J=0;J<5;++J)
        {
            const FVector Edge=J==0?FMath::Lerp(P-Up(Size*.51),A,.58):J==4?FMath::Lerp(P+Up(Size*.72),B,.7):
                FMath::Lerp(A,B,(J-1)*.5);
            const FVector C=Edge+R*Random.FRandRange(-.28f,.28f)+Up(Random.FRandRange(-.15f,.15f))+F*.13;
            const double Scale=Random.FRandRange(.236f,.567f);
            const FVector N=(F+Up(J*.69-1.43)+R*Random.FRandRange(-.69f,.69f)).GetSafeNormal();
            const FQuat Q=FQuat::FindBetweenNormals(FVector::UpVector,N)*FQuat(FVector::UpVector,Twist+K+J);
            Flowers[Random.RandRange(0,Palette-1)].Emplace(Q,C*100.,FVector(Scale));
        }
    }
    for(int32 I=0;I<Sides;++I)
    {
        const int32 J=(I+1)%Sides;
        Mesh.ProcIndexBuffer.Append({Bottom,Low[I],Low[J],Low[I],High[J],Low[J],Low[I],High[I],High[J],High[I],Top,High[J]});
    }
    // Emit the other material only after finishing this section. A new
    // entry in the tile's material map can relocate its buffers.
    for(int32 K=0;K<Sides;K+=3)
    {
        const FVector F=Az(Twist+K*2.*PI/Sides),R=Right(F),A=Leaves[K];
        const FVector Stem=A-F*.34+Up(.12);
        for(int32 Leaf=-1;Leaf<=1;++Leaf)
        {
            const FVector Tip=A+F*.46+R*(.38*Leaf)-Up(.38+.12*Leaf);
            const FVector Mid=(Stem+Tip)*.5+Up(.095);
            City.Quad(Stem,Mid-R*.095,Tip,Mid+R*.095,RGB(0x7C9A49));
            City.Quad(Stem,Mid+R*.095,Tip,Mid-R*.095,RGB(0x557437));
        }
    }
}

void Cherry(FCity& City,FVector P,double Scale,FRandomStream& Random,FFlowers& Flowers)
{
    TArray<FShoot> Tree;
    Tree.Reserve(100);
    Colonize(Tree,Random);
    const FColor Bark=Mix(RGB(0x392233),RGB(0x754031),Random.FRand());
    const FColor Hue=Mix(RGB(0xF884AD),RGB(0xFFE0D7),Random.FRand());
    for(int32 I=1;I<Tree.Num();++I)
    {
        const auto& Node=Tree[I];
        const auto& Parent=Tree[Node.Parent];
        const FVector A=P+Parent.P*Scale,B=P+Node.P*Scale;
        const double Outer=Scale*(.013+.046*FMath::Sqrt(double(Node.Load)));
        const double Inner=I==1?Outer*1.55:FMath::Min(Outer*1.28,Scale*(.024+.046*FMath::Sqrt(double(Parent.Load))));
        City.Pole(A-(B-A)*.04,B+(B-A)*.045,Inner,Outer,Bark,I<4?8:5,EMat::Timber);
        if(Node.Load==1&&Node.P.Z>4.13)
        {
            const double Span=Scale*Random.FRandRange(1.24f,2.14f);
            Rosette(City,B,Span,Mix(Hue,RGB(0xFFAAC2),Random.FRand()*.49),Random,Flowers);
        }
    }
    for(int32 I=0;I<6;++I)
    {
        const FVector D=Az(I*1.047+.31),A=P+Up(Scale*.67),B=P+D*(Scale*Random.FRandRange(1.1f,2.1f))-Up(.13);
        City.Pole(A,B,.23*Scale,.077,Bark,6,EMat::Timber);
    }
}

void ShoulderBamboo(FCity& City,FVector P,FRandomStream& Random)
{
    for(int32 Stem=0;Stem<6;++Stem)
    {
        const FVector F=Az(Random.FRand()*6.283),R=Right(F);
        const FVector A=P+F*1.52-Up(.9),Axis=Up(Random.FRandRange(6.f,12.f))+F*1.89;
        const FColor Bark=Mix(RGB(0x436C34),RGB(0xACC652),Random.FRand());
        City.Pole(A,A+Axis,.123,.048,Bark,6);
        for(int32 I=3;I<=7;++I)
        {
            const FVector C=A+Axis*(I/8.);
            City.Pole(C,C+Up(.086),.141,.12,Shade(Bark,.76),5);
            const FVector V=I%2?R:-R;
            const FVector Top=C+V*.95+Up(.53);
            City.Pole(C,Top,.046,.013,Bark,4);
            for(int32 K=-2;K<3;++K)
            {
                const FVector Tip=Top+V*1.12+F*(K*.43)+Up(.18-.12*K*K);
                const FVector Mid=(Top+Tip)*.5+Up(.19);
                City.Quad(Top,Mid-F*.16,Tip,Mid+F*.16,Shade(Bark,1.1));
                City.Quad(Top,Mid+F*.16,Tip,Mid-F*.16,Shade(Bark,.75));
            }
        }
    }
}
}

void BuildCanopy(FCity& City,const TArray<FVector>& Road)
{
    City.D.Garden=MakeShared<FGarden>();
    City.D.Garden->Pond=MakePond(City,{6608.,2524.,28.},12.5);
    // Trunk collision is independent of the render seed and remains
    // identical when the dedicated simulation skips geometry.
    TArray<FVector> Avenue;
    FRandomStream Plot(50123);
    for(int32 I=0;I<44;++I)
        for(double S:{-1.,1.})
        {
            const double X=6319.+I*12.83+Plot.FRandRange(-1.6f,1.6f);
            if(S<0.&&X>6542.&&X<6642.) continue;
            Avenue.Add({X,2550.+S*Plot.FRandRange(14.93f,16.82f),28.});
        }
    for(FVector P: {FVector(6582.,2517.,28.),FVector(6636.,2519.,28.),FVector(6643.,2504.,28.),
                    FVector(6569.,2508.,28.),FVector(6525.,2518.,28.),FVector(6699.,2518.,28.)})
        Avenue.Add(P);
    for(const auto& P:Avenue) City.D.Wall(P+Up(1.88),FVector(.9,.9,4.),FVector::ForwardVector,false);
    if(!City.Owner) return;
    const int32 Saved=City.Detail;
    City.Detail=1;
    FFlowers Flowers;
    FRandomStream Random(22836);
    for(const auto& P:Avenue)
    {
        Cherry(City,P,Random.FRandRange(.92f,1.37f),Random,Flowers);
        for(int32 K=0;K<24;++K)
        {
            const FVector A=P+Az(K*2.4)*Random.FRandRange(.8f,4.2f)+Up(.126);
            const double Scale=Random.FRandRange(.072f,.204f);
            Flowers[K%Palette].Emplace(FQuat(FVector::UpVector,K*1.924),A*100.,FVector(Scale));
        }
    }
    // Stone outcrops, cedars and spring foliage follow the elevation of
    // the verges. Leave a broad view corridor to the pagoda and pool.
    for(int32 I=4;I<Road.Num()-4;I+=3)
    {
        const FVector P=Road[I],F=(Road[I+1]-Road[I-1]).GetSafeNormal2D();
        if(P.Y>2380.&&P.Y<2700.&&P.X>6280.&&P.X<6910.) continue;
        for(double S:{-1.,1.})
        {
            const FVector Out=Right(F)*S;
            FVector A=P+Out*Random.FRandRange(18.f,27.f);
            A.Z=City.D.Bed(A.X,A.Y);
            if(A.Z<2.8||(FMath::Abs(A.Y-1880.)<35.&&A.X<6498.)) continue;
            if(I%15==4&&P.X<6950.&&P.Y<2400.) ShoulderBamboo(City,A,Random);
            else if(I%24==4)
                Cherry(City,A,Random.FRandRange(1.13f,1.48f),Random,Flowers);
            else if(I%9!=4)
                Canopy::Pine(City,A,Random.FRandRange(8.f,23.f),Random.FRand());
            else
            {
                const double R=Random.FRandRange(1.7f,4.6f);
                City.Pole(A-Up(1.1),A+Up(R*.65),R,R*.73,RGB(0x686A66),6,EMat::Masonry);
                City.Pole(A+Up(R*.65),A+Up(R*.97),R*.73,.01,RGB(0x729044),6);
            }
        }
    }
    City.Detail=Saved;
    UStaticMesh* Flower=FlowerMesh(false);
    const FColor Tints[]={RGB(0xFFB4C7),RGB(0xFE78A6),RGB(0xFFDEE0)};
    for(int32 K=0;K<Palette;++K) Batch(City,Flower,Flowers[K],Tints[K]);
    auto& Garden=*City.D.Garden;
    Garden.Flutter.Init(FTransform(FQuat::Identity,FVector(660800.,255000.,3100.),FVector(.08)),PetalCount);
    Garden.Wind=Batch(City,FlowerMesh(true),Garden.Flutter,RGB(0xFFB3CA),true);
}

void Animate(FIslandData& D,float Time,FVector ViewPos)
{
    if(!D.Garden) return;
    auto& Garden=*D.Garden;
    AnimatePond(Garden.Pond,Time,ViewPos);
    auto* Wind=Garden.Wind.Get();
    if(!Wind) return;
    if(ViewPos.X<6200.||ViewPos.X>7000.||FMath::Abs(ViewPos.Y-2550.)>118.||ViewPos.Z>146.)
    {
        if(Wind->IsVisible()) Wind->SetVisibility(false);
        return;
    }
    if(Wind->IsVisible()&&FMath::Abs(Time-Garden.Last)<.033f) return;
    Garden.Last=Time;
    for(int32 I=0;I<PetalCount;++I)
    {
        const double Phase=I*2.3999632,T=Time*(.81+(I%17)*.046)+Phase;
        const double Age=FMath::Frac(T*.129);
        const double Sweep=FMath::Sin(T*1.25);
        const double X=6307.+(I*151%575)+Age*6.72+1.88*Sweep;
        const double Y=2550.+(I%2?1.:-1.)*(13.-Age*(I%31))+2.28*FMath::Cos(T*2.);
        const double Z=28.17+(1.-Age)*(6.+I%8)+.16*Sweep;
        const double Scale=(.118+.039*(I%7))*Ramp(0.,.088,Age)*Ramp(1.,.94,Age);
        const FQuat Q=FQuat(FVector::UpVector,T)*FQuat(FVector::RightVector,T*2.16);
        Garden.Flutter[I]=FTransform(Q,FVector(X,Y,Z)*100.,FVector(Scale));
    }
    Wind->BatchUpdateInstancesTransforms(0,Garden.Flutter,false,true,true);
    if(!Wind->IsVisible()) Wind->SetVisibility(true);
}

void Release(FIslandData& D)
{
    if(D.Garden)
        for(const auto& Part:D.Garden->Instances)
            if(Part.IsValid()) Part->DestroyComponent();
}
}
