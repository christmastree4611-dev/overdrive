#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace Inversion
{
const FColor Pearl=RGB(0xE2E6EC),Shell=RGB(0x3B465B),Charcoal=RGB(0x242F41);
const FColor Coral=RGB(0xFF7344),Mint=RGB(0x23DFBF);
const FVector East(1.,0.,0.),South(0.,1.,0.);
constexpr double Level=FInversion::Level;

static void Rail(FCity& City,FVector A,FVector B,FColor Accent)
{
    const FVector F=(B-A).GetSafeNormal2D();
    const double Length=FVector::Dist2D(A,B);
    City.Quad(A-Up(.61),B-Up(.61),B+Up(.73),A+Up(.73),Pearl);
    City.Quad(A+Up(.73),B+Up(.73),B+Up(.97),A+Up(.97),Accent);
    City.Pole(A+Up(1.09),B+Up(1.09),.14,.14,Shell,4);
    City.Box(A+Up(.58),FVector(.52,.53,1.26),Shell,EMat::Metal,F);
    City.Box(A+Up(1.24),FVector(.52,.52,.12),Accent,EMat::Lamp,F);
    City.D.Wall((A+B)*.5+Up(.69),FVector(Length+.35,.64,1.88),F,false);
}

static void Bridge(FCity& City,const TArray<FVector>& Route,bool Ring)
{
    const double Width=Ring?15.:12.;
    City.Map.Roads.Add(Route);
    City.Map.RoadWidths.Add(float(2.*Width));
    const int32 Last=Route.Num()-1;
    const auto Edge=[&](int32 I)
    {
        const FVector Prev=I==0?(Ring?Route[Last-1]:Route[0]):Route[I-1];
        const FVector Next=I==Last?(Ring?Route[1]:Route[Last]):Route[I+1];
        return Right(Next-Prev).GetSafeNormal2D();
    };
    int32 Count=0;
    for(int32 I=1;I<=Last;++I)
    {
        FVector A=Route[I-1],B=Route[I];
        const FVector F=(B-A).GetSafeNormal2D(),Center=(A+B)*.5;
        if(Ring && Center.Y>3270. && Center.Y<3740.) continue;
        if(!Ring && (B.Y<=2846. || A.Y>=3149.999)) continue;
        if(!Ring)
        {
            // The upper road occupies the last section of the merge.
            A.Z-=.03*Ramp(3100.,3130.,A.Y);
            B.Z-=.03*Ramp(3100.,3130.,B.Y);
            if(I<=3) { A.Z-=.02; B.Z-=.02; }
        }
        const FVector U=Edge(I-1),V=Edge(I);
        const FVector L=A-U*Width,M=B-V*Width,N=B+V*Width,P=A+U*Width;
        City.Quad(L,M,N,P,RGB(0x6D7886),EMat::Road);
        City.RoadMask(L,1.12,1.,1.);
        City.D.Floor(L,M,N,P);
        City.Quad(L-Up(1.55),P-Up(1.55),N-Up(1.55),M-Up(1.55),Shell);
        const bool Merge=Ring?Center.Y<3151. && Center.X> -4018.&&Center.X< -3772.:
            Center.Y<2869.||Center.Y>3098.;
        for(double S:{-1.,1.})
        {
            const FVector D=A+U*(S*Width),E=B+V*(S*Width);
            City.Quad(D,E,E-Up(1.55),D-Up(1.55),Shell);
            const bool Branch=Ring&&S>0.&&Center.X> -3024.&&Center.X< -2891.&&Center.Y>3820.;
            if(!Branch&&(!Merge|| (Ring&&S<0.)))
            {
                Rail(City,D,E,(Count%4<2)?Mint:Coral);
                City.Stripe(D-U*(1.27*S)+Up(.04),E-V*(1.27*S)+Up(.04),.25,Pearl);
            }
        }
        if(Count%2==1) City.Stripe(A+Up(.048),B+Up(.048),.19,Pearl);
        if(!Merge && Count%12==7)
        {
            const double H=FMath::Max(2.,Center.Z-City.D.Bed(Center.X,Center.Y));
            const FVector Beam=Center-Up(2.1);
            City.Pole(Beam,Beam-Up(H),1.61,2.24,Shell,8);
            City.D.Wall(Beam-Up(H*.5),FVector(3.2,3.2,H),F,false);
            City.Box(Beam,FVector(3.6,Width*1.94,1.3),Shell,EMat::Metal,F,true);
            for(double Side:{-1.,1.}) City.Pole(Beam-Up(7.),Beam+U*(Side*Width*.8),.73,.61,Pearl,5);
        }
        ++Count;
    }
}

static void Roads(FCity& City)
{
    TArray<FVector> Link;
    for(int32 I=0;I<=24;++I)
    {
        const double Y=2840.+148.*I/24.;
        Link.Add(FVector(-3820.,Y,15.+13.*Ramp(2858.,2988.,Y)));
    }
    for(int32 I=1;I<=36;++I)
    {
        const double A=I*UE_DOUBLE_PI/72.;
        Link.Add(FVector(-3982.+162.*FMath::Cos(A),2988.+162.*FMath::Sin(A),Level));
    }
    for(int32 I=1;I<=20;++I) Link.Add(FVector(-3982.-158.*I/20.,3150.,Level));
    Bridge(City,Link,false);

    TArray<FVector> Loop;
    const auto Straight=[&](FVector From,FVector To,int32 Steps)
    {
        for(int32 I=0;I<Steps;++I) Loop.Add(FMath::Lerp(From,To,I/double(Steps)));
    };
    const auto Bend=[&](double X,double Y,int32 Quarter)
    {
        const FVector C(X,Y,Level);
        for(int32 I=0;I<24;++I) Loop.Add(C+Az(-(Quarter+I/24.)*UE_DOUBLE_PI*.5)*120.);
    };
    Straight(Link.Last(),FVector(-4880.,3150.,Level),94);
    Bend(-4880.,3270.,1);
    Straight(FVector(-5000.,3270.,Level),FVector(-5000.,3740.,Level),60);
    Bend(-4880.,3740.,2);
    Straight(FVector(-4880.,3860.,Level),FVector(-3020.,3860.,Level),236);
    Bend(-3020.,3740.,3);
    Straight(FVector(-2900.,3740.,Level),FVector(-2900.,3270.,Level),60);
    Bend(-3020.,3270.,4);
    Straight(FVector(-3020.,3150.,Level),Link.Last(),142);
    Loop.Add(Link.Last());
    Bridge(City,Loop,true);
}

static void Terminal(FCity& City,bool Finish)
{
    const double X=Finish?-3150.:-4850.,W=Finish?390.:260.;
    const double Sign=Finish?1.:-1.;
    const FVector Out=East*Sign;
    const FVector C(X,3505.,Level);
    const FVector Base=C+Out*(W*.5);
    const FVector Edge=C+Out*W;
    City.Slab(Base-Up(1.),FVector(W,470.,2.),RGB(0x7B828B),EMat::Road);
    for(int32 I=0;I<47;++I)
    {
        const FVector A=Edge+South*(I*10.-235.);
        Rail(City,A,A+South*10.,I%2?Mint:Pearl);
        const FVector B=C+South*(I*10.-235.);
        const bool Open=FMath::Abs(B.Y+5.-3310.)<=16. || FMath::Abs(B.Y+5.-3670.)<=16. ||
            FMath::Abs(B.Y+5.-(Finish?3555.:3490.))<=20.;
        if(!Open) Rail(City,B,B+South*10.,I%2?Pearl:Coral);
        if(I%6==3)
            for(double D:{22.,W-22.})
            {
                const FVector Leg=B+Out*D-Up(2.);
                City.Pole(Leg,Leg-Up(31.),2.42,3.26,Charcoal,8);
                City.D.Wall(Leg-Up(16.),FVector(4.8,4.8,32.),East,false);
            }
    }
    for(double Side:{-1.,1.})
    {
        const FVector A=C+South*(Side*235.);
        for(int32 I=0;I<int32(W/10.);++I)
        {
            const FVector P=A+Out*(I*10.);
            const double Run=FMath::Abs(P.X+5.*Sign-(Finish?-2900.:-5000.));
            if(Run>28.) Rail(City,P,P+Out*10.,I%2?Pearl:Coral);
        }
    }

    const FColor Colors[]={Mint,Coral,RGB(0xBF88FF)};
    const TCHAR* Names[]={TEXT("01   AILERON"),TEXT("02   SKYFOLD"),TEXT("03   AIRLOCK")};
    for(int32 Lane=0;Lane<3;++Lane)
    {
        const FVector Start(X,3310.+Lane*180.+(Finish&&Lane==1?65.:0.),Level);
        const FVector Gate=Start+Out*17.;
        for(double Side:{-1.,1.})
        {
            const FVector Leg=Gate+South*(Side*17.8);
            City.Solid(Leg+Up(6.3),FVector(1.63,1.23,12.6),Charcoal,EMat::Metal,East,false);
            City.Box(Leg-Up(.01)+Up(2.),FVector(1.66,1.27,3.5),Colors[Lane]);
            City.Box(Leg-South*(Side*.64)+Up(5.),FVector(.36,.12,8.7),Colors[Lane],EMat::Lamp);
            City.Stripe(Start+South*(Side*14.5)+Up(.05),Start+Out*83.+South*(Side*14.5)+Up(.05),.62,Colors[Lane]);
        }
        City.Box(Gate+Up(12.),FVector(1.5,36.8,2.37),Charcoal,EMat::Metal,East,true);
        City.Text(Gate-East*.77+Up(12.),-East,Finish?TEXT("BRAKE"):Names[Lane],1.69,Colors[Lane],EMat::Lamp);
        City.Text(Gate+East*.77+Up(12.),East,TEXT("INVERSION"),1.51,Pearl,EMat::Matte);
        City.Box(Gate+Up(10.85),FVector(1.58,34.8,.16),Colors[Lane],EMat::Lamp,East,true);
        if(City.Owner)
        {
            City.D.StreetLight(Gate+Up(10.4),Mix(Colors[Lane],Pearl,.75),682.f,29.f);
            for(double S:{-1.,1.})
                City.D.StreetLight(Gate+South*(S*13.5)+Up(10.4),Colors[Lane],450.f,22.f);
        }
        City.Paint(Start+Out*43.+Up(.051),East,Finish?TEXT("SLOW"):Names[Lane],Finish?4.:2.14,Pearl);
        for(int32 I=0;I<4;++I)
        {
            const FVector A=Start+Out*(61.+9.*I)+Up(.05);
            for(double Side:{-1.,1.}) City.Stripe(A-South*(9.*Side)-East*4.,A,.95,Colors[Lane]);
        }
    }
    for(int32 I=0;I<47;++I)
    {
        const FVector A(Finish?-2900.:-5000.,3270.+I*10.,Level+.045);
        if(I%2==0) City.Stripe(A,A+South*7.,.24,Pearl);
        City.Stripe(A+Out*14.,A+Out*14.+South*10.,.29,Pearl);
    }
}

static void Station(FCity& City,bool Finish)
{
    // The inner command post takes its visitors up a real outdoor stair to
    // the viewing gallery. The road and both launch aprons stay open below.
    const FVector F=Finish?-East:East,Y=Right(F);
    const FVector C(Finish?-2794.:-5074.,Finish?3440.:3400.,Level);
    const FColor Accent=Finish?Coral:Mint,Graphite=RGB(0x222E47),Pane=RGB(0x436984);
    const double H=Finish?21.:34.;
    City.Slab(C+Up(3.13),FVector(34.,46.,.46),Shell,EMat::Matte);
    City.Box(C+Up(2.812),FVector(34.17,46.16,.17),Accent,EMat::Lamp,East,true);
    City.Solid(C-F*5.+Up(H*.5),FVector(13.,19.,H),Pearl);
    for(double Sign:{-1.,1.})
    {
        for(double D:{-13.3,14.6})
            City.Solid(C+Y*(Sign*19.)+F*D+Up(1.45),FVector(1.52,1.68,2.9),Graphite);
        const FVector Edge=C+Y*(Sign*22.78)+Up(3.36);
        City.Solid(Edge+Up(.47),FVector(34.,.32,.94),Pearl,EMat::Matte,East,false);
        City.Box(Edge+Up(1.02),FVector(34.,.42,.12),Accent,EMat::Metal);
        City.Solid(C+F*16.83+Y*(13.7*Sign)+Up(3.88),FVector(.35,18.3,1.04),Shell,EMat::Matte,East,false);
        City.Box(C+F*16.83+Y*(13.7*Sign)+Up(4.44),FVector(.47,18.3,.11),Accent,EMat::Lamp);
        for(int32 I=0;I<4;++I)
        {
            const FVector P=C+Y*(11.7*Sign)+F*(-9.6+3.*I);
            City.Solid(P+Up(H*.51),FVector(1.24,.68,H*1.02),Shell,EMat::Metal,East,false);
            City.Box(P+Y*(Sign*.36)+Up(H*.74),FVector(.55,.103,H*.38),Accent,EMat::Lamp);
        }
        City.Bench(C+F*4.+Y*(Sign*16.)+Up(3.36),F);
    }
    City.Solid(C-F*16.8+Up(3.84),FVector(.36,45.7,.96),Shell,EMat::Matte,East,false);
    const FVector Foot=C+F*25.16,Top=C+F*17.+Up(3.36),Across=Y*4.4;
    City.D.Floor(Foot-Across,Top-Across,Top+Across,Foot+Across);
    for(int32 I=0;I<16;++I)
    {
        const double Rise=.21*(I+.5);
        const FVector P=C+F*(17.+(15.5-I)*.51);
        City.Box(P+Up(Rise*.5),FVector(.51,8.8,Rise),Pearl);
        if(Rise>.5)
            City.D.Wall(P+Up((Rise-.4)*.5),FVector(.51,8.8,Rise-.4),East,false);
        for(double Sign:{-1.,1.})
            City.D.Wall(P+Y*(Sign*4.52)+Up((Rise+.9)*.5),FVector(.51,.16,Rise+.9),East,false);
        City.Box(P+F*.185+Up(Rise+.009),FVector(.125,8.8,.018),I%4?Shell:Accent);
    }
    for(double Sign:{-1.,1.})
    {
        const FVector A=C+Y*(4.52*Sign);
        City.Pole(A+F*25.17+Up(1.),A+F*17.+Up(4.39),.071,.071,Graphite,5);
        for(int32 I=0;I<5;++I)
        {
            const FVector P=A+F*(25.17-I*2.04)+Up(I*.84);
            City.Pole(P,P+Up(1.),.077,.077,Graphite,5);
        }
    }
    const FVector Roof=C+Up(H);
    City.Box(C+F*1.53+Up(H*.54),FVector(.18,18.,H*.82),Graphite);
    City.Text(C+F*1.65+Up(H*.57),F,Finish?TEXT("EAST"):TEXT("WEST"),3.8,Accent);
    for(int32 J=0;J<2;++J)
    {
        const FVector O=Roof+Up(4.51*J);
        const double W=J?19.:15.7;
        City.Box(O,FVector(W+1.,34.,.69),Graphite,EMat::Metal,East,true);
        City.Box(O+Up(.39),FVector(W+.91,34.,.13),Accent,EMat::Lamp);
        City.Solid(O+Up(2.4),FVector(W,32.,3.82),Pane,EMat::Glass);
        for(int32 I=-4;I<=4;++I)
            City.Box(O+F*(W*.5)+Y*(I*3.8)+Up(2.4),FVector(.27,.22,3.84),Shell,EMat::Metal);
    }
    City.Box(Roof+Up(9.32),FVector(22.,37.,.87),Pearl,EMat::Matte,East,true);
    City.Box(Roof+Up(10.),FVector(18.,35.,.56),Shell);
    City.Pole(Roof+Up(10.),Roof+Up(31.),.66,.14,Graphite,6);
    for(double D:{13.,20.,29.})
    {
        City.Pole(Roof+Up(D),Roof+Up(D+.54),.88,.88,Coral,6,EMat::Lamp);
        City.Pole(Roof+Up(D),Roof+Up(10.)+Y*13.,.064,.064,Pearl,4);
    }

    const FVector Bay(C.X,Finish?3610.:3580.,Level);
    City.Solid(Bay+Up(4.31),FVector(25.,42.,8.62),Graphite);
    City.Box(Bay+Up(8.75)+F*6.,FVector(39.,48.,.69),Pearl,EMat::Matte,East,true);
    City.Box(Bay+Up(8.29)+F*6.,FVector(39.,48.,.24),Accent,EMat::Lamp);
    for(int32 I=-1;I<=1;++I)
    {
        const FVector Door=Bay+F*12.55+Y*(13.*I);
        City.Box(Door+Up(3.17),FVector(.29,11.2,6.34),Shell);
        for(int32 J=0;J<7;++J)
            City.Box(Door+F*.16+Up(J*.89+.65),FVector(.065,11.23,.13),RGB(0x8E97A2),EMat::Metal);
        City.Box(Door+F*.21+Up(4.6),FVector(.076,9.23,.95),Pane,EMat::Glass);
        City.Box(Door+F*6.+Up(8.24),FVector(10.46,.15,.24),Pearl,EMat::Lamp,East,true);
        City.Paint(Door+F*22.4+Up(.04),-F,I==-1?TEXT("01"):I==0?TEXT("02"):TEXT("03"),3.7,Pearl);
        City.Stripe(Door+F*.4+Y*6.42+Up(.03),Door+F*29.+Y*6.42+Up(.03),.28,Accent);
        if(City.Owner) City.D.StreetLight(Door+F*7.+Up(7.92),Pearl,464.f,20.f);
    }
    City.Text(Bay+F*12.57+Up(7.33),F,Finish?TEXT("RETURN BAY"):TEXT("STAGING"),1.47,Accent);
    if(City.Owner) City.D.StreetLight(C+F*11.+Up(13.51),Pearl,573.f,25.f);
}

static void Wayfinding(FCity& City)
{
    const auto Arch=[&](FVector P,FVector F,const TCHAR* Label,FColor Hue)
    {
        const FVector Y=Right(F);
        for(double S:{-1.,1.})
        {
            const FVector Stem=P+Y*(S*14.41);
            City.Pole(Stem-Up(1.),Stem+Up(11.7),.43,.37,Shell,6);
            City.D.Wall(Stem+Up(4.),FVector(.74,.74,12.),East,false);
            City.Pole(Stem+Up(4.),Stem+Up(6.4),.44,.42,Hue,6,EMat::Lamp);
            City.Pole(Stem+Up(6.68),Stem-Y*(S*4.)+Up(10.4),.26,.23,Pearl,4);
        }
        City.Box(P+Up(10.82),FVector(1.13,30.7,2.41),Charcoal,EMat::Metal,F,true);
        City.Box(P+Up(9.53),FVector(1.22,30.74,.18),Hue,EMat::Lamp,F,true);
        City.Text(P-F*.603+Up(10.82),-F,Label,1.76,Hue);
        City.Text(P+F*.603+Up(10.82),F,TEXT("KESTREL"),1.65,Pearl,EMat::Matte);
    };
    Arch(FVector(-3820.,2890.,17.1),South,TEXT("INVERSION"),Mint);
    Arch(FVector(-4640.,3150.,Level),-East,TEXT("LAUNCH   <<<"),Mint);
    Arch(FVector(-3230.,3860.,Level),East,TEXT("RETURN   <<<"),Coral);
    for(double Row:{3150.,3860.})
        for(int32 I=0;I<20;++I)
        {
            const double X=-4840.+I*91.;
            if(Row<3200.&&X> -4030.&&X< -3750.) continue;
            const FVector Edge(X,Row+(Row<3200.?-14.6:14.6),Level);
            const FVector C=Edge+Up(11.57);
            const FVector Toward=South*(Row<3200.?1.:-1.);
            City.Pole(Edge,C,.213,.126,Shell,6);
            City.Pole(C,C+Toward*4.,.159,.15,Shell,5);
            City.Box(C+Toward*4.,FVector(2.36,1.2,.25),Pearl,EMat::Lamp,East,true);
            if(City.Owner) City.D.StreetLight(C+Toward*4.-Up(.15),RGB(0xE1F0FF),849.f,31.f);
        }
}
}

void FCity::InversionHub()
{
    Inversion::Roads(*this);
    Inversion::Terminal(*this,false);
    Inversion::Terminal(*this,true);
    Inversion::Station(*this,false);
    Inversion::Station(*this,true);
    Inversion::Wayfinding(*this);
}
}
