#include "IslandVale.h"

namespace OD::Aurora::Vale
{
double Elevation(double X,double Y)
{
    // Broad folds in the northern fields. The irrigated floodplain in
    // the south is deliberately level for long trailers and harvesters.
    const double Ridge=57.*Ramp(-75.,-987.,Y);
    const double Hills=(6.*FMath::Sin(X*.007)-3.6*FMath::Cos(Y*.009))*Ramp(-167.,-567.,Y);
    const double Knoll=13.*Ramp(-382.,-782.,X)*Ramp(110.,587.,Y);
    return 12.+Ridge+Hills+Knoll;
}

double Coast(double X,double Y)
{
    const double A=X/930.,B=Y/1122.;
    return FMath::Sqrt(FMath::Sqrt(A*A*A*A+B*B*B*B))+
           .012*FMath::Sin(.014*X+.006*Y)-.009*FMath::Cos(.018*Y-.007*X);
}

double Canal(double X)
{
    constexpr double Bend[][2]={
        {1010.,-110.},
        {760.,-141.},
        {602.,-113.},
        {419.,-84.},
        {221.,-39.},
        {104.,8.},
        {62.,67.},
        {19.,110.},
        {-81.,164.},
        {-220.,175.},
        {-343.,93.},
        {-401.,34.},
        {-544.,2.},
        {-750.,7.},
        {-1010.,-44.}
    };
    for(int32 I=1;I<int32(UE_ARRAY_COUNT(Bend));++I)
        if(X>=Bend[I][0])
        {
            const double T=FMath::Clamp((X-Bend[I-1][0])/(Bend[I][0]-Bend[I-1][0]),0.,1.);
            return FMath::Lerp(Bend[I-1][1],Bend[I][1],T);
        }
    return -44.;
}

double Camber(const TArray<FVector>& Path,int32 I,int32 ID)
{
    if(ID!=1&&ID!=2) return 0.;
    const FVector P=Path[I],A=Path[FMath::Max(0,I-2)],B=Path[FMath::Min(Path.Num()-1,I+2)];
    const double K=2.*((P-A).GetSafeNormal2D()^(B-P).GetSafeNormal2D()).Z/
                       FMath::Max(1.,FVector::Dist2D(A,B));
    const double Gate=Ramp(565.,285.,P.Y);
    const double Blend=Ramp(0.,9.,FMath::Min(I,Path.Num()-1-I));
    return FMath::Clamp(-K*(ID==1?9.4:5.2),-.087,.087)*Blend*Gate;
}

FValley::FValley(FCity& In):City(In),Data(In.D)
{
    const auto Road=[&](int32 ID,const TArray<FVector>& Control,double Spacing,double Half,ESurface Surface)
    {
        FPass& Lane=Route[ID];
        const bool Loop=ID>0&&ID<4;
        Lane.Path=Ribbon(Control,Loop,Spacing);
        Lane.Material=Surface;
        Lane.Half=Half;
        for(FVector& P:Lane.Path)
        {
            if(!ID)
                P.Z=4.05+16.95*Ramp(1477.,1201.,P.X)-9.*Ramp(1060.,820.,P.X);
            else P.Z=Elevation(P.X,P.Y);
            P.X+=CenterX;
        }
        const int32 End=Lane.Path.Num()-1;
        for(int32 I=0;I<=End;++I)
        {
            const FVector A=Lane.Path[I==0?(Loop?End-1:0):I-1];
            const FVector B=Lane.Path[I==End?(Loop?1:End):I+1];
            Lane.RightEdge.Add(Right(B-A).GetSafeNormal2D()+Up(Camber(Lane.Path,I,ID)));
        }
    };
    Road(0,{
        {1650.,600.,0.},{1550.,600.,0.},{1420.,600.,0.},{1210.,600.,0.},
        {1020.,600.,0.},{820.,600.,0.},{700.,600.,0.},{555.,600.,0.}
    },8.,12,ESurface::Asphalt);
    Road(1,{
        {555.,600.,0.},{465.,600.,0.},{302.,654.,0.},{230.,770.,0.},
        {110.,912.,0.},{-98.,939.,0.},{-264.,906.,0.},{-410.,828.,0.},
        {-450.,717.,0.},{-390.,625.,0.},{-214.,600.,0.},{-111.,562.,0.},
        {-121.,461.,0.},{-262.,395.,0.},{-481.,397.,0.},{-675.,462.,0.},
        {-772.,357.,0.},{-741.,167.,0.},{-655.,57.,0.},{-617.,-101.,0.},
        {-693.,-249.,0.},{-771.,-382.,0.},{-765.,-578.,0.},{-676.,-723.,0.},
        {-568.,-803.,0.},{-439.,-771.,0.},{-412.,-675.,0.},{-529.,-566.,0.},
        {-520.,-441.,0.},{-368.,-424.,0.},{-189.,-591.,0.},{-178.,-809.,0.},
        {-72.,-941.,0.},{109.,-966.,0.},{312.,-899.,0.},{385.,-775.,0.},
        {337.,-666.,0.},{195.,-601.,0.},{124.,-454.,0.},{117.,-253.,0.},
        {240.,-173.,0.},{337.,-264.,0.},{418.,-420.,0.},{563.,-547.,0.},
        {681.,-506.,0.},{756.,-351.,0.},{758.,-242.,0.},{677.,-81.,0.},
        {535.,1.,0.},{500.,119.,0.},{587.,226.,0.},{658.,327.,0.},
        {712.,470.,0.},{703.,552.,0.},{661.,598.,0.}
    },8.,10.3,ESurface::Asphalt);
    Road(2,{
        {175.,564.,0.},{69.,506.,0.},{75.,333.,0.},{191.,235.,0.},
        {352.,234.,0.},{389.,143.,0.},{333.,24.,0.},{194.,18.,0.},
        {105.,-89.,0.},{22.,-289.,0.},{29.,-527.,0.},{1.,-628.,0.},
        {-104.,-607.,0.},{-137.,-447.,0.},{-227.,-356.,0.},{-393.,-303.,0.},
        {-487.,-171.,0.},{-452.,-87.,0.},{-341.,-80.,0.},{-290.,-202.,0.},
        {-166.,-208.,0.},{-115.,-110.,0.},{-158.,-18.,0.},{-206.,72.,0.},
        {-121.,111.,0.},{6.,103.,0.},{39.,182.,0.},{-73.,266.,0.},
        {-243.,246.,0.},{-374.,172.,0.},{-500.,172.,0.},{-512.,263.,0.},
        {-390.,315.,0.},{-216.,315.,0.},{-39.,398.,0.},{-11.,564.,0.},
        {57.,641.,0.},{153.,652.,0.},{253.,617.,0.},{416.,554.,0.},
        {523.,476.,0.},{532.,384.,0.},{459.,320.,0.},{291.,319.,0.},
        {164.,373.,0.},{123.,441.,0.},{153.,494.,0.},{224.,506.,0.},
        {316.,447.,0.},{379.,434.,0.},{407.,472.,0.},{367.,524.,0.},
        {260.,567.,0.}
    },7.,8.8,ESurface::Dirt);
    Road(3,{
        {123.,740.,0.},{8.,740.,0.},{-91.,682.,0.},{-268.,673.,0.},
        {-352.,689.,0.},{-366.,748.,0.},{-301.,776.,0.},{-210.,735.,0.},
        {-145.,752.,0.},{-160.,802.,0.},{-204.,843.,0.},{-182.,881.,0.},
        {-95.,867.,0.},{-58.,817.,0.},{-2.,800.,0.},{57.,863.,0.},
        {117.,848.,0.},{158.,797.,0.}
    },5.,7.2,ESurface::Gravel);
    Road(4,{
        {230.,770.,0.},{195.,749.,0.},{123.,740.,0.},{74.,714.,0.},
        {57.,641.,0.}
    },5.,8.1,ESurface::Gravel);
}

bool FValley::Clear(FVector P,double Radius,int32 Skip) const
{
    if(P.Y>898.-Radius&&FMath::Abs(P.X+4514.)<12.+Radius) return false;
    for(int32 ID=0;ID<Count;++ID)
    {
        if(ID==Skip) continue;
        const double Limit=FMath::Square(Radius+Route[ID].Half+.54);
        for(const FVector& T:Route[ID].Path)
            if(FVector::DistSquared2D(T,P)<Limit) return false;
    }
    return true;
}

FColor FieldColor(double X,double Y,double F)
{
    const int32 I=FMath::FloorToInt((X+940.)/133.),J=FMath::FloorToInt((Y+1140.)/112.);
    const FColor Field[]={RGB(0x89A446),RGB(0xCEB34D),RGB(0x758742),RGB(0xC49147),RGB(0x55763F),RGB(0xB6B14D)};
    const FColor Crop=Field[FMath::Abs(I*31+J*59+I*J*11)%6];
    const FColor Meadow=Mix(RGB(0x50683A),RGB(0x95AE51),F);
    const double Edge=Ramp(.95,.84,Coast(X,Y))*Ramp(64.,110.,FMath::Abs(Y-Canal(X)));
    return Mix(Meadow,Shade(Crop,.87+F*.23),Edge*.93);
}

void Earthworks(FCity& City)
{
    FIslandData& Data=City.D;
    for(int32 J=0;J<=NY;++J)
    {
        const double Y=Y0+Grid*J;
        if(FMath::Abs(Y)>1260.) continue;
        for(int32 I=0;I<=NX;++I)
        {
            const double X=X0+Grid*I-CenterX;
            if(FMath::Abs(X)>1090.) continue;
            const double R=Coast(X,Y);
            if(R>1.11) continue;
            const double Valley=Elevation(X,Y)-.54;
            const double Bank=FMath::Abs(Y-Canal(X));
            // Keep both mouths open at low tide, with a little extra width
            // for a skiff to turn where the millrace bends between orchards.
            const double Wide=6.+8.*Ramp(615.,231.,FMath::Abs(X));
            const double Field=FMath::Lerp(-7.4,Valley,Ramp(18.+Wide,62.,Bank));
            const double Shore=FMath::Min(Field,Field*Ramp(1.,.889,R)-60.*Ramp(1.,1.11,R));
            float& Z=Data.Height[J*(NX+1)+I];
            Z=FMath::Max(Z,float(Shore));
        }
    }

    // Keep the banking and sloping shoulders clear on both sides of
    // each bend. At the river only lower the bank, leaving water below.
    const FValley District(City);
    for(int32 ID=1;ID<Count;++ID)
    {
        const FPass& Lane=District.Route[ID];
        for(int32 K=1;K<Lane.Path.Num();++K)
        {
            const FVector A=Lane.Path[K-1],V=Lane.Path[K]-A;
            const double Inv=1./FMath::Max(.01,V.SizeSquared2D());
            const int32 BX=FMath::RoundToInt((A.X-X0)/Grid),BY=FMath::RoundToInt((A.Y-Y0)/Grid);
            for(int32 J=BY-2;J<=BY+2;++J)
                for(int32 I=BX-2;I<=BX+2;++I)
                {
                    const FVector Q(X0+Grid*I,Y0+Grid*J,0.);
                    const double T=FMath::Clamp(((Q.X-A.X)*V.X+(Q.Y-A.Y)*V.Y)*Inv,0.,1.);
                    const FVector Hit=A+V*T;
                    const double Dist=FVector::Dist2D(Hit,Q);
                    if(Dist>33.) continue;
                    const FVector Edge=FMath::Lerp(Lane.RightEdge[K-1],Lane.RightEdge[K],T);
                    const double Side=(Q.X-Hit.X)*Edge.X+(Q.Y-Hit.Y)*Edge.Y;
                    const double Deck=Hit.Z-.46+Side*Edge.Z;
                    float& Z=Data.Height[J*(NX+1)+I];
                    Z=FMath::Min(Z,float(Deck+.12*FMath::Max(0.,Dist-27.)));
                }
        }
    }
}

void Build(FCity& City)
{
    FValley District(City);
    District.Pave();
    District.Harvest();
    District.CropPlot();
    District.Villages();
    District.Orchard();
}
}
