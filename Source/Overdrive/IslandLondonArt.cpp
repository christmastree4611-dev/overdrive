#include "IslandLondon.h"
namespace OD::Aurora::London {
namespace {
FVector Base(double X,double Y){return FVector(X,Y,Level(X,Y));}
const FColor Stone=RGB(0xD3B581),Chalk=RGB(0xDED9CC),Lead=RGB(0x374451),Dusk=RGB(0x20333F),
    Gilt=RGB(0xDAAB43),Blue=RGB(0x2D85B4),Vault=RGB(0x57636C),Silver=RGB(0xE9E5D9);

void Westminster(FCity& C) {
    const auto P=Base(-9816.,662.);
    const auto F=Az(1.40),R=Right(F);
    C.Solid(P+Up(31.),FVector(13,13,74),Stone,EMat::Masonry,F);
    C.Solid(P+F*85+Up(7),FVector(146,34,34),Stone,EMat::Masonry,F);
    if(!C.Owner)return;
    C.Box(P+F*85+Up(25.),FVector(148,36,2),Lead,EMat::Slate,F);
    C.Box(P+Up(68),FVector(15,15,14),Stone,EMat::Masonry,F);
    for(double H:{11.,23.,33.,42.,53.,60.,75.,80.})C.Box(P+Up(H),FVector(15.6,15.6,1.),Gilt,EMat::Metal,F);
    for(int J=0;J<4;++J){
        auto Axis=Az(1.4+UE_PI*.5*J),X=Right(Axis);
        const auto Face=P+Up(68)+Axis*7.53;
        for(double D:{-5.5,-3.,0.,3.,5.5})
            C.Box(P+Axis*6.45+X*D+Up(32.),FVector(.63,.81,56.),Chalk,EMat::Matte,Axis);
        C.Pole(Face,Face+Axis*.15,5.7,5.7,Lead,24);
        C.Pole(Face+Axis*.16,Face+Axis*.27,5.27,5.27,RGB(0xFFF8D6),24,EMat::Lamp);
        for(int H=0;H<12;++H){
            double A=UE_PI*H/6.;
            const auto Ray=X*FMath::Cos(A)+Up(FMath::Sin(A));
            C.Pole(Face+Axis*.29+Ray*4.1,Face+Axis*.29+Ray*5.,.18,.18,Dusk,5);
        }
        for(int S:{-1,1})C.Pole(Face+Axis*.32,Face+Axis*.32+X*(S>0?3.7:-2.8)+Up(1.7),.20,.19,Dusk);
        C.Pole(P+Up(74)+Axis*7.+X*7.,P+Up(84)+Axis*7.+X*7.,.82,.01,Gilt);
    }
    C.Pole(P+Up(75.),P+Up(81.),10.,5.,Lead,4,EMat::Slate);
    C.Pole(P+Up(81.),P+Up(86.),4.6,4.6,Gilt,6);
    C.Pole(P+Up(86.),P+Up(98.),6.,.1,Lead,4);
    C.Pole(P+Up(98.),P+Up(101.),.4,.12,Gilt,5);
    for(int I=0;I<25;++I)for(int S:{-1,1}){
        FVector B=P+F*(16.+I*5.8)+R*S*17.1;
        C.Box(B+Up(12.),FVector(3.3,.22,19.),Dusk,EMat::Glass,F);
        C.Box(B+Up(12.),FVector(.42,.45,21.),Chalk,EMat::Matte,F);
        C.Box(B-F*2.74+Up(14.),FVector(1.2,1.7,28.),Chalk,EMat::Matte,F);
        C.Pole(B-F*2.74+Up(28.),B-F*2.74+Up(33.+(I%6==0?7:0)),1.05,.01,Stone,5);
    }
}
// Follow the same surveyed centreline and slopes as the road and guard rails.
void WestminsterBridge(FCity& C)
{
    if(!C.Owner)return;
    const FVector Start(-9799.6,623.1,0.),Finish(-9458.4,632.1,0.);
    const FVector Axis=(Finish-Start).GetSafeNormal2D(),R=Right(Axis);
    const FColor Green=RGB(0x277864),Dark=RGB(0x184B44),Glow=RGB(0xFFE6AE);
    for(double Side:{-1.,1.}) {
        auto Edge=[&](double S){
            const auto P=Start+Axis*S;
            return Base(P.X,P.Y)+R*(Side*9.43)+Up(.08);
        };
        for(int I=0;I<7;++I) {
            const auto Pier=Edge(25.+40.*I);
            C.Box(Pier-Up(6.45),FVector(3.75,1.25,10.4),Chalk,EMat::Masonry,Axis);
            for(int J=0;J<12;++J) {
                const auto Spring=[&](double U){return Edge(25.+40.*(I+U))-Up(1.68+15.*FMath::Square(U-.5));};
                const auto A=Spring(J/12.),B=Spring((J+1)/12.);
                C.Pole(A,B,.48,.48,Dark,6);
                C.Pole(A,Edge(25.+40.*(I+J/12.))-Up(.87),.18,.18,Green,5);
            }
        }
        for(int I=0;I<14;++I) {
            const auto A=Edge(25.+I*20.),B=Edge(45.+I*20.);
            const FVector Centre=(A+B)*.5;
            C.Box(Centre-Up(.36),FVector(20.1,.43,1.03),Green,EMat::Metal,(B-A).GetSafeNormal());
            C.Pole(A+Up(.23),B+Up(.23),.11,.11,Green,5);
            C.Pole(A+Up(1.29),B+Up(1.29),.105,.105,Green,5);
            for(int J=0;J<20;++J) {
                const auto P=FMath::Lerp(A,B,J*.05);
                C.Pole(P+Up(.23),P+Up(1.29),.065,.065,Green,4);
                C.Pole(P+Up(.38),P+Axis*.5+Up(1.18),.052,.052,Dark,4);
                C.Pole(P+Axis*.5+Up(1.18),P+Axis+Up(.38),.052,.052,Dark,4);
            }
        }
        for(int I=0;I<=7;++I) {
            const auto P=Edge(25.+I*40.);
            C.Box(P+Up(.74),FVector(1.,.85,1.48),Dark,EMat::Metal,Axis);
            C.Pole(P+Up(1.48),P+Up(5.58),.21,.094,Green,7,EMat::Metal);
            for(double H:{1.5,2.1,4.3,5.45})C.Pole(P+Up(H),P+Up(H+.115),.24,.24,Gilt,8);
            for(int J=-1;J<=1;++J){
                const auto Foot=P+Axis*(J*1.12)+Up(J?5.1:5.71);
                C.Pole(P+Up(4.31),Foot,.09,.075,Green,5);
                C.Pole(Foot,Foot+Up(.33),.09,.34,Dark,6);
                C.Pole(Foot+Up(.33),Foot+Up(1.13),.315,.45,Glow,6,EMat::Lamp);
                C.Pole(Foot+Up(1.13),Foot+Up(1.52),.55,.055,Green,6);
                C.Pole(Foot+Up(1.52),Foot+Up(1.74),.093,.012,Gilt,6);
            }
            C.D.StreetLight(P+Up(6.4)-R*(Side*1.65),Glow,3200.f,19.f);
        }
    }
}
void TwinTowers(FCity& C) {
    const auto F=FVector(153.41,-391.81,0.).GetSafeNormal2D(),R=Right(F);
    const auto O=Base(-7271.9,175.7);
    auto Rail=[&](double X,double Y,double Z){return O+F*X+R*Y+Up(Z);};
    for(int I:{-1,1})for(int J:{-1,1}){
        const auto P=Rail(44.*I,16.*J,0.);
        C.Solid(P+Up(17),FVector(19.,10.,59.),Chalk,EMat::Masonry,F);
        if(!C.Owner)continue;
        for(double Z:{8.,16.,24.,32.,42.,46.})C.Box(P+Up(Z),FVector(20.,11.,.9),Stone,EMat::Matte,F);
        C.Pole(P+Up(46.),P+Up(63.),9.,.08,Lead,4,EMat::Slate);
        C.Pole(P+Up(63.),P+Up(67.),.31,.05,Gilt,6);
        for(int A:{-1,1})for(int B:{-1,1}){
            auto W=P+F*8.75*A+R*4.42*B;
            C.Pole(W-Up(2),W+Up(49),1.29,1.36,Stone,8,EMat::Masonry);
            C.Pole(W+Up(49),W+Up(57),1.72,.01,Lead,8);
            for(int Z=6;Z<42;Z+=8)C.Box(P+F*(9.6*A)+R*(2.*B)+Up(Z),FVector(.25,2.4,4.64),Dusk,EMat::Glass,F);
        }
    }
    if(!C.Owner)return;
    for(int I:{-1,1}){
        const auto P=Rail(44.*I,0.,33.);
        C.Box(P,FVector(18.,26.,12.),Chalk,EMat::Masonry,F);
        C.Box(P-Up(7.),FVector(19.,26.,2.),Blue,EMat::Metal,F);
        for(int J=-3;J<=3;++J)C.Box(P+F*I*9.14+R*(2.9*J),FVector(.26,1.58,7.),Dusk,EMat::Glass,F);
        const auto Y=9.85*I;
        for(double Z:{31.,37.})C.Box(Rail(0,Y,Z),FVector(90.,2.,1.5),Blue,EMat::Metal,F);
        for(int K=0;K<12;++K)C.Pole(Rail(K*6.-36,Y,K%2?31:37),Rail(K*6.-30,Y,K%2?37:31),.46,.46,Silver,5);
        for(int J:{-1,1}){
            auto Cable=[&](double D){return Rail((44.+D)*J,Y,2.+35.*FMath::Square(1.-D/96.));};
            for(int L=0;L<16;++L){
                auto A=Cable(L*6.);
                C.Pole(A,Cable(L*6.+6.),.78,.78,Blue,6);
                C.Pole(A,Rail((44.+L*6.)*J,Y,0.),.18,.18,Silver,5);
            }
        }
    }
}
}
namespace {
void Wheel(FCity& C) {
    const auto B=Base(-9494.,382.),P=B+Up(65.),F=Az(1.23),R=Right(F);
    C.Solid(B-Up(5.),FVector(61.,38.,12.),Chalk,EMat::Matte,F);
    if(!C.Owner)return;
    for(int S:{-1,1})C.Pole(B+F*S*26.-R*12.,P-R*3.,2.35,1.55,Silver,9,EMat::Metal);
    auto At=[&](int I,double Radius){double Angle=UE_PI*I/48.;return P+(F*FMath::Sin(Angle)+Up(FMath::Cos(Angle)))*Radius;};
    C.Pole(P-R*9.,P+R*6.,4.,3.1,Silver,14,EMat::Metal);
    for(int I=0;I<96;++I){
        const auto A=At(I,57.),B0=At(I+1,57.);
        C.Pole(A,B0,.65,.65,Silver,5,EMat::Metal);
        C.Pole(At(I,53.8),At(I+1,53.8),.46,.46,Silver,5);
        C.Pole(At(I,53.8),B0,.28,.28,Silver,4);
        if(I%3==0){
            C.Pole(P+R*(I%2?1.5:-1.5),At(I,53.8),.103,.103,Silver,4);
            const auto Cabin=At(I,59.);
            C.Pole(Cabin-R*3.,Cabin+R*3.,1.74,1.74,RGB(0x578DA6),10,EMat::Glass);
            for(double T:{-3.1,2.9})C.Pole(Cabin+R*T,Cabin+R*(T+.2),1.87,1.87,Silver,10);
            C.Box(Cabin-Up(1.51),FVector(2.4,5.7,.32),Silver,EMat::Lamp,F);
        }
    }
}
void Cathedral(FCity& C) {
    const auto P=Base(-8493.,-480.);
    C.Solid(P+Up(10.),FVector(57.,40.,32.),Chalk,EMat::Masonry);
    if(!C.Owner)return;
    for(double H:{23.,28.,42.,48.})C.Pole(P+Up(H),P+Up(H+1.9),24.5,24.5,Chalk,24);
    C.Pole(P+Up(26.),P+Up(50.),19.5,19.5,Vault,28);
    for(int J=0;J<32;++J)C.Pole(P+Az(UE_PI*J/16.)*21.+Up(27.),P+Az(UE_PI*J/16.)*21.+Up(48.),.97,.85,Chalk);
    for(int I=0;I<10;++I) {
        auto R=[](int J){return FMath::Sqrt(1.-J*.01*J)*22.;};
        C.Pole(P+Up(49.+I*2.3),P+Up(51.3+I*2.3),R(I),R(I+1),Vault,28,EMat::Metal);
    }
    C.Pole(P+Up(70.),P+Up(81.),5.,4.,Chalk,12);
    C.Pole(P+Up(81.),P+Up(87.),5.,.1,Lead,12);
    C.Pole(P+Up(86.),P+Up(91.),.42,.42,Gilt);
    C.Box(P+Up(89.),FVector(.53,3.4,.53),Gilt);
    for(int I=-4;I<=4;++I)C.Pole(P+FVector(-30.,I*4.,-1.),P+FVector(-30.,I*4.,24.),1.1,.88,Chalk,10);
    for(int S:{-1,1}){
        const auto A=P+FVector(-24.,S*18.,0.);
        C.Box(A+Up(36.),FVector(9.,9.,24.),Chalk);
        C.Pole(A+Up(48.),A+Up(59.),5.,.4,Vault,7);
        C.Pole(A+Up(59.),A+Up(63.),.51,.1,Gilt);
    }
}
void Shard(FCity& C) {
    const auto P=Base(-7790.,232.);
    C.Solid(P+Up(12),FVector(30.,31.,30.),Lead,EMat::Masonry);
    if(!C.Owner)return;
    for(int I=0;I<7;++I) {
        const auto F=Az(I*2.*UE_PI/7.),V=Right(F);
        const auto A=P+F*25.,B=P+F*3.6+Up(213.+((I*7)%23));
        const auto Hue=I%2?RGB(0x729DB0):RGB(0x47647B);
        C.Quad(A-V*16.,A+V*16.,B+V*3.,B-V*3.,Hue,EMat::Glass);
        C.Pole(A-V*16.,B-V*3.,.74,.25,Silver,4);
        C.Pole(A+V*16.,B+V*3.,.74,.25,Silver,4);
        for(int J=1;J<49;++J) {
            auto Z=FMath::Lerp(A,B,J*.019);
            double Len=16.-J*.019*13.;
            C.Pole(Z-V*Len,Z+V*Len,.145,.145,Lead,4,EMat::Metal);
        }
    }
}
}
void Landmarks(FCity& City) {
    Westminster(City);
    WestminsterBridge(City);
    TwinTowers(City);
    Cathedral(City);
    Shard(City);
    Wheel(City);
}
}
