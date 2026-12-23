#include "IslandPrivate.h"

namespace OD::Aurora
{
// The piers and arch intrados leave a 104 m span at the spring line. All
// decorative work is outside the diving line and under the hulls above it.
static void Arcade(FCity& City,FVector At,FVector F,int32 Index)
{
    const FVector Side=Right(F), Pivot(At.X,At.Y,-29.);
    const FColor Stone=RGB(0x7F9C97),Dark=RGB(0x3D625F),Gold=RGB(0xC39D57);
    const FColor Glow=(Index%3==0)?RGB(0xFFBC41):RGB(0x22FFCD);
    for(double Sign:{-1.,1.})
    {
        const FVector C=Pivot+Side*(Sign*56.5);
        City.Solid(C-Up(15.6),FVector(11.,9.,31.2),Dark,EMat::Matte,F,false);
        for(int32 J=0;J<8;++J)
        {
            const double Len=J==0 || J==7?13.2:11.6;
            City.Box(C-Up((J+.5)*3.87),FVector(Len,Len-1.8,3.8),
                     Shade(Stone,.85+.045*((J+Index)%4)),EMat::Matte,F);
        }
        City.Box(C-Up(29.),FVector(19.,16.,5.),Dark,EMat::Matte,F);
        City.Box(C-Up(1.8),FVector(15.,13.,1.2),Gold,EMat::Metal,F,true);
        City.Box(C-Up(2.8),FVector(14.,12.,.62),Glow,EMat::Lamp,F,true);
        for(double Face:{-1.,1.})
        {
            const FVector Center=C+F*(Face*5.86)-Up(15.);
            City.Box(Center,FVector(.4,5.,20.),Dark,EMat::Matte,F);
            City.Box(Center+F*(Face*.3),FVector(.35,1.1,16.),Glow,EMat::Lamp,F);
            for(double K:{-1.,1.})
            {
                const FVector Shift=Side*(K*3.45);
                City.Pole(Center+Shift-Up(12.),Center+Shift+Up(12.),.64,.54,Gold,5,EMat::Metal);
            }
        }
    }
    // Individually keyed voussoirs with luminous inlays. One narrow
    // collision prism per block follows the arched ceiling at depth.
    const auto Arc=[&](double T,double U)
    {
        return Pivot+Side*((52.+9.*U)*FMath::Cos(T))+Up((18.5+5.5*U)*FMath::Sin(T));
    };
    constexpr int32 Blocks=19;
    for(int32 J=0;J<Blocks;++J)
    {
        const double A=PI*J/Blocks,B=PI*(J+1)/Blocks;
        const bool Key=J==Blocks/2;
        const double Half=Key?7.4:5.6+.11*((J+Index)%4);
        const FVector V=F*Half;
        const FVector P=Arc(A,0.),Q=Arc(B,0.),R=Arc(B,1.),S=Arc(A,1.);
        const FColor Tint=Key?Gold:Shade(Stone,1.06-.07*((Index*J+J*J)%5));
        City.Quad(P-V,Q-V,R-V,S-V,Tint);
        City.Quad(S+V,R+V,Q+V,P+V,Tint);
        City.Quad(P-V,P+V,Q+V,Q-V,Dark);
        City.Quad(S-V,R-V,R+V,S+V,Shade(Stone,.75));
        City.Quad(P-V,S-V,S+V,P+V,Dark);
        City.Quad(Q+V,R+V,R-V,Q-V,Dark);
        for(double Face:{-1.,1.})
        {
            const FVector Inset=F*((Half+.05)*Face);
            City.Quad(Arc(A,.2)+Inset,Arc(B,.2)+Inset,Arc(B,.37)+Inset,Arc(A,.37)+Inset,
                      Glow,EMat::Lamp);
            City.Quad(Arc(A,.66)+Inset,Arc(B,.66)+Inset,Arc(B,.76)+Inset,Arc(A,.76)+Inset,
                      Gold,EMat::Metal);
        }
        if((J%3)==0)
            City.Quad(P-V*.74-Up(.09),P+V*.74-Up(.09),Q+V*.74-Up(.09),Q-V*.74-Up(.09),Glow,EMat::Lamp);
        const double Xmin=FMath::Min(Q|Side,R|Side),Xmax=FMath::Max(P|Side,S|Side);
        const double Lower=FMath::Min(P.Z,Q.Z),Upper=FMath::Max(R.Z,S.Z);
        const FVector Center=F*(Pivot|F)+Side*(.5*(Xmin+Xmax))+Up(.5*(Lower+Upper));
        City.D.Wall(Center,FVector(2.*Half,Xmax-Xmin,Upper-Lower),F,false);
        City.D.Floor(S-V,R-V,R+V,S+V,ESurface::Gravel);
    }
}

static void Wreck(FCity& City,FVector P,FVector F,double Scale)
{
    const FVector Side=Right(F);
    const auto Point=[&](double X,double Y,double Z)
    {
        return P+(F*X+Side*Y+Up(Z))*Scale;
    };
    const FColor Rust=RGB(0xA5543B),Iron=RGB(0x47545D),Paint=RGB(0xB7D3C4),Lamp=RGB(0x64FDDF);
    constexpr double Stations[]={-55.,-44.,-20.,15.,34.,47.,58.};
    constexpr double Beam[]={7.,11.,11.,11.,10.,7.,.16};
    constexpr double Deck[]={16.,15.,14.,14.,15.,17.,20.};
    for(int32 I=1;I<7;++I)
    {
        const double X=Stations[I-1],Y=Stations[I],A=Beam[I-1],B=Beam[I],H=Deck[I-1],K=Deck[I];
        City.Quad(Point(X,-A,H),Point(Y,-B,K),Point(Y,B,K),Point(X,A,H),Iron);
        for(double S:{1.,-1.})
        {
            const FVector U=Point(X,S*A,H),V=Point(Y,S*B,K);
            City.Quad(U,V,Point(Y,S*B*.72,-2.),Point(X,S*A*.72,-2.),I%2==1?Rust:Shade(Rust,.85));
            City.Quad(U,V,V+Up(.92*Scale),U+Up(.92*Scale),Paint);
            if(I==3 || I==4)
                for(double Xp=X+2.;Xp<Y;Xp+=4.1)
                {
                    const FVector Hole=Point(Xp,S*(A+(B-A)*(Xp-X)/(Y-X)),11.);
                    City.Pole(Hole-Side*(S*Scale),Hole+Side*(S*.13*Scale),.77*Scale,.77*Scale,Iron,7);
                    City.Pole(Hole+Side*(S*.12*Scale),Hole+Side*(S*.19*Scale),.61*Scale,0.,Lamp,7,EMat::Lamp);
                }
        }
        City.D.Wall(Point(.5*(X+Y),0.,.25*(H+K)),FVector(Y-X,A+B,.5*(H+K))*Scale,F);
    }
    City.Box(Point(-55.,0.,7.),FVector(.4,14.,18.)*Scale,Iron,EMat::Matte,F);
    City.Solid(Point(-31.,0.,19.),FVector(22.,18.,10.)*Scale,Paint,EMat::Matte,F);
    City.Box(Point(-26.,0.,24.3),FVector(18.,22.,1.4)*Scale,Iron,EMat::Matte,F,true);
    City.Solid(Point(-27.,0.,27.),FVector(12.,19.8,4.)*Scale,Iron,EMat::Matte,F);
    for(double S:{-1.,1.})
    {
        City.Text(Point(-31.,S*9.1,19.),Side*S,TEXT("MOSAIC"),2.9,Rust,EMat::Matte);
        for(int32 K=-2;K<=2;++K)
            City.Box(Point(-27.+2.25*K,S*10.,27.),FVector(1.95,.3,2.)*Scale,
                     K==-1?Lamp:RGB(0x18394C),K==-1?EMat::Lamp:EMat::Gloss,F);
        City.Pole(Point(21.,S*4.,14.),Point(10.,S*4.,32.),.61*Scale,.33*Scale,Paint,6);
        City.Pole(Point(10.,S*4.,32.),Point(12.,S*4.,16.),.07,.07,Iron,4);
    }
    City.Pole(Point(-31.,0.,28.),Point(-39.,-6.,44.),.68*Scale,.31*Scale,Iron,7);
    City.Pole(Point(-39.,-6.,44.),Point(-39.,-6.,45.),.68,.57,Lamp,6,EMat::Lamp);
    City.Pole(Point(-38.,0.,24.),Point(-38.,0.,33.),2.3*Scale,1.94*Scale,Rust,8);
    City.Pole(Point(-38.,0.,33.),Point(-38.,0.,34.),2.*Scale,2.*Scale,Iron,8);
    for(int32 I=0;I<4;++I)
    {
        const FVector C=Point(-10.+I*11.,I%2?3.:-4.,16.);
        const FVector Axis=Az(.14*I)*F.X+Right(Az(.14*I))*F.Y;
        City.Solid(C,FVector(10.,4.4,4.)*Scale,I%2==0?RGB(0xAD9947):Rust,EMat::Matte,Axis);
        for(double S:{-1.,1.})
            for(int32 K=-4;K<=4;++K)
                City.Box(C+(Axis*double(K)+Right(Axis)*(S*2.2))*Scale,FVector(.14,.17,4.)*Scale,Iron,EMat::Matte,Axis);
    }
}

static void Garden(FCity& City,FVector At,FRandomStream& Rand)
{
    At.Z=City.D.Bed(At.X,At.Y);
    if(At.Z>-55.) return;
    City.Boulder(At,Rand.FRandRange(4.5f,8.5f),false);
    for(int32 J=0;J<2;++J)
    {
        const FVector Point=At+Az(J*4.7+At.X)*Rand.FRandRange(8.f,18.f);
        City.Boulder(Point,Rand.FRandRange(2.f,5.f),false);
    }
    FRandomStream Fans(Rand.RandRange(1,1000000));
    if(!City.Owner) return;
    const FColor Coral[]={RGB(0xE03C5E),RGB(0xFFBA37),RGB(0x5952CC),RGB(0x21C9A6)};
    const FColor Glow[]={RGB(0xFF6F92),RGB(0xFFE480),RGB(0x8884FF),RGB(0x41FFD9)};
    for(int32 J=0;J<5;++J)
    {
        const double Angle=J*1.28+At.X;
        const FVector Branch=Az(Angle),R=Right(Branch);
        const FVector Root=At+Branch*Fans.FRandRange(6.f,13.f)-Up(.6);
        const double Height=Fans.FRandRange(4.f,12.f);
        const int32 Hue=Fans.RandRange(0,3);
        FVector Next=Root;
        for(int32 K=0;K<3;++K)
        {
            const FVector Prev=Next;
            Next+=Up(Height/3.)+Branch*Fans.FRandRange(-.7f,.8f);
            City.Pole(Prev,Next,.56-K*.12,.45-K*.115,Coral[Hue],4);
            const double S=(K+J)%2?-1.:1.;
            const FVector End=Next+R*(S*Height*.29)-Up(Height*.08);
            const FVector Tip=End+Up(Height*.25)+R*(S*.45);
            City.Pole(Prev,End,.31,.24,Coral[Hue],4);
            City.Pole(End,Tip,.27,.21,Coral[Hue],4);
            City.Pole(Tip,Tip+Up(.75),.36,0.,Glow[Hue],5,EMat::Lamp);
        }
        City.Pole(Next,Next+Up(.83),.37,0.,Glow[Hue],5,EMat::Lamp);
        for(int32 K=0;K<3;++K)
        {
            const FVector Start=Root+Branch*(3.5+.8*K)+R*K;
            const FVector X=Start+Up(4.)-Branch*.68+R*1.3;
            const FVector Y=X+Up(Fans.FRandRange(1.f,6.f))+Branch;
            City.Quad(Start-R*.68,Start+R*.68,X+R*.34,X-R*.34,RGB(0x388A5D));
            City.Tri(X-R*.34,X+R*.34,Y,RGB(0x99D96A));
        }
    }
}

void FCity::Reef()
{
    // Gates are also used in Tools/Events.py. The open two ends on each side
    // give the submarine time to dive into the arcade and climb out of it.
    const FVector Gates[]={
        FVector(-2630.,2700.,-9.),
        FVector(-2400.,2690.,-15.),
        FVector(-2160.,2700.,-25.),
        FVector(-1940.,2800.,-34.),
        FVector(-1790.,3020.,-33.),
        FVector(-1750.,3250.,-27.),
        FVector(-1890.,3450.,-17.),
        FVector(-2130.,3530.,-15.),
        FVector(-2390.,3480.,-22.),
        FVector(-2590.,3320.,-32.),
        FVector(-2720.,3080.,-35.),
        FVector(-2710.,2890.,-24.),
    };
    FRandomStream Rand(390483),Canopy(223511);
    Detail=1;
    Wreck(*this,FVector(-1871.,3150.,-60.),Az(1.39),1.);
    Wreck(*this,FVector(-690.,-1865.,-60.),Az(-.23),.86);
    for(int32 I=0;I<12;++I)
    {
        const FVector P=Gates[I],Q=Gates[(I+1)%12],F=(Q-Gates[(I+11)%12]).GetSafeNormal2D();
        Detail=1;
        if(P.Z< -20.) Arcade(*this,P,F,I);
        School(FMath::Lerp(P,Q,.55)+Right((Q-P).GetSafeNormal2D())*(I%2?-19.:19.)-Up(3.),I);
        Detail=2;
        for(double S:{1.,-1.})
        {
            Garden(*this,P+Right(F)*(S*70.),Rand);
            const double Along=Canopy.FRandRange(.29f,.75f);
            Garden(*this,FMath::Lerp(P,Q,Along)+Right((Q-P).GetSafeNormal2D())*(S*Canopy.FRandRange(64.f,110.f)),Rand);
        }
    }
    Detail=2;
    for(int32 I=0;I<18;++I)
    {
        const double X=-1440.+I*131.;
        const double Y=-2115.+FMath::Abs(X-180.)*.13;
        if(I%2==1) School(FVector(X,Y+(I%4==1?24.:-24.),-31.+FMath::Abs(X+480.)*.011),I+12);
        for(double S:{-1.,1.})
            Garden(*this,FVector(X,Y+S*Canopy.FRandRange(71.f,109.f),-60.),Rand);
    }
    Detail=0;
}
}
