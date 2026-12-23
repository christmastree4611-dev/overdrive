#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Garage(FVector Base)
{
    constexpr double Rise=5.65;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Stone=RGB(0xBBC0BB),Steel=RGB(0x364052),Deck=RGB(0x717985);
    const FColor White=RGB(0xECEDE1),Gold=RGB(0xF9BD35),Mint=RGB(0x2FE9C5);
    const FColor Colors[]={RGB(0x33C8B5),RGB(0xFA7736),RGB(0x3596DB),RGB(0xF24C67)};

    // The navigable top and the shallow underside are separate. A tyre arriving
    // up a slope can meet the landing without colliding with a vertical seam.
    const auto Plate=[&](FVector C,double X,double Y)
    {
        const FVector A=East*(X*.5),B=South*(Y*.5);
        Box(C-Up(.29),FVector(X,Y,.58),Deck,EMat::Road,East,true);
        D.Floor(C-A-B,C+A-B,C+A+B,C-A+B);
        D.Wall(C-Up(.53),FVector(X,Y,.16),East,false);
    };
    const auto Rail=[&](FVector C,FVector F,double Length,FColor Band)
    {
        Solid(C+Up(.49),FVector(Length,.44,.98),Stone,EMat::Matte,F,false);
        Box(C+Up(.73),FVector(Length,.47,.32),Band,EMat::Matte,F);
        Box(C+Up(1.02),FVector(Length,.53,.10),Steel,EMat::Matte,F);
    };

    for(int32 J=0;J<4;++J)
    {
        const FVector C=Base+Up(J*Rise);
        const FColor Hue=Colors[J];
        if(J>0)
        {
            Plate(C,82.,88.);
            for(double S:{-1.,1.}) Plate(C+East*(S*54.5),27.,128.);
        }
        else
            Slab(C-Up(.035),FVector(136.,128.,.086),Deck,EMat::Road);
        const FString FloorName=FString::Printf(TEXT("P%d"),J+1);
        for(double S:{-1.,1.})
        {
            const FVector End=C+East*(S*67.8);
            const bool Passage=J==0 || (J==3 && S<0.);
            if(!Passage) Rail(End,South,128.,Hue);
            else for(double R:{-1.,1.})
                Rail(End+South*(R*(J==0?27.5:37.5)),South,J==0?34.:53.,Hue);
            Rail(C+South*(63.8*S),East,136.,Hue);
            Rail(C+South*(44.*S),East,82.,Hue);
            if(J>0)
                Board(End+Up(.12)+East*(.34*S)-South*35.,East*S,8.,2.08,*FloorName,Steel,Hue);
            if(J<3)
            {
                // Coloured bands and lit downlights make the decks easy to
                // distinguish from both the street and the cockpit.
                for(double X:{-39.,-13.,13.,39.})
                {
                    const FVector P=C+East*X+South*(S*24.);
                    Solid(P+Up(Rise*.5),FVector(.84,.84,Rise),Stone,EMat::Matte,East,false);
                    Box(P+Up(1.1),FVector(.89,.89,.82),Hue);
                    Box(P+Up(.48),FVector(.92,.92,.18),Steel);
                    Box(P-South*(S*6.)+Up(Rise-.66),FVector(5.4,.42,.12),White,EMat::Lamp,East,true);
                    if(Owner&&FMath::Abs(X)>30.)
                        D.StreetLight(P-South*(S*6.)+Up(Rise-.79),White,90.f,7.4f);
                }
                for(double T:{-1.,1.})
                {
                    const FVector P=C+East*(T*66.9)+South*(S*43.);
                    Solid(P+Up(Rise*.5),FVector(1.3,1.3,Rise),Steel,EMat::Matte,East,false);
                    Board(P-East*(T*.93)+Up(2.31),-East*T,3.44,2.65,*FloorName,Steel,Hue);
                    const FVector Q=C+East*(T*41.)+South*(54.*S);
                    const bool UpLane=J<3 && (J%2==0?-1.:1.)==S && T==S;
                    const bool DownLane=J>0 && (J%2==0?1.:-1.)==S && T==-S;
                    if(!UpLane&&!DownLane) Rail(Q,South,19.5,Hue);
                }
                for(int32 I=-9;I<=9;++I)
                {
                    const FVector Bay=C+East*(I*4.)+South*(S*31.)+Up(.031);
                    RoadLine(Bay-South*3.9,Bay+South*3.9,.15,White);
                }
                const FVector P=C+South*(S*35.)+Up(.031);
                RoadLine(P-East*36.,P+East*36.,.16,White);
            }
        }
        if(J<3)
        {
            // Alternating ends leave a full 27 m turning apron at each level.
            const FVector F=J%2?-East:East,R=Right(F);
            const FVector A=C-F*41.-R*54.+Up(J==0?.008:0.);
            const FVector B=C+F*41.-R*54.+Up(Rise);
            const FVector W=R*10.;
            Quad(A-W,B-W,B+W,A+W,Deck,EMat::Road);
            D.Floor(A-W,B-W,B+W,A+W);
            Quad(A+W-Up(.51),B+W-Up(.51),B-W-Up(.51),A-W-Up(.51),Stone);
            for(double S:{-1.,1.})
            {
                const FVector From=A+W*S,To=B+W*S;
                Quad(From,To,To+Up(1.),From+Up(1.),Stone);
                const FVector In=-R*(S*.016);
                Quad(From+In+Up(.6),To+In+Up(.6),To+In+Up(.92),From+In+Up(.92),Hue);
                RoadLine(From-R*(S*.72)+Up(.023),To-R*(S*.72)+Up(.023),.22,Gold);
            }
            for(int32 I=0;I<14;++I)
            {
                const FVector P=FMath::Lerp(A,B,(I+.5)/14.);
                for(double S:{-1.,1.})
                    D.Wall(P+W*S+Up(.42),FVector(6.,.38,1.27),F,false);
                D.Wall(P-Up(.79),FVector(6.,20.,.35),F,false);
            }
            // Centreline dashes and the direction of the next climb.
            for(int32 I=0;I<8;++I)
                RoadLine(FMath::Lerp(A,B,(I+.31)/8.)+Up(.025),FMath::Lerp(A,B,(I+.69)/8.)+Up(.025),.22,White);
            const FVector Entry=A-F*12.+Up(.039);
            if(Owner) D.StreetLight(Entry+Up(4.8),White,112.f,8.f);
            Paint(Entry,F,TEXT("UP"),3.75,Mint);
            for(double S:{-1.,1.}) Pole(B+F*24.8+R*(S*5.),B+F*24.8+R*(S*5.)+Up(1.),.10,.10,Steel,5);
            Board(B+F*24.8+Up(1.78),-F,13.,1.82,J==2 ? TEXT("ROOF >"):TEXT("UP >"),Steel,Hue);
        }
    }

    // A landing circle and a jump over the west street tie the roof into the
    // surrounding district. Cars land in the open central park.
    const FVector RoofCenter=Base+Up(3.*Rise+.035);
    for(double S:{-1.,1.})
    {
        Rail(RoofCenter+East*(41.*S)+South*(54.*S),South,19.5,Colors[3]);
        if(S<0.) Rail(RoofCenter-East*41.+South*54.,South,19.5,Colors[3]);
        const FVector Entry=Base+East*(S*67.);
        Board(Entry+East*(S*1.45)+Up(4.89),East*S,19.,1.76,TEXT("NEON PARK"),Steel,Mint);
        Board(Entry+East*(S*1.45)+Up(4.89)-South*54.,East*S,17.,1.76,
              S<0.?TEXT("ROOF ACCESS"):TEXT("P1"),Steel,Gold);
        for(double Y:{-62.,62.})
        {
            const FVector Mast=Base+East*(S*66.6)+South*Y;
            Solid(Mast+Up(9.8),FVector(2.,2.,19.6),Steel,EMat::Matte,East,false);
            Box(Mast+Up(19.96),FVector(2.15,2.15,.73),Mint,EMat::Lamp);
            Board(Mast+East*(S*1.24)+Up(16.),S*East,4.9,6.8,TEXT("P"),Steel,White);
        }
    }
    Ring(RoofCenter,18.2,.64,Gold);
    Paint(RoofCenter+Up(.018),East,TEXT("H"),13.6,White);
    const FVector Lip=RoofCenter-East*48.,End=Lip-East*23.+Up(4.18),Half=South*9.7;
    Quad(Lip+Half,End+Half,End-Half,Lip-Half,Steel,EMat::Road);
    D.Floor(Lip+Half,End+Half,End-Half,Lip-Half,ESurface::Stunt);
    for(double S:{-1.,1.})
    {
        const FVector W=Half*S;
        Tri(Lip+W,End+W,End+W-Up(4.18),Steel);
        Stripe(Lip+W+Up(.033),End+W+Up(.033),.55,Gold);
    }
    Paint(Lip+East*13.,-East,TEXT("JUMP"),3.3,Gold);
    for(int32 J=1;J<6;++J)
    {
        const FVector V=FMath::Lerp(Lip,End,(J+.5)/6.)+Up(.07);
        for(double S:{-1.,1.}) Stripe(V+East*1.5+Half*(S*.45)-Up(.27),V,.51,Mint,EMat::Lamp);
    }
}
}
