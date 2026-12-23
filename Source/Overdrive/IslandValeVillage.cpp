#include "IslandVale.h"

namespace OD::Aurora::Vale
{
// Parcels are stored as XY centres and a horizontal radius. Leave the crop
// approaches and the runway clear even on a crosswind landing.
bool FValley::Available(FVector P,double Radius) const
{
    const double X=P.X-CenterX;
    if(X>52.-Radius&&P.Y>751.-Radius) return false;
    if(X>258.-Radius&&P.Y>601.-Radius) return false;
    for(const FVector& Site:Parcels)
        if(FVector::DistSquared2D(P,Site)<FMath::Square(Radius+Site.Z)) return false;
    return Clear(P,Radius);
}

namespace
{
struct FVillage
{
    FValley& Town;
    FCity& City;
    FIslandData& Land;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Navy=RGB(0x2D434A),Roof=RGB(0x384D59),Berry=RGB(0xA54835);
    const FColor Clay=RGB(0xB86337),Timber=RGB(0x785444),Honey=RGB(0xF0B34B);
    const FColor Cream=RGB(0xFAEFCC),Leaf=RGB(0x476841),Green=RGB(0x377364);
    const FColor Chalk=RGB(0xDDD7BE),Stone=RGB(0x908679),Glass=RGB(0x658199);
    const FColor Amber=RGB(0xF6B96D),White=RGB(0xFFF8EA);
    FRandomStream Gen{452065};

    explicit FVillage(FValley& In):Town(In),City(In.City),Land(In.Data) {}

    FVector Site(double X,double Y,double R)
    {
        const FVector Base=At(X,Y,Land.Bed(CenterX+X,Y));
        Town.Parcels.Add(FVector(Base.X,Y,R));
        return Base;
    }

    void Roofline(FVector Base,FVector Out,double Depth,double Width,double Height,FColor Dye,FColor Wall)
    {
        const FVector X=Out*(Depth+.81),Y=Right(Out)*(Width+.73);
        const FVector Tip=Base+Up(Height);
        City.Quad(Base-X-Y,Tip-Y,Tip+Y,Base-X+Y,Dye);
        City.Quad(Tip-Y,Base+X-Y,Base+X+Y,Tip+Y,Shade(Dye,.92));
        City.Pole(Tip-Y,Tip+Y,.23,.23,Shade(Dye,.77),4);
        for(double S:{-1.,1.})
        {
            const FVector Edge=Base+X*S;
            City.Box(Edge-Up(.12),FVector(.35,Width*2.+1.71,.38),Cream,EMat::Matte,Out);
            City.Tri(Base-X+Y*S,Base+X+Y*S,Tip+Y*S,Wall);
            City.Pole(Base-X+Y*S,Tip+Y*S,.16,.16,Cream,4);
            City.Pole(Base+X+Y*S,Tip+Y*S,.16,.16,Cream,4);
        }
    }

    void House(FVector Base,FVector Out,int32 I,int32 Style)
    {
        const bool Store=I%5==0;
        const int32 Stories=Store?2:(I%3==0?1:2);
        const double Height=3.94*Stories+.63,Depth=Store?7.3:6.14,Width=Store?9.2:7.91;
        const FColor Color[]={RGB(0xE7C163),RGB(0xDFD0AC),RGB(0xC8956A),RGB(0xF0DFB4),
                              RGB(0x8CB4A1),RGB(0xE8A380),RGB(0xDAD5CB),RGB(0xAEC0BD)};
        const FColor Skin=Color[(I+Style*3)%8];
        const FColor Shutter=I%3==0?Green:I%3==1?Navy:Berry;
        const FColor Tiles=Style==1?(I%2?Clay:Berry):(I%2?Roof:Green);
        const FVector X=Out,Y=Right(X);
        const auto P=[&](double DX,double DY,double DZ){return Base+X*DX+Y*DY+Up(DZ);};
        const auto Block=[&](FVector Q,double A,double B,double C,FColor Hue,EMat M=EMat::Matte)
        {
            City.Box(Q,FVector(A,B,C),Hue,M,X);
        };
        City.Solid(P(0.,0.,Height*.5-1.39),FVector(Depth*2.,Width*2.,Height+2.78),Skin,EMat::Matte,Out);
        Block(P(0.,0.,-.77),Depth*2.+.38,Width*2.+.47,3.26,Stone);
        Roofline(P(0.,0.,Height),Out,Depth,Width,Store?3.:4.9,Tiles,Skin);
        Block(P(-1.8,Width*.52,Height+3.14),1.28,1.52,5.7,Timber);
        Block(P(-1.8,Width*.52,Height+6.),1.62,1.78,.33,Chalk);
        const int32 Last=City.Detail;
        City.Detail=1;
        for(double S:{-1.,1.})
        {
            Block(P(Depth+.08,S*(Width-.08),Height*.5),.4,.48,Height,Cream);
            Block(P(0.,(Width+.06)*S,3.12),Depth*1.29,.13,1.83,Glass,EMat::Glass);
            Block(P(0.,(Width+.11)*S,3.12),.31,.18,2.13,Cream);
        }
        if(Stories==2) Block(P(0.,0.,4.46),Depth*2.+.31,Width*2.+.37,.21,Cream);
        for(int32 J=0;J<Stories;++J)
            for(int32 T=-1;T<=1;++T)
            {
                const bool Door=J==0&&T==0;
                const double W=Store&&J==0?4.26:2.17;
                const double Y1=T*Width*.625;
                const double Z=Door?1.76:J*3.88+2.67;
                const double H=Door?3.55:1.95;
                Block(P(Depth+.097,Y1,Z),.19,W+.47,H+.32,Cream);
                const FVector Pane=P(Depth+.176,Y1,Z);
                Block(Pane,.18,W,H,Door?Shutter:Glass,Door?EMat::Matte:EMat::Glass);
                if(Door)
                {
                    Block(Pane+Up(.61)+X*.12,.13,1.34,1.47,Glass,EMat::Glass);
                    Block(Pane+X*.19+Y*.87-Up(.42),.13,.15,.44,Honey,EMat::Metal);
                }
                else
                {
                    if((I+T+J)%3)
                    {
                        City.Detail=3;
                        Block(Pane+X*.121,.08,W-.12,H-.12,Amber,EMat::Lamp);
                        City.Detail=1;
                    }
                    Block(Pane+X*.161,.09,.124,H,Cream);
                    Block(Pane+X*.149,.13,W,.121,Cream);
                    if(!Store)
                        for(double S:{-1.,1.})
                            Block(Pane+Y*(S*(W*.5+.56)),.19,.58,H*.96,Shutter);
                }
            }
        if(Store)
        {
            const TCHAR* Shop[]={TEXT("ORCHARD FRUIT"),TEXT("RIDGE DAIRY"),TEXT("FLOUR MILL"),TEXT("VALE GOODS")};
            City.Board(P(Depth+.41,0.,4.99),X,Width*1.67,1.54,Shop[Style],Shutter,Cream);
            for(int32 T=-5;T<=5;++T)
            {
                const double DY=T*1.45;
                const FVector Top=P(Depth+.23,DY,4.2),Tip=P(Depth+3.16,DY,3.46);
                const FColor Dye=(T%2)?Shutter:Cream;
                City.Quad(Top-Y*.727,Tip-Y*.727,Tip+Y*.727,Top+Y*.727,Dye);
                City.Quad(Tip-Y*.727,Tip+Y*.727,Tip+Y*.727-Up(.41),Tip-Y*.727-Up(.41),Dye);
            }
        }
        else
        {
            Block(P(Depth+1.51,0.,3.86),3.5,5.77,.29,Tiles);
            for(double S:{-1.,1.}) Block(P(Depth+2.67,2.48*S,1.53),.26,.28,4.52,Cream);
        }
        City.Detail=Last;
    }

    void Street(int32 Road,FVector Center,double Radius,int32 Style)
    {
        const auto& Lane=Town.Route[Road];
        int32 I=0;
        for(int32 J=3;J<Lane.Path.Num()-3;J+=2)
        {
            const FVector P=Lane.Path[J];
            if(FVector::DistSquared2D(P,Center)>Radius*Radius) continue;
            const FVector X=Lane.RightEdge[J].GetSafeNormal2D();
            for(double S:{-1.,1.})
            {
                const FVector O=P+X*(S*(Lane.Half+Gen.FRandRange(17.f,28.f)));
                const double Z=Land.Bed(O.X,O.Y);
                if(Z<7. || FMath::Abs(P.Z-Z)>4.5||FMath::Abs(O.Y-Canal(O.X-CenterX))<83.) continue;
                if(!Town.Available(O,15.6)) continue;
                House(Site(O.X-CenterX,O.Y,16.),-X*S,I,Style);
                if(I%3==0)
                {
                    const FVector Verge=P+X*(S*(Lane.Half+4.8));
                    if(Town.Clear(Verge,3.8))
                        City.Loose(FVector(Verge.X,Verge.Y,Land.Bed(Verge.X,Verge.Y)),
                                    EProp::Lamp,-X*S);
                }
                ++I;
            }
        }
    }

    void Junctions()
    {
        const auto Marker=[&](double X,double Y,FVector Face,const TCHAR* Word,FColor Hue)
        {
            const FVector O=At(X,Y,Land.Bed(X+CenterX,Y));
            if(O.Z<3.5||!Town.Clear(O,6.44)) return;
            Town.Parcels.Add(FVector(O.X,O.Y,6.44));
            const FVector Side=Right(Face);
            City.Board(O+Up(3.15),Face,10.6,2.52,Word,Hue,Cream);
            City.Board(O+Up(3.15)-Face*.33,-Face,10.6,2.52,TEXT("GOLDEN VALE"),Navy,Cream);
            for(double S:{-1.,1.})
            {
                const FVector P=O+Side*(S*3.84)-Face*.19;
                City.Solid(P+Up(.91),FVector(.39,.41,3.06),Timber,EMat::Matte,Face,false);
                City.Box(P+Up(1.54),FVector(.46,.44,.55),Honey,EMat::Lamp,Face);
            }
        };
        Marker(798.,622.,East,TEXT("<< SKYSEED"),Green);
        Marker(775.,577.,East,TEXT("MILLRACE >"),Green);
        Marker(529.,566.,East,TEXT("<< FIELD"),Green);
        Marker(549.,653.,-South,TEXT("CITY >"),Navy);
        Marker(266.,766.,-South,TEXT("FARM >"),Green);
        Marker(104.,704.,South,TEXT("CITRUS >"),Berry);
        Marker(-435.,473.,South,TEXT("FARMSTEAD"),Berry);
        Marker(-406.,306.,-East,TEXT("ORCHARD"),Green);
        Marker(-525.,-390.,-South,TEXT("HIGH VALE"),Green);
        Marker(315.,-690.,South,TEXT("DAIRY"),Berry);
        City.Paint(At(500.,627.,12.074),South,TEXT("SKYSEED"),1.97,Cream);
        City.Paint(At(795.,600.,12.084),-East,TEXT("VALE  1"),1.67,Cream);
        // Kilometre markers distinguish the paved loop from the dirt stage.
        for(int32 ID=1;ID<=2;++ID)
        {
            const auto& Lane=Town.Route[ID];
            double Arc=0.;
            int32 Number=1;
            for(int32 J=1;J<Lane.Path.Num()-1;++J)
            {
                const FVector P=Lane.Path[J];
                Arc+=FVector::Dist2D(Lane.Path[J-1],P);
                if(Arc<Number*1000.||Number>9||FMath::Abs(P.Y-Canal(P.X-CenterX))<113.) continue;
                const FVector F=(P-Lane.Path[J-1]).GetSafeNormal2D();
                const FVector Q=P+Right(F)*(Lane.Half+8.);
                const double FloorZ=Land.Bed(Q.X,Q.Y);
                if(FloorZ<4.||!Town.Available(Q,3.38)) continue;
                TCHAR Sign[]={TCHAR(ID==1?'V':'R'),' ',TCHAR('0'+Number),0};
                City.Loose(FVector(Q.X,Q.Y,FloorZ),EProp::Sign,Right(F),Sign);
                ++Number;
            }
        }
    }

    void Sailmill(double X,double Y,double Height)
    {
        const FVector P=Site(X,Y,24.),Top=P+Up(Height);
        City.Pole(P-Up(2.7),Top,10.,6.18,Chalk,10);
        City.Pole(P+Up(6.),P+Up(8.),9.76,9.34,Berry,10);
        City.Pole(Top-Up(3.13),Top,6.72,6.34,Timber,10);
        City.Pole(Top,Top+Up(8.64),7.74,.53,Roof,10);
        City.Pole(Top+Up(8.),Top+Up(10.87),.47,.22,Honey,6);
        Land.Wall(P+Up(Height*.5),FVector(15.,15.,Height+2.));
        const FVector Level=P+Up(11.);
        City.Pole(Level-Up(.7),Level,12.45,12.45,Berry,12);
        City.Pole(Level,Level+Up(.19),12.46,.001,Stone,12);
        for(int32 J=0;J<12;++J)
        {
            const FVector A=Az(J*PI/6.),B=Az((J+1)*PI/6.);
            City.Pole(Level+A*12.,Level+A*12.+Up(1.94),.16,.16,Cream,4);
            City.Pole(Level+A*12.+Up(1.94),Level+B*12.+Up(1.94),.13,.13,Cream,4);
            City.Pole(Level+A*11.4,Level+A*8.91-Up(3.),.23,.23,Timber,4);
            if(J%2==0)
                City.Box(P+A*7.5+Up(Height*.59),FVector(1.62,2.67,4.44),Navy,EMat::Glass,A);
        }
        const FVector Hub=Top-South*9.;
        City.Pole(Top,Hub,1.91,1.23,Timber,8);
        if(!City.Owner) return;
        const int32 Old=City.Detail,Key=City.PropKey;
        City.Detail=5;
        City.PropKey=Land.Attractions.Add({nullptr,Hub,0.,Y*.1,.39});
        for(int32 I=0;I<4;++I)
        {
            const FVector U(FMath::Cos(.5*PI*I),0.,FMath::Sin(.5*PI*I));
            const FVector V=South^U;
            City.Pole(-South*.13,U*20.5,.61,.28,Timber,6);
            City.Pole(U*6.+V*4.,U*20.6+V*4.,.13,.11,Berry,5);
            for(int32 J=0;J<6;++J)
            {
                const FVector A=U*(6.+J*2.41),B=A+U*2.25;
                City.Quad(A,B,B+V*3.11,A+V*3.11,J==5?Berry:Cream);
                City.Pole(A,A+V*4.1,.14,.14,Timber,4);
            }
        }
        City.Pole(South*.39,-South*.96,1.72,1.38,Berry,8);
        City.Pole(-South*.96,-South*1.47,1.41,0.,Honey,8);
        City.Detail=Old;
        City.PropKey=Key;
    }

    void Watermill()
    {
        const FVector P=Site(-548.,-74.,38.);
        City.Solid(P+Up(1.74),FVector(40.,20.,23.54),Timber,EMat::Matte,East);
        City.Box(P+Up(7.4),FVector(41.,21.4,12.6),Clay);
        Roofline(P+Up(13.7),South,10.3,20.6,7.52,Roof,Cream);
        for(double S:{-1.,1.})
        {
            City.Board(P+South*(10.91*S)+Up(9.13),South*S,31.8,4.21,TEXT("MILLRACE  FLOUR"),Timber,Cream);
            for(int32 I=-4;I<=4;++I)
                City.Box(P+South*(10.74*S)+East*(4.39*I)+Up(4.48),FVector(2.91,.26,2.93),Navy,EMat::Glass);
        }
        const FVector Center=At(-548.,-32.,7.14);
        City.Pole(Center-South*38.,Center+South*4.01,1.53,1.68,Timber,9);
        for(double S:{-1.,1.})
        {
            const FVector Beam=Center+East*(6.*S)-South*19.;
            City.Solid(Beam,FVector(.79,34.,1.22),Roof,EMat::Metal,East,false);
            City.Pole(Beam+South*12.,Beam+South*12.-Up(10.),.82,1.17,Stone,6);
        }
        Land.Wall(Center,FVector(15.,6.1,17.),East,false);
        if(!City.Owner) return;
        const int32 Old=City.Detail,Key=City.PropKey;
        City.Detail=5;
        City.PropKey=Land.Attractions.Add({nullptr,Center,0.,0.,-.37});
        for(int32 J=0;J<18;++J)
        {
            const double T=PI*J/9.;
            const FVector A(FMath::Cos(T),0.,FMath::Sin(T)),B(FMath::Cos(T+PI/9.),0.,FMath::Sin(T+PI/9.));
            for(double S:{-1.,1.})
            {
                const FVector Hub=South*(S*3.);
                City.Pole(Hub+A*8.,Hub+B*8.,.41,.41,Berry,5);
                if(J%2==0) City.Pole(Hub,Hub+A*8.,.44,.29,Timber,4);
            }
            const FVector L=South*3.34;
            City.Quad(A*7.31-L,A*7.31+L,A*9.21+L,A*9.21-L,Clay);
            City.Pole(A*9.21-L,A*9.21+L,.22,.22,Cream,4);
        }
        City.Detail=Old;
        City.PropKey=Key;
    }
};
}

void FValley::Villages()
{
    FVillage Town(*this);
    // Keep the curved lead-ins to the four drive-through barns open.
    for(FVector P:{At(-212.,671.,38.),At(-156.,884.,33.),At(276.,236.,38.),At(-343.,318.,33.)})
        Parcels.Add(P);
    Town.Watermill();
    Town.Sailmill(-273.,832.,32.);
    Town.Sailmill(-479.,-704.,31.);
    Town.Sailmill(191.,-790.,40.);
    Town.Sailmill(-661.,605.,31.);
    Town.Junctions();
    Town.Street(1,At(-413.,389.,0.),166.,0);
    Town.Street(1,At(151.,-900.,0.),181.,1);
    Town.Street(1,At(-548.,-68.,0.),146.,2);
    Town.Street(1,At(530.,206.,0.),116.,3);
    Town.Street(2,At(130.,363.,0.),81.,0);
    Town.Street(2,At(-328.,-301.,0.),115.,1);
}
}
