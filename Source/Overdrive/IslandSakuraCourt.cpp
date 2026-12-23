#include "IslandSakura.h"
#include "IslandCanopy.h"

namespace OD::Aurora::Sakura
{
namespace
{
const FColor Cedar=RGB(0x81351D),Lacquer=RGB(0xDB4122),Coral=RGB(0xF05828),Gold=RGB(0xF2BA50);
const FColor Ebon=RGB(0x291C23),Iron=RGB(0x213640),Slate=RGB(0x42626A),Copper=RGB(0x82A399);
const FColor Granite=RGB(0x949291),Parchment=RGB(0xF5DFB4),Sill=RGB(0x553730);

void Collar(FCity& City,FVector Base,double R)
{
    City.Pole(Base-Up(.05),Base+Up(.28*R),R*1.25,R*1.25,Granite,8,EMat::Masonry);
    City.Pole(Base+Up(.28*R),Base+Up(.94*R),R*1.13,R*.83,Iron,8,EMat::Slate);
    City.Pole(Base+Up(.94*R),Base+Up(1.04*R),R*.96,R*.96,Gold,8,EMat::Metal);
}

void Beds(FCity& City)
{
    FRandomStream Rand(90281);
    // Dwarf box, moss-covered stone and small clumps of flowering grass.
    // Keep the two paths and the low foreground of the pool open.
    const auto Border=[&](FVector P,double Scale,bool Rock)
    {
        const FVector A=P-Up(.12);
        if(Rock)
        {
            const FVector Peak=A+Up(Scale*.89)+FVector(.18,-.23,0.);
            City.Pole(A,Peak,Scale*1.12,Scale*.72,RGB(0x676668),7,EMat::Masonry);
            City.Pole(Peak,Peak+Up(Scale*.26),Scale*.74,.02,RGB(0x778E3A),7);
        }
        for(int32 K=0;K<5;++K)
        {
            const FVector F=Az(K*2.397);
            const FVector Root=A+F*(Scale*(Rock?1.11:.77));
            const double H=Scale*Rand.FRandRange(.89f,1.69f);
            const FColor Hue=Mix(RGB(0x164B39),RGB(0xA2BC40),Rand.FRand());
            Canopy::Oak(City,Root-Up(.24*H),H,Hue,K*1.81,false);
            const FVector Clump=P+F*(Scale*1.47);
            for(int32 J=0;J<9;++J)
            {
                const FVector D=Az(J*2.39);
                const FVector Tip=Clump+D*(.24+.022*J)+Up(Rand.FRandRange(.25f,.76f));
                const FVector Side=Right(D)*.052,Middle=(Clump+Tip)*.5+Up(.072);
                City.Quad(Clump,Middle-Side,Tip,Middle+Side,RGB(0x9CBB48));
                City.Quad(Clump,Middle+Side,Tip,Middle-Side,RGB(0x689548));
                if(J%4==0)
                {
                    const FColor Bloom=K%2?RGB(0xFEE1AC):RGB(0xBE85D3);
                    City.Pole(Tip-Up(.063),Tip+Up(.067),.082,.029,Bloom,5);
                }
            }
        }
    };
    for(int32 I=0;I<49;++I)
    {
        const double X=6350.+10.21*I;
        Border({X,2570.4,28.},Rand.FRandRange(.91f,1.74f),I%4==0);
        if(X<6538.||X>6695.)
            Border({X,2529.,28.},Rand.FRandRange(1.08f,1.74f),I%3==1);
    }
    for(int32 I=0;I<54;++I)
    {
        const double X=6540.+Rand.FRand()*158.,Y=2512.+Rand.FRand()*20.;
        if(FMath::Abs(X-6556.)<5.||FMath::Abs(X-6588.)<5.||FMath::Abs(X-6629.)<5.||
           FMath::Abs(X-6684.)<5.||FMath::Square(X-6608.)+FMath::Square(Y-2524.)<230.) continue;
        Border({X,Y,28.},Rand.FRandRange(.71f,1.61f),I%4==1);
    }
    for(int32 I=0;I<28;++I)
    {
        const double A=1.25+I*.17;
        const FVector P=FVector(6608.,2524.,28.)+Az(A)*13.83;
        if(P.Y>2534.4||P.X<6593.) continue;
        Border(P,Rand.FRandRange(.39f,.89f),I%5==0);
    }
    City.Detail=1;
    for(int32 I=0;I<180;++I)
    {
        const double X=6347.+Rand.FRand()*523.,Y=I%2?Rand.FRandRange(2405.f,2460.f):Rand.FRandRange(2630.f,2655.f);
        const double H=Rand.FRandRange(7.f,24.f);
        Canopy::Pine(City,{X,Y,28.},H,Rand.FRand());
    }
}

// The square hip is evaluated in one local frame per face. Curvature
// rises at the ridge and curls up again at each of the four corners.
void Hip(FCity& City,FVector Origin,double Span,double Height)
{
    constexpr int32 Strips=14,Rows=5;
    for(int32 Side=0;Side<4;++Side)
    {
        const FVector F=Az(.5*PI*Side),Y=Right(F);
        const auto Tile=[&](double U,double V)
        {
            const double R=Span*(.06+.94*V);
            const double Peak=FMath::Square(1.-V)+.13*(1.-V);
            const double Lip=.42*FMath::Square(U*U)*V*V*V;
            return Origin+(F+Y*U)*R+Up((Peak+Lip)*Height);
        };
        for(int32 J=0;J<Strips;++J)
        {
            const double U=-1.+2.*J/Strips,W=U+2./Strips;
            for(int32 K=0;K<Rows;++K)
            {
                const double V=double(K)/Rows,T=V+1./Rows;
                const FVector A=Tile(U,V),B=Tile(U,T),C=Tile(W,T),D=Tile(W,V);
                City.Quad(A,B,C,D,Shade(Slate,1.09-.07*K+.04*(J%3)),EMat::Slate);
                City.Quad(A-Up(.27),D-Up(.27),C-Up(.27),B-Up(.27),K==4?Cedar:Ebon,EMat::Timber);
                if(J==0)
                {
                    City.Pole(A,B,.18,.18,Copper,7,EMat::Metal);
                    if(K==Rows-1)
                    {
                        City.Pole(B,B+(F-Y)*.41+Up(.83),.2,.05,Gold,7,EMat::Metal);
                        City.Pole(B+Up(.1),B+Up(.74),.12,.24,Gold,6,EMat::Metal);
                    }
                }
            }
            const FVector A=Tile(U,1.),B=Tile(W,1.);
            City.Quad(A-Up(.3),B-Up(.3),B,A,Iron,EMat::Slate);
            City.Pole(A-Up(.24),B-Up(.24),.075,.075,Gold,5,EMat::Metal);
        }
        // Raised ridge tiles and ceramic end caps share a near-distance
        // tile with the rafters. The entire silhouette survives at range.
        const int32 Saved=City.Detail;
        City.Detail=2;
        const int32 Count=FMath::CeilToInt(2.*Span/.52);
        for(int32 J=1;J<Count;++J)
        {
            const double U=2.*J/Count-1.;
            const FVector A=Tile(U,1.),B=Tile(U,.78);
            City.Pole(A+F*.09,B,.094,.083,Copper,5,EMat::Slate);
            City.Pole(A+F*.088,A+F*.118,.128,.128,Iron,7,EMat::Slate);
            City.Pole(A+F*.119,A+F*.139,.054,.054,Gold,5,EMat::Metal);
            if(J%2==0) City.Pole(A-Up(.36),Tile(U,.56)-Up(.37),.115,.14,Coral,4,EMat::Timber);
        }
        City.Detail=Saved;
    }
    City.Box(Origin+Up(Height*1.13),FVector(Span*.17,Span*.17,.36),Iron,EMat::Slate);
}

// Shrines and the central tower use the same bay -> storey -> roof
// production. Shorter storeys lose a pair of bays as they taper.
void Pavilion(FCity& City,FVector P,double Width,int32 Floors)
{
    const double Plinth=Width+5.8;
    City.Solid(P+Up(.58),FVector(Plinth,Plinth,1.16),Granite,EMat::Masonry);
    City.Box(P+Up(1.18),FVector(Plinth+.32,Plinth+.32,.22),RGB(0xD2C5B2),EMat::Masonry);
    City.D.Wall(P+Up(.96+Floors*3.),FVector(Width,Width,6.*Floors),FVector::ForwardVector,false);
    if(!City.Owner) return;
    for(int32 Step=0;Step<7;++Step)
    {
        const double H=(Step+1)*.182;
        City.Box(P+FVector(0.,Plinth*.5+2.84-Step*.42,H*.5),FVector(6.52,.43,H),RGB(0xB9B5A7),EMat::Masonry);
    }
    FVector Base=P+Up(1.34);
    for(int32 Storey=0;Storey<Floors;++Storey)
    {
        const double R=Width*.5-Storey*1.04,H=Storey==0?5.36:4.15;
        const int32 Bays=R>=8.?7:R>=5.?5:3;
        const double Pitch=2.*R/Bays;
        City.Box(Base+Up(.12),FVector(2.*R+3.3,2.*R+3.3,.41),Sill,EMat::Timber);
        City.Box(Base+Up(H*.5),FVector(2.*R,2.*R,H),Parchment,EMat::Timber);
        for(int32 Side=0;Side<4;++Side)
        {
            const FVector F=Az(.5*PI*Side),Y=Right(F),O=Base+F*R;
            for(int32 I=0;I<=Bays;++I)
            {
                const FVector Post=O+Y*(Pitch*I-R);
                City.Pole(Post,Post+Up(H+.12),.24,.212,Lacquer,8,EMat::Timber);
                if(Storey==0) Collar(City,Post,.41);
                for(int32 K=0;K<3;++K)
                {
                    const FVector End=Post+Up(H-.74+.24*K);
                    City.Box(End+F*(K*.22),FVector(.72+.48*K,.62+.34*K,.19),K==1?Gold:Lacquer,EMat::Timber,F,true);
                }
                if(I==Bays) continue;
                const FVector Bay=Post+Y*(Pitch*.5);
                const bool Door=Storey==0&&I==Bays/2;
                const double S=Door?.33:1.04;
                City.Box(Bay+F*.06+Up((S+H-1.1)*.5),FVector(.145,Pitch-.51,H-1.1-S),
                         Door?Sill:RGB(0xF4AD56),Door?EMat::Timber:EMat::Paper,F);
                for(int32 K=-2;K<=2;++K)
                    City.Box(Bay+F*.158+Y*(K*(Pitch-.52)/5.)+Up((S+H-1.1)*.5),FVector(.09,.054,H-1.1-S),Ebon,EMat::Timber,F);
                if(Door)
                {
                    City.Pole(Bay+F*.2+Up(1.95),Bay+F*.245+Up(1.95),.39,.39,Gold,12,EMat::Metal);
                    City.Pole(Bay+F*.245+Up(1.95),Bay+F*.27+Up(1.95),.31,.31,Lacquer,12);
                }
                else if(!Storey||I==0||I==Bays-1)
                {
                    const FVector Lamp=Bay+F*2.01+Up(H-.94);
                    City.Pole(Lamp,Lamp+Up(1.49),.03,.03,Ebon,4);
                    Lantern(City,Lamp,.46,!Storey&&Side==1);
                }
            }
            for(double Z:{.81,H-1.06,H-.14})
                City.Box(O+Up(Z)+F*.12,FVector(.25,R*2.+1.5,.21),Lacquer,EMat::Timber,F,true);
            if(Storey>0)
            {
                const FVector Rail=O+F*1.46;
                for(double Z:{.64,1.32})
                    City.Box(Rail+Up(Z),FVector(.16,2.*R+3.2,.145),Coral,EMat::Timber,F);
                for(int32 K=0;K<Bays*2;++K)
                {
                    const FVector Joint=Rail+Y*((R+1.46)*(double(K)/Bays-1.));
                    City.Box(Joint+Up(.78),FVector(.14,.14,1.28),Lacquer,EMat::Timber);
                    City.Box(Joint+Up(1.46),FVector(.18,.18,.09),Gold,EMat::Metal);
                }
            }
        }
        const double Rise=2.22+.122*R;
        Hip(City,Base+Up(H+.15),R+3.68,Rise);
        Base+=Up(H+1.38);
        if(Storey==Floors-1)
        {
            const FVector Spire=Base+Up(Rise*1.13-1.19);
            const double Finial=Floors==1?2.74:7.4;
            City.Pole(Spire,Spire+Up(Finial),.31,.06,Gold,9,EMat::Metal);
            for(int32 K=0;K<9;++K)
                City.Pole(Spire+Up(.36+K*Finial*.084),Spire+Up(.54+K*Finial*.084),.84-.054*K,.22,Gold,10,EMat::Metal);
        }
    }
}
}

void Lantern(FCity& City,FVector P,double Radius,bool Light)
{
    if(!City.Owner) return;
    const int32 Saved=City.Detail;
    City.Detail=2;
    const auto Level=[&](double H){return P+Up(H*Radius);};
    for(int32 I=-3;I<3;++I)
    {
        const double U=I/3.,V=(I+1)/3.;
        const double R=Radius*(1.-.38*U*U),T=Radius*(1.-.38*V*V);
        City.Pole(Level(1.3*U),Level(1.3*V),R,T,Mix(RGB(0xFFD177),RGB(0xF65A22),FMath::Abs(U+V)*.53),10,EMat::Paper);
        City.Pole(Level(1.3*U-.026),Level(1.3*U+.026),R+.018,R+.018,Cedar,10);
    }
    City.Pole(Level(-.91),Level(.91),Radius*.42,Radius*.42,RGB(0xFFBC62),6,EMat::Lamp);
    for(double Sign:{-1.,1.})
        City.Pole(Level(Sign*1.28),Level(Sign*1.51),Radius*.71,Radius*.56,Iron,9,EMat::Metal);
    City.Pole(Level(-2.17),Level(-1.5),Radius*.16,Radius*.05,Lacquer,5,EMat::Timber);
    if(Light) City.D.StreetLight(P,RGB(0xFF9B54),580.f,11.f);
    City.Detail=Saved;
}

void Gate(FCity& City,FVector P,FVector Forward,double HalfSpan)
{
    const FVector Y=Right(Forward);
    const double H=HalfSpan*.91;
    for(double S:{-1.,1.})
    {
        const FVector A=P+Y*(HalfSpan*S),B=A+Up(H)-Y*(.71*S);
        City.D.Wall(A+Up(H*.5),FVector(1.32,1.36,H),Forward,false);
        if(!City.Owner) continue;
        City.Pole(A,B,.61,.49,Lacquer,12,EMat::Timber);
        Collar(City,A,1.05);
        City.Box(B-Up(.28),FVector(1.72,1.66,.36),Gold,EMat::Metal,Forward,true);
        City.Box(B-Up(.61),FVector(1.44,1.32,.35),Ebon,EMat::Timber,Forward,true);
        const FVector C=P+Y*(S*(HalfSpan-3.33))+Up(H-3.84);
        City.Pole(C,C+Up(1.91),.046,.046,Iron);
        Lantern(City,C,.74,true);
    }
    if(!City.Owner) return;
    City.Box(P+Up(H-1.96),FVector(1.02,2.*HalfSpan+3.97,.67),Lacquer,EMat::Timber,Forward,true);
    City.Box(P+Up(H),FVector(1.52,2.*HalfSpan+5.12,.64),Coral,EMat::Timber,Forward,true);
    City.Box(P+Up(H-.88),FVector(1.16,1.73,2.34),Gold,EMat::Metal,Forward,true);
    for(double S:{-1.,1.})
    {
        const FVector Sign=P+Up(H-.88)+Forward*(.592*S);
        City.Box(Sign,FVector(.12,1.51,2.06),Iron,EMat::Slate,Forward);
        for(int32 I=0;I<5;++I)
        {
            const double T=I*.4*PI;
            const FVector C=Sign+(Y*FMath::Cos(T)+Up(FMath::Sin(T)))*.336;
            City.Pole(C+Forward*(S*.064),C+Forward*(S*.11),.238,.238,Gold,8,EMat::Metal);
        }
    }
    const auto Eave=[&](double T){return P+Y*(T*(HalfSpan+3.84))+Up(H+.26+1.1*FMath::Square(T*T));};
    for(int32 J=0;J<22;++J)
    {
        const FVector A=Eave(J/11.-1.),B=Eave((J+1)/11.-1.);
        const FVector W=Forward*1.02,Top=Up(.49);
        City.Quad(A-W,B-W,B,A,Ebon,EMat::Timber);
        City.Quad(A,B,B+W,A+W,Ebon,EMat::Timber);
        City.Quad(A+W+Top,B+W+Top,B-W+Top,A-W+Top,Slate,EMat::Slate);
        for(double S:{-1.,1.})
        {
            const FVector U=A+W*S,V=B+W*S;
            City.Quad(U,V,V+Top,U+Top,Iron,EMat::Slate);
            City.Pole(U,V,.078,.078,Gold,5,EMat::Metal);
        }
    }
}

void BuildCourt(FCity& City)
{
    Pavilion(City,{6610.,2488.,28.},20.,5);
    Pavilion(City,{6556.,2496.,28.},12.,1);
    Pavilion(City,{6684.,2499.,28.},14.,2);
    Pavilion(City,{6749.,2598.,28.},16.,3);
    for(double Y:{2462.,2627.})
        City.D.Wall({6629.16,Y,29.45},FVector(328.64,.82,2.91));
    if(!City.Owner) return;
    const int32 Saved=City.Detail;
    City.Detail=2;
    for(double S:{-1.,1.})
    {
        const double Y=2550.+S*11.;
        for(int32 I=0;I<200;++I)
        {
            const FVector A(6311.+2.87*I,Y+S*1.63,28.);
            City.Box(A,FVector(2.86,3.26,.14),Shade(Granite,1.08+.037*(I%4)),EMat::Masonry);
            City.Box(A-FVector(0.,S*1.49,0.),FVector(2.84,.28,.23),Parchment,EMat::Masonry);
        }
        for(int32 I=0;I<29;++I)
        {
            const FVector A(6326.+I*19.34,Y+S*1.94,28.);
            if(FMath::Abs(A.X-6660.)<5.||FMath::Abs(A.X-6360.)<5.||FMath::Abs(A.X-6840.)<5.) continue;
            Collar(City,A,.52);
            City.Box(A+Up(1.96),FVector(.22,.22,3.92),Ebon,EMat::Timber);
            City.Box(A+Up(3.91),FVector(.26,2.04,.22),Lacquer,EMat::Timber);
            Lantern(City,A+FVector(0.,-.82*S,3.1),.451,true);
        }
    }
    for(double X:{6556.,6588.,6629.,6684.})
    {
        for(int32 I=0;I<21;++I)
            for(int32 J=-2;J<=2;++J)
                City.Box({X+J*1.33,2534.98-I*1.3,28.},FVector(1.305,1.274,.093),Shade(Granite,1.04+.042*((I+J+3)%5)),EMat::Masonry);
    }
    for(int32 I=0;I<95;++I)
        City.Box({6543.+I*1.62,2508.1,28.},FVector(1.594,3.3,.14),RGB(0xB2ACA1),EMat::Masonry);
    for(double Y:{2462.,2627.})
    {
        const int32 N=52;
        for(int32 I=0;I<N;++I)
        {
            const FVector A(6468.+I*6.32,Y,28.);
            City.Box(A+Up(.42),FVector(6.34,.85,.84),Granite,EMat::Masonry);
            City.Box(A+Up(1.71),FVector(6.32,.49,1.74),Parchment,EMat::Timber);
            City.Box(A+Up(2.75),FVector(6.33,.99,.33),Iron,EMat::Slate);
            City.Box(A+Up(1.55),FVector(.33,.67,2.36),Cedar,EMat::Timber);
        }
    }
    Beds(City);
    City.Detail=Saved;
}
}
