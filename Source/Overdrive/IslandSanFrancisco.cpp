#include "IslandSanFrancisco.h"
#include "IslandSFArt.h"
#include "IslandSurvey.h"

namespace OD::Aurora::SF
{
namespace
{
constexpr int West=8600,East=12600,North=-1000,South=1800,Pitch=200;
constexpr int Cols=20,Rows=14;
constexpr double Curb=10.,Walk=14.,Rise=.12;

struct FContours
{
    double H[Cols+1][Rows+1];
    FContours()
    {
        for(int I=0;I<=Cols;++I)
            for(int J=0;J<=Rows;++J) {
                const double X=West+Pitch*I,Y=North+Pitch*J;
                const auto Dome=[&](double CX,double CY,double SX,double SY){
                    return FMath::Exp(-FMath::Square((X-CX)/SX)-FMath::Square((Y-CY)/SY));
                };
                const double Twin=150.*Dome(10350,1110,755,702);
                const double Nob=75.*Dome(11320,70,570,470);
                const double Russian=67.*Dome(11380,-538,590,416);
                const double Telegraph=38.*Dome(11950,-504,232,320);
                const double Presidio=70.*Dome(9260,-522,640,535);
                const double Fort=31.*Dome(10170,-268,470,310);
                const double Crest=Twin+Nob+Russian+Telegraph+Presidio+Fort;
                const double Shore=double(FMath::Min(FMath::Min(I,Cols-I),FMath::Min(J,Rows-J)));
                // Blend sampled Bay Area heights with the condensed layout, then cap street grades.
                const double SurveyZ=Survey::Contour(I,J);
                const double Adjusted=FMath::Lerp(Crest,SurveyZ*.78,.78);
                H[I][J]=6.+FMath::Min(Adjusted,Shore*36.);
            }
        // The serpentine section loses 54 metres between Russian Hill and
        // the saddle below Telegraph Hill, independently of the avenues.
        H[14][2]=78.;
        H[15][2]=51.;
        H[16][2]=24.;
        // Limit individual streets, leaving the crossroads and their
        // crosswalks level even at the crown of Russian Hill.
        for(int Pass=0;Pass<7;++Pass)
            for(int I=1;I<Cols;++I)for(int J=1;J<Rows;++J)
                H[I][J]=FMath::Min(H[I][J],36.+FMath::Min(FMath::Min(H[I-1][J],H[I+1][J]),FMath::Min(H[I][J-1],H[I][J+1])));
    }
};

double Profile(double T)
{
    // Constant grade with parabolic easements off both level crossings.
    const double X=FMath::Clamp(T-14.,0.,172.);
    if(X<34.)return X*X/(68.*138.);
    if(X>138.)return 1.-FMath::Square(172.-X)/(68.*138.);
    return (X-17.)/138.;
}

double Bend(double X)
{
    if(X<=11414.||X>=11786.)return 0.;
    const double T=FMath::Fmod(X-11400.,200.);
    if(T<14.||T>186.)return 0.;
    const double U=(T-14.)/172.;
    return 13.5*FMath::Sin(U*UE_DOUBLE_TWO_PI*2.)*Ramp(0.,.14,U)*Ramp(1.,.86,U);
}
FVector Ground(double X,double Y) { return FVector(X,Y,Level(X,Y)); }
bool ParkGap(int X) { return X>=8800&&X<10200&&(X-8800)%400==0; }
}

double Level(double X,double Y)
{
    static const FContours Contours;
    X=FMath::Clamp(X-double(West),0.,double(East-West));
    const double D=FMath::Abs(Y+600.);
    if(D>14.&&D<186.) {
        // Ease gently off the extra-wide level crossing at Lombard Street.
        const double Stretched=14.+172.*FMath::Clamp((D-30.)/156.,0.,1.);
        Y=-600.+FMath::Sign(Y+600.)*Stretched;
    }
    Y=FMath::Clamp(Y-double(North),0.,double(South-North));
    int I=FMath::Min(Cols-1,int(X/Pitch)),J=FMath::Min(Rows-1,int(Y/Pitch));
    const auto& H=Contours.H;
    const double U=Profile(X-I*Pitch),V=Profile(Y-J*Pitch);
    return FMath::Lerp(FMath::Lerp(H[I][J],H[I+1][J],U),FMath::Lerp(H[I][J+1],H[I+1][J+1],U),V);
}

double Bed(double X,double Y,FVector* Normal)
{
    if(Normal)*Normal=FVector::UpVector;
    if(X>=West-30.&&X<=East+30.&&Y>=North-30.&&Y<=South+30.) {
        if(Normal) *Normal=FVector(Level(X-1.,Y)-Level(X+1.,Y),Level(X,Y-1.)-Level(X,Y+1.),2.).GetSafeNormal();
        return Level(X,Y)-2.3;
    }
    return -60.;
}

const TCHAR* District(double X,double Y)
{
    if(X<8570.) {
        if(X>8320.&&Y>=-1030.&&Y<=1830.&&FMath::Abs(Y-1000.)>36.)return TEXT("Ocean Beach");
        return Y>900.&&Y<1600.?TEXT("Pacific Viaduct"):TEXT("Aurora Strait");
    }
    if(X>12630.&&FMath::Abs(Y-800.)<250.)return X<14100.?TEXT("Bay Bridge"):TEXT("Yerba Buena");
    if(Y< -1030.&&FMath::Abs(X-9400.)<820.)return Y< -3250.?TEXT("Marin Headlands"):TEXT("Golden Gate Bridge");
    if(FMath::Abs(X-11500.)<260.&&FMath::Abs(Y+2150.)<220.)return TEXT("Alcatraz");
    if(X>12630.||Y< -1030.||Y>1830.)return TEXT("San Francisco Bay");
    if(X<8960.)return TEXT("Ocean Beach");
    if(Y>=196.&&Y<=606.&&X<=10200.)return TEXT("Golden Gate Park");
    if(X<10060.&&Y< -230.)return TEXT("Presidio");
    if(Y< -770.&&X>10900.)return TEXT("Fisherman's Wharf");
    if(X>=12440.)return TEXT("Embarcadero");
    if(X<10200.)return Y<200.?TEXT("Richmond"):TEXT("Sunset District");
    if(X<10980.)return Y< -300.?TEXT("Marina District"):Y>810.?TEXT("Twin Peaks"):TEXT("Alamo Square");
    if(Y< -350.)return X<11750.?TEXT("Russian Hill"):TEXT("Telegraph Hill");
    if(Y<220.)return X<11500.?TEXT("Nob Hill"):X<11960.?TEXT("Chinatown"):TEXT("Financial District");
    return Y<935.?TEXT("SoMa"):TEXT("Mission District");
}

void Register(FCity& City,const FLine& Path,float Width)
{
    City.Map.Roads.Add(Path);
    City.Map.RoadWidths.Add(Width);
}

void Sign(FCity& City,FVector P,FVector Front,const TCHAR* Name)
{
    if(!City.Owner)return;
    for(double S:{-1.,1.}) {
        const auto Foot=P+Right(Front)*10.7*S;
        City.Pole(Foot-Up(.15),Foot+Up(7.9),.16,.12,RGB(0x435460),6,EMat::Metal);
    }
    City.Pole(P-Right(Front)*10.7+Up(7.6),P+Right(Front)*10.7+Up(7.6),.19,.19,RGB(0x8C9EA2),5);
    City.Board(P+Up(7.6)+Front*.29,Front,12.4,2.16,Name,RGB(0x105C50),RGB(0xFFF5DC));
}

void StreetLamp(FCity& City,FVector Base,FVector Out,FColor Hue)
{
    if(!City.Owner)return;
    const auto Steel=RGB(0x364547);
    const FVector Arm=Base+Up(8.8)+Out*2.8;
    City.Pole(Base,Base+Up(8.),.145,.078,Steel,5);
    City.Pole(Base+Up(7.96),Arm,.073,.062,Steel,4);
    City.Box(Arm,FVector(1.36,.43,.18),Steel,EMat::Metal,Out);
    City.Box(Arm-Up(.13),FVector(1.18,.32,.113),Hue,EMat::Lamp,Out,true);
    City.D.StreetLight(Arm-Up(.23),Hue,2050.f,18.f);
}

namespace
{
void OceanBeach(FCity& City)
{
    // The sand shelf follows the promenade, widening into low dunes at
    // the park. Leave a trough beneath the western viaduct.
    auto Sample=[](double Y,int I) {
        const double T=I/12.;
        const double Margin=Ramp(1430.,1150.,FMath::Abs(Y-400.));
        const double Inlet=Ramp(16.,125.,FMath::Abs(Y-1000.));
        const double Width=174.+49.*FMath::Cos(.006*Y)+21.*FMath::Sin(.029*Y);
        const double Crest=3.9*Ramp(0.,.21,T)*Ramp(.57,.26,T)*(.64+.36*FMath::Cos(Y*.079));
        const double Z=6.-9.*T+Crest;
        return FVector(West-30.-Width*T,Y,FMath::Lerp(-4.,Z,Margin*Inlet));
    };
    for(int Y=North-30;Y<South+30;Y+=20)for(int K=0;K<12;++K) {
        const FVector A=Sample(Y,K),B=Sample(Y+20,K),C=Sample(Y+20,K+1),D=Sample(Y,K+1);
        City.D.Floor(A,B,C,D,ESurface::Sand);
        const double Sea=Ramp(.4,2.5,A.Z);
        const auto Tint=Mix(RGB(0xA38B6D),RGB(0xE5C68B),Sea);
        City.Quad(A,B,C,D,Mix(Tint,RGB(0x918D52),Ramp(5.,7.,A.Z)));
    }
}

void BaseBlocks(FCity& City)
{
    // These inset meshes never span a carriageway. Their extra vertices
    // near the corners follow the eased vertical curves on steep blocks.
    constexpr double Samples[]={10,14,31,48,100,152,169,186,190};
    for(int I=0;I<Cols;++I)for(int J=0;J<Rows;++J) {
        const int X=West+Pitch*I,Y=North+Pitch*J;
        const bool Park=X<10200&&Y>=200&&Y<600;
        const bool Curve=(X==11400||X==11600)&&(Y==-800||Y==-600);
        const FColor Tint=Park?RGB(0x66894A):Curve?RGB(0x4B7440):RGB(0xABA49B);
        auto Point=[&](double U,double V){
            const double A=X+U,B=Y+V;
            return Ground(A,B)+Up(Curve&&FMath::Abs(B+600.)<48.?-2.:Rise);
        };
        for(int K=1;K<9;++K)for(int L=1;L<9;++L) {
            const FVector A=Point(Samples[K-1],Samples[L-1]),B=Point(Samples[K],Samples[L-1]);
            const FVector C=Point(Samples[K],Samples[L]),D=Point(Samples[K-1],Samples[L]);
            City.D.Floor(A,B,C,D,(Park||Curve)?ESurface::Grass:ESurface::Asphalt);
            City.Quad(A,B,C,D,Tint);
        }
    }
    // Extend the promenade right to the waterline and close the edge.
    for(int I=0;I<4;++I) {
        const bool Wide=I%2==0;
        const FVector Out=Az((I-1)*UE_DOUBLE_HALF_PI);
        const FVector F=Right(Out);
        const double R=Wide?2000.:1400.;
        const FVector Centre=FVector(10600.,400.,6.)+Out*(Wide?1400.:2000.);
        for(double T=-R-30.;T<R+10.;T+=20.) {
            const auto A=Centre+F*T+Out*10.,B=A+F*20.,P=A+Out*20.,Q=B+Out*20.;
            const bool Exit=(I==0&&FMath::Abs(P.X+F.X*10.-9400.)<20.)||(I==1&&FMath::Abs(P.Y+F.Y*10.-800.)<20.)
                ||(I==3&&FMath::Abs(P.Y+F.Y*10.-1000.)<20.);
            if(Exit||(I==2&&(FMath::Abs(P.X+F.X*10.-10200.)<20.||FMath::Abs(P.X+F.X*10.-11600.)<20.)))continue;
            City.D.Floor(P,Q,B,A);
            City.Quad(P,Q,B,A,RGB(0xBEB8A9));
            City.Quad(P-Up(9.),Q-Up(9.),Q,P,RGB(0x665954));
            City.D.Wall((P+Q)*.5-Up(3.7),FVector(20.,1.,7.34),F,false);
            City.Pole(P-Up(3.),P+Up(.6),.31,.28,RGB(0x413F3A),6);
            if(T< -R-10.)City.Quad(A-Up(9.),P-Up(9.),P,A,RGB(0x665954));
        }
    }
    OceanBeach(City);
}

void Cross(FCity& City,int X,int Y)
{
    const FVector P=Ground(X,Y),A=P-FVector(10.,10.,0.),B=P+FVector(10.,-10.,0.),C=P+FVector(10.,10.,0.),D=P+FVector(-10.,10.,0.);
    City.D.Floor(A,B,C,D);
    City.Quad(A,B,C,D,RGB(0x555256),EMat::Road);
    City.RoadMask(A,1.,1.,1.);
    if(!City.Owner)return;
    TGuardValue<int32> Near(City.Detail,1);
    const auto White=RGB(0xEEEEE7);
    for(int I=0;I<4;++I){
        const FVector F=Az(I*UE_DOUBLE_HALF_PI),R=Right(F);
        const FVector Q=P+F*11.+Up(.036);
        if((X==West&&I==2)||(X==East&&I==0)||(Y==North&&I==3)||(Y==South&&I==1))continue;
        for(int J=-6;J<=6;++J) {
            const auto Start=Q+R*(J*1.37);
            City.RoadLine(Start-F*.85,Start+F*.85,.68,White);
        }
        City.RoadLine(Q+F*1.65-R*9.6,Q+F*1.65-R*.25,.38,White);
    }
}

void Street(FCity& City,int X,int Y,bool Eastbound)
{
    const bool Turns=Eastbound&&Y==-600&&(X==11400||X==11600);
    const bool Cable=!Eastbound&&X==11400;
    const int Count=Turns?90:18;
    const FVector F=Eastbound?FVector::ForwardVector:FVector::RightVector;
    auto Centre=[&](double T) {
        const double A=X+F.X*T;
        return Ground(A,Y+F.Y*T+(Turns?Bend(A):0.));
    };
    auto Side=[&](double T){return Turns?Right(Centre(T+.25)-Centre(T-.25)).GetSafeNormal():Right(F);};
    const auto White=RGB(0xF4EEDF),Gold=RGB(0xFFBD2C);
    const auto Lift=Up(.036);
    for(int I=0;I<Count;++I) {
        const double T=180.*I/Count+10.,U=T+180./Count;
        const FVector A=Centre(T),B=Centre(U),R=Side(T),W=Side(U);
        const double L0=Turns?FMath::Lerp(Curb,7.6,Ramp(10.,30.,T)*Ramp(190.,170.,T)):Curb;
        const double L1=Turns?FMath::Lerp(Curb,7.6,Ramp(10.,30.,U)*Ramp(190.,170.,U)):Curb;
        const auto L=A-R*L0,Q=B-W*L1,M=B+W*L1,N=A+R*L0;
        City.D.BankedFloor(L,Q,M,N);
        City.Quad(L,Q,M,N,Turns?RGB(0x9A5440):RGB(0x504F54),EMat::Road);
        City.RoadMask(L,1.6,1.,1.);
        if(!City.Owner&&!Turns)continue;
        for(double S:{-1.,1.}) {
            const auto V=R*S,Z=W*S;
            const auto G=A+V*L0,H=B+Z*L1;
            if(Turns) {
                const auto E=FVector(T+X,Y+S*41.,Level(T+X,Y)-1.);
                const auto J=FVector(U+X,Y+S*41.,Level(U+X,Y)-1.);
                if(S>0.)City.Quad(G,H,J,E,RGB(0x517041));
                else City.Quad(H,G,E,J,RGB(0x517041));
                City.D.Floor(G,H,J,E,ESurface::Grass);
                if(T>=18.&&T<182.) {
                    const auto Along=(H-G).GetSafeNormal2D();
                    const auto C=(G+H)*.5+V*.54;
                    const auto Size=FVector((H-G).Size()+.17,1.,.87);
                    City.Solid(C+Up(.22),Size,RGB(0x915338),EMat::Masonry,Along,false);
                    if(City.Owner&&I%3==0) {
                        City.Box(C+Up(.87),FVector(2.32,1.25,.87),RGB(0x3B672D),EMat::Matte,Along);
                        for(double Offset:{-.64,.64})
                            City.Box(C+Along*Offset+Up(1.34),FVector(.52,.55,.38),I%2?RGB(0xF7769C):RGB(0xD63259));
                    }
                }
            } else {
                TGuardValue<bool> Pavement(City.bPaving,true);
                City.Quad(G,H,H+Up(Rise),G+Up(Rise),RGB(0xABA8A1));
                if(S>0.)City.Quad(G+Up(.125),H+Up(.125),H+Z*4.+Up(.125),G+V*4.+Up(.125),RGB(0xCDC8C1));
                else City.Quad(H+Up(.125),G+Up(.125),G+V*4.+Up(.125),H+Z*4.+Up(.125),RGB(0xCDC8C1));
            }
            if(I==0||I==Count-1)continue;
            TGuardValue<int32> Near(City.Detail,1);
            City.RoadLine(A+V*.145+Lift,B+Z*.145+Lift,.128,Gold);
            City.RoadLine(G-V*.69+Lift,H-Z*.69+Lift,.18,White);
            if(!Turns) {
                const auto D=A+V*4.55+Lift;
                City.RoadLine(D,D+(B-A)*.39,.145,White);
                if(Cable)for(double Rail:{1.6,2.97}) {
                    City.RoadLine(A+V*Rail+Lift,B+Z*Rail+Lift,.24,RGB(0x252629));
                    City.RoadLine(A+V*Rail+Up(.064),B+Z*Rail+Up(.064),.11,RGB(0xB2B9B9));
                }
            }
        }
    }
    if(!City.Owner||Turns)return;
    TGuardValue<int32> Near(City.Detail,1);
    for(double S:{-1.,1.}) {
        const auto R=Right(F)*S;
        StreetLamp(City,Centre(100.+S*45.)+R*11.05,-R,RGB(0xFFE8BB));
    }
}

FLine Row(int Y,int First=West,int Last=East)
{
    FLine Result;
    for(double X=First;X<=Last;X+=Y==-600?2.5:5.)
        Result.Add(Ground(X,Y+(Y==-600?Bend(X):0.)));
    return Result;
}
FLine Column(int X,int First=North,int Last=South)
{
    FLine Result;
    for(int Y=First;Y<=Last;Y+=5)Result.Add(Ground(X,Y));
    return Result;
}

FLine Circuit(const TArray<FVector2D>& Points)
{
    FLine Result;
    auto Place=[&](FVector2D A){ Result.Add(Ground(A.X,A.Y)); };
    auto Along=[&](FVector2D A,FVector2D B){
        const int N=FMath::CeilToInt((B-A).Size()/5.);
        for(int I=0;I<N;++I)Place(FMath::Lerp(A,B,double(I)/N));
    };
    auto Previous=Points[0];
    for(int I=1;I<Points.Num();++I){
        const auto P=Points[I];
        const auto Approach=P+(Points[I-1]-P).GetSafeNormal()*20.;
        const auto Exit=P+(Points[(I+1)%Points.Num()]-P).GetSafeNormal()*20.;
        Along(Previous,Approach);
        for(int J=0;J<10;++J){
            const double U=.1*J;
            Place(FMath::Lerp(FMath::Lerp(Approach,P,U),FMath::Lerp(P,Exit,U),U));
        }
        Previous=Exit;
    }
    Along(Previous,Points[0]);
    Place(Points[0]);
    return Result;
}
}

void Build(FCity& City)
{
    BaseBlocks(City);
    for(int X=West;X<=East;X+=Pitch)for(int Y=North;Y<=South;Y+=Pitch){
        Cross(City,X,Y);
        if(X<East) Street(City,X,Y,true);
        if(Y<South) {
            if(!ParkGap(X)||Y<200||Y>=600) Street(City,X,Y,false);
            else {
                for(int K=10;K<190;K+=10){
                    const FVector A=Ground(X-10,Y+K)+Up(.11),B=Ground(X+10,Y+K)+Up(.11);
                    const FVector C=Ground(X+10,Y+K+10)+Up(.11),D=Ground(X-10,Y+K+10)+Up(.11);
                    City.D.Floor(A,B,C,D,ESurface::Grass);
                    City.Quad(A,B,C,D,RGB(0x66894A));
                }
            }
        }
    }
    Register(City,GoldenGate(City),20.f);
    Register(City,Row(-600,10800,12400),15.f);
    Register(City,Circuit({{11200,-1000},{12600,-1000},{12600,1400},{11400,1400},
        {11400,800},{10200,800},{10200,-1000}}),19.f);
    Register(City,Circuit({{11000,200},{11400,200},{11400,-800},{12000,-800},{12000,0},
        {12400,0},{12400,600},{10800,600},{10800,200}}),19.f);
    Register(City,EastBay(City),20.f);
    Register(City,Marin(City),18.f);
    Register(City,PacificLink(City),18.f);
    Register(City,Circuit({{9200,600},{10400,600},{10400,1600},{11200,1600},
        {11200,1000},{11800,1000},{11800,1800},{8800,1800},{8800,600}}),19.f);
    Register(City,Circuit({{10600,-1000},{12600,-1000},{12600,800},{11400,800},{11400,0},
        {10800,0},{10800,1200},{12000,1200},{12000,1800},{8600,1800},
        {8600,200},{10000,200},{10000,-400},{9200,-400},{9200,-1000}}),19.f);
    for(int Y=North;Y<=South;Y+=Pitch)Register(City,Row(Y),Y==-600?15.f:20.f);
    for(int X=West;X<=East;X+=Pitch)Register(City,Column(X,North,ParkGap(X)?200:South),20.f);
    for(int X=West;X<=East;X+=Pitch)if(ParkGap(X))Register(City,Column(X,600,South),20.f);
    Sign(City,Ground(9400,-315),FVector::RightVector,TEXT("GOLDEN GATE"));
    Sign(City,Ground(11330,-600),-FVector::ForwardVector,TEXT("LOMBARD ST"));
    Sign(City,Ground(12475,800),-FVector::ForwardVector,TEXT("BAY BRIDGE"));
    Sign(City,Ground(12600,-315),-FVector::RightVector,TEXT("EMBARCADERO"));
    Sign(City,Ground(11400,-125),FVector::RightVector,TEXT("RUSSIAN HILL"));
    BuildArt(City);
}
}
