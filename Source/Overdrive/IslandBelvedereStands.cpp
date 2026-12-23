#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
namespace
{
struct FPavilion
{
    FDowns& V;
    FCity& City;
    FIslandData& Land;
    const FColor Copper=RGB(0xB06940),Bunting=RGB(0xF4C551),Port=RGB(0x813729),Cream=RGB(0xEFE4C0);
    const FColor Bottle=RGB(0x254B3C),Fern=RGB(0x42705C),Shadow=RGB(0x34433E),Sky=RGB(0x6F9DC1);
    const FColor Warm=RGB(0xFFE3A6),Steel=RGB(0x758682),Salt=RGB(0xC7C1A8);

    void Crowd(FVector Base,FVector Out,int32 Bays,int32 Rows,FRandomStream& Seat)
    {
        if(!City.Owner) return;
        const FVector F=Right(Out);
        const FColor Cloth[]={V.Scarlet,Port,V.White,Sky,Bunting,V.Navy,Fern,Steel,Cream};
        const FColor Skin[]={RGB(0xEDB388),RGB(0xAB6E4F),RGB(0x985731),RGB(0xF6D2AF)};
        City.Detail=1;
        for(int32 Row=0;Row<Rows;Row+=2)
            for(int32 K=0;K<Bays;++K)
            {
                const FVector Center=Base-Out*(Row*1.28+.77)+Up(3.12+Row*.685)+F*((K+.5-Bays*.5)*24.);
                for(int32 J=0;J<12;++J)
                {
                    const double Chance=Seat.FRand();
                    if(Chance<.17) continue;
                    const FVector O=Center+F*((J-5.5)*1.76+Seat.FRandRange(-.47f,.47f));
                    const double Height=Seat.FRandRange(.56f,.89f);
                    const FVector Waist=F*.262,Shoulder=F*.334,H=F*.147;
                    const FVector Neck=O+Up(Height)+Out*.091;
                    const FColor Coat=Cloth[(K+J+Row)%9],Tone=Skin[(2*K+Row+J)%4];
                    City.Quad(O-Waist,O+Waist,Neck+Shoulder,Neck-Shoulder,Coat);
                    City.Quad(O+Waist,O-Waist,Neck-Shoulder,Neck+Shoulder,Shade(Coat,.67));
                    City.Quad(Neck-H,Neck+H,Neck+H+Up(.264),Neck-H+Up(.264),Tone);
                    City.Quad(Neck-H+Up(.21),Neck+H+Up(.21),Neck+F*.115+Up(.339),Neck-F*.115+Up(.339),V.Iron);
                    if(Chance<.81) continue;
                    const FVector Arm=Neck+Shoulder*.86,Hand=Arm+F*.216+Up(.47);
                    City.Quad(Arm-F*.067,Arm+F*.067,Hand+F*.059,Hand-F*.059,Tone);
                    if(Chance>.928) City.Tri(Hand,Hand+F*.57+Up(.09),Hand+Up(.36),Row%3?Cream:V.Scarlet);
                }
            }
        City.Detail=0;
    }

    void Stand(FVector Front,FVector Out,int32 Bays,bool Grand,const TCHAR* Name)
    {
        const FVector F=Right(Out);
        const int32 Rows=Grand?16:9;
        const double Span=Bays*24.,Depth=Rows*1.28,Top=3.42+.685*Rows;
        const FVector Root=Front-Out*Depth;
        Land.Wall(Front-Out*(Depth*.5)+Up(2.28),FVector(Span,Depth,18.4),F,false);
        City.Box(Front-Out*(Depth*.5)-Up(9.17),FVector(Span,Depth,19.24),V.Stone,EMat::Matte,F);
        City.Box(Front+Up(1.23),FVector(Span,1.03,2.66),Bottle,EMat::Matte,F);
        City.Box(Front+Up(2.44),FVector(Span,1.31,.22),Bunting,EMat::Matte,F);
        City.Box(Root+Up(Top*.49),FVector(Span,.77,Top),V.Brick,EMat::Matte,F);
        for(int32 I=0;I<Rows;++I)
        {
            const double Height=2.51+.685*I;
            const FVector Q=Front-Out*(.76+1.28*I);
            City.Box(Q+Up(.5*Height),FVector(Span,1.31,Height),Salt,EMat::Matte,F);
            for(int32 J=0;J<Bays;++J)
            {
                const FVector Seat=Q+F*((J+.5-Bays*.5)*24.)+Up(Height+.25);
                const FColor Hue=(I/4+J)%2?Bottle:Fern;
                City.Box(Seat,FVector(21.86,.91,.49),Hue,EMat::Matte,F);
            }
        }
        FRandomStream Spectators(FMath::RoundToInt(Front.X*3.41+Front.Y));
        Crowd(Front,Out,Bays,Rows,Spectators);
        const double Rise=Grand?7.24:5.11;
        for(int32 I=0;I<=Bays;++I)
        {
            const FVector Base=Root+F*(24.*I-Span*.5);
            const FVector Heel=Base+Up(Top+Rise);
            const FVector Tip=Heel+Out*(Depth+2.01)-Up(.93);
            City.Pole(Base-Up(1.3),Heel,.41,.28,Bottle,7);
            City.Pole(Heel,Tip,.327,.21,Copper);
            City.Pole(Heel-Up(4.),Tip-Out*3.41,.236,.13,Bottle);
            City.Pole(Heel,Heel+Up(5.28),.148,.084,Steel);
            City.Pole(Heel+Up(4.67),Tip-Out*2.13,.076,.062,Steel,5);
            City.Pole(Tip-Up(2.76),Tip+Up(1.61),.23,.23,Cream,6);
            City.Box(Tip+Up(1.61),FVector(.79,.82,.29),Warm,EMat::Lamp,F);
            if(I%2==1)
            {
                const FVector M=Tip+Up(4.26);
                City.Pole(Tip+Up(1.66),M+Up(2.81),.083,.065,Bottle);
                City.Quad(M+Up(.41),M+F*3.91,M+F*3.91+Up(1.96),M+Up(2.37),I%4>1?V.Scarlet:Fern);
                City.Quad(M+Up(.41),M+F*3.91,M+F*3.91+Up(.35),M+Up(.76),Cream);
            }
            if(I==0) continue;
            const FVector Offset=F*24.;
            const FVector Face=Tip-Offset*.5;
            // A shallow barrel vault in each bay. The edge has a
            // separate depth and underside so it reads from the grid.
            const double ArcHeight=Grand?3.73:2.63;
            for(int32 K=0;K<9;++K)
            {
                const double T=K/9.,Next=(K+1)/9.;
                const FVector A=Tip-Offset*T+Up(ArcHeight*FMath::Sin(T*PI));
                const FVector B=Tip-Offset*Next+Up(ArcHeight*FMath::Sin(Next*PI));
                const FVector Behind=Heel-Tip;
                const FColor Color=K%3?Cream:Salt;
                City.Quad(B,A,A+Behind,B+Behind,Color);
                City.Quad(A-Up(.57),B-Up(.57),B+Behind-Up(.57),A+Behind-Up(.57),Shadow);
                City.Quad(A,B,B-Up(.59),A-Up(.59),Copper);
                City.Pole(A-Up(.612),B-Up(.612),.073,.073,Warm,5,EMat::Lamp);
                if(K%3==0)
                    City.Pole(A-Up(.68),A+Behind-Up(.68),.094,.094,Fern,5);
            }
            City.Box(Face-Up(1.57),FVector(24.4,.684,1.73),Bottle,EMat::Matte,F,true);
            City.Box(Face-Up(2.47),FVector(24.4,.83,.18),Bunting,EMat::Matte,F);
            City.Text(Face+Out*.371-Up(1.58),Out,I%2?Name:TEXT("B  A  C"),1.12,Cream);
            const FVector Banner=Front+F*(24.*(I-.5)-Span*.5)+Out*.57+Up(1.24);
            City.Text(Banner,Out,I%2?TEXT("BELVEDERE"):TEXT("EST  1931"),1.14,Warm);
            if(City.Owner&&Grand) Land.StreetLight(Face+Out*2.46-Up(3.),Warm,3182.f,39.f);
        }
    }

    void Build()
    {
        Stand(FVector(6446.,944.,32.),V.South,9,true,TEXT("MOTOR  CLUB"));
        Stand(FVector(6716.,944.,32.),V.South,9,true,TEXT("LAUREL"));
        Stand(FVector(6956.,944.,32.),V.South,9,true,TEXT("CROWN"));
        Stand(FVector(7511.,791.,64.),FVector(-.888,-.46,0.).GetSafeNormal2D(),5,false,TEXT("BOWL"));
        Stand(FVector(7519.,-609.,88.),-V.East,5,false,TEXT("NORTH  CAPE"));
        Stand(FVector(6507.,-943.,31.),FVector(.595,.804,0.).GetSafeNormal2D(),4,false,TEXT("THE  DELL"));
        Stand(FVector(5711.,-158.,83.),FVector(.941,-.34,0.).GetSafeNormal2D(),5,false,TEXT("HIGHLANDS"));
        Stand(FVector(5790.,883.,35.),FVector(.879,-.476,0.).GetSafeNormal2D(),4,false,TEXT("ROSE"));
    }
};
}

void Grandstands(FDowns& Venue)
{
    FPavilion Club{Venue,Venue.City,Venue.Land};
    Club.Build();
}
}
