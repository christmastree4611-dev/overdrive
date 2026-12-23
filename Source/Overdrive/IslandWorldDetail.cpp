#include "IslandWorldDetail.h"
#include "IslandPrivate.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace OD::Aurora::WorldDetail {
// The visible terrain and suspension probes use this same array. Apply the
// sampled relief before any authored cuttings, runway levelling or grading.
void Relief(FCity& City)
{
    TArray<uint8> Field;
    if(!FFileHelper::LoadFileToArray(Field, *(FPaths::ProjectContentDir()/TEXT("Data/RidgeDetail.bin"))) ||
       Field.Num()!=City.D.Height.Num()) {
        UE_LOG(LogTemp,Warning,TEXT("Ridge detail missing or not aligned with terrain grid"));
        return;
    }
    int32 Count=0;
    for(int32 K=0;K<Field.Num();++K) {
        float& H=City.D.Height[K];
        if(H<7.f)continue;
        // Plains and beaches retain the original grade. Blend ravines and
        // outcrops into higher country without displacing the shoreline.
        const double Factor=Ramp(7.,40.,H)*FMath::Min(1.,H*.013);
        H+=float((int(Field[K])-128)*.183*Factor);
        ++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("OD_RELIEF samples=%d changed=%d"),Field.Num(),Count);
}

namespace {
// Keep new foliage off every registered lane, including sections skirting
// the hillside that are built entirely out of the height grid.
struct FCorridors {
    TSet<FIntPoint> Paved;
    static FIntPoint Cell(FVector P) {
        return FIntPoint(FMath::FloorToInt(P.X/10.),FMath::FloorToInt(P.Y/10.));
    }
    explicit FCorridors(const FCity& City) {
        for(int32 I=0;I<City.Map.Roads.Num();++I) {
            const auto& Line=City.Map.Roads[I];
            const int Reach=FMath::CeilToInt((.5*City.Map.RoadWidths[I]+3.)/10.);
            FIntPoint Last(INT32_MIN,0);
            for(int32 J=1;J<Line.Num();++J) {
                if(FMath::Max(Line[J].X,Line[J-1].X)<X0 || FMath::Min(Line[J].X,Line[J-1].X)>X0+NX*Grid)continue;
                const int N=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(Line[J],Line[J-1])/7.));
                for(int K=0;K<=N;++K) {
                    const FIntPoint Axis=Cell(FMath::Lerp(Line[J-1],Line[J],double(K)/N));
                    if(Axis==Last)continue;
                    Last=Axis;
                    for(int A=-Reach;A<=Reach;++A)for(int B=-Reach;B<=Reach;++B)
                        Paved.Add(Axis+FIntPoint(A,B));
                }
            }
        }
    }
    bool Clear(const FIslandData& D,FVector P) const {
        if(Paved.Contains(Cell(P)))return false;
        if(const auto* Lot=D.Index.Find(Bucket(P.X,P.Y))) {
            for(auto I:Lot->Faces)if(D.Surfaces[I].Contains(P))return false;
            for(auto I:Lot->Barriers) {
                const auto& Wall=D.Walls[I];
                const auto Delta=P-Wall.C;
                if(FMath::Abs(Delta|Wall.X)<Wall.Half.X+3.&&FMath::Abs(Delta|Right(Wall.X))<Wall.Half.Y+3.)return false;
            }
        }
        return true;
    }
};

void Ridge(FCity& City,FVector P,FVector N,double Height,bool Arid)
{
    // The hard mineral beds follow the local contour rather than X/Y.
    const auto Face=N.GetSafeNormal2D(),Along=Right(Face);
    const FColor Rock=Arid?RGB(0xB27750):RGB(0x73756D);
    const FColor Cap=P.Z>195.&&P.Y< -2450.?RGB(0xE3ECF1):Arid?RGB(0xD1A16B):RGB(0x839458);
    const auto Base=P-Face*Height*.36-Up(Height*.75);
    const auto B=Base+Along*Height*.87,C=Base-Along*Height*.75;
    const auto Crown=P-Face*Height*.22+Up(Height*.38);
    const auto U=Crown+Along*Height*.45,V=Crown-Along*Height*.63;
    const auto Mid=P+Face*.26*Height;
    City.Tri(C,B,Mid,Shade(Rock,.73));City.Tri(Mid,V,C,Shade(Rock,.84));
    City.Tri(Mid,U,V,Rock);City.Tri(Mid,B,U,Shade(Rock,1.1));
    const auto Rear=Crown-Face*Height-Up(.22*Height);
    City.Tri(Rear,V,U,Cap);City.Tri(Rear,U,B,Rock);City.Tri(Rear,C,V,Rock);
}

void Tuft(FCity& City,FVector P,double H,FColor Hue,double Angle)
{
    for(int I=0;I<7;++I) {
        const auto Out=Az(Angle+I*2.4),Side=Right(Out);
        const auto Base=P+Out*(H*.16)-Up(.14);
        const auto Knee=Base+Out*(H*.29)+Up(H*.53);
        const auto Tip=Knee+Out*(H*.39)+Up(H*(I%3==0?.58:.23));
        const auto Leaf=Shade(Hue,.73+I*.055);
        const auto Left=Base-Side*(H*.21),RightEdge=Base+Side*(H*.21);
        const auto BendL=Knee-Side*(H*.15),BendR=Knee+Side*(H*.15);
        City.Tri(Left,BendL,BendR,Leaf);
        City.Tri(Left,BendR,RightEdge,Leaf);
        City.Tri(BendL,Tip,BendR,Shade(Leaf,1.15));
    }
}

void Dapple(FCity& City,const FCorridors& Routes)
{
    FRandomStream Random(105313);
    int Bluffs=0,Scrub=0;
    for(int I=0;I<35000;++I) {
        FVector P(Random.FRandRange(-5260,7650),Random.FRandRange(-4100,4110),0.);
        FVector N;
        P.Z=City.D.Bed(P.X,P.Y,&N);
        if(P.Z<1.36||!Routes.Clear(City.D,P))continue;
        if(P.Z<6.&&P.Z>3.3&&FMath::Abs(P.X)<3200.&&P.Y<800.)continue;
        const bool Arid=(P.X>815.&&P.X<3300.&&P.Y>700.&&P.Y<2230.)||
            (P.X>3650.&&P.Y< -1020.)||(P.X> -2900.&&P.X< -1500.&&P.Y< -2400.);
        if(N.Z<.84&&P.Z>8.) {
            TGuardValue<int32> Detail(City.Detail,1);
            Ridge(City,P,N,Random.FRandRange(4.f,12.f),Arid);
            ++Bluffs;
            continue;
        }
        if(P.Z>167.&&P.Y< -2410.)continue;
        const double Patch=FMath::Cos(P.Y*.029-P.X*.022)+FMath::Cos(P.X*.014+P.Y*.04);
        if(Patch<-.25)continue;
        TGuardValue<int32> Detail(City.Detail,2);
        const bool Reed=P.Z<3.29;
        const FColor Hue=Arid?RGB(0xAF9856):Reed?RGB(0x8E934B):P.Y< -2250.?RGB(0x346050):
            Mix(RGB(0x52692F),RGB(0x8FA351),.45+.3*Patch);
        const double Radius=Random.FRandRange(.6f,1.4f);
        for(int J=0;J<4;++J) {
            auto Foot=P+Az(J*2.4+Patch)*(J*Radius);
            Foot.Z=City.D.Bed(Foot.X,Foot.Y);
            Tuft(City,Foot,Radius*(Reed?1.6:1.)*(1.-.105*J),Hue,J*.32+Patch);
        }
        ++Scrub;
    }
    UE_LOG(LogTemp,Display,TEXT("OD_WILDS bluffs=%d thickets=%d"),Bluffs,Scrub);
}

void StreetNames(FCity& City)
{
    // Names at signalised intersections match the overhead signs in IslandSign.
    static const TCHAR* Cross[]={TEXT("HARBOR"),TEXT("SUNSET"),TEXT("MESA"),TEXT("CIVIC ST"),TEXT("GROVE"),TEXT("GARDEN"),TEXT("PIER")};
    static const TCHAR* Main[]={TEXT("COVE"),TEXT("WEST ST"),TEXT("AVIATION"),TEXT("QUAY ST"),TEXT("PORT AV"),TEXT("PALMS AV"),TEXT("VISTA ST"),TEXT("NEON ST"),TEXT("DEPOT")};
    TGuardValue<int32> Detail(City.Detail,1);
    for(int I=0;I<9;++I)for(int J=0;J<7;++J) {
        const int Side=(I+J)%2?1:-1;
        for(int S:{-1,1}) {
            if((I==0&&S<0)||(I==8&&S>0)||(J==0&&S*Side<0)||(J==6&&S*Side>0))continue;
            const FVector Base(-800.+I*200.+S*14.8,-600.+200.*J+S*Side*14.8,4.08);
            const FVector Forward(S,0,0),Across(0.,Side*S,0.);
            City.Pole(Base-Up(.2),Base+Up(4.15),.078,.062,RGB(0x65777C),6,EMat::Metal);
            for(int K=0;K<2;++K) {
                const auto Face=K?Forward:Across;
                const auto Word=K?Main[I]:Cross[J];
                const auto Label=Base+Up(K?3.78:3.18);
                City.Box(Label,FVector(3.2,.12,.56),RGB(0x166150),EMat::Matte,Right(Face),true);
                for(double Dir:{-1.,1.})City.Text(Label+Face*(Dir*.073),Face*Dir,Word,.32,RGB(0xF2F6E9));
                City.Box(Label+Up(.25),FVector(3.2,.128,.026),RGB(0xC9DCC2),EMat::Lamp,Right(Face));
            }
        }
    }
}

void PromenadeLights(FCity& City)
{
    TGuardValue<int32> Detail(City.Detail,1);
    const FColor Iron=RGB(0x283740),Pearl=RGB(0xFFE1A0);
    for(int Row:{-400,400})for(int Block:{-500,-300,100,300,500}) {
        const auto Hue=Row<0?RGB(0xFF6854):RGB(0x5ACED0);
        for(int Cross:{-49,0,49}) {
            const FVector C(Block+Cross,Row,4.13);
            for(int Side:{-1,1}) {
                const auto Base=C+FVector(0.,Side*13.37,0.);
                City.Pole(Base,Base+Up(9.48),.073,.05,Iron,5);
                City.Box(Base+Up(9.56),FVector(.18,.18,.24),Hue,EMat::Lamp);
            }
            FVector Prev=FVector::ZeroVector;
            for(int J=0;J<=24;++J) {
                double K=J/12.-1.;
                const FVector P=C+FVector(0.,K*13.37,7.75+1.65*K*K);
                if(J)City.Pole(Prev,P,.024,.024,Iron,3);
                if(J>0&&J<24) {
                    City.Pole(P,P-Up(.15),.032,.044,Iron,3);
                    City.Pole(P-Up(.15),P-Up(.45),.085,.138,J%3?Pearl:Hue,5,EMat::Lamp);
                }
                Prev=P;
            }
            City.D.StreetLight(C+Up(7.38),Pearl,980.f,14.f);
        }
    }
}

void Reflectors(FCity& City)
{
    TGuardValue<int32> Detail(City.Detail,1);
    const auto White=RGB(0xE8E6D9),Iron=RGB(0x35414A);
    for(const auto& Route:City.Scenic) {
        if(Route.Style==5)continue;
        double Since=0.;
        for(int I=1;I<Route.Points.Num();++I) {
            const auto P=Route.Points[I],Delta=P-Route.Points[I-1];
            Since+=Delta.Size();
            if(Since<36.)continue;
            Since=0.;
            const auto Axis=Delta.GetSafeNormal2D();
            if(Axis.IsNearlyZero())continue;
            for(int S:{-1,1}) {
                FVector Base=P+Right(Axis)*(S*(Route.Width*.5+1.27));
                Base.Z=City.D.Bed(Base.X,Base.Y);
                if(FMath::Abs(Base.Z-P.Z)>.86)continue;
                City.Box(Base+Up(.25),FVector(.13,.18,1.68),White,EMat::Matte,Axis);
                City.Box(Base+Up(.85),FVector(.15,.2,.32),Iron,EMat::Matte,Axis);
                City.Box(Base+Up(.85),FVector(.167,.14,.16),S>0?RGB(0xFFE5A1):RGB(0xFF6140),EMat::Lamp,Axis);
            }
        }
    }
}
}

void Build(FCity& City)
{
    if(!City.Owner)return;
    const FCorridors Routes(City);
    Dapple(City,Routes);
    StreetNames(City);
    PromenadeLights(City);
    Reflectors(City);
}
}
