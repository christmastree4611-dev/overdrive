#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
const FVector AlpineOrigin(1090.,-3120.,0.);
const FVector LakeCentre(1282.,-3213.,245.);
constexpr double RadiusX=191.,RadiusY=112.;
constexpr double SnowLevel=143.;
constexpr double SummitZ=403.;
constexpr int32 JunctionPoint=679;

double BasinR(FVector P)
{
    const double X=(P.X-LakeCentre.X)/RadiusX,Y=(P.Y-LakeCentre.Y)/RadiusY;
    return FMath::Sqrt(X*X+Y*Y);
}

void SmoothAlpine(TArray<FVector>& Path,bool Loop,int32 Reach,int32 Passes)
{
    const int32 Count=Path.Num()-int32(Loop);
    for(int32 Iteration=0;Iteration<Passes;++Iteration)
    {
        const TArray<FVector> Last=Path;
        const int32 Edge=Loop?0:Reach;
        const int32 Weight=(Reach+1)*(Reach+1);
        for(int32 I=Edge;I<Count-Edge;++I)
        {
            FVector Sum=FVector::ZeroVector;
            for(int32 K=-Reach;K<=Reach;++K)
                Sum+=Last[(I+K+Count)%Count]*(Reach+1-FMath::Abs(K));
            Path[I]=Sum/double(Weight);
        }
        if(Loop) Path.Last()=Path[0];
    }
}

double AlpineSlope(const TArray<FVector>& Path,int32 I)
{
    const int32 Last=Path.Num()-1;
    const FVector A=Path[FMath::Max(0,I-7)],B=Path[I],C=Path[FMath::Min(Last,I+7)];
    const double Turn=2.*((B-A).GetSafeNormal2D()^(C-B).GetSafeNormal2D()).Z/FMath::Max(1.,FVector::Dist2D(A,C));
    const double RampIn=Ramp(36.,65.,I)*Ramp(Last-3.,Last-26.,I);
    const double Level=Ramp(6.,19.,FMath::Abs(I-JunctionPoint));
    return FMath::Clamp(-Turn*13.6,-.155,.155)*RampIn*Level;
}

void FitRoad(FPass& Road,bool Loop,bool Bank)
{
    const int32 Last=Road.Path.Num()-1;
    for(int32 I=0;I<=Last;++I)
    {
        const FVector A=Road.Path[I?I-1:Loop?Last-1:0];
        const FVector B=Road.Path[I<Last?I+1:Loop?1:Last];
        Road.RightEdge.Add(Right((B-A).GetSafeNormal2D())+Up(Bank?AlpineSlope(Road.Path,I):0.));
    }
}

double Plateau(double X,double Y)
{
    const double U=(X-1090.)/765.,V=(Y+3120.)/540.;
    return FMath::Sqrt(U*U+V*V);
}

struct FNearestSlope
{
    double Sq=1.e10,Target=0.;
};

FNearestSlope NearRoad(FVector P,const FPass& Road)
{
    FNearestSlope Nearest;
    for(int32 I=1;I<Road.Path.Num();++I)
    {
        const FVector A=Road.Path[I-1];
        if(FMath::Abs(P.X-A.X)>157.||FMath::Abs(P.Y-A.Y)>157.) continue;
        const FVector Delta=Road.Path[I]-A;
        const double T=FMath::Clamp(((P.X-A.X)*Delta.X+(P.Y-A.Y)*Delta.Y)/Delta.SizeSquared2D(),0.,1.);
        const FVector C=A+Delta*T;
        const double Sq=FVector::DistSquared2D(P,C);
        if(Sq>=Nearest.Sq) continue;
        const FVector R=FMath::Lerp(Road.RightEdge[I-1],Road.RightEdge[I],T);
        const double Offset=(P.X-C.X)*R.X+(P.Y-C.Y)*R.Y;
        Nearest.Sq=Sq;
        Nearest.Target=C.Z+FMath::Clamp(Offset,-19.,19.)*R.Z;
    }
    return Nearest;
}
}

double AlpineBank(const TArray<FVector>& Path,int32 I) {return AlpineSlope(Path,I);}

void FCity::AlpinePlan()
{
    FPass& Pass=Alpine[0];
    Pass.Half=10.5;
    Pass.Material=ESurface::Asphalt;
    Pass.Path=Ribbon({
        {-270.,719.,42.},
        {-162.,715.,42.},
        {7.,627.,42.},
        {178.,490.,46.},
        {338.,415.,58.},
        {513.,316.,73.},
        {643.,197.,86.},
        {681.,42.,98.},
        {644.,-119.,114.},
        {525.,-293.,132.},
        {336.,-391.,148.},
        {117.,-454.,159.},
        {-94.,-435.,174.},
        {-226.,-385.,185.},
        {-405.,-370.,200.},
        {-536.,-278.,213.},
        {-611.,-162.,225.},
        {-650.,-38.,237.},
        {-610.,117.,251.},
        {-497.,214.,263.},
        {-329.,296.,273.},
        {-164.,377.,287.},
        {-5.,384.,298.},
        {105.,338.,304.},
        {99.,262.,308.},
        {-49.,219.,318.},
        {-224.,202.,331.},
        {-363.,143.,342.},
        {-461.,42.,354.},
        {-483.,-100.,363.},
        {-407.,-226.,375.},
        {-288.,-232.,386.},
        {-230.,-144.,392.},
        {-285.,-66.,398.},
        {-365.,-32.,403.}
    },false,6.);
    SmoothAlpine(Pass.Path,false,5,2);
    for(FVector& P:Pass.Path) P+=AlpineOrigin;
    const FVector Peak=Pass.Path.Last();
    for(FVector& P:Pass.Path)
    {
        const double Distance=FVector::Dist2D(P,Peak);
        P.Z=FMath::Lerp(SummitZ,P.Z,Ramp(0.,98.,Distance));
    }
    const FVector Join=Pass.Path[JunctionPoint];
    for(FVector& P:Pass.Path)
        P.Z=FMath::Lerp(Join.Z,P.Z,Ramp(16.,68.,FVector::Dist2D(Join,P)));
    FitRoad(Pass,false,true);

    FPass& Trail=Alpine[1];
    Trail.Half=12.;
    Trail.Material=ESurface::Snow;
    Trail.Path=Ribbon({
        {212.,278.,302.},
        {385.,255.,296.},
        {510.,179.,286.},
        {531.,66.,271.},
        {446.,-10.,258.},
        {448.,-137.,250.},
        {326.,-232.,245.},
        {166.,-224.,245.},
        {34.,-157.,245.},
        {-107.,-191.,257.},
        {-143.,-67.,269.},
        {-87.,15.,267.},
        {32.,8.,254.},
        {124.,-65.,245.},
        {246.,-112.,245.},
        {329.,-37.,245.},
        {283.,58.,261.},
        {162.,93.,267.},
        {109.,149.,285.},
        {142.,229.,298.}
    },true,6.);
    SmoothAlpine(Trail.Path,true,7,3);
    for(FVector& P:Trail.Path)
    {
        P+=AlpineOrigin;
        P.Z=FMath::Lerp(LakeCentre.Z,P.Z,Ramp(1.105,1.88,BasinR(P)));
    }
    TArray<FVector> GradeLine=Trail.Path;
    SmoothAlpine(GradeLine,true,9,3);
    for(int32 I=0;I<Trail.Path.Num();++I)
    {
        FVector& P=Trail.Path[I];
        P.Z=FMath::Lerp(LakeCentre.Z,GradeLine[I].Z,Ramp(.99,1.31,BasinR(P)));
    }
    const FVector Staging=Trail.Path[0];
    for(FVector& P:Trail.Path)
    {
        P.Z=FMath::Lerp(Staging.Z,P.Z,Ramp(19.,58.,FVector::Dist2D(Staging,P)));
        const auto Roller=[&](double X,double Y,double Radius,double Height)
        {
            const double T=FMath::Clamp(FVector::Dist2D(P,AlpineOrigin+FVector(X,Y,0.))/Radius,0.,1.);
            return Height*(1.+FMath::Cos(PI*T))*.5;
        };
        P.Z+=Roller(324.,271.,40.,.87)+Roller(417.,244.,46.,1.21)+Roller(-136.,-66.,47.,.97);
    }
    FitRoad(Trail,true,false);

    FPass& Oval=Alpine[2];
    Oval.Half=10.3;
    Oval.Material=ESurface::Ice;
    for(int32 I=0;I<132;++I)
    {
        const double A=I*2.*PI/132.-PI*.5;
        Oval.Path.Add(LakeCentre+FVector(.68*RadiusX*FMath::Cos(A),.68*RadiusY*FMath::Sin(A),0.));
    }
    const FVector Begin=Oval.Path[0];
    Oval.Path.Add(Begin);
    FitRoad(Oval,true,false);

    FPass& Link=Alpine[3];
    Link.Half=8.75;
    Link.Material=ESurface::Snow;
    const FVector P0=Pass.Path[JunctionPoint],P1=Trail.Path[0];
    for(int32 I=0;I<=24;++I)
    {
        const double T=I/24.;
        FVector P=FMath::Lerp(P0,P1,T);
        P.Z=FMath::Lerp(P0.Z,P1.Z,Ramp(.15,.82,T));
        Link.Path.Add(P);
    }
    FitRoad(Link,false,false);

    // Fit the broad snowfield first, then the three surface runs. Adjacent
    // level changes are blended across the full space between hairpins.
    const FVector Terrace=Peak+(Peak-Pass.Path.Last(1)).GetSafeNormal2D()*43.;
    for(int32 J=0;J<=NY;++J)
    {
        const double Y=Y0+Grid*J;
        if(Y< -3750.||Y> -2490.) continue;
        for(int32 I=0;I<=NX;++I)
        {
            const double X=X0+Grid*I,Radius=Plateau(X,Y);
            if(Radius>=1.14) continue;
            const FVector P(X,Y,0.);
            const double Base=D.Height[I+J*(NX+1)];
            const double Ridge=FMath::Sin(X*.022+Y*.006)*FMath::Cos(Y*.035);
            const double West=Ramp(1480.,752.,X);
            const double Summit=FMath::Lerp(262.,427.,West)+23.*Ridge;
            const double Existing=FMath::Lerp(Base,Summit,Ramp(1.02,.43,Radius));
            const double Lake=BasinR(P);
            const double Bowl=FMath::Lerp(244.35,Existing,Ramp(.92,1.91,Lake));
            double Total=Bowl,Weight=1.;
            for(int32 ID:{0,1,3})
            {
                const FNearestSlope Nearest=NearRoad(P,Alpine[ID]);
                const double Dist=FMath::Sqrt(Nearest.Sq);
                if(Dist>149.) continue;
                const double Strength=Ramp(148.,37.,Dist)*89.*89./FMath::Max(2.,FMath::Square(Dist-18.));
                const double Cut=ID==0?1.28:.69;
                Total+=(Nearest.Target-Cut)*Strength;
                Weight+=Strength;
            }
            double Elevation=Total/Weight;
            Elevation=FMath::Lerp(244.37,Elevation,Ramp(.98,1.16,Lake));
            Elevation=FMath::Lerp(402.3,Elevation,Ramp(41.,67.,FVector::Dist2D(P,Terrace)));
            D.Height[I+J*(NX+1)]=float(FMath::Lerp(Base,Elevation,Ramp(1.104,.938,Radius)));
        }
    }
    const auto Lower=[&](FVector Point)
    {
        const double Excess=D.Bed(Point.X,Point.Y)-Point.Z+.32;
        if(Excess<=0.) return;
        const int32 I=FMath::FloorToInt((Point.X-X0)/Grid),J=FMath::FloorToInt((Point.Y-Y0)/Grid);
        const int32 Root=I+J*(NX+1);
        for(int32 K:{0,1,NX+1,NX+2}) D.Height[Root+K]-=float(Excess);
    };
    for(const FPass& Road:Alpine)
        for(int32 I=0;I<Road.Path.Num();++I)
            for(double Side:{-1.,-.5,0.,.5,1.})
                Lower(Road.Path[I]+Road.RightEdge[I]*(Side*Road.Half));
}

namespace
{
struct FFrostline
{
    FCity& City;
    FIslandData& Data;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x263649),Steel=RGB(0x5B7183),Powder=RGB(0xE7F0F2),Evergreen=RGB(0x1B4B45);
    const FColor Snow=RGB(0xD8E8EF),Slate=RGB(0x415069),White=RGB(0xF5F2E6),Sun=RGB(0xFFB922);
    const FColor Rose=RGB(0xF34868),Blue=RGB(0x196FBA),Teal=RGB(0x27E7DA),Glacier=RGB(0x79B2D1);
    const FColor Tarmac=RGB(0x494F5B),Ochre=RGB(0x9A684A),Timber=RGB(0x784930);
    const FPass& Pass;
    const FPass& Trail;
    const FPass& Link;

    explicit FFrostline(FCity& InCity):City(InCity),Data(City.D),
        Pass(City.Alpine[0]),Trail(City.Alpine[1]),Link(City.Alpine[3]) {}

    void FrostPanel(FVector A,FVector B,FVector C,FVector E,FColor Tint,bool Frozen,bool TrailBand=false)
    {
        if(!City.Owner) return;
        City.bFrost=true;
        City.Quad(A,B,C,E,Tint);
        auto& Vertices=City.Section(A,EMat::Matte).ProcVertexBuffer;
        const double Type=Frozen?-1.:TrailBand?1.:0.;
        Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(TrailBand?-10.:0.,Type);
        Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(TrailBand?10.:0.,Type);
        City.bFrost=false;
    }

    bool AtMerge(FVector P) const
    {
        return FVector::DistSquared2D(P,Link.Path[0])<25.*25.||
               FVector::DistSquared2D(P,Link.Path.Last())<26.*26.;
    }

    void Verge(FVector A,FVector B,FVector U,FVector V,double Width,int32 ID,int32 I,double Sign)
    {
        const bool Climb=ID==0,Overpass=Climb&&A.Y> -2680.;
        const FVector Start=A+U*(Sign*Width),End=B+V*(Sign*Width);
        const FVector Edge=(Start+End)*.5,F=(End-Start).GetSafeNormal2D();
        if(AtMerge(Edge)) return;
        if(Climb&&A.Y> -2452.&&FMath::Abs(Edge.Y+2401.)<18.2) return;
        if(Climb&&I>=Pass.Path.Num()-3) return;
        const bool GradeSnow=Edge.Z>SnowLevel;
        const double Gap=Climb?5.83:12.24;
        FVector ToeA=Start+U.GetSafeNormal2D()*(Sign*Gap),ToeB=End+V.GetSafeNormal2D()*(Sign*Gap);
        ToeA.Z=Data.Bed(ToeA.X,ToeA.Y)-.043;
        ToeB.Z=Data.Bed(ToeB.X,ToeB.Y)-.043;
        if(!Overpass && BasinR(Edge)>1.025)
        {
            if(GradeSnow) FrostPanel(Start,End,ToeB,ToeA,Snow,false);
            else City.Quad(Start,End,ToeB,ToeA,RGB(0x888980));
            Data.Floor(Start,End,ToeB,ToeA,GradeSnow?ESurface::Snow:ESurface::Gravel);
        }
        if(Overpass)
        {
            City.Quad(Start,End,End-Up(1.32),Start-Up(1.32),Slate,EMat::Metal);
            const FVector VA=Start+U*Sign*.018,VB=End+V*Sign*.018;
            City.Quad(VA-Up(.25),VB-Up(.25),VB-Up(.46),VA-Up(.46),Blue,EMat::Lamp);
        }
        if(!Climb)
        {
            // No rigid fences inside the bowl or at lake transitions.
            if(I%9==3&&ID==1&&BasinR(Edge)>1.06)
            {
                const FVector Base=Edge+Right(F)*(Sign*.65);
                City.Pole(Base-Up(.38),Base+Up(1.89),.086,.068,Sign>0.?Rose:Blue,4);
                City.Pole(Base+Up(1.39),Base+Up(1.68),.089,.085,White,4,EMat::Lamp);
                if(I%27==3)
                {
                    const FVector R=Right(F)*Sign;
                    City.Quad(Base+Up(1.88),Base+R*1.1+Up(1.76),Base+R*1.08+Up(.92),
                              Base+Up(1.05),Sign>0.?Rose:Blue);
                }
            }
            return;
        }

        const double Bank=(U.Z+V.Z)*Sign*.5;
        const bool Outside=Bank>.066;
        const bool Wall=Overpass||Outside||ToeA.Z<Edge.Z-.67||I%97<42;
        const FVector StripeStart=Start-U*(Sign*.78)+Up(.052),StripeEnd=End-V*(Sign*.78)+Up(.052);
        City.RoadLine(StripeStart,StripeEnd,.245,White);
        if(Outside)
            City.Quad(StripeStart+U*(Sign*.14),StripeEnd+V*(Sign*.14),End+Up(.05),Start+Up(.05),I%2?Rose:White);
        if(Wall)
        {
            City.Quad(Start+Up(.49),End+Up(.49),End+Up(.89),Start+Up(.89),I%6<3?Steel:Slate,EMat::Metal);
            City.Quad(Start+Up(.89),End+Up(.89),End+Up(.97),Start+Up(.97),GradeSnow?Blue:Sun,EMat::Lamp);
            City.Box(Start+Up(.42),FVector(.22,.31,1.14),Steel,EMat::Metal,F);
            const double Span=FVector::Dist2D(Start,End);
            Data.Wall(Edge+Up(.43),FVector(Span+.16,.34,1.12),F,false);
            if(Outside&&I%4==0)
            {
                const FVector Hub=Edge+Up(1.94),In=-Right(F)*Sign;
                City.Box(Hub,FVector(2.13,.14,1.31),Ink,EMat::Metal,F,true);
                City.Pole(Hub-Up(.51),Edge+Up(.46),.086,.07,Steel,5);
                for(double S:{-1.,1.})
                    City.Pole(Hub+In*.16-F*.52+Up(S*.52),Hub+In*.16+F*.57,.103,.101,Sun,4,EMat::Lamp);
            }
        }
        if(I%6==0 && !Outside)
        {
            City.Pole(Edge-Up(.23),Edge+Up(1.41),.106,.097,Powder,5);
            City.Pole(Edge+Up(1.05),Edge+Up(1.32),.108,.105,Sign>0.?Rose:Blue,5,EMat::Lamp);
        }
    }

    void Deck(int32 ID)
    {
        const FPass& Road=City.Alpine[ID];
        const bool Paved=ID==0;
        const double Width=Road.Half;
        double Odometer=0.;
        int32 Marker=1;
        for(int32 I=1;I<Road.Path.Num();++I)
        {
            const FVector A=Road.Path[I-1],B=Road.Path[I],U=Road.RightEdge[I-1],V=Road.RightEdge[I];
            const FVector L=A-U*Width,M=B-V*Width,R=A+U*Width,T=B+V*Width;
            const FVector C=(A+B)*.5,F=(B-A).GetSafeNormal2D();
            if(Paved)
            {
                Data.BankedFloor(L,M,T,R);
                const bool Shared=FMath::Abs(C.Y+2401.)<19.;
                const FVector H=Up(Shared?.11:0.);
                const int32 Slices=FMath::Abs(U.Z-V.Z)>.002?4:1;
                if(City.Owner)
                    for(int32 K=0;K<Slices;++K)
                    {
                        const double X=double(K)/Slices,Y=double(K+1)/Slices;
                        const FVector P=FMath::Lerp(L,R,X)+H,Q=FMath::Lerp(M,T,X)+H;
                        City.Quad(P,Q,FMath::Lerp(M,T,Y)+H,FMath::Lerp(L,R,Y)+H,Tarmac,EMat::Road);
                        auto& Vertices=City.Section(P,EMat::Road).ProcVertexBuffer;
                        Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(X*2.24-1.12,1.);
                        Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(Y*2.24-1.12,1.);
                    }
                if(!Shared && !AtMerge(C))
                {
                    if(I%2==0 || FMath::Abs(U.Z)>.112)
                        City.RoadLine(A+Up(.046),B+Up(.046),.24,Sun);
                if(I%18==0 && (I<437||I>494) && FMath::Abs(U.Z)<.108)
                        City.Light(A+U*(I%36?10.78:-10.78),Right(F)*(I%36?-1.:1.),9.);
                }
                if(C.Y> -2680.)
                {
                    City.Quad(L-Up(1.27),R-Up(1.27),T-Up(1.27),M-Up(1.27),Ink,EMat::Metal);
                    Data.Wall(C-Up(.95),FVector(FVector::Dist2D(A,B)+.11,20.95,.47),F,false);
                    if(I%18==0 && !Shared)
                    {
                        const double Floor=Data.Bed(C.X,C.Y)-.55;
                        const double Height=C.Z-Floor-2.;
                        if(Height>1.)
                        {
                            City.Solid(C-Up(2.+Height*.5),FVector(4.3,6.17,Height),Steel,EMat::Matte,F,false);
                            City.Box(C-Up(2.1),FVector(5.47,20.,1.68),Powder,EMat::Matte,F,true);
                            for(double Side:{-1.,1.})
                                City.Pole(C-Up(13.),C+Right(F)*(Side*7.3)-Up(2.11),1.57,1.32,Steel,6);
                        }
                    }
                }
                Odometer+=FVector::Dist(A,B);
                if(Odometer>Marker*500.)
                {
                    const FVector Foot=C-Right(F)*11.2-Up(U.Z*11.2);
                    City.Pole(Foot-Up(.83),Foot+Up(3.86),.14,.093,Slate);
                    City.Board(Foot+Up(3.24),-F,6.64,1.69,
                        *FString::Printf(TEXT("%d M"),FMath::RoundToInt(C.Z)),Blue,Powder);
                    ++Marker;
                }
            }
            else
            {
                const double Lake=BasinR(C);
                const bool Frozen=ID==1&&Lake<1.025;
                Data.Floor(L,M,T,R,Frozen?ESurface::Ice:ESurface::Snow);
                const FVector Offset=Up(ID==3?.064:.024);
                FrostPanel(L+Offset,M+Offset,T+Offset,R+Offset,Frozen?Glacier:Powder,Frozen,ID==1&&!Frozen);
            }
            for(double S:{-1.,1.}) Verge(A,B,U,V,Width,ID,I,S);
        }
    }

    void Lake()
    {
        constexpr int32 Count=116;
        const auto Side=[&](int32 I,double Radius)
        {
            const double Angle=I*2.*PI/Count;
            return LakeCentre+FVector(RadiusX*FMath::Cos(Angle),RadiusY*FMath::Sin(Angle),0.)*Radius;
        };
        for(int32 I=1;I<=Count;++I)
        {
            const FVector A=Side(I-1,.97),B=Side(I,.97);
            const FVector D=Side(I-1,.48),E=Side(I,.48);
            const FColor Azure=RGB(0x639BBE);
            FrostPanel(LakeCentre,D,E,LakeCentre,Azure,true);
            FrostPanel(D,A,B,E,Glacier,true);
            Data.Face(LakeCentre,A,B,ESurface::Ice);
            const FVector X=Side(I-1,1.086),Y=Side(I,1.086);
            FVector P=X,Q=Y;
            P.Z=Data.Bed(P.X,P.Y)-.04;
            Q.Z=Data.Bed(Q.X,Q.Y)-.04;
            FrostPanel(A,P,Q,B,Powder,false);
            Data.Floor(A,P,Q,B,ESurface::Snow);
            if(I%4==0 && City.Open(A,6.,72,72))
            {
                const FVector Marker=Side(I,.88);
                City.Pole(Marker-Up(.28),Marker+Up(.97),.093,.081,Blue,5);
                City.Pole(Marker+Up(.76),Marker+Up(1.14),.104,.094,Sun,5,EMat::Lamp);
            }
        }
    }

    void Gallery()
    {
        // Open avalanche gallery on the outer wall of the north-west climb.
        // Wide gaps between the columns frame the sea below.
        constexpr int32 Begin=439,Last=492;
        const FVector Z=Up(10.71);
        for(int32 I=Begin;I<Last;++I)
        {
            const FVector A=Pass.Path[I],B=Pass.Path[I+1],F=(B-A).GetSafeNormal2D();
            const FVector R=Pass.RightEdge[I].GetSafeNormal2D(),V=Pass.RightEdge[I+1].GetSafeNormal2D();
            const FVector L=A-R*13.,M=B-V*13.,T=B+V*13.,E=A+R*13.;
            const FVector O=Up(1.17);
            City.Quad(L+Z,E+Z,T+Z,M+Z,Slate);
            FrostPanel(L+Z+O,M+Z+O,T+Z+O,E+Z+O,Powder,false);
            City.Quad(E+Z,T+Z,T+Z+O,E+Z+O,Timber);
            City.Quad(L+Z,M+Z,M+Z+O,L+Z+O,Slate);
            City.Quad(L-Up(2.4),M-Up(2.4),M+Z,L+Z,Steel);
            City.Quad(L+R*.055+Up(2.19),M+V*.055+Up(2.19),M+V*.055+Up(2.54),L+R*.055+Up(2.54),Sun,EMat::Lamp);
            const double Length=FVector::Dist2D(A,B);
            Data.Wall((A+B)*.5+Z+O*.5,FVector(Length+.42,26.,1.17),F);
            Data.Wall((L+M)*.5+Up(4.8),FVector(Length+.42,.5,14.45),(M-L).GetSafeNormal2D(),false);

            if((I-Begin)%3==0||I==Last-1)
            {
                City.Solid(E-R*.72+Up(4.98),FVector(1.11,1.29,11.89),Timber,EMat::Matte,F,false);
                City.Box(A+Z-Up(.49),FVector(1.28,26.37,.96),Timber,EMat::Matte,F,true);
                City.Pole(E-R*.72+Up(6.18),E-R*6.58+Up(10.57),.44,.42,Ochre,6);
                City.Box(A+Z-Up(.99),FVector(.57,14.82,.14),White,EMat::Lamp,F,true);
                if(City.Owner) Data.StreetLight(A+Z-Up(1.12),RGB(0xFFE1BE),752.f,27.f);
            }
        }
        for(int32 I:{Begin,Last})
        {
            const FVector F=(Pass.Path[I+1]-Pass.Path[I-1]).GetSafeNormal2D();
            const FVector Face=I==Begin?-F:F;
            City.Board(Pass.Path[I]+Z+Face*.91,Face,25.4,2.87,TEXT("SHELTER   /   03"),Ink,Sun);
        }
    }

    void Chalet(FVector Base,FVector Out,double Scale)
    {
        const FVector Along=Right(Out);
        const auto Place=[&](double X,double Y,double Z)
        {
            return Base+(Out*X+Along*Y+Up(Z))*Scale;
        };
        City.Solid(Place(0.,0.,2.18),FVector(13.6,22.,6.2)*Scale,Timber,EMat::Matte,Out);
        City.Solid(Place(0.,0.,7.4),FVector(12.87,21.4,5.03)*Scale,Ochre,EMat::Matte,Out);
        for(double S:{-1.,1.})
        {
            const FVector E=Out*S;
            const FVector A=Place(S*8.47,-12.98,8.31),B=Place(S*8.47,12.98,8.31);
            const FVector D=Place(0.,-12.98,13.98),C=Place(0.,12.98,13.98);
            City.Quad(A,B,C,D,Slate);
            const FVector H=Up(.54*Scale);
            FrostPanel(A+H,B+H,C+H,D+H,Powder,false);
            City.Quad(A,B,B+H,A+H,Powder);
            City.Quad(A,D,D+H,A+H,Powder);
            City.Quad(B,C,C+H,B+H,Powder);
            City.Tri(Place(-6.5,10.68*S,9.84),Place(6.5,10.68*S,9.84),
                     Place(0.,10.68*S,13.99),Timber);
            City.Box(Place(S*7.34,0.,5.61),FVector(2.3,23.4,.37)*Scale,Slate,EMat::Metal,Out,true);
            City.Box(Place(S*8.38,0.,5.38),FVector(.19,22.4,.19)*Scale,Sun,EMat::Lamp,Out,true);
            for(int32 J=-3;J<=3;++J)
            {
                const FVector Frame=Place(S*6.81,J*2.99,2.98),Half=Along*(1.27*Scale);
                City.ShopGlass(Frame-Half-Up(1.76*Scale),Frame+Half-Up(1.76*Scale),3.05*Scale,Blue,3+J);
                City.Box(Place(S*6.47,J*2.99,7.35),FVector(.22,2.13,2.13)*Scale,
                         J%3?RGB(0xFFB761):Ink,J%3?EMat::Lamp:EMat::Matte,Out);
                City.Box(Place(S*6.52,J*2.99,7.39),FVector(.23,.12,2.17)*Scale,Timber,EMat::Matte,Out);
                City.Box(Place(S*6.52,J*2.99,7.39),FVector(.23,2.17,.11)*Scale,Timber,EMat::Matte,Out);
            }
            City.Box(Place(S*7.36,0.,.09),FVector(1.41,22.,.28)*Scale,Ink,EMat::Matte,Out);
            if(City.Owner) Data.StreetLight(Base+E*(7.88*Scale)+Up(5.3*Scale),RGB(0xFFCA8D),131.f,16.f);
        }
        City.Box(Place(-2.,7.14,13.16),FVector(1.68,1.72,5.8)*Scale,Slate,EMat::Matte,Out);
        City.Box(Place(-2.,7.14,16.2),FVector(1.96,1.99,.42)*Scale,Powder,EMat::Matte,Out,true);
    }

    void Summit()
    {
        const FVector End=Pass.Path.Last(),F=(End-Pass.Path.Last(1)).GetSafeNormal2D(),R=Right(F);
        const FVector C=End+F*43.;
        const double W=35.;
        const FVector A=End-R*W,B=End+R*W,D=End+F*86.-R*W,E=End+F*86.+R*W;
        City.Box(C-Up(1.94),FVector(86.,W*2.,3.84),Steel,EMat::Matte,F,true);
        City.Quad(A,D,E,B,Tarmac,EMat::Road);
        City.RoadMask(A,1.,-2.,-2.);
        Data.Floor(A,D,E,B);
        const auto Edge=[&](FVector P,FVector Q)
        {
            const FVector Axis=(Q-P).GetSafeNormal2D();
            City.Solid((P+Q)*.5+Up(.59),FVector(FVector::Dist2D(P,Q),.57,1.24),Slate,EMat::Metal,Axis,false);
            City.Pole(P+Up(1.24),Q+Up(1.24),.12,.12,Sun,5,EMat::Lamp);
        };
        Edge(A,D);
        Edge(B,E);
        Edge(D,E);
        Edge(A,End-R*10.8);
        Edge(B,End+R*10.8);
        for(double S:{-1.,1.})
            for(double Along:{12.,47.,72.})
            {
                const FVector Foot=End+F*Along+R*(S*29.);
                const double Height=FMath::Max(1.,Foot.Z-Data.Bed(Foot.X,Foot.Y));
                City.Solid(Foot-Up(Height*.5+.28),FVector(5.66,6.2,Height),Steel,EMat::Matte,F,false);
            }
        City.Ring(C+Up(.037),17.8,.42,White,64);
        City.Ring(C+Up(.036),18.62,.26,Sun,64);
        City.Paint(C+Up(.046),F,TEXT("403"),6.4,White);
        for(int32 J=-9;J<=9;++J)
        {
            const FVector V=End+R*J+Up(.067);
            City.Stripe(V-F,V,1.,J%2?White:Ink);
            City.Stripe(V,V+F,1.,J%2?Ink:White);
        }

        Chalet(C+R*26.,-R,.92);
        City.Board(C+R*18.13+Up(5.26),-R,19.36,1.94,TEXT("FROSTLINE   /   403"),Ink,Sun);
        const FVector Tower=C+F*22.-R*25.;
        City.Solid(Tower+Up(4.8),FVector(12.,12.,9.6),Powder,EMat::Matte,F);
        City.Pole(Tower+Up(9.6),Tower+Up(18.8),4.65,3.12,Slate,12);
        const auto Dome=[&](int32 I,int32 J)
        {
            const double A1=J*PI/16.;
            return Tower+Up(19.+6.7*FMath::Sin(A1))+Az(I*PI/10.)*(6.7*FMath::Cos(A1));
        };
        for(int32 I=0;I<20;++I)
            for(int32 J=0;J<8;++J)
                City.Quad(Dome(I,J),Dome(I+1,J),Dome(I+1,J+1),Dome(I,J+1),
                          (I+J)%3?Glacier:Powder,EMat::Gloss);
        City.Pole(Tower+Up(18.36),Tower+Up(19.14),6.91,6.91,Rose,20,EMat::Lamp);
        City.Pole(Tower+Up(25.),Tower+Up(36.),.31,.14,Slate,6);
        City.Box(Tower+Up(36.24),FVector(.61,.61,.61),Rose,EMat::Lamp);
        Data.Wall(Tower+Up(17.2),FVector(8.1,8.1,16.9),F);
        for(double S:{-1.,1.})
        {
            const FVector Root=End+R*(S*11.4);
            City.Solid(Root+Up(5.),FVector(.82,.81,10.4),Steel,EMat::Metal,F,false);
            City.Light(C+F*38.+R*(S*26.),-F,12.);
        }
        City.Box(End+Up(10.),FVector(1.31,24.9,1.75),Ink,EMat::Metal,F,true);
        City.Board(End+Up(10.)-F*.88,-F,24.8,3.,TEXT("FROSTLINE   /   403 M"),Blue,White);
        City.Board(End+Up(10.)+F*.88,F,24.8,3.,TEXT("NORTH SOUND"),Ink,Teal);
    }

    void RouteSigns()
    {
        for(int32 ID:{0,1})
        {
            const FPass& Road=ID==0?Pass:Trail;
            const int32 I=ID==0?54:8;
            const FVector V=Road.Path[I],F=(Road.Path[I+1]-Road.Path[I-1]).GetSafeNormal2D(),R=Right(F);
            const double W=Road.Half+1.66;
            for(double S:{-1.,1.})
            {
                const FVector P=V+R*(S*W);
                City.Pole(P-Up(1.66),P+Up(9.38),.46,.34,Steel,6);
                City.Pole(P+Up(1.74),P+Up(3.83),.53,.48,S>0.?Rose:Teal,6,EMat::Lamp);
                City.Pole(P+Up(6.45),P+Up(9.19)-R*(S*4.88),.24,.21,Steel,6);
            }
            City.Box(V+Up(9.33),FVector(1.56,2.*W+1.8,2.16),Ink,EMat::Metal,F,true);
            City.Board(V+Up(9.43)-F*.91,-F,2.*W+1.9,3.11,ID==0?TEXT("FROSTLINE PASS"):TEXT("POWDER BOWL"),Blue,White);
            City.Board(V+Up(9.43)+F*.91,F,2.*W+1.9,3.11,ID==0?TEXT("NORTH SOUND"):TEXT("POWDER BOWL"),Ink,Sun);
        }
        const FVector Join=Link.Path[0],Exit=(Link.Path.Last()-Join).GetSafeNormal2D();
        for(double S:{-1.,1.})
        {
            const FVector PoleBase=Join+Exit*27.+Right(Exit)*(S*10.83);
            City.Pole(PoleBase-Up(2.83),PoleBase+Up(3.76),.15,.13,Ink);
            City.Board(PoleBase+Up(3.),-Exit,9.26,1.86,S>0.?TEXT("ICE LAKE"):TEXT("POWDER"),Blue,Powder);
        }
        // Snow poles and a few distance gates mark the trail. Keep the
        // corners themselves open for long slides and recovery manoeuvres.
        for(int32 I:{62,163,235,306,377})
        {
            const FVector P=Trail.Path[I],F=(Trail.Path[I+1]-Trail.Path[I-1]).GetSafeNormal2D();
            for(double S:{-1.,1.})
            {
                const FVector Out=Right(F)*S,Foot=P+Out*16.6;
                City.Pole(Foot-Up(3.2),Foot+Up(5.67),.12,.096,Slate,5);
                const FColor Hue=S>0.?Rose:Blue;
                for(int32 J=0;J<4;++J)
                {
                    const FVector Q=Foot+Up(1.21+J*1.07);
                    City.Quad(Q,Q+Out*1.66,Q+Out*1.48+Up(1.07),Q+Up(1.07),J%2?White:Hue);
                }
            }
        }
    }

    void Fir(FVector P,double Height,FRandomStream& RNG)
    {
        const bool AlpineSnow=P.Z>SnowLevel;
        City.Pole(P-Up(1.8),P+Up(Height*.7),Height*.038,Height*.023,Timber,5);
        const double Azimuth=RNG.FRandRange(-3.f,3.f);
        const FColor Needle=Mix(Evergreen,Slate,RNG.FRandRange(.0f,.48f));
        for(int32 K=0;K<3;++K)
        {
            const double R=Height*(.255-.047*K);
            const FVector Center=P+Up(Height*(.21+.195*K));
            const FVector Top=Center+Up(.406*Height)+Az(Azimuth)*(Height*.025);
            for(int32 J=0;J<7;++J)
            {
                const auto Branch=[&](int32 I)
                {
                    const double A=Azimuth+I*2.*PI/7.+K;
                    return Center+Az(A)*(R*(1.+.118*FMath::Sin(A*4.)))+Up(R*.14*FMath::Cos(3.*A));
                };
                const FVector A=Branch(J),B=Branch(J+1);
                if(AlpineSnow)
                {
                    const FVector U=FMath::Lerp(A,Top,.17),V=FMath::Lerp(B,Top,.17);
                    const FVector Fold=(U+V)*.5;
                    const FVector Skirt=Fold+(Fold-Center)*.185-Up(.094*R);
                    City.Quad(A,B,V,U,Needle);
                    City.Tri(U,Skirt,Top,J%3?Snow:Powder);
                    City.Tri(Skirt,V,Top,J%3?Powder:Snow);
                }
                else City.Tri(A,B,Top,Needle);
            }
        }
    }

    void Outcrop(FVector P,double Scale,double Yaw)
    {
        // Broken ledges and a windward snow cornice. Keep the snow cap
        // in the same material as the slope so its pattern crosses the lip.
        const FVector F=Az(Yaw),R=Right(F);
        const double Height[]={-1.39,.31,.36,.74,.81,.94,1.02};
        const double Radius[]={1.18,.91,.86,.82,.68,.76,.65};
        const FColor Rocks[]={Ink,Steel,Slate,Steel,Snow,Powder};
        const auto Point=[&](int32 Side,int32 Layer)
        {
            const double A=Side*PI*.2;
            const double Width=Radius[Layer]*(1.+.083*FMath::Sin(3.*A+Yaw));
            const double Tilt=Height[Layer]+.091*FMath::Cos(A)+.052*FMath::Sin(4.*A);
            return P+(F*(1.19*Width*FMath::Cos(A)+.26*Height[Layer])+
                      R*(.69*Width*FMath::Sin(A))+Up(Tilt))*Scale;
        };
        for(int32 J=0;J<10;++J)
        {
            for(int32 K=0;K<6;++K)
            {
                const FVector A=Point(J,K),B=Point(J+1,K),C=Point(J+1,K+1),E=Point(J,K+1);
                if(K>=4) FrostPanel(A,B,C,E,Rocks[K],false);
                else City.Quad(A,B,C,E,Shade(Rocks[K],.91+.047*(J%4)));
            }
            const FVector Peak=P+Up(Scale*1.18);
            FrostPanel(Peak,Point(J,6),Point(J+1,6),Peak,Snow,false);
        }
        Data.Wall(P+F*(.21*Scale),FVector(1.49,.83,2.)*Scale,F);
    }

    void Treeline()
    {
        FRandomStream Trees(521973);
        TArray<FVector> Placed;
        const FVector Cabin=Trail.Path[49]-Trail.RightEdge[49]*44.;
        FVector Porch=Cabin;
        Porch.Z=Data.Bed(Cabin.X,Cabin.Y);
        if(City.Open(Porch,21.,71,74))
        {
            const FVector Face=Trail.RightEdge[49];
            Chalet(Porch,Face,1.28);
            City.Board(Porch+Face*10.81+Up(6.73),Face,17.6,1.94,TEXT("TIMBERLINE"),Ink,Sun);
            City.Solid(Porch-Up(4.67),FVector(17.2,28.1,9.16),Slate,EMat::Matte,Face);
        }
        for(int32 ID:{0,1})
        {
            const FPass& Road=ID==1?Trail:Pass;
            for(int32 I=ID==1?19:267;I<Road.Path.Num()-6;I+=ID==1?18:39)
            {
                if(ID==0&&I>432&&I<503) continue;
                const FVector Root=Road.Path[I],RightDir=Road.RightEdge[I].GetSafeNormal2D();
                const double Side=ID==1&&I==37?-1.:Trees.FRand()<.48f?-1.:1.;
                const FVector Center=Root+RightDir*(Side*Trees.FRandRange(35.f,53.f));
                if(BasinR(Center)<1.05||FVector::DistSquared2D(Center,Pass.Path.Last())<99.*99.) continue;
                if((I%5)==0)
                {
                    FVector Crag=Center;
                    Crag.Z=Data.Bed(Crag.X,Crag.Y);
                    if(Crag.Z>Root.Z-17.&&City.Open(Crag,23.,71,74)&&BasinR(Crag)>1.16&&
                       FVector::DistSquared2D(Crag,Cabin)>42.*42.)
                        Outcrop(Crag,Trees.FRandRange(8.f,15.f),Trees.FRandRange(-3.f,3.f));
                }
                for(int32 J=0;J<9;++J)
                {
                    FVector P=Center+Az(Trees.FRandRange(-3.1f,3.1f))*Trees.FRandRange(4.f,28.f);
                    FVector N;
                    P.Z=Data.Bed(P.X,P.Y,&N);
                    if(P.Z<Root.Z-12.||P.Z>Root.Z+29.||N.Z<.72||BasinR(P)<1.092) continue;
                    if(FVector::DistSquared2D(P,Cabin)<21.*21.||!City.Open(P,14.,71,74)) continue;
                    bool Clear=true;
                    for(const FVector Existing:Placed)
                        if(FVector::DistSquared2D(P,Existing)<5.9*5.9) {Clear=false;break;}
                    if(!Clear) continue;
                    Placed.Add(P);
                    const double H=Trees.FRandRange(9.1f,19.3f);
                    Fir(P,H,Trees);
                    Data.Wall(P+Up(.27*H),FVector(.62,.62,.69*H),East,false);
                }
            }
        }
    }

    void Highlands()
    {
        FRandomStream Grove(814201);
        for(int32 I=0;I<81;++I)
        {
            const double A=I*2.399963;
            const double Radius=Grove.FRandRange(.71f,1.04f);
            const FVector Center=AlpineOrigin+FVector(FMath::Cos(A)*751.*Radius,FMath::Sin(A)*534.*Radius,0.);
            for(int32 K=0;K<10;++K)
            {
                FVector P=Center+Az(Grove.FRandRange(-3.14f,3.14f))*Grove.FRandRange(0.f,41.f);
                FVector N;
                P.Z=Data.Bed(P.X,P.Y,&N);
                if(P.Z<6.||P.Z>257.||N.Z<.69||!City.Open(P,29.,71,74)) continue;
                const double H=Grove.FRandRange(7.f,20.f);
                Fir(P,H,Grove);
            }
        }
        for(int32 I=0;I<102;++I)
        {
            const double A=I*2.399963;
            const double Radius=Grove.FRandRange(.37f,1.06f);
            FVector P=AlpineOrigin+FVector(FMath::Cos(A)*736.*Radius,FMath::Sin(A)*541.*Radius,0.);
            P.Z=Data.Bed(P.X,P.Y);
            if(P.Z<19.||!City.Open(P,42.,71,74)||BasinR(P)<1.13||FVector::DistSquared2D(P,Pass.Path.Last())<120.*120.) continue;
            const double R=Grove.FRandRange(7.1f,17.f);
            City.Boulder(P,R,false);
            if(P.Z>SnowLevel)
                City.Pole(P+Up(R*.57),P+Up(R*1.01),R*.73,.07,Powder,7);
        }
    }

    void Build()
    {
        for(const FPass& Road:City.Alpine)
        {
            City.Map.Roads.Add(Road.Path);
            City.Map.RoadWidths.Add(float(Road.Half*2.));
        }
        Deck(0);
        Deck(1);
        Deck(3);
        Lake();
        Gallery();
        Summit();
        RouteSigns();
        Highlands();
        Treeline();
    }
};
}

void FCity::Frostline()
{
    FFrostline Range(*this);
    Range.Build();
}
}
