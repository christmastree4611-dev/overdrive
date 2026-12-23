#include "IslandMirador.h"
#include "IslandCanopy.h"

namespace OD::Aurora::Mirador
{
namespace
{
constexpr double Plaza=Peak-.03;
struct FLookout
{
    FHill& Site;
    FCity& City;
    FIslandData& Data;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Glass=RGB(0x386481),Copper=RGB(0xBE7443),Stone=RGB(0xBAA78D);
    const FColor Slate=RGB(0x536171),White=RGB(0xF7F1E5),Pearl=RGB(0xC1D4D2);
    const FColor Dark=RGB(0x18263B),Gold=RGB(0xF9C96F),Tide=RGB(0x5BE5DD);

    void Rail(FVector A,FVector B,double Height=1.16)
    {
        const double L=FVector::Dist2D(A,B);
        const int32 Posts=FMath::Max(1,FMath::CeilToInt(L/3.72));
        for(int32 K=0;K<=Posts;++K)
        {
            const FVector P=FMath::Lerp(A,B,double(K)/Posts);
            City.Pole(P,P+Up(Height),.083,.068,Dark,5);
        }
        City.Pole(A+Up(Height),B+Up(Height),.084,.084,Copper,6,EMat::Metal);
        City.Pole(A+Up(.43),B+Up(.43),.049,.049,Slate,5);
        Data.Wall((A+B)*.5+Up(Height*.47),FVector(L,.22,Height+.16),(B-A).GetSafeNormal2D(),false);
    }

    void Mount()
    {
        // The observation deck straddles a sharp shoulder. Recessed piers
        // carry both ends down into the actual surveyed bed.
        City.Solid(FVector(-99.,1305.,170.1),FVector(83.,63.,17.42),Stone,EMat::Matte,East,false);
        for(double S:{-1.,1.})
        {
            const FVector Side(-99.,1305.+S*39.,Plaza);
            City.Box(Side-Up(3.1),FVector(104.7,5.84,2.88),Slate,EMat::Matte,East,true);
            City.Box(Side-Up(1.36)+South*(S*3.05),FVector(106.,.38,.21),Gold,EMat::Lamp);
            for(int32 I=-3;I<=3;++I)
            {
                const FVector O=Side+East*(I*15.7);
                const double Height=FMath::Max(8.,Plaza-Data.Bed(O.X,O.Y)+6.);
                City.Solid(O-Up(Height*.5+3.65),FVector(3.2,4.18,Height),Slate,EMat::Matte,East,false);
                for(double D:{-1.,1.})
                    City.Pole(O-Up(10.),O+East*(6.21*D)-Up(4.39),.68,.48,Stone,6);
            }
            Rail(Side+South*(S*2.45)-East*52.21,Side+South*(S*2.45)+East*52.21);
            for(double D:{-1.,1.})
            {
                const FVector End(-99.+D*52.12,1305.,Plaza);
                Rail(End+South*(S*41.21),End+South*(S*9.11));
            }
        }
        City.Slab(FVector(-99.,1341.42,Plaza+.046),FVector(104.92,9.22,.232),Stone);
        for(int32 K=0;K<10;++K)
        {
            const FVector A(-105.+K*5.36,1320.,Peak+.036);
            City.Stripe(A,A+South*13.,.164,White);
            City.Stripe(A,A+East*1.16,.18,White);
            if(K<9)
            {
                City.Solid(A+East*2.68+South*11.71+Up(.013),FVector(3.09,.376,.22),Slate);
                City.Box(A+East*2.68+South*11.71+Up(.148),FVector(2.1,.41,.045),Gold);
            }
        }
        City.Paint(FVector(-119.,1324.,Peak+.041),South,TEXT("P"),4.21,White);
        for(double X:{-144.,-117.,-91.,-63.})
        {
            const FVector O(X,1344.66,Plaza+.162);
            const FVector F=Az(1.39-.008*(X+100.)),W=Right(F);
            City.Pole(O,O+Up(.18),.39,.32,Slate,9);
            City.Pole(O+Up(.18),O+Up(1.42),.168,.124,Copper,8,EMat::Metal);
            const FVector View=O+Up(1.49);
            City.Box(View,FVector(.59,.32,.24),Slate,EMat::Metal,W);
            for(double S:{-1.,1.})
            {
                const FVector Axis=View+W*(S*.15);
                City.Pole(Axis-F*.32,Axis+F*.34,.063,.115,Dark,8);
                City.Pole(Axis+F*.34,Axis+F*.375,.117,.012,Glass,8,EMat::Glass);
                City.Pole(Axis-F*.28,Axis-F*.36,.091,.021,Dark,8);
            }
            Data.Wall(O+Up(.72),FVector(.49,.37,1.64),W,false);
        }
        for(double X:{-149.,-138.,-128.,-118.,-108.})
        {
            const FVector O(X,1330.,Plaza);
            City.Solid(O+Up(.45),FVector(3.3,3.6,.94),Stone);
            Canopy::Pine(City,O+Up(.94),6.6+.63*FMath::Cos(X),.67);
        }
    }

    void Observatory()
    {
        const FVector O(-92.,1281.,Plaza),Shoulder=O+Up(9.61);
        const FVector F=Az(-1.21),R=Right(F);
        City.Pole(O,Shoulder,12.38,11.91,Stone,32);
        City.Pole(O+Up(4.91),O+Up(8.61),12.27,12.26,Glass,32,EMat::Glass);
        City.Pole(Shoulder-Up(1.),Shoulder-Up(.23),12.44,12.84,Dark,32);
        City.Pole(Shoulder-Up(.21),Shoulder,12.91,12.91,Tide,32,EMat::Lamp);
        City.Pole(Shoulder,Shoulder+Up(.19),12.91,.0,Dark,32);
        for(int32 I=0;I<32;++I)
        {
            const FVector N=Az(2.*PI*(I+.5)/32.);
            const FVector Column=O+N*12.23;
            City.Pole(Column+Up(4.61),Column+Up(8.71),.124,.173,White,5);
            Data.Wall(O+N*11.7+Up(4.8),FVector(1.57,2.68,9.6),N,false);
        }
        const auto Dome=[&](double U,double V,double Radius)
        {
            const double A=.248+(2.*PI-.496)*U,P=V*1.561;
            return Shoulder+(F*FMath::Cos(A)+R*FMath::Sin(A))*(Radius*FMath::Cos(P))+Up(Radius*FMath::Sin(P));
        };
        // Bright ribs reveal the rotation track from the valley below.
        constexpr int32 Segments=38,Rings=12;
        for(int32 I=0;I<Segments;++I)
            for(int32 J=0;J<Rings;++J)
            {
                const double A=double(I)/Segments,B=double(I+1)/Segments,T=double(J)/Rings,U=double(J+1)/Rings;
                const FVector L=Dome(A,T,12.63),K=Dome(B,T,12.63),M=Dome(B,U,12.63),Q=Dome(A,U,12.63);
                City.Quad(L,K,M,Q,I%4?White:Pearl,EMat::Metal);
                Data.Floor(L,K,M,Q);
                if(I%4==0) City.Pole(L,Q,.073,.069,Slate,5,EMat::Metal);
                if(I==0||I==Segments-1)
                {
                    const double Edge=I==0?A:B;
                    const FVector Start=Dome(Edge,T,12.68),End=Dome(Edge,U,12.68);
                    City.Quad(Start,End,Dome(Edge,U,11.46),Dome(Edge,T,11.46),Copper,EMat::Metal);
                    City.Pole(Start,End,.23,.21,Copper,6,EMat::Metal);
                }
            }
        const FVector Axis=(F+Up(.525)).GetSafeNormal();
        City.Pole(Shoulder,Shoulder+Axis*16.87,1.67,1.44,Dark,16,EMat::Metal);
        for(double D:{8.32,12.88,15.71,16.71})
            City.Pole(Shoulder+Axis*D,Shoulder+Axis*(D+.23),1.68,1.68,Copper,16,EMat::Metal);
        City.Pole(Shoulder+Axis*16.87,Shoulder+Axis*16.91,1.44,0.,Glass,18,EMat::Glass);
        City.Pole(Shoulder+Up(12.44),Shoulder+Up(12.71),.47,.16,Gold,9,EMat::Lamp);
        City.Board(O+South*12.11+Up(5.),South,17.77,2.21,TEXT("MIRADOR"),Dark,Gold);
        City.Box(O+South*12.33+Up(1.95),FVector(4.61,.39,3.85),Glass,EMat::Glass);
        for(double X:{-2.37,0.,2.37})
            City.Box(O+South*12.64+Up(1.95)+East*X,FVector(.14,.24,3.84),Dark,EMat::Metal);
        City.Box(O+South*13.03+Up(3.8),FVector(7.18,3.1,.24),Copper,EMat::Metal,East,true);
        City.Box(O+South*14.31+Up(3.63),FVector(6.41,.41,.14),Gold,EMat::Lamp,East,true);
        if(City.Owner) Data.StreetLight(O+South*13.81+Up(3.41),Gold,291.f,12.6f);
    }

    void Terrace()
    {
        const FVector O(-131.,1281.5,Plaza),Top=O+Up(5.6);
        City.Solid(O+Up(2.39),FVector(22.,17.41,4.99),Glass,EMat::Glass);
        City.Slab(Top-Up(.36),FVector(24.,20.2,.72),Stone);
        for(int32 K=-4;K<=4;++K)
            City.Box(O+East*(2.69*K)+Up(2.43),FVector(.26,17.86,4.94),Dark,EMat::Metal);
        City.Board(O+South*10.24+Up(4.97),South,16.16,2.11,TEXT("SUMMIT  CAFE"),Dark,Tide);
        City.Box(O+South*9.14+Up(3.86),FVector(22.3,1.41,.16),Gold,EMat::Lamp,East,true);
        Rail(Top+FVector(-11.77,-9.81,0.),Top+FVector(-11.77,9.81,0.));
        Rail(Top+FVector(11.77,-9.81,0.),Top+FVector(11.77,-7.91,0.));
        Rail(Top+FVector(11.77,-2.91,0.),Top+FVector(11.77,9.81,0.));
        for(double S:{-1.,1.})
        {
            const FVector End=Top+South*(9.81*S);
            Rail(End-East*11.77,End+East*11.77);
        }
        const FVector Bottom(-107.8,1276.,Plaza);
        constexpr int32 Risers=21;
        for(int32 J=0;J<Risers;++J)
        {
            const double H=5.6*(J+1)/Risers,Tread=11.2/Risers;
            const FVector Step=Bottom-East*(Tread*(J+.5));
            City.Slab(Step+Up(H*.5),FVector(Tread,4.12,H),J%2?Pearl:Stone);
            if(J%4==0) City.Box(Step+Up(H-.068)+East*(Tread*.5),FVector(.051,3.97,.065),Gold,EMat::Lamp);
        }
        for(double S:{-1.,1.})
        {
            const FVector A=Bottom+South*(S*2.11);
            City.Pole(A+Up(1.21),A-East*11.21+Up(6.81),.081,.081,Copper,6);
            for(int32 J=0;J<=20;J+=4)
            {
                const FVector P=A-East*(.56*J)+Up(.28*J);
                City.Pole(P,P+Up(1.21),.067,.067,Dark,5);
            }
        }
        for(double X:{-7.61,-1.32,5.36})
        {
            const FVector Table=Top+East*X+South*2.;
            City.Pole(Table,Table+Up(3.41),.084,.068,Slate,7);
            City.Pole(Table+Up(.87),Table+Up(.97),1.21,1.22,Copper,10);
            City.Pole(Table+Up(.97),Table+Up(.98),1.22,0.,White,10);
            City.Pole(Table+Up(2.78),Table+Up(3.58),2.41,0.,X>0.?Site.Orange:Site.Green,10);
            Data.Wall(Table+Up(.54),FVector(1.58,1.58,1.14),East,false);
            for(int32 I=0;I<3;++I)
            {
                const FVector N=Az(2.*PI*I/3.),Seat=Table+N*1.67;
                City.Box(Seat+Up(.32),FVector(.41,.44,.62),Slate,EMat::Metal,N);
                City.Box(Seat+Up(.65),FVector(.64,.82,.12),Copper,EMat::Matte,N);
                City.Box(Seat+N*.31+Up(.99),FVector(.09,.74,.71),Copper,EMat::Matte,N);
            }
        }
    }
};
}

void Lookout(FHill& Hill)
{
    FLookout Perch{Hill,Hill.City,Hill.Data};
    Perch.Mount();
    Perch.Observatory();
    Perch.Terrace();
}
}
