#include "IslandLumen.h"

namespace OD::Aurora::Lumen
{
namespace
{
struct FHighlands
{
    FCity& City;
    const FNetwork& Network;
    FRandomStream Trees{213888};
    const FVector East=FVector::ForwardVector;
    const FColor Bark=RGB(0x765138),Rock=RGB(0x535F69),Ledge=RGB(0x747D7D);
    const FColor Fern=RGB(0x417A59),Moss=RGB(0x83A94C),Leaf=RGB(0x85C166);
    const FColor Pine=RGB(0x285A4B),Peach=RGB(0xF48CA1),Plum=RGB(0xBD486A);

    FHighlands(FCity& InCity,const FNetwork& InPlan):City(InCity),Network(InPlan){}

    bool Clear(FVector P,double Margin) const
    {
        if(P.X>5163.&&FMath::Abs(P.Y-3390.23)<18.+Margin) return false;
        if(P.X<4388.||P.Z<4.) return false;
        if(P.Y>3091.&&P.Y<3175.&&P.X<5000.) return false;
        if(P.X>4820.&&P.X<5020.&&P.Y>2990.&&P.Y<3192.) return false;
        return !Network.Near(P,Margin);
    }

    // Wide, layered crowns viewed from the open cable-car windows. Both
    // conifers and flowering varieties use the same low-cost radial facets.
    void Crown(FVector Base,double H,double Angle,bool Flowers)
    {
        const FVector Stem=Base+Up(H*.57)+Az(Angle)*(.078*H);
        const FColor Color=Flowers?Mix(Peach,Plum,Trees.FRand()):Mix(Fern,Moss,Trees.FRand());
        City.Pole(Base-Up(.36),Stem,H*.029,H*.017,Bark,5);
        for(int32 J=0;J<3;++J)
        {
            const FVector Top=Stem+Az(Angle+J*2.1)*(H*.197)+Up(H*(.07+.054*J));
            const double Radius=H*(J==2?.256:.218);
            const FVector Peak=Top+Up(Radius*1.12),Root=Top-Up(Radius*.87);
            for(int32 I=0;I<6;++I)
            {
                const auto Side=[&](int32 K)
                {
                    const double T=Angle+K*PI/3.;
                    return Top+Az(T)*Radius+Up(.16*Radius*FMath::Cos(T*3.));
                };
                const FVector A=Side(I),B=Side(I+1);
                City.Tri(Root,B,A,Shade(Color,.63+.06*J));
                City.Tri(A,B,Peak,Shade(Color,1.+.09*J+.06*FMath::Cos(Angle+I)));
            }
        }
        if(H>11.) City.D.Wall(Base+Up(H*.31),FVector(.64,.64,H*.67),East,false);
    }

    void Columns(FVector Anchor,double Angle)
    {
        const FVector Along=Az(Angle);
        const int32 Count=Trees.RandRange(3,6);
        for(int32 I=0;I<Count;++I)
        {
            FVector P=Anchor+Along*((I-2)*4.16)+Right(Along)*Trees.FRandRange(-.9f,.9f);
            P.Z=City.D.Bed(P.X,P.Y);
            if(!Clear(P,9.5)) continue;
            const double H=Trees.FRandRange(4.5f,13.6f),W=Trees.FRandRange(2.3f,4.91f);
            const FVector Top=P+Up(H)+Right(Along)*(W*.28);
            City.Pole(P-Up(H*2.3),Top,W*1.42,W,Shade(Rock,.85+.09*I),6);
            City.Pole(Top,Top+Up(.55),W,W*.86,Ledge,6);
            City.Pole(Top+Up(.55),Top+Up(.82),W*.86,.015,I%3?Ledge:Fern,6);
            City.D.Wall(P,FVector(W*1.72,W*1.71,H*2.+.95),Along);
        }
    }

    void Grass(FVector P,double Height,double Angle)
    {
        for(int32 J=0;J<5;++J)
        {
            const FVector F=Az(Angle+J*2.4),R=Right(F);
            const FVector Stem=P+F*(.26*Height)-Up(.11);
            const FVector Tip=P+F*(Height*(.46+.11*J))+Up(Height*(1.-J*.11));
            City.Tri(Stem-R*(.16*Height),Stem+R*(.16*Height),Tip,J%2?Leaf:Fern);
        }
    }

    void Plant()
    {
        // Concentrate the taller trees into separate copses. Leave the
        // volcanic cliffs, switchback sightlines and gondola spans legible.
        const int32 OldDetail=City.Detail;
        City.Detail=0;
        for(int32 J=0;J<214;++J)
        {
            const double X=Trees.FRandRange(4374.f,5231.f),Y=Trees.FRandRange(2418.f,3820.f);
            FVector Anchor(X,Y,City.D.Bed(X,Y));
            if(!Clear(Anchor,2.4)) continue;
            const bool Blossom=J%9==0;
            const int32 Count=Trees.RandRange(5,13);
            for(int32 I=0;I<Count;++I)
            {
                const double Angle=I*2.4+J*1.72;
                FVector P=Anchor+Az(Angle)*(12.71*FMath::Sqrt(double(I)));
                FVector N;
                P.Z=City.D.Bed(P.X,P.Y,&N);
                if(!Clear(P,8.66)) continue;
                if(N.Z<.51)
                {
                    if(I==0) Columns(P,FMath::Atan2(N.X,-N.Y));
                    continue;
                }
                const double H=Trees.FRandRange(7.6f,17.9f);
                if(Blossom||I%3==0) Crown(P,H,Angle,Blossom);
                else City.Pine(P,H*1.19);
            }
        }

        // A lower line of bamboo-like shrubs and flowering trees makes
        // each hairpin readable from the cockpit without overhanging a lane.
        for(int32 ID:{1,3})
        {
            const auto& Road=Network.Roads[ID];
            for(int32 J=5;J<Road.Path.Num()-4;J+=3)
            {
                const FVector Base=Road.Path[J],R=Road.RightEdge[J].GetSafeNormal2D();
                if(Base.X<4400.) continue;
                for(double S:{-1.,1.})
                {
                    FVector P=Base+R*(S*(Road.Half+Trees.FRandRange(7.2f,12.71f)));
                    FVector N;
                    P.Z=City.D.Bed(P.X,P.Y,&N);
                    if(!Clear(P,5.68)||N.Z<.64) continue;
                    if((J/3+ID+int32(S))%4==0)
                        Crown(P,Trees.FRandRange(7.4f,12.9f),J*.71,J%5<2);
                    City.Detail=1;
                    for(int32 T=0;T<4;++T)
                    {
                        FVector Q=P+Right(R)*(T*1.21-2.13);
                        Q.Z=City.D.Bed(Q.X,Q.Y);
                        Grass(Q,Trees.FRandRange(.68f,1.92f),J+T*.62);
                    }
                    City.Detail=0;
                }
            }
        }
        City.Detail=OldDetail;
    }
};
}

void Hillsides(FCity& City,const FNetwork& Network)
{
    FHighlands Highlands(City,Network);
    Highlands.Plant();
}
}
