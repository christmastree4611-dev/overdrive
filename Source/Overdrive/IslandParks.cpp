#include "IslandPrivate.h"

namespace OD::Aurora
{
// Irregular crowns share the same breakaway batches as lampposts. The
// canopy separates at the fork and tumbles independently of the trunk.
void FCity::ShadeTree(FVector P,double H,double Angle)
{
    const FColor Blossom[]={RGB(0xACD847),RGB(0x4B965D),RGB(0x81B948),RGB(0xF975AA),RGB(0xEC9E43)};
    const int32 Type=FMath::FloorToInt(Angle*13.)%5;
    const FColor Tint=Blossom[Type];
    for(int32 K=0;K<4;++K)
    {
        const bool Top=K==3;
        const FVector C=P+Up(H*(Top?.845:.672))+(Top?FVector::ZeroVector:Az(Angle+K*2.0944)*(.192*H));
        const double Radius=H*(Top?.248:.195);
        const FVector Cap=C+Up(Radius*.86),BasePoint=C-Up(Radius*.72);
        const auto Facet=[&](int32 I,bool Upper)
        {
            const double A=Angle+K+I*2.*PI/7.;
            return C+Az(A+(Upper?.23:0.))*(Radius*(.91+.13*FMath::Sin(3.*A)))+
                Up(Radius*((Upper?.34:-.34)+.16*FMath::Sin(5.*A)));
        };
        for(int32 I=0;I<7;++I)
        {
            const FVector A=Facet(I,false),B=Facet(I+1,false),E=Facet(I,true),F=Facet(I+1,true);
            const FColor Leaf=Shade(Tint,.82+.08*FMath::Cos(Angle+I)+.052*K);
            Tri(A,BasePoint,B,Shade(Leaf,.59));
            Quad(A,B,F,E,Leaf);
            Tri(E,F,Cap,Shade(Leaf,1.17));
        }
    }
}

void FCity::ParkFeatures(FVector Block)
{
    const FVector C=Block+Up(.196),East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Slate=RGB(0x344557),Ivory=RGB(0xE9EAD9),Jade=RGB(0x31E4BD),Gold=RGB(0xFFC02F);
    const FColor Rose=RGB(0xFF4171),Copper=RGB(0xAD5C34),Blue=RGB(0x1E93CD);
    constexpr int32 Count=72;
    const auto Angle=[&](int32 I){return Az(I*2.*PI/Count);};
    // The park walks double as short skid rings. Paths between the trees
    // connect them to each adjacent street without a kerb-height jump.
    for(int32 I=1;I<=Count;++I)
    {
        const FVector U=Angle(I-1),V=Angle(I);
        D.Floor(C+U*28.,C+U*36.,C+V*36.,C+V*28.);
    }
    for(int32 I=0;I<4;++I)
    {
        const FVector F=Az(.5*PI*I+.25*PI/3.);
        const FVector A=C+F*34.,B=C+F*77.;
        Stripe(A,B,9.,Ivory);
        D.Floor(A-Right(F)*4.5,B-Right(F)*4.5,B+Right(F)*4.5,A+Right(F)*4.5);
        for(double S:{-1.,1.})
        {
            const FVector Edge=C+F*55.+Right(F)*(S*7.);
            Loose(Edge,EProp::Bench,F);
            Light(Edge+F*4.,-Right(F)*S,6.4);
        }
    }
    if(Block.X<0.)
    {
        // The foundry park has a banked concrete bowl with six open ramps.
        const double Dist[]={.001,9.,13.,16.,18.,19.8,21.3,22.,23.};
        const double Z[]={0.,0.,.17,.68,1.42,2.6,4.18,5.73,5.73};
        for(int32 I=1;I<=Count;++I)
        {
            const auto Surface=[&](int32 A,int32 K)
            {
                const double Wave=FMath::Abs(FMath::Cos(A*6.*PI/Count));
                const double Height=Z[K]*Ramp(.42,.99,Wave);
                return C+Angle(A)*Dist[K]+Up(Height+.025);
            };
            for(int32 K=0;K<8;++K)
            {
                const FVector P=Surface(I-1,K),Q=Surface(I-1,K+1),R=Surface(I,K+1),T=Surface(I,K);
                const FColor Color=K==7?(I%3?Copper:Ivory):K==4?Blue:K%2?RGB(0x888E91):RGB(0x808789);
                Quad(P,Q,R,T,Color,EMat::Road);
                D.Floor(P,Q,R,T,ESurface::Stunt,.46f);
            }
            const FVector OuterA=Surface(I-1,8),OuterB=Surface(I,8);
            const FVector LowerA=C+Angle(I-1)*26.5,LowerB=C+Angle(I)*26.5;
            Quad(OuterA,LowerA,LowerB,OuterB,Slate);
            D.Floor(OuterA,LowerA,LowerB,OuterB,ESurface::Stunt);
            Pole(OuterA,OuterB,.12,.12,Gold,4,EMat::Lamp);
        }
        Paint(C+Up(.062),East,TEXT("FOUNDRY"),1.79,Ivory);
    }
    else if(Block.X>500.)
    {
        // Two free-spinning orbit sculptures at the Arts stop.
        Solid(C+Up(.81),FVector(13.,13.,1.62),Slate);
        for(int32 Layer=0;Layer<2;++Layer)
        {
            const FVector Hub=C+Up(13.)+South*(Layer?2.6:-2.6);
            Pole(Hub-Up(11.52),Hub,.63,.5,Slate,9);
            D.Wall(Hub-Up(5.8),FVector(.89,.89,12.6),East,false);
            Detail=5;
            PropKey=D.Attractions.Add({nullptr,Hub,0.,0.,Layer?.31:-.23});
            const auto Orbit=[&](int32 I,double R)
            {
                const double A=I*.04*PI;
                return FVector(R*FMath::Cos(A),1.55*FMath::Sin(A*3.),R*FMath::Sin(A));
            };
            for(int32 J=0;J<50;++J)
            {
                const FColor Hue=Layer?Rose:Jade;
                const double Radius=Layer?9.8:8.7;
                Pole(Orbit(J,Radius),Orbit(J+1,Radius),.29,.29,J%5==0?Ivory:Hue,5,EMat::Lamp);
                if(J%10==0)
                {
                    Pole(FVector::ZeroVector,Orbit(J,Radius),.5,.24,Hue,6,EMat::Metal);
                    Pole(Orbit(J,Radius),Orbit(J,Radius+1.48),.74,.03,Gold,6,EMat::Lamp);
                }
            }
            Detail=0;
        }
        for(int32 I=0;I<3;++I)
            Ring(C+Up(.025),10.+I*3.1,.42,I%2?Rose:Jade,48,EMat::Lamp);
    }
    else
    {
        // A shallow reflecting pool under the ballistic jets.
        Pole(C-Up(.1),C+Up(.5),15.76,15.76,Slate,64);
        Ring(C+Up(.5),14.94,.82,Ivory,64);
        Ring(C+Up(.42),0.,14.99,RGB(0x298CA9),64,EMat::Gloss);
        Pole(C+Up(.34),C+Up(1.1),4.57,3.27,Slate,32);
        Ring(C+Up(1.1),0.,3.27,Jade,32,EMat::Lamp);
        D.Wall(C+Up(.33),FVector(6.5,6.5,1.41));
        for(int32 I=0;I<32;++I)
        {
            const FVector F=Az(PI*(I+.5)/16.),R=Right(F);
            D.Wall(C+F*15.38+Up(.23),FVector(3.09,.78,.51),R);
        }
        if(Owner)
        {
            Detail=13;
            PropKey=0;
            D.Fountain.Center=C+Up(.48);
            for(int32 Jet=0;Jet<16;++Jet)
                for(int32 K=0;K<16;++K)
                {
                    const FVector P=Az(Jet*PI*.125)*4.+Up(K*.29);
                    Pole(P,P+Up(.32),.126,.09,K%4?RGB(0x96DDEE):Ivory,3,EMat::Gloss);
                }
            Detail=0;
        }
        for(int32 I=0;I<4;++I)
        {
            const FVector F=Az(I*PI*.5);
            D.StreetLight(C+F*3.+Up(8.6),Blue,448.f,18.f);
        }
    }
}
}

namespace OD
{
using namespace Aurora;

void FIslandData::FountainSpray(float Time,FVector ViewPos)
{
    auto* Mesh=Fountain.Mesh.Get();
    if(!Mesh||FVector::DistSquared(ViewPos,Fountain.Center)>275.*275.||
       FMath::Abs(Fountain.Last-Time)<.035f) return;
    Fountain.Last=Time;
    TArray<FVector>& P=Fountain.Positions;
    const auto* Section=Mesh->GetProcMeshSection(0);
    if(!Section||Section->ProcVertexBuffer.Num()!=16*16*12) return;
    P.SetNumUninitialized(16*16*12,EAllowShrinking::No);
    for(int32 J=0;J<16;++J)
    {
        const FVector F=Az(J*PI*.125),S=Right(F);
        const double Duration=J%2?2.02:2.82,Speed=9.15/Duration;
        for(int32 K=0;K<16;++K)
        {
            const double Age=FMath::Fmod(Time+K*Duration/16.+J*.177,Duration);
            const FVector C=F*(4.4+Speed*Age)+Up(4.905*Age*(Duration-Age));
            const FVector Dir=(F*Speed+Up(4.905*(Duration-2.*Age))).GetSafeNormal();
            const FVector R=Dir^S;
            const double Radius=.126-.062*Age/Duration;
            const int32 Start=(J*16+K)*12;
            for(int32 I=0;I<3;++I)
            {
                const double A=I*2.*PI/3.,B=(I+1)*2.*PI/3.;
                const FVector U=(S*FMath::Cos(A)+R*FMath::Sin(A))*Radius;
                const FVector V=(S*FMath::Cos(B)+R*FMath::Sin(B))*Radius;
                P[Start+I*4]=(C+U)*100.;
                P[Start+I*4+1]=(C+V)*100.;
                P[Start+I*4+2]=(C+Dir*.68+V*.65)*100.;
                P[Start+I*4+3]=(C+Dir*.68+U*.65)*100.;
            }
        }
    }
    Mesh->UpdateMeshSection(0,P,{},{},{},{});
}
}
