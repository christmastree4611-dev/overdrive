#include "IslandLondon.h"
#include "IslandVale.h"

namespace OD::Aurora::London {
namespace {
#include "IslandLondonData.inl"
constexpr double West=-11150.,East=-6275.,North=-2250.,South=2250.,Step=37.5;
static_assert(UE_ARRAY_COUNT(Heights)==131*121 && UE_ARRAY_COUNT(Sizes)==154);
bool Tide(double X,double Y) {
    if(X<West||X>=East||Y<North||Y>=South)return true;
    int I=int((X-West)*4./Step),J=int((Y-North)*4./Step);
    return (TideBits[J*65+(I>>3)]&(1<<(I&7)))!=0;
}
}
double Level(double X,double Y) {
    const double A=FMath::Clamp((X-West)/Step,0.,130.),B=FMath::Clamp((Y-North)/Step,0.,120.);
    const int I=FMath::Min(129,int(A)),J=FMath::Min(119,int(B)),K=J*131+I;
    const double U=A-I,V=B-J;
    return .1*((1.-V)*((1.-U)*Heights[K]+U*Heights[K+1])+V*((1.-U)*Heights[K+131]+U*Heights[K+132]));
}
double Bed(double X,double Y,FVector* N) {
    if(Tide(X,Y)) {if(N)*N=FVector::UpVector;return -32.;}
    if(N)*N=FVector(Level(X-1,Y)-Level(X+1,Y),Level(X,Y-1)-Level(X,Y+1),2.).GetSafeNormal();
    return Level(X,Y)-.39;
}
const TCHAR* District(double X,double Y) {
    if(X>East)return TEXT("Albion Crossing");
    if(X<West||FMath::Abs(Y)>2250)return TEXT("English Channel");
    if(FMath::Abs(X+7270)<92&&Y>25&&Y<339)return TEXT("Tower Bridge");
    if(FMath::Abs(Y-626)<80&&X>-9830&&X<-9520)return TEXT("Westminster Bridge");
    if(Tide(X,Y))return TEXT("River Thames");
    if(X<-9600)return Y<0?TEXT("West End, London"):TEXT("Westminster");
    if(Y>430)return TEXT("South Bank");
    return X>-7500?TEXT("Tower Hamlets"):X<-8730?TEXT("The Strand"):TEXT("City of London");
}
namespace {
FVector At(double X,double Y,double H=0.) { return FVector(X,Y,Level(X,Y)+H); }
void Ground(FCity& C) {
    auto Patch=[&](double X,double Y,double S){
        if(Tide(X+S*.5,Y+S*.5))return;
        FVector A=At(X,Y,-.35),B=At(X+S,Y,-.35),D=At(X,Y+S,-.35),F=At(X+S,Y+S,-.35);
        const bool Park=(X<-10600&&Y>20&&Y<483)||(X< -10040&&X> -10670&&Y>245&&Y<650);
        C.D.Floor(A,B,F,D,Park?ESurface::Grass:ESurface::Asphalt);
        C.Quad(A,B,F,D,Park?RGB(0x63884B):RGB(0xAAABA7));
        auto Bank=[&](FVector P,FVector Q,FVector Out){
            const FVector Mid=(P+Q)*.5+Out;
            if(Tide(Mid.X,Mid.Y))C.Quad(P,Q,Q-Up(46),P-Up(46),RGB(0x75685E),EMat::Masonry);
        };
        Bank(A,B,FVector(0,-1,0));Bank(B,F,FVector(1,0,0));Bank(F,D,FVector(0,1,0));Bank(D,A,FVector(-1,0,0));
    };
    for(int I=0;I<130;++I)for(int J=0;J<120;++J) {
        double X=West+I*Step,Y=North+J*Step;
        bool River=false;
        for(int K=0;K<4;++K)River|=(TideBits[(J*4+K)*65+I/2]&(I%2?240:15))!=0;
        if(!River)Patch(X,Y,Step);
        else for(int U=0;U<4;++U)for(int V=0;V<4;++V)Patch(X+U*Step*.25,Y+V*Step*.25,Step*.25);
    }
    if(!C.Owner)return;
    for(int I=0;I<int(UE_ARRAY_COUNT(Banks));I+=4){
        const auto A=At(.1*Banks[I],.1*Banks[I+1]),B=At(.1*Banks[I+2],.1*Banks[I+3]);
        if(FVector::Dist(A,B)<400.)C.Quad(A,B,B-Up(14),A-Up(14),RGB(0x746253),EMat::Masonry);
    }
}
using FPath=TArray<FVector>;
FPath RoundPath(const FPath& Source,bool Loop) {
    FPath Out;
    auto Push=[&](FVector B){
        if(Out.Num()){
            const FVector A=Out.Last();
            const int N=FMath::CeilToInt(FVector::Dist2D(A,B)/8.);
            if(FVector::Dist2D(A,B)<.25)return;
            for(int J=1;J<N;++J)Out.Add(FMath::Lerp(A,B,double(J)/N));
        }
        Out.Add(B);
    };
    const int End=Source.Num()-1;
    for(int I=0;I<=End;++I){
        FVector P=Source[I];
        if((I==0||I==End)&&!Loop){Push(P);continue;}
        const FVector Prev=Source[I?I-1:End-1],Next=Source[I<End?I+1:1];
        const FVector A=P+(Prev-P).GetSafeNormal2D()*FMath::Min(12.,FVector::Dist2D(Prev,P)*.4);
        const FVector B=P+(Next-P).GetSafeNormal2D()*FMath::Min(12.,FVector::Dist2D(Next,P)*.4);
        for(int K=I==0?3:0;K<=(I==End?3:6);++K){
            double T=K/6.;
            Push(FMath::Lerp(FMath::Lerp(A,P,T),FMath::Lerp(P,B,T),T));
        }
    }
    if(Loop)Out.Last()=Out[0];
    for(auto& P:Out)P.Z=Level(P.X,P.Y);
    return Out;
}
void Road(FCity& C,FPath Path,int K,TMap<FIntPoint,int>& Paved) {
    const bool Link=K==4;
    const double Half=K<5?9.5:7.;
    C.Map.Roads.Add(Path);C.Map.RoadWidths.Add(Half*2);
    double S=0;
    for(int I=1;I<Path.Num();++I) {
        FVector A=Path[I-1],B=Path[I],F=(B-A).GetSafeNormal2D(),R=Right(F);
        const auto Side=[&](int Idx){
            if(Idx==0||Idx+1==Path.Num())return R;
            const auto Axis=Right((Path[Idx+1]-Path[Idx-1]).GetSafeNormal2D());
            return (Axis|R)>.5?Axis:R;
        };
        const FVector V=Side(I-1),W=Side(I);
        const double Span=FVector::Dist2D(A,B);
        // Survey profiles are shared at crossings. A small render offset separates through routes.
        const FVector Bias=Up((K<5?.068-K*.009:((K%9)*.0025)));
        C.D.Floor(A-V*Half,B-W*Half,B+W*Half,A+V*Half);
        C.Quad(A-V*Half+Bias,B-W*Half+Bias,B+W*Half+Bias,A+V*Half+Bias,RGB(0x53555B),EMat::Road);
        const bool Bridge=Link||Tide((A.X+B.X)*.5,(A.Y+B.Y)*.5);
        S+=Span;
        const auto Cell=FIntPoint(FMath::RoundToInt((A.X+B.X)/18.),FMath::RoundToInt((A.Y+B.Y)/18.));
        const int Old=Paved.FindOrAdd(Cell,K);
        if(K>Old&&K!=4)continue;
        if(C.Owner) {
            C.RoadLine(A+Bias+Up(.024),FMath::Lerp(A,B,.47)+Bias+Up(.024),.16,RGB(0xECEAE2));
            for(double Sign:{-1.,1.}){
                const auto Edge=A+V*(Half*Sign)+Bias,End=B+W*(Half*Sign)+Bias;
                C.Quad(Edge,End,End-Up(Bridge?1.55:.52),Edge-Up(Bridge?1.55:.52),RGB(0x4C5157));
                C.RoadLine(Edge-V*Sign*.49+Up(.022),End-W*Sign*.49+Up(.022),.135,RGB(0xEDD775));
                if(K<5)C.RoadLine(Edge-V*Sign*.81+Up(.022),End-W*Sign*.81+Up(.022),.135,RGB(0xEDD775));
                if(Bridge){
                    C.Pole(Edge+Up(1.35),End+Up(1.35),.11,.11,RGB(0x315057),5,EMat::Metal);
                    C.Pole(Edge,Edge+Up(1.4),.1,.1,RGB(0x284741),5);
                }else{
                    C.Quad(Edge,End,End+W*Sign*3.,Edge+V*Sign*3.,RGB(0xC5BFB6));
                }
            }
        }
        // The two circuits share some Thames crossings. Give the through route
        // physical parapets without fencing off junctions at either bank.
        if(Bridge&&!Link&&K==Old&&K<4&&Span>.15) {
            const auto Mid=(A+B)*.5;
            if(Tide(Mid.X-F.X*8.,Mid.Y-F.Y*8.)&&Tide(Mid.X+F.X*8.,Mid.Y+F.Y*8.)) {
                for(double Sign:{-1.,1.}) {
                    const FVector Start=A+V*(Sign*Half),End=B+W*(Sign*Half);
                    C.D.Wall((Start+End)*.5+Up(.59),FVector(FVector::Dist(Start,End)+.25,.35,1.55),(End-Start).GetSafeNormal2D(),false);
                }
            }
        }
        if(Link&&I>4&&I<Path.Num()-5) {
            for(double Sign:{-1.,1.})C.D.Wall((A+B)*.5+R*Sign*Half+Up(.43),FVector(Span+.25,.4,1.4),F,false);
            if(I%10==0)C.Solid(A-Up(53),FVector(3.,11.,103.),RGB(0x868B8F),EMat::Matte,F,false);
        }
        if(S>=42.&&C.Owner&&K<=4&&!(A.X>-9797.&&A.X<-9462.&&A.Y>611&&A.Y<650)) {
            S=0.;
            const auto Pole=A+V*(Half+.61);
            C.Pole(Pole-Up(.51),Pole+Up(6.),.105,.079,RGB(0x242A25));
            C.Pole(Pole+Up(5.9),Pole+Up(6.59),.25,.36,RGB(0xFFDF9A),6,EMat::Lamp);
            C.Pole(Pole+Up(6.59),Pole+Up(6.94),.45,.02,RGB(0x242A25));
        }
    }
}
}
void Build(FCity& City) {
    Ground(City);
    TMap<FIntPoint,int> Paved;
    int Off=0;
    for(int K=0;K<155;++K){
        FPath P;
        if(K==4){
            // Join the outer shoulder of Vale's cambered western bend.
            const FVector Origin(-5029.9,-382,Vale::Elevation(-771,-382)+.89);
            const FVector Dest=At(East,-318);
            for(int I=0;I<=160;++I){
                const double T=I/160.;
                auto A=FMath::Lerp(Origin,Dest,T);
                A.Z=FMath::Lerp(Origin.Z,Dest.Z,Ramp(.035,.98,T))+7.*FMath::Square(FMath::Sin(UE_PI*T));
                P.Add(A);
            }
        } else {
            for(int J=0;J<Sizes[K<4?K:K-1];++J) {
                P.Add(At(Coords[Off]*.1,Coords[Off+1]*.1));Off+=2;
            }
            P=RoundPath(P,K==0||K==2||K==3);
        }
        Road(City,MoveTemp(P),K,Paved);
    }
    Landmarks(City);
    if(City.Owner){
        const FColor Black=RGB(0x222629),Red=RGB(0xBB1222);
        TGuardValue<int32> Close(City.Detail,1);
        for(int I=0;I<int(UE_ARRAY_COUNT(Furniture));I+=4){
            const auto P=At(Furniture[I]*.1,Furniture[I+1]*.1,-.32);
            const auto F=FVector(Furniture[I+2],Furniture[I+3],0.).GetSafeNormal2D(),R=Right(F);
            int Kind=(I/4)%15;
            if(Kind==0){
                // Glazed street kiosk with a red cast-iron frame and illuminated header.
                City.Box(P+Up(1.38),FVector(1.28,1.28,2.76),Red,EMat::Metal,F);
                City.Pole(P+Up(2.76),P+Up(2.96),.9,.51,Red,4);
                for(FVector Side:{F,-F,-R}){
                    City.Box(P+Side*.65+Up(1.39),FVector(.045,.92,1.92),RGB(0x263647),EMat::Glass,Side);
                    City.Box(P+Side*.68+Up(2.54),FVector(.048,1.,.18),RGB(0xFFE0BB),EMat::Lamp,Side);
                    City.Box(P+Side*.68+Up(1.39),FVector(.06,.064,1.96),Red,EMat::Metal,Side);
                    for(int J=0;J<4;++J)City.Box(P+Side*.69+Up(.77+J*.396),FVector(.04,.96,.052),Red,EMat::Metal,Side);
                }
            } else if(Kind<5) {
                const double H=8.+I%5;
                City.Pole(P-Up(.3),P+Up(.71*H),.27,.14,RGB(0x544233),6);
                City.ShadeTree(P,H,(I%29*5+1.3)/13.);
                City.Box(P+Up(.05),FVector(2.,2.,.14),RGB(0x626856),EMat::Matte,F);
            } else if(Kind==6) {
                City.Pole(P,P+Up(1.42),.32,.36,Red,9);
                City.Pole(P+Up(1.42),P+Up(1.52),.41,.39,Red,9);
                City.Box(P-R*.35+Up(1.26),FVector(.38,.049,.11),Black,EMat::Matte,F);
                City.Box(P-R*.35+Up(.92),FVector(.24,.033,.32),RGB(0xF4EBCD),EMat::Matte,F);
            } else if(Kind==8) {
                for(double T:{-2.,2.})City.Pole(P+F*T,P+F*T+Up(2.75),.09,.09,Black);
                City.Box(P+Up(2.76),FVector(4.9,1.7,.18),Red,EMat::Metal,F);
                City.Box(P+Up(.57),FVector(3.7,.51,.22),Black,EMat::Metal,F);
                City.Box(P+R*.5+Up(1.39),FVector(4.,.085,2.54),RGB(0x65939A),EMat::Glass,F);
            } else {
                for(int J=-1;J<=1;++J){
                    const auto B=P+F*3.5*J;
                    City.Pole(B-Up(.23),B+Up(.94),.122,.086,Black,5);
                    City.Pole(B+Up(.91),B+Up(1.02),.095,.09,RGB(0xDFA147),5);
                }
            }
        }
    }
    for(int I=0;I<int(UE_ARRAY_COUNT(Houses));I+=7){
        const auto P=At(Houses[I]*.1,Houses[I+1]*.1);
        const FVector Axis=FVector(Houses[I+4],Houses[I+5],0.).GetSafeNormal2D();
        const double W=Houses[I+2]*.1,D=Houses[I+3]*.1;
        const bool Core=P.X>-8590&&P.X<-7530&&P.Y<.0&&P.Y>-1010;
        const double Height=Core?18.+I%67:9.+I%17;
        const FColor Tint=I%3==0?RGB(0x9C6350):I%3==1?RGB(0xB5947B):RGB(0xDACAB2);
        City.Solid(P+Up(Height*.5-2.),FVector(W,D,Height+4.),Core?RGB(0x3E5F74):Tint,Core?EMat::Glass:EMat::Masonry,Axis);
        if(!City.Owner)continue;
        City.Box(P+Up(Height+.32),FVector(W+.6,D+.6,.65),RGB(0x51505A),EMat::Matte,Axis);
        if(Houses[I+6]>133)continue;
        TGuardValue<int32> Detail(City.Detail,1);
        for(int Side=0;Side<4;++Side) {
            const auto F=(Side%2?Right(Axis):Axis)*(Side<2?1.:-1.),R=Right(F);
            const double Width=Side%2?W:D;
            const auto Base=P+F*((Side%2?D:W)*.5+.06);
            const int Levels=FMath::Max(2,int(Height/3.85));
            for(int J=0;J<Levels;++J) {
                const FVector Center=Base+Up(Height*(J+.55)/Levels);
                const double H=Core?2.6:1.95;
                City.Quad(Center-R*(Width*.46)-Up(H*.5),Center+R*(Width*.46)-Up(H*.5),
                    Center+R*(Width*.46)+Up(H*.5),Center-R*(Width*.46)+Up(H*.5),Core?RGB(0x507588):RGB(0x243849),EMat::Glass);
            }
            const int N=FMath::Max(2,FMath::RoundToInt(Width/(Core?3.6:3.45)));
            for(int J=1;J<N;++J){
                auto Mid=Base+R*(Width*(double(J)/N-.5))+F*.05;
                const double Radius=Core?.09:.62;
                City.Quad(Mid-R*Radius,Mid+R*Radius,Mid+R*Radius+Up(Height),Mid-R*Radius+Up(Height),Core?RGB(0x85939B):Tint);
            }
        }
    }
}
}
