#include "IslandCanopy.h"
#include "IslandMirador.h"

namespace OD::Aurora::Canopy
{
namespace
{
// Share the smooth-lit perimeter of each whorl. A trunk and three
// irregular branch skirts need 32 vertices, including every tip.
struct FSapling
{
    FCity& City;
    FProcMeshSection& Mesh;
    FSapling(FCity& In,FVector P):City(In),Mesh(In.Section(P,EMat::Matte)) {}

    void Stem(FVector P,FVector Q,double R,FColor Bark)
    {
        uint32 Base[4],Top[4];
        for(int32 I=0;I<4;++I)
        {
            const FVector D=Az(I*PI*.5+.32);
            Base[I]=City.Vertex(Mesh,P+D*R,D,Shade(Bark,.76));
            Top[I]=City.Vertex(Mesh,Q+D*(R*.64),D,Bark);
        }
        for(int32 I=0;I<4;++I)
        {
            const int32 J=(I+1)%4;
            Mesh.ProcIndexBuffer.Append({Base[I],Top[J],Base[J],Base[I],Top[I],Top[J]});
        }
    }

    template<int32 N>
    void Tier(FVector A,FVector B,double R,double T,FColor Leaf)
    {
        const uint32 Peak=City.Vertex(Mesh,B,Up(1.),Shade(Leaf,1.19));
        uint32 Points[N];
        for(int32 I=0;I<N;++I)
        {
            const FVector F=Az(T+I*(2.*PI/N));
            const double Skirt=FMath::Cos(I*2.713+T*7.33);
            const FVector Edge=A+F*(R*(1.+.141*Skirt))-Up(R*.139*Skirt);
            Points[I]=City.Vertex(Mesh,Edge,(F+Up(.39)).GetSafeNormal(),Shade(Leaf,.84+.104*Skirt));
        }
        for(int32 I=0;I<N;++I)
            Mesh.ProcIndexBuffer.Append({Points[I],Peak,Points[(I+1)%N]});
    }

    void Crown(FVector O,double R,double Twist,FColor Leaf)
    {
        constexpr int32 Sides=8;
        const uint32 Bottom=City.Vertex(Mesh,O-Up(R*.78),-Up(1.),Shade(Leaf,.39));
        const uint32 Tip=City.Vertex(Mesh,O+Up(R*1.17),Up(1.),Shade(Leaf,1.24));
        uint32 Base[Sides],Top[Sides];
        for(int32 I=0;I<Sides;++I)
        {
            const double T=Twist+I*(2.*PI/Sides),U=FMath::Sin(I*2.179+Twist*13.);
            const FVector F=Az(T),G=Az(T+.254);
            const FVector A=O+F*(R*(.97+.12*U))-Up(R*(.18+.17*U));
            const FVector B=O+G*(R*(.66-.08*U))+Up(R*(.61+.16*U));
            Base[I]=City.Vertex(Mesh,A,(F-Up(.23)).GetSafeNormal(),Shade(Leaf,.61+.12*U));
            Top[I]=City.Vertex(Mesh,B,(G+Up(.88)).GetSafeNormal(),Shade(Leaf,1.01+.14*U));
        }
        for(int32 I=0;I<Sides;++I)
        {
            const int32 J=(I+1)%Sides;
            Mesh.ProcIndexBuffer.Append({Bottom,Base[I],Base[J],Base[I],Top[J],Base[J],
                                         Base[I],Top[I],Top[J],Top[I],Tip,Top[J]});
        }
    }
};
}

void Pine(FCity& City,FVector P,double H,double Tint)
{
    if(!City.Owner) return;
    const double Twist=Tint*6.819+.039*P.X;
    const double R=H*(.188+.031*FMath::Cos(Twist));
    const FVector Lean=Az(Twist)*(H*.056);
    const FColor Leaf=Mix(RGB(0x204C3A),RGB(0x639349),Tint);
    FSapling Tree(City,P);
    Tree.Stem(P-Up(.83),P+Up(.41*H),H*.023,RGB(0x675144));
    for(int32 K=0;K<3;++K)
    {
        const FVector F=P+Up(H*(.168+.209*K))+Lean*(K*.29);
        Tree.Tier<7>(F,F+Up(H*.414)+Lean*.34,R*(1.-K*.186),Twist+.49*K,Shade(Leaf,.85+.108*K));
    }
}

void Oak(FCity& City,FVector P,double H,FColor Hue,double Phase,bool Fork)
{
    if(!City.Owner) return;
    const FVector Direction=Az(Phase);
    const FVector Crown=P+Up(H*.674)+Direction*(H*.073);
    FSapling Tree(City,P);
    Tree.Stem(P-Up(.77),Crown,H*.023,RGB(0x775341));
    Tree.Crown(Crown,H*.339,Phase,Hue);
    if(!Fork) return;
    const FVector Side=Crown-Direction*(H*.304)-Up(H*.092);
    Tree.Stem(P+Up(H*.24),Side,H*.013,RGB(0x785849));
    Tree.Crown(Side,H*.217,Phase+1.041,Shade(Hue,1.094));
}

void Build(FCity& City)
{
    if(!City.Owner) return;
    FRandomStream Plants(636197);
    struct FGrove
    {
        double X,Y,Width,Height;
        int32 Clusters,Trees,First,Last;
    };
    constexpr FGrove Shapes[]={
        {-2551.,705.,793.,858.,168,11,30,30},    // Cedar Ridge
        {-1398.,749.,558.,959.,109,9,49,49},     // Cedar Headwall
        {-715.,727.,1449.,945.,151,8,29,29},     // Mirador
        {3662.,-3880.,1550.,884.,119,8,118,120}  // Starling
    };
    const FColor Spring=RGB(0x98B543),Pale=RGB(0xC7C468),Dark=RGB(0x284F3C);
    const FColor Ember=RGB(0xBB6136),Lime=RGB(0x83AA63),Evergreen=RGB(0x307360);
    const FColor Stem=RGB(0x7F654B),Birch=RGB(0xBEAE96);
    for(int32 Zone=0;Zone<int32(UE_ARRAY_COUNT(Shapes));++Zone)
    {
        const FGrove& Grove=Shapes[Zone];
        for(int32 K=0;K<Grove.Clusters;++K)
        {
            const FVector O(Grove.X+Grove.Width*Plants.FRand(),Grove.Y+Grove.Height*Plants.FRand(),0.);
            const bool Needles=(Zone!=3&&K%4<2)||Zone==2;
            const double Radius=Plants.FRandRange(13.f,31.f);
            const FColor Leaf=K%17==0?Ember:K%5==0?Lime:K%3==0?Spring:Evergreen;
            for(int32 J=0;J<Grove.Trees;++J)
            {
                const double Phase=K*3.108+J*2.4,Spread=Radius*FMath::Sqrt(double(J)/Grove.Trees);
                FVector P=O+Az(Phase)*Spread;
                FVector N;
                P.Z=City.D.Bed(P.X,P.Y,&N);
                if(P.Z<3.4||N.Z<.79||(Zone==2&&P.Z>119.)) continue;
                if(Zone==0&&(P.Y<730.||P.Y>1572.)&&FMath::Abs(P.X+2100.)<42.) continue;
                if(Zone==2&&P.Y<764.&&FMath::Abs(P.X)<39.) continue;
                if(!City.Open(P,Zone==3?42.:8.7,Grove.First,Grove.Last)) continue;
                if(Zone==2&&Mirador::Reserved(P,4.7)) continue;
                const double Height=Plants.FRandRange(6.4f,13.7f);
                const double ShadeValue=Plants.FRand();
                if(Needles&&J%4!=2)
                    Pine(City,P,Height,ShadeValue);
                else
                {
                    FSapling Tree(City,P);
                    const FVector Branch=Az(Phase)*(.079*Height);
                    const FVector Center=P+Branch+Up(.646*Height);
                    Tree.Stem(P-Up(.58),Center,.021*Height,K%5?Stem:Birch);
                    const FColor Hue=Mix(Leaf,Dark,.09+.41*ShadeValue);
                    Tree.Crown(Center,Height*.341,Phase,Hue);
                    if(!J)
                        Tree.Crown(Center+Branch*3.-Up(Height*.114),Height*.231,Phase+.91,Mix(Hue,Pale,.28));
                }
            }
        }
    }

    // Small plants and gravel pockets stream with the approaching driver.
    // Each group follows the bank's own normal at the outer shoulder.
    City.Detail=2;
    const FColor Rock=RGB(0x88877A),Sun=RGB(0xDEC454);
    for(int32 RoadID:{29,30,49})
    {
        const auto& Path=City.Map.Roads[RoadID];
        const double Width=City.Map.RoadWidths[RoadID]*.5;
        for(int32 I=5;I<Path.Num()-5;++I)
        {
            const FVector F=(Path[I+1]-Path[I-1]).GetSafeNormal2D();
            const double S=I%2?1.:-1.;
            const FVector R=Right(F)*S;
            for(int32 J=0;J<3;++J)
            {
                const double Away=Plants.FRandRange(4.91f,12.81f);
                FVector P=Path[I]+R*(Width+Away)+F*Plants.FRandRange(-4.1f,4.1f);
                FVector N;
                P.Z=City.D.Bed(P.X,P.Y,&N);
                if(P.Z<2.94||FMath::Abs(P.Z-Path[I].Z)>9.1||N.Z<.57) continue;
                if(!City.Open(P,2.,RoadID,RoadID)) continue;
                if((I+2*J)%5==0)
                {
                    const double Size=Plants.FRandRange(.28f,1.18f);
                    City.Pole(P-N*(Size*.75),P+N*(Size*.37),Size,Size*.62,Rock,5);
                    City.Pole(P+N*(Size*.37),P+N*(Size*.58),Size*.62,0.,Shade(Rock,1.18),5);
                    continue;
                }
                const double W=Plants.FRandRange(.44f,1.39f);
                for(int32 K=0;K<7;++K)
                {
                    const FVector D=Az(I*.619+K*2.39);
                    const FVector A=P-N*.17+D*(W*.21),B=P+D*(W*.85)+N*(W*(.96-.088*K));
                    const FVector L=Right(D)*(W*.18);
                    City.Tri(A-L,B,A+L,Mix(Dark,K>4?Spring:Lime,Plants.FRand()));
                    if((I+K)%23==0)
                        City.Tri(B-L*.54,B+L*.54,B+N*(W*.19),Sun);
                }
            }
        }
    }
    City.Detail=0;
}
}
