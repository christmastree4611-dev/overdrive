#include "IslandTern.h"

namespace OD::Aurora::Tern
{
namespace
{
double Footprint(double X,double Y,double A,double B,double H,double W)
{
    const double U=FMath::Abs(X-A)-H+69.,V=FMath::Abs(Y-B)-W+69.;
    return FMath::Sqrt(FMath::Square(FMath::Max(0.,U))+FMath::Square(FMath::Max(0.,V)))+
           FMath::Min(0.,FMath::Max(U,V))-69.;
}

TArray<FVector> KartCircuit()
{
    return Ribbon({
        {-4700.,1388.,0.},{-4800.,1388.,0.},{-4864.,1353.,0.},{-4899.,1288.,0.},
        {-4978.,1249.,0.},{-5085.,1269.,0.},{-5134.,1332.,0.},{-5128.,1454.,0.},
        {-5064.,1516.,0.},{-5001.,1495.,0.},{-4989.,1430.,0.},{-5001.,1406.,0.},
        {-5021.,1373.,0.},{-5014.,1350.,0.},{-4992.,1335.,0.},{-4944.,1344.,0.},
        {-4903.,1421.,0.},{-4908.,1490.,0.},{-5007.,1575.,0.},{-5011.,1637.,0.},
        {-4948.,1684.,0.},{-4849.,1677.,0.},{-4784.,1611.,0.},{-4772.,1544.,0.},
        {-4787.,1515.,0.},{-4809.,1484.,0.},{-4799.,1458.,0.},{-4781.,1451.,0.},
        {-4714.,1462.,0.},{-4685.,1539.,0.},{-4644.,1583.,0.},{-4569.,1578.,0.},
        {-4514.,1515.,0.},{-4531.,1427.,0.},{-4611.,1388.,0.}
    },true,3.);
}

TArray<FVector> Motocross()
{
    return Ribbon({
        {-4290.,1230.,0.},{-4170.,1230.,0.},{-4050.,1230.,0.},{-3930.,1230.,0.},
        {-3820.,1230.,0.},{-3695.,1232.,0.},{-3598.,1257.,0.},{-3567.,1313.,0.},
        {-3602.,1368.,0.},{-3669.,1387.,0.},{-3724.,1342.,0.},{-3788.,1309.,0.},
        {-3854.,1323.,0.},{-3949.,1391.,0.},{-4034.,1386.,0.},{-4132.,1312.,0.},
        {-4206.,1322.,0.},{-4246.,1386.,0.},{-4306.,1416.,0.},{-4404.,1401.,0.},
        {-4490.,1346.,0.},{-4514.,1286.,0.},{-4462.,1233.,0.},{-4380.,1230.,0.}
    },true,2.);
}

// Both jumps have long landing faces that continue past the ballistic
// touchdown. The rhythm section between them is meant to be doubled.
double Profile(double S)
{
    const auto Table=[&](double Height,double A,double B,double C,double D)
    {
        return Height*(Ramp(A,B,S)-Ramp(C,D,S));
    };
    return Table(5.67,116.,147.,168.,224.)+
           Table(1.64,268.,285.,286.,302.)+Table(1.64,302.,319.,320.,336.)+
           Table(1.64,336.,353.,354.,370.)+Table(1.64,370.,387.,388.,404.)+
           Table(7.04,443.,479.,507.,574.)+Table(3.6,976.,1030.,1065.,1131.)+
           Table(3.85,1131.,1184.,1190.,1252.)+Table(2.3,1324.,1353.,1360.,1396.)+
           Table(4.1,1513.,1575.,1613.,1695.);
}

struct FCourses
{
    FCity& City;
    FIslandData& Land;
    const FColor Grey=RGB(0x484F5B),Tyre=RGB(0x252D37),Navy=RGB(0x25314C);
    const FColor Shell=RGB(0xF9F0DC),Red=RGB(0xD73328),Mint=RGB(0x2DDAC2);
    const FColor Brick=RGB(0xB6683D),Soil=RGB(0xA05C39),Ochre=RGB(0xC48954),Slate=RGB(0x616B72);

    void Link()
    {
        const TArray<FVector> P=Ribbon({
            {-4514.,906.,0.},{-4514.,946.,0.},{-4514.,1046.,0.},
            {-4514.,1134.,0.},{-4514.,1226.,0.},{-4514.,1286.,0.},
            {-4514.,1376.,0.},{-4514.,1452.,0.},{-4514.,1515.,0.}
        },false,5.);
        City.Map.Roads.Add(P);
        TArray<FVector>& LinkRoad=City.Map.Roads.Last();
        City.Map.RoadWidths.Add(17.f);
        for(FVector& V:LinkRoad)
            V.Z=12.-1.47*Ramp(1032.,1202.,V.Y);
        const FVector W(8.5,0.,0.);
        for(int32 I=1;I<LinkRoad.Num();++I)
        {
            const FVector A=LinkRoad[I-1],B=LinkRoad[I];
            const double Y=(A.Y+B.Y)*.5;
            const bool Pier=Y>1000.&&Y<1226.;
            const bool Junction=Y<931.||FMath::Abs(Y-1286.)<76.||Y>1380.;
            City.Quad(A+W,B+W,B-W,A-W,Grey,EMat::Road);
            City.RoadMask(A+W,1.33,1.,1.);
            Land.Floor(A+W,B+W,B-W,A-W);
            if(!Junction&&I%3!=0) City.RoadLine(A+Up(.032),B+Up(.032),.21,Shell);
            if(Pier&&I%10==0)
            {
                const FVector Seat=Up(1.93);
                City.Solid(A-Up(42.25),FVector(4.4,3.7,80.),Slate,EMat::Matte,FVector::ForwardVector,false);
                City.Box(A-Seat,FVector(17.1,3.7,1.01),Tyre);
            }
            for(double S:{-1.,1.})
            {
                const FVector V=W*S,G=A+V,H=B+V;
                if(!Junction)
                    City.RoadLine(G-V*.071+Up(.038),H-V*.071+Up(.038),.198,Shell);
                if(Pier)
                {
                    City.Quad(G-Up(1.57),H-Up(1.57),H,G,Slate);
                    City.Quad(G,H,H+Up(.74),G+Up(.74),I%6<3?Shell:Navy);
                    City.Pole(G+Up(1.11),H+Up(1.11),.099,.099,Red,5);
                    City.Box(H+Up(.876),FVector(.23,.31,.51),Slate);
                    Land.Wall((G+H)*.5+Up(.61),FVector(.45,B.Y-A.Y+.18,1.61),FVector::ForwardVector,false);
                    if(I%3==0) City.Box(G+Up(1.21),FVector(.33,.22,.148),Mint,EMat::Lamp);
                }
                else if(Y>920.)
                {
                    const FVector U=G+V*.48,T=H+V*.48;
                    const FVector L(U.X,U.Y,Land.Bed(U.X,U.Y)-.02);
                    const FVector R(T.X,T.Y,Land.Bed(T.X,T.Y)-.02);
                    if(S>0.) City.Quad(H,G,L,R,Slate);
                    else City.Quad(G,H,R,L,Slate);
                    Land.Floor(G,H,R,L,ESurface::Gravel);
                }
            }
        }
    }

    void Lap(bool Dirt)
    {
        TArray<FVector> P=Dirt?Motocross():KartCircuit();
        const int32 N=P.Num()-1;
        const double Width=Dirt?10.5:7.3;
        TArray<FVector> Edge;
        double Along=0.;
        for(int32 I=0;I<=N;++I)
        {
            if(I) Along+=FVector::Dist2D(P[I-1],P[I]);
            P[I].Z=TrackZ+(Dirt?Profile(Along):0.);
            Edge.Add(Right(P[(I+1)%N]-P[(I+N-1)%N]).GetSafeNormal2D());
        }
        City.Map.Roads.Add(P);
        City.Map.RoadWidths.Add(float(2.*Width));
        double Posts=0.;
        for(int32 I=1;I<=N;++I)
        {
            const FVector A=P[I-1],B=P[I],U=Edge[I-1],V=Edge[I],M=(A+B)*.5;
            const FVector L=A-U*Width,G=B-V*Width,H=B+V*Width,R=A+U*Width;
            const bool OpenGate=FMath::Abs(M.X+4514.)<42.&&(Dirt||M.Y<1535.);
            const double Length=FVector::Dist2D(A,B);
            Posts+=Length;
            City.Quad(L,G,H,R,Dirt?Brick:Grey,EMat::Road);
            City.RoadMask(L,Dirt?Width:1.18,Dirt?-1.:1.,Dirt?-1.:1.);
            if(Dirt) Land.BankedFloor(L,G,H,R,ESurface::Dirt);
            else Land.Floor(L,G,H,R);
            for(double S:{-1.,1.})
            {
                const FVector J=A+U*(S*Width),K=B+V*(S*Width);
                const double Kerb=Dirt?1.27:1.12;
                const FVector C=J+U*(S*Kerb),D=K+V*(S*Kerb);
                const FColor Cap=Dirt?Soil:(I%4<2?Red:Shell);
                if(S>0.) City.Quad(J,K,D,C,Cap);
                else City.Quad(K,J,C,D,Cap);
                Land.Floor(J,K,D,C,Dirt?ESurface::Dirt:ESurface::Asphalt);
                const double Run=Dirt?8.7:5.21;
                const FVector T=C+U*(S*Run)-Up(C.Z-Ground);
                const FVector E=D+V*(S*Run)-Up(D.Z-Ground);
                if(S>0.) City.Quad(C,D,E,T,Dirt?Ochre:Slate);
                else City.Quad(D,C,T,E,Dirt?Ochre:Slate);
                Land.Floor(C,D,E,T,Dirt?ESurface::Dirt:ESurface::Gravel);
                if(!Dirt)
                    City.RoadLine(J-U*(S*.21)+Up(.023),K-V*(S*.21)+Up(.023),.14,Shell);
                else if(!OpenGate&&Posts>14.)
                {
                    City.Box(D+Up(.47),FVector(.16,.16,.94),Navy);
                    City.Box(D+Up(.95),FVector(.19,.19,.39),Shell,EMat::Lamp);
                }
            }
            if(Posts>14.) Posts=0.;
            if(!Dirt&&!OpenGate)
            {
                for(double S:{-1.,1.})
                {
                    if(S>0.&&FMath::Abs(M.Y-1388.)<4.&&FMath::Abs(FMath::Abs(M.X+4700.)-67.)<13.)
                        continue;
                    const FVector Start=A+U*(S*11.79),End=B+V*(S*11.79);
                    const FVector F=(End-Start).GetSafeNormal2D();
                    const double Run=FVector::Dist2D(End,Start);
                    const FVector Center=(Start+End)*.5+Up(.41);
                    const FColor Paint=I%8<4?Navy:Mint;
                    City.Box(Center,FVector(Run+.15,.88,1.08),Paint,EMat::Matte,F);
                    Land.Wall(Center,FVector(Run+.16,.88,1.08),F,false);
                }
            }
        }
    }
};
}

void Earthworks(FCity& City)
{
    for(int32 J=0;J<=NY;++J)
    {
        const double Y=Y0+Grid*J;
        if(Y<1100.||Y>1850.) continue;
        for(int32 I=0;I<=NX;++I)
        {
            const double X=X0+Grid*I;
            if(X> -3410.) continue;
            const double West=Footprint(X,Y,-4815.,1462.,391.,280.);
            const double East=Footprint(X,Y,-4008.,1328.,520.,158.);
            const double R=FMath::Min(West,East);
            if(R>76.) continue;
            const double Rand=.5+.28*FMath::Sin(.061*X+.011*Y)+.22*FMath::Cos(.047*Y+.031*X);
            const double Z=Ground*Ramp(35.+Rand*13.,0.,R)-60.*Ramp(39.+Rand*11.,76.,R);
            float& Bed=City.D.Height[J*(NX+1)+I];
            Bed=FMath::Max(Bed,float(Z));
        }
    }
}

void Build(FCity& City)
{
    FCourses Meet{City,City.D};
    Meet.Link();
    Meet.Lap(false);
    Meet.Lap(true);
    Bowl(City);
    Paddock(City);
}
}
