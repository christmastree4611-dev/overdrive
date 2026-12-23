#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
constexpr int32 AirportNode=24;
constexpr double SoundY=-2401.;
constexpr double CoastY=-800.;
const FVector Diverge(2678.,-1811.,58.);

bool AtGrade(FVector P,const TArray<FVector>& Path,double Half)
{
    for(int32 I=1;I<Path.Num();++I)
    {
        const FVector A=Path[I-1],B=Path[I];
        if(P.X<FMath::Min(A.X,B.X)-Half || P.X>FMath::Max(A.X,B.X)+Half ||
           P.Y<FMath::Min(A.Y,B.Y)-Half || P.Y>FMath::Max(A.Y,B.Y)+Half) continue;
        const FVector AX=B-A;
        const double T=FMath::Clamp(((P.X-A.X)*AX.X+(P.Y-A.Y)*AX.Y)/AX.SizeSquared2D(),0.,1.);
        const FVector Q=A+AX*T;
        if(FMath::Abs(Q.Z-P.Z)<2.09 && FVector::DistSquared2D(P,Q)<Half*Half) return true;
    }
    return false;
}

void ShapeLink(FPass& Road,bool Loop)
{
    TArray<FVector>& Path=Road.Path;
    for(int32 Pass=0;Pass<3;++Pass)
    {
        const TArray<FVector> Last=Path;
        for(int32 I=5;I<Path.Num()-5;++I)
        {
            FVector Sum=FVector::ZeroVector;
            for(int32 K=-5;K<=5;++K) Sum+=Last[I+K]*(6-FMath::Abs(K));
            Path[I]=Sum/36.;
        }
    }
    double Along=0.;
    for(int32 I=0;I<Path.Num();++I)
    {
        if(I) Along+=FVector::Dist2D(Path[I-1],Path[I]);
        if(Loop) Path[I].Z=58.+42.*Ramp(180.,1140.,Along)-74.*Ramp(2490.,3350.,Along);
        else Path[I].Z=4.+54.*Ramp(134.,934.,Along)-32.*Ramp(1390.,1860.,Along);
    }
}
}

double TidalSlope(const TArray<FVector>& Path,int32 I,int32 ID)
{
    const FVector B=Path[I];
    if(ID==77||(ID==78&&B.X<2120.)) return 0.;
    const FVector A=Path[FMath::Max(0,I-7)],C=Path[FMath::Min(Path.Num()-1,I+7)];
    const double K=2.*((B-A).GetSafeNormal2D()^(C-B).GetSafeNormal2D()).Z/FMath::Max(1.,FVector::Dist2D(A,C));
    const double Gate=Ramp(194.,324.,FVector::Dist2D(B,Diverge));
    const double Blend=ID==76?Ramp(3260.,3080.,B.X):
        Ramp(-2301.,-2180.,B.Y)*Ramp(9.,18.,B.Z);
    return FMath::Clamp(-K*23.,-.092,.092)*Gate*Blend;
}

void FCity::PlanTidal(const TArray<FVector>& Approach)
{
    FPass& Link=Tidal[0];
    Link.Half=14.4;
    Link.Path=Ribbon({
        {2320.,-800.,0.},
        {2405.,-801.,0.},
        {2522.,-841.,0.},
        {2626.,-943.,0.},
        {2683.,-1108.,0.},
        {2695.,-1317.,0.},
        {2677.,-1517.,0.},
        {2678.,-1671.,0.},
        {2678.,-1811.,0.},
        {2667.,-1972.,0.},
        {2595.,-2160.,0.},
        {2476.,-2293.,0.},
        {2346.,-2371.,0.},
        {2227.,-2400.,0.},
        {2157.,-2401.,0.}
    },false,6.);
    ShapeLink(Link,false);
    FPass& Spiral=Tidal[1];
    Spiral.Half=12.7;
    Spiral.Path=Ribbon({
        {2678.,-1811.,0.},
        {2695.,-1962.,0.},
        {2760.,-2080.,0.},
        {2917.,-2186.,0.},
        {3063.,-2253.,0.},
        {3168.,-2396.,0.},
        {3192.,-2595.,0.},
        {3127.,-2785.,0.},
        {2932.,-2942.,0.},
        {2670.,-2959.,0.},
        {2415.,-2860.,0.},
        {2251.,-2684.,0.},
        {2203.,-2497.,0.},
        {2261.,-2305.,0.},
        {2393.,-2135.,0.},
        {2556.,-2036.,0.},
        {2715.,-2015.,0.},
        {2850.,-2053.,0.},
        {2975.,-2140.,0.},
        {3089.,-2250.,0.},
        {3200.,-2337.,0.},
        {3330.,-2389.,0.},
        {3480.,-2401.,0.},
        {3540.,-2401.,0.}
    },false,6.);
    ShapeLink(Spiral,true);

    // Tangent circular arc from the western approach directly onto the
    // eastbound beltway. It shares the exact grade of both bordering roads.
    FPass& Slip=Tidal[2];
    Slip.Half=13.2;
    const FVector A=Approach[AirportNode];
    const FVector F=(Approach[AirportNode-1]-Approach[AirportNode+1]).GetSafeNormal2D();
    const double Radius=(CoastY-A.Y)/(1.-F.X),Turn=FMath::Atan2(F.Y,F.X);
    const double ExitX=A.X+Radius*F.Y;
    const int32 Steps=FMath::CeilToInt(Radius*Turn/6.);
    for(int32 I=0;I<=Steps;++I)
    {
        const double Theta=Turn*(1.-double(I)/Steps);
        const double X=ExitX-Radius*FMath::Sin(Theta),Y=CoastY+Radius*(FMath::Cos(Theta)-1.);
        const double Z=4.+.056*Ramp(-821.,-874.,Y)+17.944*Ramp(-874.,-1805.,Y);
        Slip.Path.Add(FVector(X,Y,Z));
    }
    for(int32 ID=0;ID<3;++ID)
    {
        const auto& P=Tidal[ID].Path;
        for(int32 I=0;I<P.Num();++I)
        {
            const FVector V=P[FMath::Min(I+1,P.Num()-1)]-P[FMath::Max(0,I-1)];
            Tidal[ID].RightEdge.Add(Right(V.GetSafeNormal2D())+Up(TidalSlope(P,I,ID+75)));
        }
    }
}

bool FCity::TideJoin(FVector P,int32 Skip,double Extra) const
{
    for(int32 ID=0;ID<3;++ID)
        if(ID!=Skip&&AtGrade(P,Tidal[ID].Path,Tidal[ID].Half+Extra)) return true;
    return false;
}

namespace
{
struct FTidal
{
    FCity& City;
    FIslandData& Data;
    const FColor Ink=RGB(0x22364A),Slate=RGB(0x4F6072),Pearl=RGB(0xE1E8DE),Ochre=RGB(0xFFAE31);
    const FColor Aqua=RGB(0x1FF3CA),Coral=RGB(0xFF5637),Blue=RGB(0x237CA3),Steel=RGB(0x9EA9B4);
    const FColor Mint=RGB(0x1C9F99),Ivory=RGB(0xFFEDCE),Rose=RGB(0xFE568A);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;

    explicit FTidal(FCity& InCity):City(InCity),Data(City.D)
    {
        for(const FPass& P:City.Tidal)
        {
            City.Map.Roads.Add(P.Path);
            City.Map.RoadWidths.Add(float(P.Half*2.));
        }
    }

    bool OpenEdge(FVector P,int32 ID) const
    {
        if(City.TideJoin(P,ID,.27)) return true;
        const auto& Roads=City.Map.Roads;
        if(P.Y< -2373.&&P.Z<32.&&AtGrade(P,Roads[66],18.31)) return true;
        if(P.Y> -835.&&AtGrade(P,Roads[16],16.46)) return true;
        if(ID==2&&AtGrade(P,Roads[68],13.23)) return true;
        return false;
    }

    void Pier(FVector P,FVector F,double Half,int32 ID,int32 Step)
    {
        if(P.Z<11.||ID==2) return;
        // Boats, the sub exit and the Coast Guard transition all pass below
        // the uninterrupted span. No new piers in the east shipping lane.
        if(P.Y> -1750.&&P.Y< -1338.) return;
        if(P.X>3245.&&P.Y< -2100.) return;
        if(P.X<2305.&&P.Y< -2370.&&ID==0) return;
        const auto& Roads=City.Map.Roads;
        for(int32 J:{66,67,75,76})
            for(int32 K=0;K<Roads[J].Num();++K)
            {
                if(J==75+ID&&FMath::Abs(K-Step)<20) continue;
                const FVector Q=Roads[J][K];
                if(Q.Z<P.Z+3.&&FVector::DistSquared2D(Q,P)<39.*39.) return;
            }
        const double Floor=Data.Bed(P.X,P.Y)-1.1;
        const double H=P.Z-Floor;
        if(H<6.) return;
        const FVector R=Right(F);
        City.Solid(P-Up(.5*H+1.24),FVector(5.71,6.16,H-2.48),Slate,EMat::Matte,F,false);
        City.Box(P-Up(3.69),FVector(6.81,Half*1.87,1.31),Steel,EMat::Metal,F,true);
        for(double S:{-1.,1.})
        {
            const FVector A=P-Up(FMath::Min(H,14.9)),B=P+R*(S*Half*.83)-Up(4.11);
            City.Pole(A,B,1.91,1.49,Pearl,6);
            if(H>20.)
                City.Pole(P+R*(S*3.13)-Up(H-.37),P+R*(S*3.13)-Up(11.2),.38,.29,ID?Coral:Aqua,5,EMat::Lamp);
        }
        if(Floor< -.42)
        {
            const FVector Base(P.X,P.Y,.48);
            City.Box(Base,FVector(11.,11.,4.67),Slate,EMat::Matte,F);
            City.Box(Base+Up(2.25),FVector(11.22,11.22,.49),ID?Ochre:Coral,EMat::Matte,F);
            for(double S:{-1.,1.}) City.Box(Base+R*(S*4.84)+Up(2.84),FVector(1.31,.68,.68),Aqua,EMat::Lamp,F);
        }
    }

    void Edge(FVector A,FVector B,FVector Arm,FColor Hue,bool Lamp,bool Turn)
    {
        const FVector F=(B-A).GetSafeNormal2D(),C=(A+B)*.5;
        const double L=FVector::Dist2D(A,B);
        City.Quad(A-Up(2.23),B-Up(2.23),B+Up(.47),A+Up(.47),Slate,EMat::Metal);
        City.Quad(A+Up(.47),B+Up(.47),B+Up(.61),A+Up(.61),Hue,EMat::Lamp);
        City.Pole(A+Up(1.03),B+Up(1.03),.106,.106,Pearl,4,EMat::Metal);
        City.Box(A+Up(.72),FVector(.22,.31,.91),Steel,EMat::Metal,F);
        Data.Wall(C+Up(.46),FVector(L+.17,.34,1.23),F,false);
        if(Lamp)
        {
            const FVector Mast=C-Arm*.36+Up(9.88);
            City.Pole(C,Mast,.143,.113,Ink,5,EMat::Metal);
            City.Pole(Mast-Up(.29),Mast+Arm*4.41,.21,.11,Pearl,5);
            City.Box(Mast+Arm*4.53,FVector(2.24,.76,.13),Ivory,EMat::Lamp,Arm,true);
            City.Box(C+Up(4.66),FVector(.26,.53,3.13),Hue,EMat::Lamp,F,true);
            if(City.Owner) Data.StreetLight(Mast+Arm*4.3-Up(.19),Ivory,612.f,27.f);
        }
        if(Turn)
        {
            const FVector Beacon=C+Up(2.07);
            City.Pole(C+Up(.41),Beacon,.108,.11,Slate,4);
            City.Box(Beacon,FVector(2.67,.26,1.53),Ink,EMat::Matte,F,true);
            for(double S:{-1.,1.})
            {
                const FVector Spot=Beacon+Arm*.19+F*(S*.57);
                City.Pole(Spot-F*.35-Up(.56),Spot+F*.34,.139,.139,Hue,4,EMat::Lamp);
                City.Pole(Spot-F*.35+Up(.56),Spot+F*.34,.139,.139,Hue,4,EMat::Lamp);
            }
        }
    }

    bool AtFork(int32 ID,double S,FVector P) const
    {
        if(P.Z<53.||P.X<2620.||P.X>2740.||P.Y< -2044.||P.Y> -1935.) return false;
        return (ID==0&&S>0.)||(ID==1&&S<0.);
    }

    // Continue the deck beyond the paint split. This leaves enough runway for
    // a late change of lane before the steel barriers diverge. Both roads are
    // sampled at their actual inner edges, including bank and vertical grade.
    void Splitter()
    {
        TArray<FVector> Sides[2];
        for(int32 ID=0;ID<2;++ID)
        {
            const auto& Road=City.Tidal[ID];
            const double S=ID?-1.:1.;
            for(int32 I=1;I<Road.Path.Num();++I)
            {
                const FVector A=Road.Path[I-1]+Road.RightEdge[I-1]*(Road.Half*S);
                const FVector B=Road.Path[I]+Road.RightEdge[I]*(Road.Half*S);
                if(!AtFork(ID,S,(A+B)*.5)) continue;
                if(Sides[ID].IsEmpty()) Sides[ID].Add(A);
                Sides[ID].Add(B);
            }
            if(Sides[ID].Num()<9) return;
        }

        // Where the two inner rails intersect, start with a single triangular
        // panel, then fan out to successively wider strips of pavement.
        const auto EdgeAt=[&](int32 ID,double Y)
        {
            const auto& Rail=Sides[ID];
            for(int32 I=1;I<Rail.Num();++I)
            {
                if(Rail[I].Y>Y) continue;
                const FVector A=Rail[I-1],B=Rail[I];
                return FMath::Lerp(A,B,FMath::Clamp((Y-A.Y)/(B.Y-A.Y),0.,1.));
            }
            return Rail.Last();
        };
        constexpr double TipY=-2014.;
        const FColor Paint=RGB(0x4A505F);
        TArray<double> Stations;
        for(int32 ID=0;ID<2;++ID)
            for(FVector P:Sides[ID])
                if(P.Y>TipY&&P.Y< -1948.) Stations.Add(P.Y);
        Stations.Add(TipY);
        Stations.Sort([](double A,double B){return A>B;});
        FVector L=EdgeAt(0,-1948.),R=EdgeAt(1,-1948.);
        for(double Y:Stations)
        {
            const FVector A=EdgeAt(0,Y),B=EdgeAt(1,Y);
            if(B.X>A.X)
            {
                if(R.X<L.X)
                {
                    const double T=(L.X-R.X)/(B.X-A.X+L.X-R.X);
                    const FVector Point=FMath::Lerp(L,A,T);
                    Data.Face(Point,A,B,ESurface::Asphalt);
                    City.Tri(Point,A,B,Paint,EMat::Road);
                    City.Tri(Point-Up(2.23),B-Up(2.23),A-Up(2.23),Steel,EMat::Metal);
                }
                else
                {
                    Data.BankedFloor(L,A,B,R);
                    City.Quad(L,A,B,R,Paint,EMat::Road);
                    City.Quad(R-Up(2.23),B-Up(2.23),A-Up(2.23),L-Up(2.23),Steel,EMat::Metal);
                }
            }
            L=A; R=B;
        }
        const FVector Tip=FMath::Lerp(L,R,.4);
        for(int32 ID=0;ID<2;++ID)
        {
            const FColor Hue=ID?Coral:Aqua;
            const FVector End=Sides[ID].Last();
            FVector Previous=ID?R:L;
            for(FVector P:Sides[ID])
            {
                if(P.Y>=TipY) continue;
                const FVector A=ID?Tip:Previous,B=ID?Previous:Tip;
                Data.Face(A,P,B,ESurface::Asphalt);
                City.Tri(A,P,B,Paint,EMat::Road);
                City.Tri(A-Up(2.23),B-Up(2.23),P-Up(2.23),Steel,EMat::Metal);
                Previous=P;
            }
            for(int32 J=0;J<6;++J)
            {
                const FVector A=FMath::Lerp(Tip,End,J/6.),B=FMath::Lerp(Tip,End,(J+1)/6.);
                Edge(A,B,ID?East:-East,Hue,false,false);
                City.Box(A+Up(.79),FVector(.52,.65,.71),J%2?Hue:Ivory,EMat::Lamp);
            }
        }
        for(int32 J=0;J<5;++J)
        {
            const double Y=TipY+5.+J*6.3;
            const FVector A=EdgeAt(0,Y),B=EdgeAt(1,Y);
            const FVector Spine=FMath::Lerp(A,B,.4)+South*2.81+Up(.095);
            City.RoadLine(Spine,FMath::Lerp(A,B,.16)+Up(.073),.69,Aqua);
            City.RoadLine(Spine,FMath::Lerp(A,B,.64)+Up(.073),.69,Coral);
        }
        City.Pole(Tip,Tip+Up(2.4),.23,.17,Ink,8,EMat::Metal);
        City.Board(Tip+Up(2.31),South,5.1,1.86,TEXT("<  >"),Ink,Ivory);
    }

    void Deck(int32 ID)
    {
        const auto& Road=City.Tidal[ID];
        const double Half=Road.Half;
        double Length=0.,Next=76.;
        const FColor Paint=ID==0?RGB(0x444F5D):ID==1?RGB(0x484758):RGB(0x4F5660);
        const FColor Hue=ID==0?Aqua:ID==1?Coral:Ochre;
        for(int32 I=1;I<Road.Path.Num();++I)
        {
            const FVector A=Road.Path[I-1],B=Road.Path[I],U=Road.RightEdge[I-1],V=Road.RightEdge[I];
            const FVector F=(B-A).GetSafeNormal2D(),R=Right(F),C=(A+B)*.5;
            const double L=FVector::Dist2D(A,B);
            const FVector Left=A-U*Half,End=B-V*Half,Outer=B+V*Half,Start=A+U*Half;
            Data.BankedFloor(Left,End,Outer,Start);
            const bool Shared=OpenEdge(C,ID);
            const FVector Lift=Up(Shared?(ID==1?.138:.111):0.);
            const int32 Split=FMath::Abs(V.Z-U.Z)>.0017?4:1;
            if(City.Owner)
                for(int32 J=0;J<Split;++J)
                {
                    const double T=J/double(Split),K=(J+1)/double(Split);
                    const FVector P=FMath::Lerp(Left,Start,T)+Lift,Q=FMath::Lerp(End,Outer,T)+Lift;
                    City.Quad(P,Q,FMath::Lerp(End,Outer,K)+Lift,FMath::Lerp(Left,Start,K)+Lift,Paint,EMat::Road);
                    auto& Vertices=City.Section(P,EMat::Road).ProcVertexBuffer;
                    Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(T*4.27-2.135,1.);
                    Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(K*4.27-2.135,1.);
                }
            const bool Bridge=ID==1||(ID==0?C.Y< -873.:C.Y< -922.);
            if(Bridge)
            {
                const FVector Step=Up(2.23);
                City.Quad(Left-Step,Start-Step,Outer-Step,End-Step,Steel,EMat::Metal);
                const double Low=FMath::Min(FMath::Min(Left.Z,End.Z),FMath::Min(Outer.Z,Start.Z));
                Data.Wall(FVector(C.X,C.Y,Low-1.48),FVector(L+.09,Half*1.97,.83),F,false);
                if(Length>=Next) { Pier(C,F,Half,ID,I); Next+=109.; }
            }
            const bool Inner=ID==0&&I>121&&I<206;
            const bool Merge=ID==2||Shared||(ID==0&&C.Y> -887.);
            for(double S:{-1.,1.})
            {
                const FVector EdgeA=A+U*(S*Half),EdgeB=B+V*(S*Half);
                const FVector Border=(EdgeA+EdgeB)*.5;
                const bool Meets=OpenEdge(Border,ID)||AtFork(ID,S,Border);
                if(!Meets)
                {
                    const bool Bank=(U.Z+V.Z)*S>.12;
                    const bool Lights=!Inner&&I%9==0&&S==(I%18?1.:-1.);
                    Edge(EdgeA,EdgeB,-R*S,Hue,Lights,Bank&&I%6==3);
                    const FVector P=EdgeA-U*(S*.83)+Up(.034),Q=EdgeB-V*(S*.83)+Up(.034);
                    City.RoadLine(P,Q,.24,Pearl);
                    if(Bank||Inner)
                        City.Quad(P+U*(S*.24),Q+V*(S*.24),EdgeB+Up(.03),EdgeA+Up(.03),I%2?Hue:Pearl);
                }
                if(Shared) continue;
                City.RoadLine(A+U*(S*.19)+Up(.048),B+V*(S*.19)+Up(.048),.164,Ochre);
                if(I%2==0)
                {
                    const double Width=S*Half*.488;
                    const FVector P=A+U*Width+Up(.046),Q=B+V*Width+Up(.046);
                    City.RoadLine(P,FMath::Lerp(P,Q,.67),.21,Pearl);
                }
                if(Merge && I%4==0&&!Meets)
                    City.Box((EdgeA+EdgeB)*.5+Up(.91),FVector(.58,.43,.39),Ivory,EMat::Lamp,F);
            }
            Length+=L;
        }
    }

    void Crossing()
    {
        const auto& Path=City.Tidal[0].Path;
        constexpr int32 First=121,Last=206;
        const auto Bow=[&](int32 I,double S)
        {
            const double T=double(I-First)/(Last-First);
            const double Wave=FMath::Sin(T*PI);
            const double H=Wave*(68.+S*29.*FMath::Cos(PI*T));
            const FVector F=(Path[I+1]-Path[I-1]).GetSafeNormal2D();
            return Path[I]+Right(F)*(S*(16.47-7.9*Wave))+Up(H+1.74);
        };
        for(int32 I:{First,Last})
        {
            const FVector F=(Path[I+1]-Path[I-1]).GetSafeNormal2D();
            Pier(Path[I],F,15.4,0,I);
            for(double S:{-1.,1.})
            {
                const FVector Anchor=Path[I]+Right(F)*(S*17.11);
                City.Solid(Anchor+Up(.83),FVector(6.47,4.06,8.77),Ink,EMat::Metal,F);
                City.Box(Anchor+Up(5.19),FVector(6.61,4.29,.51),Coral,EMat::Lamp,F);
            }
        }
        for(int32 I=First;I<Last;++I)
        {
            const FVector F=(Path[I+1]-Path[I-1]).GetSafeNormal2D();
            for(double S:{-1.,1.})
            {
                const FVector A=Bow(I,S),B=Bow(I+1,S);
                const FColor Hue=S>0.?Aqua:Coral;
                City.Pole(A,B,1.19,1.19,Pearl,7);
                City.Pole(A+Up(1.23),B+Up(1.23),.24,.24,Hue,5,EMat::Lamp);
                City.Pole(A-Up(2.46),B-Up(2.46),.41,.41,Ink,5,EMat::Metal);
                if(I>First+1&&I<Last-2)
                {
                    const FVector EdgePoint=Path[I]+Right(F)*(S*14.77)-Up(.33);
                    if(I%2==0)
                    {
                        City.Pole(A-Up(1.16),EdgePoint,.143,.143,Steel,5);
                        City.Box(EdgePoint+Up(1.11),FVector(.81,.58,2.09),Hue,EMat::Lamp,F);
                    }
                    City.Pole(A,B-Up(2.47),.19,.19,Mint,5,EMat::Metal);
                }
            }
            if(I>First+9&&I<Last-9&&I%6==0)
            {
                City.Pole(Bow(I,-1.),Bow(I,1.),.51,.51,Pearl,6);
                City.Pole(Bow(I,-1.)-Up(.61),Bow(I,1.)-Up(.61),.14,.14,Aqua,4,EMat::Lamp);
            }
        }
    }

    void Portal(int32 ID,int32 I,const TCHAR* Ahead,const TCHAR* Back,FColor Hue)
    {
        const FPass& Road=City.Tidal[ID];
        const FVector C=Road.Path[I],F=(Road.Path[I+1]-Road.Path[I-1]).GetSafeNormal2D(),R=Right(F);
        const double W=Road.Half+1.03;
        for(double S:{-1.,1.})
        {
            const FVector Leg=C+R*(S*W);
            City.Solid(Leg+Up(5.29),FVector(1.13,1.22,14.73),Ink,EMat::Metal,F,false);
            City.Box(Leg+Up(9.86),FVector(1.23,1.29,4.08),Hue,EMat::Lamp,F,true);
            City.Pole(Leg+Up(6.77),Leg-R*(S*5.16)+Up(11.31),.39,.39,Steel,6);
        }
        City.Box(C+Up(11.69),FVector(1.68,W*2.+1.35,1.72),Ink,EMat::Metal,F,true);
        City.Board(C-F*1.08+Up(11.65),-F,W*2.,3.69,Ahead,Ink,Hue);
        City.Board(C+F*1.08+Up(11.65),F,W*2.,3.69,Back,Ink,Hue);
        for(double S:{-1.,1.})
            City.Box(C+R*(S*W*.5)+Up(10.69),FVector(1.04,W*.76,.22),Ivory,EMat::Lamp,F,true);
    }

    void Circuit()
    {
        // Start on the eastern straight and follow the four physical
        // junctions. This route is just samples for steering and gates.
        // Different distances between source road samples are preserved.
        const auto& Roads=City.Map.Roads;
        const auto& Trunk=Roads[66];
        const auto& Approach=Roads[68];
        const auto& Main=Roads[75];
        const auto& Slip=Roads[77];
        TArray<FVector> Lap;
        const FVector Begin(-920.,CoastY,4.);
        const auto Straight=[&](FVector A,FVector B)
        {
            const int32 Count=FMath::CeilToInt(FVector::Dist2D(A,B)/13.5);
            for(int32 K=1;K<Count;++K) Lap.Add(FMath::Lerp(A,B,double(K)/Count));
        };
        Lap.Add(Begin);
        Straight(Begin,Main[0]);
        Lap.Append(Main);
        for(int32 J=Trunk.Num()-1;J>=0;--J)
        {
            const FVector P=Trunk[J];
            if(P.X<Main.Last().X-4.&&P.X>Approach.Last().X+4.) Lap.Add(P);
        }
        for(int32 J=Approach.Num()-1;J>AirportNode;--J) Lap.Add(Approach[J]);
        Lap.Append(Slip);
        Straight(Slip.Last(),Begin);
        Lap.Add(Begin);
        City.Map.Roads.Add(MoveTemp(Lap));
        City.Map.RoadWidths.Add(25.4f);
    }

    void Build()
    {
        for(int32 ID=0;ID<3;++ID) Deck(ID);
        Splitter();
        Crossing();
        Portal(0,63,TEXT("TIDAL   LINK"),TEXT("AURORA   /   CITY"),Aqua);
        Portal(0,185,TEXT("WEST   /   SABLE  >"),TEXT("EASTPORT   1 KM"),Aqua);
        Portal(0,274,TEXT("NORTH   SOUND"),TEXT("TIDAL   LINK"),Aqua);
        Portal(1,82,TEXT("SABLE   SPIRAL"),TEXT("AURORA   /   CITY"),Coral);
        Portal(1,257,TEXT("100 M    /    SABLE"),TEXT("100 M    /    SABLE"),Ochre);
        Portal(1,413,TEXT("SUNSTONE"),TEXT("SABLE   SPIRAL"),Coral);
        Portal(1,591,TEXT("EAST    /    650 M"),TEXT("SABLE   SPIRAL"),Ochre);
        Portal(2,37,TEXT("CITY   /   EAST"),TEXT("NORTH   SOUND"),Ochre);
        Circuit();
    }
};
}

void FCity::TidalLink()
{
    FTidal Link(*this);
    Link.Build();
}
}
