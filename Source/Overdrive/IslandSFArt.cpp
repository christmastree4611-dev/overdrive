#include "IslandSFArt.h"
#include "IslandSurvey.h"
#include "IslandSanFrancisco.h"
#include "Geo.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace OD::Aurora::SF
{
namespace
{
const FColor Chalk=RGB(0xFAF0DC),Amber=RGB(0xFFB156),Moss=RGB(0x31735B),Bottle=RGB(0x2A4D4D);
const FColor Oak=RGB(0x6A3420),Pine=RGB(0x203D34),Brick=RGB(0x9B4837),Soot=RGB(0x26333E);
const FColor Flint=RGB(0x5A646A),Marine=RGB(0x496B7D),Wood=RGB(0x947451),Chrome=RGB(0xCBC4AF);
const FColor Coral=RGB(0xE45326),SignalRed=RGB(0xC2281F),Lake=RGB(0x719BAA);
const FVector East=FVector::ForwardVector,South=FVector::RightVector;
constexpr int32 Ladies=8,Flats=4,Stalls=4,Banks=4,TreeKinds=4;
constexpr int32 RearStart=Ladies+Flats+Stalls+Banks+TreeKinds,Total=RearStart+1;
constexpr int32 FlatStart=Ladies,MarketStart=FlatStart+Flats,BankStart=MarketStart+Stalls,TreeStart=BankStart+Banks;

FVector Seat(FVector P){return FVector(P.X,P.Y,Level(P.X,P.Y)+.12);}
FColor Paint(int32 I)
{
    static constexpr uint32 Body[]={0xBD6564,0xE5A659,0xDACE84,0x7FB8A0,0x70A6C1,0x7088B3,0xBA93B7,0xDFC6AE,
        0xEBD7B8,0xAD6350,0xBED0C1,0xE4C88F,0xCB9D75,0xBA6856,0xC6BFA4,0xBCB3AE,
        0xBCCCD4,0xC29779,0xEAD6BD,0x32666B};
    return RGB(Body[I]);
}

// One GPU instance per frontage. All sills, windows and dormers are shared
// between copies of a style. Independent city chunks own its collision and
// long-range shell, so the skyline remains visible well beyond the LOD radius.
struct FArchitecture
{
    FGeo Walls,Glass,Lights;
    bool HasStorefront=false;
    void Box(FVector P,FVector Size,FColor C) {Walls.Box(P,FQuat::Identity,Size*.5,C);}
    static void Plane(FGeo& Geo,FVector P,FVector Face,double Width,double Height,FColor C)
    {
        const FVector W=Right(Face)*(Width*.5),H=Up(Height*.5);
        Geo.Face(P-W-H,P+W-H,P+W+H,P-W+H,C,Face);
    }
    void Window(FVector P,FVector Face,double Width,double Height,FColor Frame,bool Cross=true)
    {
        Plane(Walls,P,Face,Width+.31,Height+.32,Frame);
        Plane(Walls,P+Face*.028,Face,Width+.12,Height+.12,Soot);
        Plane(Glass,P+Face*.05,Face,Width,Height,Marine);
        if(Cross)
        {
            Plane(Walls,P+Face*.072,Face,.085,Height,Frame);
            Plane(Walls,P+Face*.073+Up(Height*.13),Face,Width,.091,Frame);
        }
    }
    void Spire(FVector Foot,double Radius,double H,FColor Hue)
    {
        for(int32 I=0;I<6;++I)
        {
            const FVector L=Az(I*PI/3.)*Radius,R=Az((I+1)*PI/3.)*Radius;
            Walls.Face(Foot+L,Foot+R,Foot+R*.005+Up(H),Foot+L*.005+Up(H),Hue);
        }
    }

    // Frontage at x=0, twelve metres wide, two or three floors. A
    // three-sided bay projects over the garage, with stairs to a side door.
    void Victorian(int32 I)
    {
        const FColor Body=Paint(I),Trim=I%2?Chalk:RGB(0xFFF4DB);
        const FColor Accent=I%3==0?Bottle:I%3==1?Brick:RGB(0x2B445D);
        const int32 Levels=2+(I==2||I==4||I==7);
        const double Top=2.7+Levels*3.45;
        const double K=I%2?1.:-1.;
        Box({.08,0,1.33},{.25,11.96,2.66},Shade(Body,.68));
        Box({.28,0,2.71},{.64,12.,.31},Trim);
        Plane(Walls,{.24,K*1.23,1.33},East,6.28,2.41,Accent);
        for(int32 J=0;J<7;++J)Plane(Walls,{.26,K*1.23,.42+J*.31},East,6.03,.265,Shade(Trim,.82));
        for(int32 J=0;J<6;++J)Plane(Glass,{.28,K*1.23+(J-2.5)*.96,2.04},East,.8,.32,Marine);
        const double Door=-K*3.47;
        for(int32 S=0;S<9;++S)
        {
            const double H=2.77*(9-S)/9.;
            Box({.68+S*.304,Door,H*.5},{S?.316:1.1,2.8,H},Chrome);
        }
        for(double Side:{-1.,1.})
        {
            const double Y=Door+Side*1.35;
            Box({.79,Y,3.94},{.23,.23,2.96},Trim);
            Box({3.11,Y,.65},{.23,.25,1.34},Accent);
            Walls.Beam({.76,Y,3.67},{3.11,Y,1.34},.074,Trim);
            Box({.19,Side*5.74,(Top+2.8)*.5},{.39,.29,Top-2.8},Trim);
        }
        Plane(Walls,{.058,Door,4.1},East,1.86,2.77,Trim);
        Plane(Walls,{.087,Door,4.02},East,1.56,2.61,Accent);
        Plane(Glass,{.123,Door,4.61},East,.92,.96,Bottle);
        Box({.59,Door,5.62},{1.96,3.35,.25},Trim);
        Plane(Lights,{.14,Door-1.21,4.76},East,.21,.46,Amber);
        const double BayY=1.64*K;
        for(int32 J=0;J<Levels;++J)
        {
            const double H=2.78+3.45*J;
            if(J>0)Window({.07,Door,H+1.63},East,1.74,2.22,Trim);
            const FVector A(.02,BayY-3.22,H),B(1.52,BayY-1.84,H),C(1.52,BayY+1.84,H),D(.02,BayY+3.22,H);
            const FVector Corners[]={A,B,C,D};
            for(int32 E=0;E<3;++E)
            {
                const FVector From=Corners[E],To=Corners[E+1],N=-Right(To-From).GetSafeNormal();
                const FVector Mid=(From+To)*.5;
                const double Span=FVector::Dist(From,To);
                Walls.Face(From,To,To+Up(3.45),From+Up(3.45),Body,N);
                Window(Mid+N*.043+Up(1.71),N,Span-.54,2.14,Trim);
                Plane(Walls,Mid+N*.14+Up(.17),N,Span+.17,.32,Accent);
                Plane(Walls,Mid+N*.15+Up(3.14),N,Span+.18,.18,Trim);
                Walls.Beam(From,From+Up(3.46),.104,Trim);
            }
            Walls.Face(A,B,C,D,Trim,-FVector::UpVector);
        }
        Box({.49,0.,Top-.07},{2.4,11.99,.32},Trim);
        Box({.26,0.,Top+.21},{1.84,11.93,.27},Accent);
        for(int32 J=0;J<14;++J)Box({1.22,J*.837-5.44,Top-.42},{.41,.18,.48},Trim);
        const FVector Peak(1.57,BayY,Top+3.68);
        for(double Sign:{-1.,1.})
        {
            const FVector Edge(1.57,BayY+Sign*3.67,Top+.28);
            const FVector Back=East*13.;
            Walls.Face(Peak,Edge,Edge-Back,Peak-Back,Accent,(South*Sign+Up(1.)).GetSafeNormal());
            Walls.Beam(Peak,Edge,.187,Trim);
            Walls.Beam(Peak-Up(.63),Edge-South*Sign*.77,.066,Accent);
        }
        Walls.Face({1.41,BayY-3.65,Top+.27},{1.41,BayY+3.65,Top+.27},Peak-East*.16+South*.05,Peak-East*.16-South*.05,Body,East);
        Window({1.47,BayY,Top+1.42},East,.87,1.14,Trim);
        Box({-6.,4.1*K,Top+.77},{1.12,.8,1.58},Brick);
        Box({-6.,4.1*K,Top+1.61},{1.4,1.01,.18},Trim);
        if(I%3==0)Spire({1.47,BayY,Top+3.55},.32,1.58,Accent);
    }

    void Apartment(int32 I)
    {
        HasStorefront=true;
        const FColor Body=Paint(I);
        const int32 Storeys=3+I%3;
        const double H=4.5+3.22*Storeys;
        Box({.16,0,H-.2},{.74,24.,.48},Chalk);
        Box({.34,0,H-.69},{.58,24.,.32},Shade(Body,.55));
        Box({.09,0,2.18},{.24,24.,4.36},Shade(Body,.72));
        for(int32 J=-2;J<2;++J)
        {
            const double Y=(J+.5)*5.97;
            Window({.26,Y,2.15},East,4.55,3.21,Chalk,false);
            Plane(Walls,{.34,Y,2.15},East,.21,3.31,Chalk);
            for(int32 L=0;L<Storeys;++L)
            {
                const double Z=6.08+L*3.22;
                for(double S:{-1.,1.})Window({.053,Y+S*1.17,Z},East,1.38,2.01,Chalk,false);
                if((I+J)%2==0)
                {
                    Box({.46,Y,Z-1.22},{.97,4.99,.19},Chrome);
                    for(int K=0;K<8;++K)Plane(Walls,{.93,Y+(K-3.5)*.675,Z-.74},East,.056,.92,Soot);
                    Plane(Walls,{.94,Y,Z-.29},East,4.88,.128,Soot);
                }
            }
        }
        const FColor Hue=I%3==0?Moss:I%3==1?SignalRed:Marine;
        Box({.46,0,4.41},{1.04,23.89,.32},Chalk);
        for(int32 J=0;J<24;++J)
        {
            const FVector A(.32,J-11.99,3.89),B=A+South*.992,R=East*1.71-Up(.51);
            Walls.Face(A,B,B+R,A+R,J%2==0?Hue:Chalk,FVector(.29,0.,.95));
            Plane(Walls,A+R+South*.49-Up(.19),East,.99,.38,J%2==0?Hue:Chalk);
        }
    }
    void Depot(int32 I)
    {
        const double H=7.3+(I%4)*.54;
        for(int32 J=-2;J<2;++J)
        {
            const double Y=(J+.5)*7.48;
            Plane(Walls,{.12,Y,2.43},East,5.79,4.91,Soot);
            for(int32 K=0;K<9;++K)Plane(Walls,{.16,Y,.32+.51*K},East,5.5,.45,Shade(Chrome,.81));
            Window({.16,Y,H-1.33},East,5.82,1.38,Chrome);
            Box({.64,Y,5.06},{1.35,7.38,.24},Wood);
        }
        for(double Side:{-1.,1.})
        {
            const FVector A(0.,0.,H+3.1),B(0.,15.*Side,H),R(-30.,0.,0.);
            Walls.Face(A,B,B+R,A+R,Flint,(South*.21*Side+Up(1.)).GetSafeNormal());
            Walls.Beam(A,B,.23,Chalk);
        }
        Walls.Face({0.,-14.9,H},{0.,14.9,H},{0.,.09,H+3.1},{0.,-.09,H+3.1},Paint(I),East);
        Box({.72,0.,H-.15},{1.72,30.,.34},Chalk);
    }
    void Office(int32 I)
    {
        const int32 Design=I-BankStart;
        const FColor Tints[]={RGB(0x4E738C),RGB(0x423A39),RGB(0x678E9A),RGB(0x4693A4)};
        const FColor Trim=Design==3?Marine:Paint(I);
        for(int32 Side=0;Side<4;++Side)
        {
            const FVector Face=Az(Side*.5*PI),W=Right(Face);
            for(int32 K=0;K<16;++K)
            {
                const FVector Base=Face*20.1+Up(K*4.+2.);
                const double Glazing=Design==2?2.42:Design==1?3.31:3.61;
                Plane(Glass,Base,Face,Design==2?36.7:39.74,Glazing,Shade(Tints[Design],.93+.06*((K*17+Side)%4)));
                Plane(Walls,Base-Up(1.9),Face,39.91,Design==0?.52:.21,Trim);
                if((K+Side*5)%5==0)
                    Plane(Walls,Base+W*((K*7+Side)%11-5)*2.61+Face*.023,Face,2.42,Glazing*.95,RGB(0xDCC298));
            }
            for(int32 J=-7;J<=7;++J)
            {
                const FVector Post=Face*20.19+W*(J*2.61)+Up(32.);
                const double Gauge=Design==1?.51:Design==2?.62:.16;
                Plane(Walls,Post,Face,Gauge,63.85,Design==0?Flint:Trim);
                if(Design==1&&J%3==0)
                    Box(Post,Side%2?FVector(.68,.95,64.):FVector(.95,.68,64.),Trim);
            }
            Box(Face*19.81+Up(63.87),Side%2?FVector(40.,1.,.61):FVector(1.,40.,.61),Trim);
        }
    }
    // Monterey cypress and open, wind-shaped coastal pine crowns.
    // A single shared shell for the side streets and roofscape of the Mission.
    // Local dimensions 20 x 20 x 16 m, scaled with the footprint at placement.
    void Rear()
    {
        for(FVector Face:{-East,South,-South})
        {
            for(int Row=0;Row<4;++Row)
            {
                const FVector P=Face*10.045+Up(2.15+3.73*Row);
                Plane(Walls,P+Up(1.48),Face,20.,.21,Chrome);
                for(int Bay=-2;Bay<=2;++Bay)
                {
                    if(Row==0&&(Bay==-1||Bay==1))continue;
                    const FVector W=P+Right(Face)*(3.78*Bay);
                    Window(W,Face,1.91,2.04,Chalk,false);
                    Plane(Walls,W+Face*.084,Face,.1,2.09,Chrome);
                }
            }
            Plane(Walls,Face*10.06+Up(.46),Face,20.,.92,Flint);
        }
        Box(FVector(-4.,3.,16.62),FVector(4.5,3.,1.24),Chrome);
        Box(FVector(-4.,3.,17.27),FVector(4.7,3.2,.15),Soot);
        for(double Y:{-6.,-4.35})
        {
            Box(FVector(5.,Y,16.62),FVector(.95,.95,1.24),Brick);
            Box(FVector(5.,Y,17.27),FVector(1.15,1.15,.17),Flint);
        }
    }

    void Cypress(int32 Kind)
    {
        const double Drift=.23*Kind;
        const FColor Leaf=Kind%2?Moss:RGB(0x566931);
        Walls.Beam({0.,0.,-.6},{Drift,0.,5.8},.32,Oak);
        for(int32 J=0;J<6;++J)
        {
            const FVector A=Az(J*2.4+Kind)*((5-J)*.66)+FVector(Drift*2.,0.,5.6+J*.61);
            Walls.Beam({Drift,0.,3.65+J*.34},A,.117,Oak);
            const double R=2.11+(J%3)*.22;
            const FColor Hue=Mix(Pine,Leaf,.53+.09*J);
            for(int32 K=0;K<6;++K)
            {
                const FVector U=Az(K*PI/3.),V=Az((K+1)*PI/3.);
                const FVector B=A+U*R,C=A+V*R;
                Walls.Face(B,C,A+V*.86+Up(1.8),A+U*.86+Up(1.8),Hue);
                Walls.Face(A+U*.06-Up(1.12),A+V*.06-Up(1.12),C,B,Shade(Hue,.76));
            }
            for(double D:{0.,UE_DOUBLE_PI}) Walls.Face(A+Up(1.8)+Az(D)*.86,A+Up(1.8)+Az(D+PI*.3333)*.86,
                    A+Up(1.8)+Az(D+PI*.6667)*.86,A+Up(1.8)+Az(D+PI)*.86,Hue);
        }
    }
    UStaticMesh* Cook(FCity& City)
    {
        UStaticMesh* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
        FMeshDescription Geometry;
        FStaticMeshAttributes Attr(Geometry);
        Attr.Register();
        // AuroraGlass samples a second UV set. Leave UV1 explicitly zero
        // for exterior panes, and reserve its upper tiles for shop interiors.
        Attr.GetVertexInstanceUVs().SetNumChannels(2);
        const auto Add=[&](const FGeo& Shape,UMaterialInterface* Skin)
        {
            if(Shape.I.IsEmpty())return;
            const FPolygonGroupID Group=Geometry.CreatePolygonGroup();
            Attr.GetPolygonGroupMaterialSlotNames()[Group]=Mesh->AddMaterial(Skin);
            const auto Vertex=[&](int32 I)
            {
                const auto Corner=Geometry.CreateVertex();
                Attr.GetVertexPositions()[Corner]=FVector3f(Shape.P[I]);
                const auto Point=Geometry.CreateVertexInstance(Corner);
                const FVector N=Shape.N[I];
                Attr.GetVertexInstanceNormals()[Point]=FVector3f(N);
                Attr.GetVertexInstanceTangents()[Point]=FVector3f(FMath::Abs(N.Z)>.99?East:Right(N).GetSafeNormal());
                Attr.GetVertexInstanceBinormalSigns()[Point]=1.f;
                Attr.GetVertexInstanceUVs().Set(Point,0,FVector2f(Shape.UV[I]));
                const bool Shop=HasStorefront&&(&Shape==&Glass)&&Shape.P[I].Z<400.;
                Attr.GetVertexInstanceUVs().Set(Point,1,Shop?FVector2f(Shape.UV[I])+FVector2f(0.f,2.f):FVector2f::ZeroVector);
                const FColor Hue=Shape.C[I];
                Attr.GetVertexInstanceColors()[Point]=FVector4f(Hue.R/255.f,Hue.G/255.f,Hue.B/255.f,1.f);
                return Point;
            };
            for(int32 I=0;I<Shape.I.Num();I+=3)
            {
                const FVertexInstanceID Vertices[]={Vertex(Shape.I[I]),Vertex(Shape.I[I+1]),Vertex(Shape.I[I+2])};
                Geometry.CreateTriangle(Group,Vertices);
            }
        };
        Add(Walls,Material(EMat::Matte));
        Add(Glass,City.D.Glass.IsValid()?City.D.Glass.Get():Material(EMat::Glass));
        Add(Lights,Material(EMat::Lamp));
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bFastBuild=true;
        Params.bCommitMeshDescription=false;
        Params.bMarkPackageDirty=false;
        return Mesh->BuildFromMeshDescriptions({&Geometry},Params)?Mesh:nullptr;
    }
};

struct FBorough
{
    FCity& City;
    FRandomStream Rand{415917};
    TArray<FTransform> Instances[Total];
    explicit FBorough(FCity& InCity):City(InCity){}

    void Publish()
    {
        if(!City.Owner)return;
        int32 Count=0,Styles=0;
        for(int32 I=0;I<Total;++I)
        {
            if(Instances[I].IsEmpty())continue;
            FArchitecture Style;
            if(I<FlatStart)Style.Victorian(I);
            else if(I<MarketStart)Style.Apartment(I);
            else if(I<BankStart)Style.Depot(I);
            else if(I<TreeStart)Style.Office(I);
            else if(I==RearStart)Style.Rear();
            else Style.Cypress(I-TreeStart);
            UStaticMesh* Shape=Style.Cook(City);
            if(!Shape)continue;
            UInstancedStaticMeshComponent* Part=NewObject<UInstancedStaticMeshComponent>(City.Owner);
            Part->SetupAttachment(City.Owner->GetRootComponent());
            Part->SetAbsolute(true,true,true);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetStaticMesh(Shape);
            const int32 Range=I<TreeStart&&I>=BankStart?250000:I>=TreeStart&&I<RearStart?170000:89000;
            Part->SetCullDistances(Range-15000,Range);
            // Placement and collision use metres. Mesh vertices and instance
            // translations are both in Unreal centimetres at upload time.
            for(FTransform& T:Instances[I]) T.SetTranslation(T.GetTranslation()*100.);
            Part->AddInstances(Instances[I],false,false,false);
            Part->RegisterComponent();
            City.D.SFInstances.Add(Part);
            Count+=Instances[I].Num();++Styles;
        }
        UE_LOG(LogTemp,Display,TEXT("OD_SF_ART styles=%d placements=%d"),Styles,Count);
    }
    void Tree(FVector Spot,double Size)
    {
        const FVector P=Seat(Spot);
        const int32 Kind=Rand.RandRange(0,TreeKinds-1);
        const double Side=Size*Rand.FRandRange(.72f,1.13f);
        Instances[TreeStart+Kind].Emplace(FRotator(0.,Rand.FRandRange(0.f,359.f),0.),P,FVector(Side,Side,Size));
        City.D.Wall(P+Up(Size*1.95),FVector(Size*.53,Size*.53,Size*5.),East,false);
    }
    void Tower(FVector Site,double Width,double Depth,double Height,int32 Style)
    {
        const FVector P=Seat(Site);
        // Alternate broad podiums and narrower shafts. Keep the footprint
        // of each successive floor inside the one supporting it.
        const int32 Design=Style-BankStart;
        const int32 Stages=Height>132.?3:Height>69.?2:1;
        const double Lean=(Site.X>12200.?-1.:1.);
        FVector Base=P;
        double W=Width,D=Depth;
        City.Detail=0;
        for(int32 K=0;K<Stages;++K)
        {
            if(K>0)
            {
                const double DX=W*(Design==3?.26:Design==0?.08:.18);
                const double DY=D*(Design==2?.28:Design==0?.23:.11);
                W-=DX; D-=DY;
                if(Design==0||Design==1) Base+=FVector(DX*Lean*.45,DY*.41,0.);
            }
            const double H=Height/Stages;
            const double Extension=K==0?15.:.01;
            City.Solid(Base+Up((H-Extension)*.5),FVector(W,D,H+Extension),Paint(Style));
            Instances[Style].Emplace(FQuat::Identity,Base,FVector(W/40.,D/40.,H/64.));
            Base+=Up(H);
            City.Box(Base,FVector(W+1.,D+1.,.45),Design==3?Flint:Chrome);
            City.Box(Base+Up(.23),FVector(W-1.8,D-1.8,.13),Flint);
        }
        const double Cap=Stages==1?4.:Design==2?16.:9.;
        City.Box(Base+Up(Cap*.5),FVector(W*.52,D*.43,Cap),Design==1?Brick:Marine,EMat::Glass);
        City.Box(Base+Up(Cap),FVector(W*.54,D*.45,.69),Chrome);
        if(Stages>1)
        {
            City.Box(Base+Up(Cap-.85),FVector(W*.53,D*.44,.52),Design==1?Amber:RGB(0xDAE8FA),EMat::Lamp);
            City.Pole(Base+Up(Cap),Base+Up(Cap+16.),.68,.18,Flint,6);
            City.Box(Base+Up(Cap+16.),FVector(.68,.68,.72),SignalRed,EMat::Lamp);
            if(Design==2||Design==0)
                for(double S:{-1.,1.}) City.Box(Base+East*(S*W*.2)+Up(Cap+2.),{1.35,D*.42,4.},Chrome);
        }
        City.Detail=1;
        for(int32 J=-1;J<=1;++J)
        {
            const FVector Vent=Base+East*(W*.19*J)+South*(D*.36);
            City.Box(Vent+Up(1.4),FVector(4.4,5.,2.8),Chrome);
            City.Pole(Vent+Up(2.8),Vent+Up(3.3),1.82,1.75,Soot,8);
        }
        City.Box(P+Up(3.34),FVector(Width+1.6,Depth+1.6,6.58),Marine,EMat::Glass);
        City.Box(P+Up(6.74),FVector(Width+3.6,Depth+3.6,.43),Chrome);
        for(int32 S=0;S<4;++S)
        {
            const FVector F=Az(S*.5*PI),Y=Right(F);
            for(int32 J=-3;J<=3;++J)
            {
                const FVector Post=P+F*((S%2?Depth:Width)*.5+.97)+Y*(J*(S%2?Width:Depth)*.159);
                City.Box(Post+Up(2.1),FVector(.89,.97,9.1),Chrome);
            }
        }
        City.Detail=0;
    }

    void District(FVector Center)
    {
        const double D=FVector::Dist2D(Center,FVector(12200.,280.,0.));
        const float Sky=FMath::Clamp(1.f-float(D)/830.f,0.f,1.f);
        for(double A:{-1.,1.})for(double B:{-1.,1.})
        {
            const FVector Site=Center+FVector(A*42.,B*42.,0.);
            const double H=Rand.FRandRange(19.f,53.f)+(Rand.FRand()<.67?Sky*Rand.FRandRange(58.f,171.f):0.);
            Tower(Site,Rand.FRandRange(52.f,74.f),Rand.FRandRange(53.f,74.f),H,BankStart+Rand.RandRange(0,3));
        }
        for(double S:{-1.,1.})for(int32 I=-3;I<=3;++I)
        {
            Tree(Center+FVector(86.*S,I*23.,0.),.88);
            Tree(Center+FVector(I*23.,86.*S,0.),.88);
        }
    }
    void Row(FVector Center,int32 Side,bool Painted,bool Urban,bool Wharf,bool Market,bool ShortRow=false)
    {
        const FVector F=Az(Side*.5*PI),R=Right(F);
        const bool Houses=Painted||(!Wharf&&!Urban&&!Market&&Rand.FRand()<.70);
        const int32 Count=ShortRow?9:Houses?(Side%2?9:13):Wharf?(Side%2?3:5):(Side%2?4:6);
        const double Length=ShortRow?112.:Side%2?(Wharf?92.:102.):160.;
        const double W=Length/Count;
        const double Depth=Wharf?30.:24.;
        const double Scale=W/(Houses?12.:Wharf?30.:24.);
        const int32 Offset=Rand.RandRange(0,7);
        for(int32 J=0;J<Count;++J)
        {
            const int32 Style=Houses?(Painted?(J+7)%8:(Offset+J+J/4)%8):
                (Wharf?MarketStart:FlatStart)+Rand.RandRange(0,3);
            const FVector Foot=Seat(Center+F*81.+R*((J-(Count-1)*.5)*W));
            const double H=Houses?2.7+3.45*(2+(Style==2||Style==4||Style==7)):
                Wharf?7.3+(Style%4)*.54:4.5+3.22*(3+Style%3);
            const double Tall=Painted?1.03:Rand.FRandRange(.93f,1.09f);
            const double Height=H*Tall;
            const double Base=Foot.Z-14.;
            const FVector Core=Foot-F*(Depth*.5)+Up((Height+Base-Foot.Z)*.5);
            const FVector Size(Depth,W-.11,Height+Foot.Z-Base);
            City.Detail=0;
            City.Solid(Core,Size,Paint(Style),EMat::Matte,F);
            City.Box(Foot-F*(Depth*.5)+Up(Height-.021),FVector(Depth+.05,W-.06,.15),Flint,EMat::Matte,F);
            Instances[Style].Emplace(F.ToOrientationQuat(),Foot,FVector(1.,Scale*.99,Tall));
            if(Houses)
                City.D.Wall(Foot+F*.74+Up(Height*.48),FVector(1.61,W*.84,Height),F,false);
            // Recesses along the shop row at street level.
            if(Market&&!Houses&&J%2==0)
            {
                static const TCHAR* Names[]={TEXT("BOOKS"),TEXT("TEA"),TEXT("CAFE"),TEXT("BAKERY"),TEXT("MARKET"),TEXT("NOODLES")};
                City.Detail=2;
                City.Board(Foot+F*1.9+Up(4.15*Tall),F,10.6,1.31,Names[Rand.RandRange(0,5)],J%3==0?Bottle:Brick,Amber);
                City.Detail=0;
            }
            if(!Painted&&J%3==1)Tree(Foot+F*3.86+R*(W*.4),Rand.FRandRange(.65f,1.21f));
        }
    }

    void Green(FVector Center,bool Park)
    {
        const bool Plaza=Center.X==10500.&&Center.Y==300.;
        const int32 Count=Plaza?23:Park?64:35;
        for(int32 J=0;J<Count;++J)
        {
            const FVector P=Center+FVector(Rand.FRandRange(-80.f,80.f),Rand.FRandRange(-80.f,80.f),0.);
            if(Plaza&&P.Y>300.&&FMath::Abs(P.X-Center.X)<66.)continue;
            if(Park&&FVector::Dist2D(P,{9890.,310.,0.})<65.)continue;
            if(Park&&FVector::Dist2D(P,{8690.,318.,0.})<44.)continue;
            Tree(P,Rand.FRandRange(.96f,2.13f));
        }
    }

    void Build()
    {
        for(int32 RowIndex=0;RowIndex<14;++RowIndex)
        {
            for(int32 Col=0;Col<20;++Col)
            {
                const double X=8700.+Col*200.,Y=-900.+RowIndex*200.;
                const FVector Center(X,Y,0.);
                if((X==12100.&&Y==-100.)||(X==12300.&&Y==500.)||
                   (X==11900.&&Y==-500.)||(X==11700.&&Y==100.))continue;
                if(X>11400.&&X<11800.&&Y>-800.&&Y<-400.)
                {
                    // Lombard needs a double setback to make room for its
                    // winding road, flower beds and pedestrian terraces.
                    const int32 Front=Y< -600.?1:3;
                    const FVector Inward=Front==1?South:-South;
                    Row(Center-Inward*35.,Front,true,false,false,false);
                    Row(Center,(Front+2)%4,true,false,false,false);
                    for(int32 S:{0,2}) Row(Center-Inward*18.,S,true,false,false,false,true);
                    for(int32 K=-4;K<=4;K+=2) Tree(Center+Inward*56.+East*(K*15.),.83);
                    for(int32 K=0;K<13;++K)
                        Tree(Center-Inward*18.+FVector(Rand.FRandRange(-40.f,40.f),Rand.FRandRange(-18.f,18.f),0.),Rand.FRandRange(1.f,1.87f));
                    continue;
                }
                const bool Park=X<10200.&&Y>200.&&Y<600.;
                const bool Fort=X<=9700.&&Y<=-500.;
                const bool Square=X==10500.&&Y==300.;
                if(Park||Fort||Square){Green(Center,Park);continue;}
                if(X>11800.&&Y>=-300.&&Y<1000.){District(Center);continue;}
                const bool Wharf=(Y==-900.&&X>=10700.)||(X>11900.&&Y>1100.);
                const bool Urban=(X>=11300.&&Y>=-300.&&Y<=1300.);
                const bool Market=(Y==900.||Y==1100.||X==11700.)&&!Wharf;
                for(int32 S=0;S<4;++S)
                {
                    const bool Painted=X==10500.&&Y==500.&&S==3;
                    Row(Center,S,Painted,Urban,Wharf,Market);
                }
                for(int32 T=0;T<17;++T)
                    Tree(Center+FVector(Rand.FRandRange(-45.f,45.f),Rand.FRandRange(-45.f,45.f),0.),Rand.FRandRange(1.2f,2.46f));
            }
            // Release scratch vertices between neighbourhoods. Instanced
            // detail is shared across rows but never contributes to collision.
            if(RowIndex%4==3)City.Flush();
        }
        // A separate metre-scale street network uses frontages fitted to surveyed blocks.
        City.Detail=0;
        for(const auto& Lot:Survey::Buildings()) {
            const FVector F(Lot.U,Lot.V,0.);
            const FVector Foot(Lot.X,Lot.Y,Survey::Level(Lot.X,Lot.Y)+.125);
            const bool Shop=Lot.X>10970.||Lot.Y<2640.;
            const int Design=Shop?Rand.RandRange(8,11):Rand.RandRange(0,7);
            const double Height=Shop?4.5+3.22*(3+Design%3):2.7+3.45*(2+(Design==2||Design==4||Design==7));
            const double Scale=Shop?Rand.FRandRange(.89f,1.74f):Rand.FRandRange(.94f,1.2f);
            const double H=Height*Scale;
            const FVector Mid=Foot-F*(Lot.Depth*.5);
            City.Solid(Mid+Up((H-6.)*.5),FVector(Lot.Depth,Lot.Width,H+6.),Paint(Design),EMat::Matte,F);
            City.Box(Mid+Up(H),FVector(Lot.Depth+.16,Lot.Width,.21),Flint,EMat::Matte,F);
            Instances[RearStart].Emplace(F.ToOrientationQuat(),Mid,FVector(Lot.Depth/20.,Lot.Width/20.,H/16.));
            Instances[Design].Emplace(F.ToOrientationQuat(),Foot,FVector(1.,Lot.Width/(Shop?24.:12.),Scale));
            if(City.Owner&&Shop&&Rand.FRand()<.23f) {
                TGuardValue<int32> Near(City.Detail,1);
                static const TCHAR* Signs[]={TEXT("COFFEE"),TEXT("BAKERY"),TEXT("BICYCLES"),TEXT("MARKET"),TEXT("PIZZA"),TEXT("VINYL")};
                City.Board(Foot+F*1.62+Up(3.89*Scale),F,9.7,1.34,Signs[Rand.RandRange(0,5)],Design%2?Bottle:Brick,Chalk);
            }
        }
        for(auto TreeP:Survey::Trees()) {
            const FVector P(TreeP.X,TreeP.Y,Survey::Level(TreeP.X,TreeP.Y)+.07);
            const float Scale=Rand.FRandRange(.58f,1.16f);
            Instances[TreeStart+Rand.RandRange(0,TreeKinds-1)].Emplace(FRotator(0,Rand.FRandRange(0.f,360.f),0),P,FVector(Scale));
        }
        Publish();
    }
};
}

void BuildArt(FCity& City)
{
    const int32 Prior=City.Detail;
    City.Detail=0;
    FBorough Blocks(City);
    Blocks.Build();
    Landmarks(City);
    City.Detail=Prior;
}
}
