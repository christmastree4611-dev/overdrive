#include "IslandQuarry.h"

namespace OD::Aurora::Basalt
{
namespace
{
FVector Point(double X,double Y,double Z)
{
    const FVector C=FQuarry::Center();
    return FVector(C.X+X,C.Y+Y,Z);
}

FVector Local(FVector P)
{
    return Point(P.X,P.Y,P.Z);
}

double Shore(FVector V)
{
    return FMath::Sqrt(FMath::Square(V.X/650.)+FMath::Square(V.Y/535.));
}

FVector Along(const TArray<FVector>& Line,int32 I,bool Loop)
{
    const int32 N=Line.Num()-1;
    const int32 Last=I?I-1:Loop?N-1:0;
    const int32 Next=I<N?I+1:Loop?1:N;
    return (Line[Next]-Line[Last]).GetSafeNormal2D();
}
}

double Bank(const TArray<FVector>& Path,int32 I,int32 ID)
{
    if(!ID) return 0.;
    const int32 N=Path.Num()-1,K=ID==1?4:5;
    const int32 L=ID==1?(I+N-K)%N:FMath::Max(0,I-K);
    const int32 M=ID==1?(I+K)%N:FMath::Min(N,I+K);
    const FVector A=Path[I]-Path[L],B=Path[M]-Path[I];
    const double Den=A.Size2D()*B.Size2D()*(A+B).Size2D();
    const double Rate=Den>.001?2.*(A^B).Z/Den:0.;
    double Slope=FMath::Clamp(-Rate*(ID==1?11.:8.),-.115,.115);
    if(ID==1)
    {
        Slope*=Ramp(108.,155.,FVector::Dist2D(Path[I],Point(164.,397.,70.)));
        Slope*=Ramp(108.,155.,FVector::Dist2D(Path[I],Point(-86.,-407.,178.)));
    }
    else
    {
        Slope*=Ramp(116.,162.,FVector::Dist2D(Path[I],Path[0]));
        Slope*=Ramp(46.,93.,FVector::Dist2D(Path[I],Path.Last()));
        Slope*=Ramp(10.8,14.9,Path[I].Z); // level apron at the foot of the pit
    }
    return Slope;
}

FWorks::FWorks(FCity& In):City(In),Data(In.D)
{
    // 100. Westbound fork from North Sound.
    Road[0].Path=Ribbon({
            {779.,749.,26.055},
            {630.,749.,26.055},
            {519.,734.,26.055},
            {421.,674.,29.},
            {345.,569.,41.},
            {300.,479.,55.},
            {260.,425.,64.},
            {222.,401.,69.},
            {164.,397.,70.}
    },false,6.);
    Road[0].Half=12.5;
    // 101. The asphalt maintenance ring, with two flat junctions.
    Road[1].Path=Ribbon({
            {164.,397.,70.},
            {0.,412.,72.},
            {-170.,388.,78.},
            {-336.,340.,91.},
            {-455.,266.,107.},
            {-531.,158.,123.},
            {-539.,26.,137.},
            {-503.,-97.,149.},
            {-476.,-191.,161.},
            {-420.,-254.,168.},
            {-306.,-299.,174.},
            {-177.,-363.,177.},
            {-86.,-407.,178.},
            {51.,-411.,175.},
            {181.,-369.,168.},
            {276.,-343.,158.},
            {380.,-316.,145.},
            {473.,-225.,133.},
            {511.,-132.,123.},
            {499.,-20.,112.},
            {537.,88.,101.},
            {519.,197.,89.},
            {452.,266.,79.},
            {309.,319.,72.},
            {241.,360.,70.}
    },true,6.);
    Road[1].Half=11.8;
    // 102. A widening gravel bench spirals round the excavation. The
    // turning head below is articulated separately to clear the sorting pad.
    TArray<FVector> Trail={{-86.,-407.,178.},{-30.,-402.,178.},{8.,-385.,178.},{52.,-344.,178.}};
    for(int32 I=1;I<=63;++I)
    {
        const double A=-PI*.5+I*PI/12.;
        const double Weight=FMath::Min3(1.,I*.18,(63-I)*.21);
        const double X=(438.-4.61*I)*FMath::Cos(A)+Weight*(12.*FMath::Sin(3.*A)+9.*FMath::Sin(5.*A));
        const double Y=(326.-3.31*I)*FMath::Sin(A)+Weight*8.*FMath::Sin(4.*A);
        Trail.Add(FVector(X,Y,178.));
    }
    Trail.Append({
            {-125.,70.,178.},
            {-139.,51.,178.},
            {-143.,32.,178.},
            {-137.,16.,178.},
            {-124.,4.,178.},
            {-106.,0.,178.},
            {-65.,0.,178.}
    });
    Road[2].Path=Ribbon(Trail,false,5.);
    Road[2].Half=10.35;

    for(int32 K=0;K<Count;++K)
    {
        auto& Lane=Road[K];
        auto& Path=Lane.Path;
        Lane.Material=K==2?ESurface::Gravel:ESurface::Asphalt;
        auto& Length=Chain[K];
        double Station=0.;
        for(int32 I=0;I<Path.Num();++I)
        {
            Path[I]=Local(Path[I]);
            if(I) Station+=FVector::Dist2D(Path[I-1],Path[I]);
            Length.Add(Station);
        }
        for(int32 I=0;I<Path.Num();++I)
        {
            FVector& P=Path[I];
            if(K==0)
            {
                // Keep both faces of the merge level until the *far* edge
                // leaves the expressway. Blend into a constant 13.5% grade.
                const double D=FMath::Clamp(Length[I]-314.,0.,380.);
                const double Climb=D<55.?D*D/110.:D>325.?325.-FMath::Square(380.-D)/110.:D-27.5;
                P.Z=26.055+(70.-26.055)*(Climb/325.);
            }
            if(K==1)
            {
                for(const FVector& J:{Point(164.,397.,70.),Point(-86.,-407.,178.)})
                    P.Z=FMath::Lerp(J.Z,P.Z,Ramp(97.,175.,FVector::Dist2D(J,P)));
            }
            if(K==2)
            {
                const double U=FMath::Clamp((Length[I]-120.)/(Station-215.),0.,1.);
                P.Z=178.-(178.-FQuarry::Level)*(U-FMath::Sin(2.*PI*U)/(3.*PI));
            }
        }
        for(int32 I=0;I<Path.Num();++I)
            Lane.RightEdge.Add(Right(Along(Path,I,K==1))+Up(Bank(Path,I,K)));
    }
}

bool FWorks::Near(FVector P,double Margin,int32 Skip) const
{
    for(int32 K=0;K<Count;++K)
    {
        if(K==Skip) continue;
        const double R2=FMath::Square(Road[K].Half+Margin);
        for(const FVector& Q:Road[K].Path)
            if(FVector::DistSquared2D(P,Q)<R2) return true;
    }
    return false;
}

void FWorks::GradePit()
{
    // Build stepped benches around the nearest cut. Only the apron, haul
    // roads and a few metres of their shoulders are smoothed. Exposed ore
    // retains the saw-toothed change of level between successive benches.
    struct FCut { double R=10000.,Target=0.; };
    const FVector Center=FQuarry::Center();
    constexpr int32 Width=80,Depth=70;
    const int32 CX=FMath::RoundToInt((Center.X-X0)/Grid)-Width/2;
    const int32 CY=FMath::RoundToInt((Center.Y-Y0)/Grid)-Depth/2;
    TArray<FCut> Cuts;
    Cuts.SetNum((Width+1)*(Depth+1));
    for(int32 K=0;K<Count;++K)
    {
        const FPass& Lane=Road[K];
        for(int32 I=1;I<Lane.Path.Num();++I)
        {
            if(K==0&&Chain[K][I]<420.) continue;
            const FVector P=Lane.Path[I-1],V=Lane.Path[I]-P;
            const double Inv=1./FMath::Max(.01,V.SizeSquared2D());
            const int32 DX=FMath::RoundToInt((P.X-X0)/Grid)-CX;
            const int32 DY=FMath::RoundToInt((P.Y-Y0)/Grid)-CY;
            for(int32 Y=FMath::Max(0,DY-5);Y<=FMath::Min(Depth,DY+5);++Y)
                for(int32 X=FMath::Max(0,DX-5);X<=FMath::Min(Width,DX+5);++X)
                {
                    const FVector A(X0+Grid*(X+CX),Y0+Grid*(Y+CY),0.);
                    const double T=FMath::Clamp(((A.X-P.X)*V.X+(A.Y-P.Y)*V.Y)*Inv,0.,1.);
                    const FVector Hit=P+V*T;
                    const double D=FVector::DistSquared2D(A,Hit);
                    FCut& Cut=Cuts[Y*(Width+1)+X];
                    if(D>=Cut.R) continue;
                    const FVector Edge=FMath::Lerp(Lane.RightEdge[I-1],Lane.RightEdge[I],T);
                    const double Side=(A.X-Hit.X)*Edge.X+(A.Y-Hit.Y)*Edge.Y;
                    Cut.R=D;
                    Cut.Target=Hit.Z-2.26+Edge.Z*FMath::Clamp(Side,-22.,22.);
                }
        }
    }
    for(int32 Y=0;Y<=Depth;++Y)
        for(int32 X=0;X<=Width;++X)
        {
            const FVector Q(X0+Grid*(X+CX),Y0+Grid*(Y+CY),0.);
            const FVector V=Q-Center;
            const double R=Shore(V);
            if(R>1.065) continue;
            const FCut& Cut=Cuts[Y*(Width+1)+X];
            const double Ridge=FMath::Sin(.028*V.X+.04*V.Y)*FMath::Cos(.031*V.Y);
            const double Spur=FMath::Sin(.027*V.Y-.06*V.X);
            const double Fall=Ramp(1.063,.878,R+.017*Ridge);
            const double Rim=117.-45.*V.Y/535.+12.*Ridge+4.*Spur;
            const double Base=8.95+(Rim-8.95)*Ramp(.15,.78,R);
            double H=FMath::Lerp(Cut.Target,Base,Ramp(33.,73.,FMath::Sqrt(Cut.R)));
            H=FMath::Max(8.94,H);
            if(FMath::Abs(V.X)<110.&&FMath::Abs(V.Y)<89.) H=8.94;
            float& Z=Data.Height[(Y+CY)*(NX+1)+X+CX];
            Z=float(FMath::Lerp(double(Z),H,Fall));
        }
}

void FWorks::Pave()
{
    const FColor Gold=RGB(0xF6BB31),Ink=RGB(0x333A4B),Steel=RGB(0x79848D),Pearl=RGB(0xE8E2CA);
    const FColor Copper=RGB(0xDA6032),Orange=RGB(0xF66834),Mint=RGB(0x39E6CE);
    const FColor Slate=RGB(0x484C53),Dirt=RGB(0xAB8161),Sand=RGB(0xBF9979);
    const FVector Center=FQuarry::Center();
    City.Slab(Center-Up(.47),FVector(186.,138.,.82),Sand,EMat::Matte,ESurface::Gravel);
    for(int32 K=0;K<Count;++K)
    {
        const FPass& Lane=Road[K];
        City.Map.Roads.Add(Lane.Path);
        City.Map.RoadWidths.Add(float(2.*Lane.Half));
        const FColor Hue=K==1?Mint:K==0?Gold:Orange;
        const bool Gravel=K==2;
        double LastPier=280.;
        for(int32 I=1;I<Lane.Path.Num();++I)
        {
            const FVector A=Lane.Path[I-1],B=Lane.Path[I];
            const FVector U=Lane.RightEdge[I-1],V=Lane.RightEdge[I];
            // Use the existing North Sound deck through the common straight.
            // Start the new edge as the outside tyre lane forks from it.
            if(!K&&B.Y> -2406.51) continue;
            const FVector LA=A-U*Lane.Half,LB=B-V*Lane.Half,RA=A+U*Lane.Half,RB=B+V*Lane.Half;
            const FVector F=(B-A).GetSafeNormal2D();
            const double Arc=Chain[K][I],End=Chain[K].Last()-Arc;
            const bool Start=!K&&B.Y> -2438.;
            const bool Elevated=!K&&Arc<638.;
            const bool Yard=K==2&&End<77.;
            const bool Merge=Near(B,8.7,K);
            const FVector Bias=Up(K==1?.031:K==2?.013:.006);
            const FColor Base=Gravel?Shade(Dirt,.948+.053*FMath::Cos(.218*I)):Slate;
            City.Quad(LA+Bias,LB+Bias,RB+Bias,RA+Bias,Base,EMat::Road);
            City.RoadMask(LA,Gravel?.34:1.32,1.,1.);
            Data.BankedFloor(LA,LB,RB,RA,Lane.Material);
            if(Elevated)
            {
                const FVector Fall=Up(1.55);
                City.Quad(RA-Fall,RB-Fall,LB-Fall,LA-Fall,Ink);
                Data.Wall((A+B)*.5-Up(1.25),FVector(FVector::Dist2D(A,B)+.24,2.*Lane.Half,.61),F,false);
                if(Arc>LastPier+78.)
                {
                    LastPier=Arc;
                    const double H=B.Z-Data.Bed(B.X,B.Y);
                    if(H>3.)
                    {
                        City.Solid(B-Up(H*.5+1.79),FVector(6.4,9.,H),Steel,EMat::Matte,F,false);
                        City.Box(B-Up(2.32),FVector(8.,22.,1.61),Ink,EMat::Metal,F,true);
                        City.Box(B-Up(3.8),FVector(6.75,9.25,1.95),Copper,EMat::Matte,F);
                    }
                }
            }
            const FVector Above=Bias+Up(.029);
            if(!Merge&&!Start&&!Yard)
            {
                if(!Gravel)
                {
                    for(double S:{-1.,1.}) City.RoadLine(A+U*(.21*S)+Above,B+V*(.21*S)+Above,.159,Gold);
                }
                else if(I%5==0) City.RoadLine(A+Above,B+Above,.17,Pearl);
            }
            for(double S:{-1.,1.})
            {
                const FVector P=A+U*(S*Lane.Half),Q=B+V*(S*Lane.Half);
                const FVector R=(P+Q)*.5;
                const FVector Tangent=(Q-P).GetSafeNormal2D();
                const double Length=FVector::Dist2D(P,Q);
                const bool Depot=K==1&&S<0.&&R.Y<Center.Y-389.&&R.X>Center.X-119.&&R.X<Center.X-5.;
                const bool Open=Yard||Depot||Near(R,6.1,K)||(!K&&R.Y>(S<0.?-2420.15:-2419.2));
                if(Elevated)
                    City.Quad(P,Q,Q-Up(1.64),P-Up(1.64),Steel);
                else if(!Open)
                {
                    const FVector T=P+U*(S*5.8),W=Q+V*(S*5.8);
                    const FVector Toe(T.X,T.Y,Data.Bed(T.X,T.Y)-.11);
                    const FVector Foot(W.X,W.Y,Data.Bed(W.X,W.Y)-.11);
                    City.Quad(P,Q,Foot,Toe,Shade(Sand,I%5?.96:1.04));
                    Data.Floor(P,Q,Foot,Toe,ESurface::Gravel);
                }
                if(Open) continue;
                City.RoadLine(P-U*(.93*S)+Above,Q-V*(.93*S)+Above,Gravel?.39:.27,
                              Gravel?(I%2?Ink:Gold):Pearl);
                if(!Gravel&&I%7==3)
                    City.Box(P-U*(S*.45)+Up(.083),FVector(.51,.21,.11),Hue,EMat::Lamp,F);
                if(Gravel&&S<0.)
                {
                    if(I%5==0)
                    {
                        City.Pole(P-Up(.62),P+Up(1.29),.097,.084,Ink,5);
                        City.Box(P+Up(1.11),FVector(.18,.26,.35),Pearl,EMat::Lamp,Tangent);
                    }
                    continue;
                }
                const FVector H=Up(1.26);
                City.Quad(P-Up(.18),Q-Up(.18),Q+H,P+H,Ink);
                const FVector In=-U*(S*.053),Next=-V*(S*.053);
                City.Quad(P+In+Up(.51),Q+Next+Up(.51),Q+Next+Up(.94),P+In+Up(.94),I%4?Steel:Hue);
                City.Quad(P+H,Q+H,Q+H-V*(S*.43),P+H-U*(S*.43),Steel);
                Data.Wall(R+Up(.48),FVector(Length+.24,.53,1.66),Tangent,false);
                if(I%6==0)
                    City.Box(P+Up(1.31),FVector(.55,.38,.16),Hue,EMat::Lamp,Tangent);
                if(I%13==0&&!Start)
                {
                    const FVector Anchor=P+U*(S*.17);
                    City.Pole(Anchor,Anchor+Up(4.17),.131,.106,Ink,5);
                    City.Pole(Anchor+Up(4.17),Anchor+Up(5.77)-U*(S*1.89),.107,.086,Ink,5);
                    const FVector Lamp=Anchor+Up(5.75)-U*(S*2.12);
                    City.Box(Lamp,FVector(.69,1.28,.19),Pearl,EMat::Lamp,F,true);
                    if(City.Owner) Data.StreetLight(Lamp-Up(.19),Pearl,267.f,14.f);
                }
            }
            if(!Gravel||I%43!=0||Yard||Merge) continue;
            const FVector Marker=LA-U*2.1;
            City.Pole(Marker-Up(1.6),Marker+Up(3.2),.154,.142,Steel,6);
            const FString Caption=FString::Printf(TEXT("%d M"),FMath::RoundToInt(A.Z));
            City.Board(Marker+Up(3.13),-F,5.4,1.67,*Caption,Ink,Gold);
        }
    }
    // Close the narrow triangular end between the two south shoulders.
    const FVector Corner(-1784.,-2419.,26.),Mouth(-1783.29,-2421.15,26.);
    const FVector Post=(Mouth+Corner)*.5;
    City.Solid(Post+Up(.58),FVector(3.07,.68,1.52),Ink,EMat::Metal,(Mouth-Corner).GetSafeNormal2D(),false);
    City.Box(Post+Up(1.43),FVector(1.,1.,.29),Gold,EMat::Lamp);
    City.Paint(Point(579.,737.,26.081),-FVector::ForwardVector,TEXT("PIT"),3.74,Gold);
}
}

namespace OD::Aurora
{
void FCity::QuarryEarthworks()
{
    Basalt::FWorks(*this).GradePit();
}

void FCity::QuarryDistrict()
{
    Basalt::FWorks Site(*this);
    Site.Pave();
    Site.Plant();
}
}
