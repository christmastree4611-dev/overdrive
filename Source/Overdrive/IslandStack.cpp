#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::StackRush()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor White=RGB(0xDEDCCA),Steel=RGB(0x384455),Orange=RGB(0xF75D32);
    const FColor Yellow=RGB(0xF8BC39),Teal=RGB(0x16B9A3),Asphalt=RGB(0x515B65);
    const FColor Cargo[]={RGB(0x266693),RGB(0xBF472D),RGB(0x2C7668),RGB(0xCE8D3E),RGB(0x75647A)};
    FRandomStream Labels(922406);
    constexpr double Level=4.05;

    // A bridge over the central service lane allows free-drive traffic to pass
    // under both cargo decks. The twelve-metre air gaps are deliberately open.
    const auto Stacks=[&](FVector A,FVector B,int32 Rows)
    {
        const FVector F=(B-A).GetSafeNormal2D(),R=Right(F);
        const double Span=FVector::Dist2D(A,B);
        const int32 Sections=FMath::RoundToInt(Span/12.);
        const double Length=Span/Sections,H=(A.Z-Level-.42)/Rows;
        Box((A+B)*.5-Up(.23),FVector(Span,19.2,.42),Steel,EMat::Matte,F,true);
        D.Wall((A+B)*.5-Up(.72),FVector(Span,19.,.30),F,false);
        for(int32 I=0;I<Sections;++I)
        {
            const FVector C=A+F*((I+.5)*Length);
            if(FMath::Abs(C.Y)<14.+Length*.5) continue;
            const FVector Base(C.X,C.Y,3.96);
            Solid(Base+Up(H*Rows*.5),FVector(Length-.05,18.59,Rows*H),Steel,EMat::Matte,F,false);
            for(double S:{-1.,1.})
                for(int32 J=0;J<Rows;++J)
                {
                    const FColor Color=Cargo[Labels.RandRange(0,4)];
                    const FVector P=Base+R*(S*9.32)+Up((J+.5)*H);
                    const FVector Edge=F*(Length*.49);
                    Quad(P-Edge-Up(.47*H),P+Edge-Up(.47*H),P+Edge+Up(.47*H),P-Edge+Up(.47*H),Color);
                    Detail=1;
                    for(int32 K=-5;K<=5;++K)
                    {
                        const FVector Q=P+F*(K*Length*.087)+R*(S*.024);
                        Quad(Q-Up(.44*H),Q+F*.10-Up(.44*H),Q+F*.10+Up(.44*H),Q+Up(.44*H),Shade(Color,.63));
                    }
                    if(J==0||J==2)
                        Text(P+R*(S*.09),R*S,I%2?TEXT("MKO"):TEXT("PACIFIC"),.9,White,EMat::Matte);
                    Detail=0;
                }
        }
    };

    const auto Run=[&](FVector A,FVector B,FColor Hue,bool RampSection,bool Lip)
    {
        const FVector F=(B-A).GetSafeNormal2D(),R=Right(F),W=R*9.6;
        const double Span=FVector::Dist2D(A,B);
        Quad(A-W,B-W,B+W,A+W,Asphalt,EMat::Road);
        RoadMask(A-W,1.,1.,1.);
        D.Floor(A-W,B-W,B+W,A+W,ESurface::Asphalt);
        const int32 Steps=FMath::CeilToInt(Span/5.);
        for(double S:{-1.,1.})
        {
            const FVector E=W*S;
            RoadLine(A+E*.85+Up(.042),B+E*.85+Up(.042),.26,White);
            if(RampSection)
                Quad(A+E,B+E,FVector(B.X+E.X,B.Y+E.Y,3.94),FVector(A.X+E.X,A.Y+E.Y,3.94),Steel);
            for(int32 I=0;I<Steps;++I)
            {
                const FVector P=FMath::Lerp(A,B,double(I)/Steps)+E;
                const FVector Q=FMath::Lerp(A,B,double(I+1)/Steps)+E;
                RoadLine(P-E*.049+Up(.027),Q-E*.049+Up(.027),.91,I%2?Hue:White);
                if(FMath::Min(P.Z,Q.Z)<4.55 || Lip) continue;
                Quad(P,Q,Q+Up(.74),P+Up(.74),I%2 ? Steel:Hue);
                D.Wall((P+Q)*.5+Up(.34),FVector(Span/Steps+.12,.28,.97),F,false);
            }
        }
        if(RampSection)
            for(int32 I=0;I<Steps;++I)
            {
                const FVector P=FMath::Lerp(A,B,(I+.5)/Steps);
                const double H=P.Z-4.94;
                if(H>.2) D.Wall(FVector(P.X,P.Y,3.94+H*.5),FVector(Span/Steps,19.,H),F,false);
            }
        if(Lip)
        {
            for(int32 I=1;I<=4;++I)
            {
                const FVector Q=FMath::Lerp(A,B,I*.23);
                const FVector P=FMath::Lerp(A,B,I*.23-.10);
                for(double S:{-1.,1.})
                    Stripe(P+W*(S*.42)+Up(.096),Q+Up(.096),.71,Yellow,EMat::Lamp);
            }
        }
    };

    for(int32 I=0;I<2;++I)
    {
        const double X=I?2853.:2741.;
        const double Height=I?9.28:11.9;
        const FVector F=I?South:-South,W=Right(F);
        const FColor Hue=I?Teal:Orange;
        const FVector T0(X,I?-324.:320.,Level),T1(X,I?320.:-324.,Level);
        const FVector A(X,I?-244.:202.,Level),B(X,I?-156.:112.,Height);
        const FVector C(X,I?-48.:40.,Height),D1=C+F*20.+Up(2.22);
        const FVector E=C+F*32.,G(X,I?123.:-141.,Height),H(X,I?211.:-231.,Level);
        Run(T0,A,Hue,false,false);
        Run(A,B,Hue,true,false);
        Stacks(B,C,I?2:3);
        Run(B,C,Hue,false,false);
        Run(C,D1,Hue,false,true);
        Stacks(E,G,I?2:3);
        Run(E,G,Hue,false,false);
        Run(G,H,Hue,true,false);
        Run(H,T1,Hue,false,false);
        for(double S:{-1.,1.})
        {
            const FVector P=A-F*16.+W*(S*11.71);
            Pole(P,P+Up(5.),.16,.16,Steel,5);
            Board(P+Up(4.35),-F,5.5,1.66,TEXT("STACK"),Steel,Hue);
            Quad(C+W*S*9.6,D1+W*S*9.6,D1+W*S*9.6-Up(2.52),C+W*S*9.6-Up(.3),Hue);
            Box(D1+W*S*9.55+Up(.44),FVector(.29,.46,.89),Yellow,EMat::Lamp,F);
            Loose(A-F*5.+W*(S*10.64),EProp::Drum);
        }
        Paint(A-F*25.+Up(.038),F,TEXT("JUMP"),3.87,White);

        const FVector Turn(2797.,I?320.:-324.,Level);
        for(int32 J=0;J<36;++J)
        {
            const FVector U=Az(J*PI/36.)*(I?1.:-1.),V=Az((J+1)*PI/36.)*(I?1.:-1.);
            const FVector OuterA=Turn+U*65.6,OuterB=Turn+V*65.6,InnerA=Turn+U*46.4,InnerB=Turn+V*46.4;
            Quad(OuterA,OuterB,InnerB,InnerA,Asphalt,EMat::Road);
            D.Floor(OuterA,OuterB,InnerB,InnerA);
            Stripe(OuterA+Up(.036),OuterB+Up(.036),.87,J%2?Hue:White);
            Stripe(InnerA+Up(.036),InnerB+Up(.036),.87,J%2?Hue:White);
            if(J%4==1)
            {
                const FVector Q=OuterA+U*2.;
                Pole(Q,Q+Up(2.7),.089,.08,Steel,5);
                Board(Q+Up(2.03),-Right(U),3.8,1.42,TEXT(">>"),Steel,Hue);
                Loose(InnerA-U*1.1,EProp::Cone);
            }
        }
    }
}
}
