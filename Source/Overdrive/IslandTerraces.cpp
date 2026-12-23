#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FSkyDeck
{
    FCity& City;
    FVector P;
    FColor Cream=RGB(0xFFE7C5),Body=RGB(0x253348),Brass=RGB(0xDA9E50),Snow=RGB(0xF7FCF4);
    FVector East=FVector::ForwardVector,South=FVector::RightVector;

    void Resort(FColor Cloth)
    {
        const FVector O=P-South*1.7;
        // A shallow tiled sun shelf with a stainless rim. All three terraces
        // share the same landing surface as the existing concrete roof.
        City.Stripe(P-East*11.7,P+East*11.7,18.8,RGB(0xB48155));
        City.Stripe(O-East*10.9+Up(.018),O+East*10.9+Up(.018),12.9,Cream);
        City.Stripe(O-East*10.5+Up(.031),O+East*10.5+Up(.031),12.1,Body);
        City.Stripe(O-East*10.34+Up(.046),O+East*10.34+Up(.046),11.8,RGB(0x1894B1),EMat::Glass);
        City.Stripe(O-East*10.34+Up(.053),O-East*8.0+Up(.053),11.8,RGB(0x46D4D2),EMat::Glass);
        const FVector A=O-East*9.75+Up(.066);
        for(int32 I=0;I<3;++I)
            City.Stripe(A+East*(.74*I)-South*5.6,A+East*(.74*I)+South*5.6,.12,RGB(0xA9EDEE));
        // Caulk joints, recessed strip lights and pairs of deck chairs.
        for(int32 I=-21;I<=21;++I)
        {
            const FVector Q=P+South*(.436*I)+Up(.011);
            City.Stripe(Q-East*11.59,Q+East*11.59,.029,RGB(0x7C5139));
        }
        for(double S:{-1.,1.})
        {
            const FVector Rail=O+South*(6.25*S)+Up(.053);
            City.Stripe(Rail-East*10.4,Rail+East*10.4,.078,Cream,EMat::Lamp);
        }
        for(int32 I=-1;I<=1;++I)
        {
            const FVector Post=P+East*(7.5*I)+South*7.;
            City.Parasol(Post,2.95,Cloth);
            if(City.Owner) City.D.StreetLight(Post+Up(1.95),Cream,21.f,3.2f);
            for(double S:{-1.,1.})
            {
                const FVector Seat=Post+East*(1.37*S);
                City.Box(Seat+Up(.13),FVector(1.05,2.09,.24),Body);
                City.Box(Seat+Up(.33),FVector(1.08,2.15,.16),Cream);
                const FVector Back=Seat+South*.44+Up(.407);
                const FVector Rest=Back+South*.64+Up(.69);
                City.Quad(Back-East*.54,Back+East*.54,Rest+East*.54,Rest-East*.54,Cloth);
                City.Box(Seat-South*.39+Up(.419),FVector(1.09,.41,.018),Cloth);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector R=O+East*10.53+South*(S*.42);
            City.Pole(R,R+Up(.69),.045,.045,Brass,5);
            City.Pole(R+Up(.69),R-East*1.1+Up(.69),.045,.045,Brass,5);
            City.Pole(R-East*1.1+Up(.69),R-East*1.1,.045,.045,Brass,5);
        }
    }

    void Court(FColor Paint)
    {
        const FVector Face=P+Up(.046);
        const FColor Line=RGB(0xF8F3E5);
        City.Stripe(P-East*11.98,P+East*11.98,18.8,RGB(0x33495D));
        City.Stripe(P-East*10.7+Up(.021),P+East*10.7+Up(.021),13.2,Paint);
        City.Stripe(Face-South*6.64,Face+South*6.64,.103,Line);
        City.Ring(Face+Up(.018),1.6,.12,Line,26);
        for(double S:{-1.,1.})
        {
            const FVector A=Face+South*(S*6.59),B=Face+East*(S*10.66),C=B-East*(S*4.2);
            City.Stripe(A-East*10.7,A+East*10.7,.113,Line);
            City.Stripe(B-South*6.6,B+South*6.6,.114,Line);
            City.Stripe(B,C,4.4,Mix(Paint,Body,.47));
            City.Stripe(C-South*2.21+Up(.01),C+South*2.21+Up(.01),.115,Line);
            for(double Dir:{-1.,1.})
                City.Stripe(B+South*(Dir*2.16)+Up(.009),C+South*(Dir*2.16)+Up(.009),.11,Line);
            City.Ring(C+Up(.012),1.57,.1,Line,24);
            for(int32 I=0;I<20;++I)
            {
                const FVector U=Az(PI*(.5+I*.05))*S,V=Az(PI*(.55+I*.05))*S;
                City.Quad(B+U*5.64,B+U*5.76,B+V*5.76,B+V*5.64,Line);
            }
            const FVector Mast=B+East*(S*.76);
            City.Solid(Mast+Up(1.77),FVector(.39,.42,3.62),Body,EMat::Matte,East,false);
            City.Box(Mast-East*(S*.87)+Up(3.33),FVector(1.75,.22,.18),Body);
            const FVector Board=B-East*(S*.94)+Up(3.36);
            City.Box(Board,FVector(.09,1.77,1.),Snow);
            City.Box(Board-East*(.059*S),FVector(.04,.73,.57),Paint);
            City.Box(Board-East*(.088*S),FVector(.033,.58,.43),Snow);
            City.Ring(Board-East*(S*.36)-Up(.31),.25,.069,RGB(0xFE693F),12);
            const FVector Lantern=P+East*(10.71*S)+South*(8.16*S);
            City.Pole(Lantern,Lantern+Up(5.8),.124,.088,Body,5);
            City.Box(Lantern+Up(5.88),FVector(.81,1.62,.36),Body);
            City.Box(Lantern+Up(5.66),FVector(.76,1.55,.086),Snow,EMat::Lamp,East,true);
            if(City.Owner) City.D.StreetLight(Lantern+Up(5.34)-South*(3.71*S),Snow,176.f,11.f);
        }
    }

    void Standpipe()
    {
        // Riveted ring bands around the staves, staggered trusses below.
        const FVector Deck=P+Up(3.34),Crown=Deck+Up(5.33);
        City.Box(Deck-Up(.23),FVector(6.8,6.8,.46),Body,EMat::Metal,East,true);
        City.D.Wall(Deck+Up(2.68),FVector(5.,5.,5.34),East,true);
        City.D.Wall(Deck-Up(.19),FVector(6.8,6.8,.38),East,true);
        for(int32 K=0;K<4;++K)
        {
            const FVector U=Az((K+.5)*PI*.5)*3.5,V=Az((K+1.5)*PI*.5)*3.5;
            City.Solid(P+U+Up(1.6),FVector(.43,.43,3.2),Body,EMat::Matte,East,false);
            City.Pole(P+U,Deck+V,.102,.102,Body,5);
            City.Pole(P+V,Deck+U,.102,.102,Body,5);
        }
        for(int32 I=0;I<22;++I)
        {
            const FVector A=Az(I*PI/11.)*3.06,B=Az((I+1)*PI/11.)*3.06;
            const FColor Hue=Shade(RGB(0xA66839),.91+.05*((I*7)%5));
            City.Quad(Deck+A,Deck+B,Crown+B,Crown+A,Hue);
            City.Tri(Crown+A*1.08,Crown+B*1.08,Crown+Up(1.38),RGB(0x697784));
        }
        for(double Z:{.34,1.41,3.84,5.16})
            City.Pole(Deck+Up(Z-.08),Deck+Up(Z+.08),3.105,3.105,Body,22,EMat::Metal);
        const FVector Pipe=P+East*4.55;
        City.Pole(Pipe,Pipe+Up(5.1),.34,.34,Brass,8,EMat::Metal);
        City.Pole(Pipe+Up(5.1),Deck+Up(1.76),.33,.33,Brass,8,EMat::Metal);
        City.Box(Crown+Up(1.42),FVector(.37,.37,.23),RGB(0xEF4220),EMat::Lamp);
    }
};
}

void FCity::LeisureRoof(FVector Top,FVector Size,int32 Style)
{
    // Keep existing helipads, spires and radio masts clear. The usable
    // rectangles here sit between the vents and the solar collectors.
    if((Size.Z>32.&&Style>=3)||Size.Z>99.) return;
    const int32 Save=Detail;
    Detail=1;
    FSkyDeck Deck{*this,Top+Up(Size.Z>32.?4.431:.886)};
    const int32 X=FMath::RoundToInt(Top.X),Y=FMath::RoundToInt(Top.Y);
    FRandomStream Roll(X*179+Y*191);
    const int32 Pick=Roll.RandRange(0,4);
    if(X< -300&&Pick<3)
        Deck.Standpipe();
    else if(Pick==1||Pick==3)
        Deck.Resort(X<0?RGB(0xF36152):RGB(0x0FB19A));
    else if(Pick==0)
        Deck.Court(Y<0?RGB(0xE66142):RGB(0x267B9C));
    Detail=Save;
}
}
