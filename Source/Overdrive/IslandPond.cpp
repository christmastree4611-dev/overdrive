#include "IslandPond.h"
#include "IslandPrivate.h"

namespace OD::Aurora
{
struct FPond
{
    struct FKoi
    {
        double Length,Phase,Orbit,Rate;
        int32 First,Last;
    };
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    FVector Centre;
    double Radius;
    TArray<FKoi> Fish;
    TArray<FPropVertex> Rest;
    TArray<FVector> Positions,Normals;
    float Last=-100.f;
    bool Visible=false;
};

namespace KoiGarden
{
constexpr double Water=.54,Bed=.083;
constexpr int32 Sides=80;

double Shore(double A,double Radius)
{
    return Radius*(.89+.071*FMath::Cos(3.*A-4.26)+.039*FMath::Cos(2.*A-3.9));
}

void Basin(FCity& City,FVector Centre,double Radius)
{
    // The collision rim uses exactly the same chords as the stone coping.
    for(int32 I=0;I<Sides;++I)
    {
        const double A=I*2.*PI/Sides,B=(I+1)*2.*PI/Sides;
        auto Edge=[&](double Angle){ return Centre+Az(Angle)*(Shore(Angle,Radius)-.31); };
        const FVector P=Edge(A),Q=Edge(B),X=(Q-P).GetSafeNormal();
        const double Span=(Q-P).Size();
        const FVector Mid=(P+Q)*.5;
        City.D.Wall(Mid+Up(.34),FVector(Span+.035,.62,.68),X);
        if(!City.Owner) continue;

        const FColor Slate=RGB(0x536063);
        const FColor Cap=Shade(RGB(0xacaa98),.91+.1*FMath::Cos(8.64*I));
        City.Box(Mid+Up(.222),FVector(Span+.08,.52,.604),Slate,EMat::Masonry,X);
        City.Box(Mid+Up(.535),FVector(Span+.07,.56,.054),Shade(Slate,.65),EMat::Slate,X);
        const FVector L=P+.006*X+Up(.56),R=Q-.006*X+Up(.56);
        const FVector Corners[]={L-.31*Az(A),L+.31*Az(A),R+.31*Az(B),R-.31*Az(B)};
        const FVector Top[]={L-.28*Az(A)+Up(.12),L+.28*Az(A)+Up(.12),R+.28*Az(B)+Up(.12),R-.28*Az(B)+Up(.12)};
        for(int32 J=0;J<4;++J)
        {
            const int32 K=(J+1)%4;
            City.Quad(Corners[J],Corners[K],Corners[K]+Up(.09),Corners[J]+Up(.09),Shade(Cap,.81),EMat::Masonry);
            City.Quad(Corners[J]+Up(.09),Corners[K]+Up(.09),Top[K],Top[J],Cap,EMat::Masonry);
        }
        City.Quad(Top[0],Top[1],Top[2],Top[3],Cap,EMat::Masonry);
    }
}

UProceduralMeshComponent* Component(FCity& City,FVector Centre,float Distance,bool Fish=false)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(City.Owner);
    Mesh->SetupAttachment(City.Owner->GetRootComponent());
    Mesh->SetAbsolute(true,true,true);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetWorldLocation(Centre*100.);
    Mesh->SetCullDistance(Distance*100.f);
    Mesh->SetCastShadow(Fish);
    Mesh->SetVisibility(!Fish);
    City.D.Meshes.Add(Mesh);
    return Mesh;
}

void Fill(FCity& City,FVector Centre,double Radius)
{
    auto* Mesh=Component(City,Centre,420.f);
    for(int32 Layer=0;Layer<2;++Layer)
    {
        const bool Surface=Layer==1;
        FProcMeshSection S;
        const auto Point=[&](FVector Offset,FColor Tint)
        {
            City.Vertex(S,Offset+Up(Surface ? Water:Bed),FVector::UpVector,Surface ? RGB(0x2e868b):Tint);
        };
        Point(FVector::ZeroVector,RGB(0x154449));
        const double Rings[]={.27,.64,.88,.961,1.};
        const uint32 Colours[]={0x235659,0x336860,0x4d8676,0x609389,0x233e3a};
        for(int32 R=0;R<(Surface ? 1:5);++R)
        {
            const uint32 Start=S.ProcVertexBuffer.Num();
            for(int32 I=0;I<Sides;++I)
            {
                const double A=I*2.*PI/Sides;
                const double Extent=Shore(A,Radius)-.46;
                Point(Az(A)*Extent*(Surface ? 1.:Rings[R]),Shade(RGB(Colours[R]),.93+.09*FMath::Cos(9.*A+R)));
                const uint32 J=Start+I,K=Start+(I+1)%Sides;
                if(!R) S.ProcIndexBuffer.Append({0,K,J});
                else S.ProcIndexBuffer.Append({J-Sides,K,J,J-Sides,K-Sides,K});
            }
        }
        auto* Shader=LoadObject<UMaterialInterface>(nullptr,Surface ?
            TEXT("/Game/Materials/M_PondWater.M_PondWater") : TEXT("/Game/Materials/M_PondBed.M_PondBed"));
        City.TotalTriangles+=S.ProcIndexBuffer.Num()/3;
        Mesh->SetProcMeshSection(Layer,S);
        Mesh->SetMaterial(Layer,Shader ? Shader:Material(EMat::Matte));
    }
    Mesh->RegisterComponent();
}

void Boulder(FCity& City,FVector P,double Size,FRandomStream& Rand)
{
    // Irregular wet stones, with a lighter, mossy crown above the waterline.
    constexpr int32 N=7;
    const FVector X=Az(Rand.FRand()*6.28),Y=Right(X)*Rand.FRandRange(.58f,.9f);
    const double H=Size*Rand.FRandRange(.72f,1.22f);
    const FColor Base=Mix(RGB(0x334748),RGB(0x636965),Rand.FRand());
    const FColor Crown=Bed+.65*H>Water ? Mix(Base,RGB(0x77884e),Rand.FRand()):Base;
    FVector Rim[N],Top[N];
    for(int32 I=0;I<N;++I)
    {
        const double A=2.*PI*I/N;
        const FVector V=(X*FMath::Cos(A)+Y*FMath::Sin(A))*Size*Rand.FRandRange(.8f,1.14f);
        Rim[I]=P+V+Up(H*Rand.FRandRange(.19f,.45f));
        Top[I]=P+V*.62+Up(H*Rand.FRandRange(.68f,.94f))+X*Size*.12;
    }
    for(int32 I=0;I<N;++I)
    {
        const int32 J=(I+1)%N;
        City.Tri(P-Up(H),Rim[J],Rim[I],Base);
        City.Quad(Rim[I],Rim[J],Top[J],Top[I],Base);
        City.Tri(Top[I],Top[J],P+Up(H),Crown);
    }
}

void Lily(FCity& City,FVector P,double Size,double Angle,bool Flower)
{
    // Leave a notch opposite the vein that carries the flower.
    const FColor Green=Mix(RGB(0x287257),RGB(0x96b346),.46+.35*FMath::Cos(Angle));
    auto Edge=[&](int32 I)
    {
        const double A=Angle+.18+I*(2.*PI-.36)/15.;
        return P+Az(A)*(Size*(1.+.045*FMath::Sin(A*4.)))+Up(.012+.008*FMath::Cos(A*3.));
    };
    for(int32 I=0;I<15;++I)
    {
        const FVector E=Edge(I);
        City.Tri(P,E,Edge(I+1),Shade(Green,1.+.064*FMath::Cos(4.*I)));
        if(I%3==1) City.Stripe(P+Up(.002),P+(E-P)*.85+Up(.002),.005,Shade(Green,1.23));
    }
    if(!Flower) return;
    const FVector Bud=P-Az(Angle)*Size*.35+Up(.046);
    for(int32 Layer=0;Layer<2;++Layer)
    {
        const FColor Pink=Layer ? RGB(0xffddd7):RGB(0xf582ac);
        const EMat Petal=Layer ? EMat::Matte:EMat::Blossom;
        for(int32 I=0;I<9;++I)
        {
            const FVector X=Az(Angle+(I+.5*Layer)*2.*PI/9.),Y=Right(X)*(.043-.009*Layer);
            const FVector Mid=Bud+X*.067+Up(.015+.024*Layer);
            const FVector Tip=Bud+X*(.14-.04*Layer)+Up(.055+.056*Layer);
            City.Tri(Bud,Mid-Y,Tip,Pink,Petal);
            City.Tri(Bud,Tip,Mid+Y,Shade(Pink,1.085),Petal);
        }
    }
    City.Pole(Bud,Bud+Up(.08),.044,.001,RGB(0xffc658),9);
}

void Garden(FCity& City,FVector Centre,double Radius)
{
    FRandomStream Rand(461);
    for(int32 I=0;I<19;++I)
    {
        const double A=I*2.*PI/19.+Rand.FRandRange(-.05f,.05f);
        const FVector X=Az(A),Y=Right(X),P=X*(Shore(A,Radius)-1.08);
        for(int32 J=0;J<7;++J)
        {
            const double Bearing=A+Rand.FRandRange(-.096f,.096f);
            const double Size=J==0 && I%3==0 ? .78 : Rand.FRandRange(.14f,.43f);
            const double Inset=Size>.5 ? 1.05:Rand.FRandRange(.82f,1.4f);
            const FVector Stone=Az(Bearing)*(Shore(Bearing,Radius)-Inset);
            Boulder(City,Centre+Stone+Up(Bed),Size,Rand);
        }
        if(I%3==0)
        {
            for(int32 J=0;J<23;++J)
            {
                const FVector Root=Centre+P+Y*Rand.FRandRange(-.58f,.58f)+Up(.25);
                const FVector Lean=Az(Rand.FRand()*6.28)*Rand.FRandRange(.06f,.44f);
                const FVector Knee=Root+Lean*.33+Up(.45);
                const FVector Tip=Root+Lean+Up(Rand.FRandRange(.64f,1.2f));
                const FColor Green=Mix(RGB(0x376442),RGB(0xbec85d),Rand.FRand());
                City.Quad(Root-.014*Y,Root+.014*Y,Knee+.024*Y,Knee-.024*Y,Shade(Green,.74));
                City.Tri(Knee-.024*Y,Knee+.024*Y,Tip,Green);
            }
        }
        if(I%3==1) continue;
        for(int32 J=0;J<10;++J)
        {
            const FVector Leaf=P-X*(.48+.43*(J%3))+Y*((J/3-1.5)*.52+Rand.FRandRange(-.27f,.27f));
            Lily(City,Centre+Leaf+Up(Water+.009+.003*(J%5)),Rand.FRandRange(.13f,.314f),Rand.FRand()*6.28,J%7==0);
        }
    }
}

// Ring radii in fractions of body length. The back stays broad behind the
// gills, narrowing to a small caudal peduncle just before the forked fin.
void Carp(FCity& City,FProcMeshSection& S,int32 Kind,double Length,double Seed)
{
    const FColor Pearl=RGB(0xfff5db),Ink=RGB(0x1c2434);
    const FColor Mark=Kind==1 ? RGB(0xffb127):RGB(0xf33715);
    const FColor Tail=Kind==1 ? RGB(0xffd775):RGB(0xf7eacb);
    const FVector Profile[]={
        {.46,.012,.016},{.444,.043,.038},{.414,.063,.065},{.37,.081,.081},
        {.31,.096,.096},{.25,.112,.101},{.19,.117,.108},{.13,.117,.112},
        {.07,.112,.111},{.01,.102,.101},{-.05,.09,.092},{-.11,.071,.081},
        {-.17,.055,.064},{-.23,.038,.047},{-.28,.023,.036},{-.32,.017,.032}};
    constexpr int32 N=12;
    const uint32 Start=S.ProcVertexBuffer.Num();
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Profile));++I)
    {
        const auto& R=Profile[I];
        const auto D=Profile[FMath::Max(I-1,0)]-Profile[FMath::Min(I+1,int32(UE_ARRAY_COUNT(Profile))-1)];
        for(int32 J=0;J<N;++J)
        {
            const double A=J*2.*PI/N,C=FMath::Cos(A),Z=FMath::Sin(A);
            const FVector Normal=FVector(-.5*(D.Y+D.Z)/D.X,C,Z).GetSafeNormal();
            const FVector P=FVector(R.X,R.Y*C,R.Z*Z-.018*Ramp(.31,.46,R.X));
            const double Patch=FMath::Cos(29.*R.X+Seed+.84*C)+.52*FMath::Sin(44.*R.X+4.*C);
            FColor Tint=Pearl;
            if(Kind==1 || (Z>.55-Patch && I>0) || (I==2 && Z>.49)) Tint=Mark;
            if(Kind>=2 && Z>-.3 && FMath::Cos(62.*R.X-Seed+4.*C)>.67 && I>3) Tint=Ink;
            if(Kind==3 && Z>0. && Patch<-.45) Tint=Ink;
            if(Z<-.4) Tint=Mix(Tint,Pearl,.64);
            City.Vertex(S,P*Length,Normal,Shade(Tint,.961+.039*FMath::Cos(3.1*I+2.9*J)));
            const uint32 U=Start+I*N+J,V=Start+I*N+(J+1)%N;
            if(I) S.ProcIndexBuffer.Append({U-N,V,U,U-N,V-N,V});
        }
    }
    auto Tri=[&](FVector A,FVector B,FVector C,FColor Tint)
    {
        const FVector Normal=((B-A)^(C-A)).GetSafeNormal();
        const uint32 K=City.Vertex(S,A*Length,Normal,Tint);
        City.Vertex(S,B*Length,Normal,Tint);
        City.Vertex(S,C*Length,Normal,Tint);
        S.ProcIndexBuffer.Append({K,K+2,K+1});
    };
    for(double Side : {-1.,1.})
    {
        const FVector Base(-.298,0.,.031*Side),Tip(-.54,0.,.126*Side),Fork(-.452,0.,0.);
        Tri(Base,FVector(-.298,0.,0.),Fork,Tail);
        Tri(Base,Tip,Fork,Shade(Tail,.91));
        Tri(Base,FVector(-.448,0.,.104*Side),Tip,Tail);
        const FVector Gill(.261,.092*Side,-.01),Wing(.101,.206*Side,-.062);
        Tri(Gill,Wing,FVector(.115,.084*Side,-.01),Tail);
        Tri(Gill,FVector(.179,.194*Side,-.057),Wing,Shade(Tail,.86));
        Tri(FVector(-.07,.067*Side,-.032),FVector(-.17,.114*Side,-.065),FVector(-.158,.031*Side,-.03),Tail);
        Tri(FVector(.45,.03*Side,-.023),FVector(.433,.036*Side,-.03),FVector(.41,.083*Side,-.064),Tail);
        const FVector Eye(.365,.077*Side,.036),Axis=FVector(0.,-.43*Side,.9)*.016;
        for(int32 I=0;I<7;++I)
        {
            auto Lid=[&](double Angle){ return Eye+FVector(.017*FMath::Cos(Angle),0.,0.)+Axis*FMath::Sin(Angle); };
            Tri(Eye+FVector(0.,.009*Side,.003),Lid(I*2.*PI/7.),Lid((I+1)*2.*PI/7.),I==2 ? Pearl:Ink);
        }
    }
    const uint32 Last=Start+uint32(UE_ARRAY_COUNT(Profile)-1)*N;
    for(int32 I=1;I+1<N;++I)
        S.ProcIndexBuffer.Append({Start,Start+I+1,Start+I,Last,Last+I,Last+I+1});
    Tri(FVector(.14,0.,.09),FVector(.063,0.,.15),FVector(-.167,0.,.051),Tail);
    Tri(FVector(.063,0.,.15),FVector(-.112,0.,.118),FVector(-.167,0.,.051),Shade(Tail,.85));
}

void Stock(FCity& City,FPond& Group)
{
    FProcMeshSection S;
    FRandomStream Rand(195);
    for(int32 Lane=0;Lane<4;++Lane)
    {
        const int32 Count=3+2*Lane;
        const double Orbit=Lane==3 ? .746:.225+.18*Lane;
        const double Rate=(Lane%2 ? -.62:.49)/(Group.Radius*Orbit);
        for(int32 I=0;I<Count;++I)
        {
            const double Length=Rand.FRandRange(.77f,1.12f);
            const double Phase=(I+Rand.FRandRange(-.2f,.2f))*2.*PI/Count+Lane*1.25;
            const int32 Start=S.ProcVertexBuffer.Num();
            Carp(City,S,(I+Lane)%4,Length,Phase*3.85);
            Group.Fish.Add({Length,Phase,Orbit,Rate,Start,S.ProcVertexBuffer.Num()});
        }
    }
    Group.Rest.Reserve(S.ProcVertexBuffer.Num());
    for(const FProcMeshVertex& V:S.ProcVertexBuffer)
        Group.Rest.Add({FVector3f(V.Position),FVector3f(V.Normal)});
    Group.Positions.SetNumUninitialized(Group.Rest.Num());
    Group.Normals.SetNumUninitialized(Group.Rest.Num());
    auto* Mesh=Component(City,Group.Centre,65.f,true);
    City.TotalTriangles+=S.ProcIndexBuffer.Num()/3;
    Mesh->SetProcMeshSection(0,S);
    Mesh->SetMaterial(0,Material(EMat::Gloss));
    Mesh->RegisterComponent();
    Group.Mesh=Mesh;
}
}

TSharedPtr<FPond> MakePond(FCity& City,FVector Centre,double Radius)
{
    TGuardValue<int32> RestoreDetail(City.Detail,0);
    KoiGarden::Basin(City,Centre,Radius);
    if(!City.Owner) return {};
    auto Pond=MakeShared<FPond>();
    Pond->Centre=Centre;
    Pond->Radius=Radius;
    KoiGarden::Fill(City,Centre,Radius);
    City.Detail=1;
    KoiGarden::Garden(City,Centre,Radius);
    KoiGarden::Stock(City,*Pond);
    return Pond;
}

void AnimatePond(const TSharedPtr<FPond>& Pond,float Time,FVector ViewPos)
{
    if(!Pond) return;
    FPond& Group=*Pond;
    auto* Mesh=Group.Mesh.Get();
    if(!Mesh) return;
    const double Dist2=FVector::DistSquared(ViewPos,Group.Centre);
    if(Dist2>65.*65.)
    {
        if(Group.Visible) Mesh->SetVisibility(false);
        Group.Visible=false;
        return;
    }
    if(Group.Visible && FMath::Abs(Time-Group.Last)<(Dist2>32.*32. ? .066f:.031f)) return;
    Group.Last=Time;
    for(const auto& Fish:Group.Fish)
    {
        // Use the actual path tangent, including the staggered changes of speed
        // and radius. A travelling wave flexes the spine through to the tail.
        const auto Path=[&](double T)
        {
            const double A=Fish.Phase+Fish.Rate*(T+1.05*FMath::Sin(.46*T+Fish.Phase));
            // Keep the outermost carp inside the fringe of submerged rocks.
            const double Sway=Fish.Orbit>.7 ? .22:.455;
            const double Radius=KoiGarden::Shore(A,Group.Radius)*Fish.Orbit+Sway*FMath::Sin(T*.63+3.*Fish.Phase);
            return Az(A)*Radius;
        };
        const FVector Centre=Path(Time);
        const double Beat=Time*(4.72/Fish.Length)+Fish.Phase;
        const double Heading=(Path(Time+.025)-Centre).HeadingAngle()+.047*FMath::Sin(Beat);
        const FVector Origin=(Centre+Up(.3+.042*FMath::Cos(Beat*.19)))*100.;
        for(int32 I=Fish.First;I<Fish.Last;++I)
        {
            const auto& Rest=Group.Rest[I];
            const FVector Local(Rest.P);
            const double Weight=FMath::Clamp(-Local.X/(Fish.Length*54.),0.,1.);
            const double Yaw=Heading+(.035+.338*Weight)*FMath::Sin(Beat-2.01*Weight);
            const FQuat Bend(FVector::UpVector,Yaw);
            Group.Positions[I]=Origin+Bend.RotateVector(Local);
            Group.Normals[I]=Bend.RotateVector(FVector(Rest.N));
        }
    }
    Mesh->UpdateMeshSection(0,Group.Positions,Group.Normals,{},{},{});
    if(!Group.Visible) Mesh->SetVisibility(true);
    Group.Visible=true;
}
}
