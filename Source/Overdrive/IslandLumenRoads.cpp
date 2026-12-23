#include "IslandLumen.h"

namespace OD::Aurora::Lumen
{
namespace
{
struct FRibbonDeck
{
    FCity& City;
    FIslandData& Data;
    const FNetwork& Network;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Tar=RGB(0x434D5A),Harbor=RGB(0x47515F),Paving=RGB(0xB2AEAA),Stone=RGB(0x8A98A3);
    const FColor Mint=RGB(0x23E1D6),Pink=RGB(0xFE3888),White=RGB(0xECEBD9),Orange=RGB(0xFFAA27);
    const FColor Ink=RGB(0x253348),Purple=RGB(0x6644AF),Steel=RGB(0x485E72),Glass=RGB(0x748698);

    FRibbonDeck(FCity& InCity,const FNetwork& InNetwork):City(InCity),Data(City.D),Network(InNetwork){}

    bool Intersects(FVector P,int32 ID,double Margin=0.) const
    {
        if(ID==3&&P.X>5164.&&FMath::Abs(P.Y-3390.23)<18.4+Margin) return true;
        if(ID==0&&P.X<2654.&&P.Y>2920.-Margin&&P.Y<2977.) return true;
        return Network.Near(P,Margin,ID);
    }

    void Light(FVector Base,FVector In,FColor Tint,bool Tall)
    {
        const double H=Tall?11.21:8.75;
        const FVector Mast=Base+Up(H),Arm=Mast+In*3.93+Up(1.58);
        City.Pole(Base-Up(.21),Mast,.149,.113,Ink,5,EMat::Metal);
        City.Pole(Mast,Arm,.142,.099,Steel,5,EMat::Metal);
        City.Box(Mast-Up(2.03),FVector(.54,.46,3.62),Tint,EMat::Lamp,In);
        City.Box(Arm-In*.39,FVector(2.15,.69,.22),White,EMat::Lamp,In,true);
        if(City.Owner) Data.StreetLight(Arm-Up(.23),Tint,643.f,27.f);
    }

    void Guard(FVector A,FVector B,FVector In,int32 I,FColor Tint,bool Turn)
    {
        const FVector F=(B-A).GetSafeNormal2D(),Mid=(A+B)*.5;
        const double L=FVector::Dist2D(A,B);
        City.Quad(A-Up(.43),B-Up(.43),B+Up(.57),A+Up(.57),Stone,EMat::Metal);
        City.Quad(A+Up(.57),B+Up(.57),B+Up(.72),A+Up(.72),Tint,EMat::Lamp);
        City.Pole(A+Up(1.14),B+Up(1.14),.113,.113,White,4,EMat::Metal);
        City.Box(A+Up(.82),FVector(.23,.38,.78),Steel,EMat::Metal,F);
        Data.Wall(Mid+Up(.59),FVector(L+.49,.56,1.64),F,false);
        if(Turn&&I%5==1)
        {
            const FVector Spot=Mid+Up(2.17)-In*.23;
            City.Pole(Mid,Spot,.14,.105,Steel,5);
            City.Box(Spot,FVector(4.46,.32,1.52),Ink,EMat::Matte,F,true);
            const double S=(Right(F)|In)>0.?1.:-1.;
            for(double T:{-1.,1.})
            {
                const FVector Arrow=Spot+In*.19+F*T;
                City.Pole(Arrow-F*(S*.41)+Up(.51),Arrow+F*(S*.41),.14,.14,Orange,4,EMat::Lamp);
                City.Pole(Arrow-F*(S*.41)-Up(.51),Arrow+F*(S*.41),.14,.14,Orange,4,EMat::Lamp);
            }
        }
    }

    void Walk(FVector A,FVector B,FVector U,FVector V,int32 I,FColor Tint)
    {
        const FVector H=Up(.122),L=A+H,R=B+H,P=L+U*4.27,Q=R+V*4.27;
        City.bPaving=true;
        City.Quad(L,R,Q,P,Paving);
        City.bPaving=false;
        Data.Floor(L,R,Q,P);
        City.Quad(A-Up(.027),B-Up(.027),R,L,Stone);
        City.Quad(L+Up(.019),R+Up(.019),R+V*.265+Up(.019),L+U*.265+Up(.019),I%5?White:Tint);
        const FVector Foot=P+U*1.51,Toe=Q+V*1.51;
        const FVector X(Foot.X,Foot.Y,Data.Bed(Foot.X,Foot.Y)-.037);
        const FVector Y(Toe.X,Toe.Y,Data.Bed(Toe.X,Toe.Y)-.037);
        City.Quad(P,Q,Y,X,Stone);
        Data.Floor(P,Q,Y,X);
        City.Detail=1;
        City.Stripe(L+U*.47+Up(.023),P-U*.21+Up(.023),.035,Steel);
        if(I%4==1)
        {
            const FVector Drain=A-U*.51+Up(.029);
            City.Box(Drain,FVector(1.31,.51,.024),Ink,EMat::Metal,(B-A).GetSafeNormal2D());
        }
        City.Detail=0;
    }

    void Road(int32 ID)
    {
        const auto& R=Network.Roads[ID];
        const double W=R.Half;
        const FColor Theme=ID==1||ID==4||ID==7?Pink:Mint;
        const FColor Tint=ID==1||ID==3?Tar:Harbor;
        for(int32 I=1;I<R.Path.Num();++I)
        {
            const FVector A=R.Path[I-1],B=R.Path[I],U=R.RightEdge[I-1],V=R.RightEdge[I];
            const FVector C=(A+B)*.5,F=(B-A).GetSafeNormal2D(),Side=Right(F);
            const FVector L=A-U*W,End=B-V*W,Q=B+V*W,P=A+U*W;
            const bool Bridge=ID==0&&C.X<3730.;
            const bool Mountain=ID==3||(ID==1&&C.X>4400.);
            const bool Junction=Intersects(C,ID,3.7);
            const double Layer=ID==0?.111:ID==1?.082:ID==2?.054:ID==3?.028:ID==8?.015:0.;
            const FVector H=Up(Layer),Mark=H+Up(.034);
            Data.BankedFloor(L,End,Q,P);
            if(City.Owner)
            {
                const int32 Strips=FMath::Abs(V.Z-U.Z)>.002?4:1;
                for(int32 K=0;K<Strips;++K)
                {
                    const double T=K/double(Strips),Next=(K+1)/double(Strips);
                    const FVector Z=FMath::Lerp(L,P,T)+H;
                    City.Quad(Z,FMath::Lerp(End,Q,T)+H,FMath::Lerp(End,Q,Next)+H,FMath::Lerp(L,P,Next)+H,Tint,EMat::Road);
                    auto& Vertices=City.Section(Z,EMat::Road).ProcVertexBuffer;
                    Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(T*3.96-1.98,1.);
                    Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(Next*3.96-1.98,1.);
                }
            }
            if(Bridge)
            {
                const FVector Slab=Up(2.34);
                City.Quad(L-Slab,P-Slab,Q-Slab,End-Slab,Steel,EMat::Metal);
                Data.Wall(C-Up(1.79),FVector(FVector::Dist2D(A,B)+.13,W*1.96,.63),F,false);
            }
            for(double S:{-1.,1.})
            {
                const FVector X=A+U*(S*W),Y=B+V*(S*W);
                const FVector Mid=(X+Y)*.5;
                // Keep the freight yard level with both sides of the harbor
                // circuit. Tractor-trailers can line up from either avenue.
                if(ID==2&&Mid.Y>2896.&&Mid.Y<2980.&&Mid.X>4070.&&Mid.X<4240.) continue;
                const bool Meets=Intersects(Mid,ID,.95);
                if(!Junction)
                {
                    City.RoadLine(A+U*(.22*S)+Mark,B+V*(.22*S)+Mark,.163,Orange);
                    if(I%2==0)
                    {
                        const FVector Line=A+U*(S*W*.49)+Mark,Tip=B+V*(S*W*.49)+Mark;
                        City.RoadLine(Line,FMath::Lerp(Line,Tip,.71),.217,White);
                    }
                }
                if(Meets) continue;
                if(ID==8)
                {
                    City.Quad(X+Mark,Y+Mark,Y-V*(1.17*S)+Mark,X-U*(1.17*S)+Mark,
                              I%4<2?Orange:White);
                    if(X.X<3810.)
                    {
                        City.Quad(X,Y,Y-Up(3.35),X-Up(3.35),Steel);
                        if(X.X>=3647.) Guard(X+H,Y+H,-Side*S,I,Mint,false);
                        if(I%4==0)
                            City.Box(X+Up(.46),FVector(.31,.46,.58),Mint,EMat::Lamp,F);
                    }
                    continue;
                }
                const bool Turn=S*(V.Z+U.Z)>.132;
                const FVector Start=X-U*(.97*S)+Mark,Finish=Y-V*(.97*S)+Mark;
                City.RoadLine(Start,Finish,.22,White);
                // Grade the entire upper cable-car forecourt from the true
                // crossfall. A stationary car can pull off without a step.
                if(ID==1&&S>0.&&Mid.X>4870.&&Mid.X<4966.&&Mid.Y>3160.&&Mid.Y<3190.)
                {
                    const FVector EastPad(X.X,3151.,164.08),WestPad(Y.X,3151.,164.08);
                    Data.BankedFloor(X,Y,WestPad,EastPad);
                    City.Quad(X+H,Y+H,WestPad+H,EastPad+H,Paving);
                    City.Quad(EastPad+H,WestPad+H,WestPad-Up(4.),EastPad-Up(4.),Stone);
                    if(I%2==0)
                        City.Stripe(FMath::Lerp(X,EastPad,.12)+Mark,FMath::Lerp(X,EastPad,.49)+Mark,.22,White);
                    continue;
                }
                if(Bridge||Mountain)
                {
                    if(Bridge)
                        City.Quad(X-Up(2.34),Y-Up(2.34),Y+H,X+H,Steel,EMat::Metal);
                    else
                    {
                        const FVector Outside=X+U*(6.12*S),Outer=Y+V*(6.12*S);
                        const FVector Foot(Outside.X,Outside.Y,Data.Bed(Outside.X,Outside.Y)-.082);
                        const FVector Toe(Outer.X,Outer.Y,Data.Bed(Outer.X,Outer.Y)-.082);
                        City.Quad(X,Y,Toe,Foot,Stone);
                        Data.Floor(X,Y,Toe,Foot,ESurface::Gravel);
                    }
                    if(Turn)
                        City.Quad(Start+U*(S*.21),Finish+V*(S*.21),Y+Mark,X+Mark,I%2?White:Theme);
                    Guard(X+H,Y+H,-Side*S,I,Theme,Turn);
                    if(I%10==0&&S==(I%20?1.:-1.)) Light(Mid+H,-Side*S,Theme,true);
                }
                else if(!Intersects(Mid,ID,5.78))
                {
                    Walk(X,Y,U*S,V*S,I,Theme);
                    if(I%11==0)
                    {
                        const FVector Anchor=Mid+Side*(S*3.55)+Up(.113);
                        Light(Anchor,-Side*S,Theme,false);
                        if(I%22==0)
                            City.Loose(Anchor+F*2.18,EProp::Waste,F);
                    }
                }
            }
        }
    }

    // Two crossed steel bows tie the long span above the powerboat course.
    // No support touches the water between the two outer foundations.
    void Prism()
    {
        const auto& Link=Network.Roads[0].Path;
        int32 Start=0,End=0;
        while(Start<Link.Num()-1&&Link[Start].X<3055.) ++Start;
        while(End<Link.Num()-1&&Link[End].X<3561.) ++End;
        if(End-Start<10) return;
        const auto Side=[&](int32 I)
        {
            return Right(Link[I+1]-Link[I-1]).GetSafeNormal2D();
        };
        const auto Bow=[&](int32 I,double S)
        {
            const double T=(I-Start)/double(End-Start),U=PI*T;
            const double Span=FMath::Cos(U)*17.81+FMath::Sin(U*3.)*5.;
            const double Height=FMath::Sin(U)*(84.+S*12.);
            return Link[I]+Side(I)*(S*Span)+Up(Height+1.38);
        };
        for(double S:{-1.,1.})
        {
            const FColor Tint=S>0.?Mint:Pink;
            for(int32 I=Start;I<End;++I)
            {
                const FVector A=Bow(I,S),B=Bow(I+1,S);
                City.Pole(A,B,1.47,1.47,White,7,EMat::Metal);
                City.Pole(A+Up(1.49),B+Up(1.49),.54,.54,Tint,5,EMat::Lamp);
                const double L=FVector::Dist2D(A,B);
                Data.Wall((A+B)*.5,FVector(L+1.,2.64,FMath::Abs(A.Z-B.Z)+2.79),(B-A).GetSafeNormal2D(),false);
                if((I-Start)%3==1)
                {
                    const double T=(I-Start)/double(End-Start);
                    const FVector Base=Link[I]+Side(I)*((T<.5?S:-S)*14.73);
                    City.Pole(Base-Up(.41),A,.159,.142,Glass,4,EMat::Metal);
                    City.Pole(Base,Base+(A-Base)*.13,.22,.17,Tint,5,EMat::Lamp);
                }
            }
        }

        for(int32 I=Start+14;I<End-10;I+=9)
        {
            City.Pole(Bow(I,-1.),Bow(I,1.),.48,.47,Steel,6);
            City.Pole(Bow(I,-1.)-Up(.72),Bow(I,1.)-Up(.72),.17,.17,Orange,5,EMat::Lamp);
        }
        for(int32 I:{36,59,82,Start,End,End+21})
        {
            if(I>=Link.Num()-1) continue;
            const FVector P=Link[I],F=-Right(Side(I));
            const bool Main=I==Start||I==End;
            const double Low=Data.Bed(P.X,P.Y)-1.,H=P.Z-Low;
            if(H<4.) continue;
            City.Solid(P-Up(H*.5+2.),FVector(Main?16.6:6.4,Main?29.1:10.7,H-3.),Steel,EMat::Matte,F,false);
            City.Box(P-Up(3.79),FVector(Main?19.43:8.17,Main?39.71:27.14,3.31),Stone,EMat::Matte,F,true);
            if(Low<0.)
            {
                const FVector Pad(P.X,P.Y,.59);
                City.Box(Pad,FVector(Main?23.:9.,Main?37.:15.,4.49),White,EMat::Matte,F);
                City.Box(Pad+Up(2.27),FVector(Main?23.6:9.5,Main?37.5:15.5,.48),Pink,EMat::Matte,F);
            }
            if(Main)
                for(double S:{-1.,1.})
                {
                    const FVector Bearing=P+Side(I)*(17.52*S);
                    City.Solid(Bearing,FVector(9.6,4.85,5.87),Ink,EMat::Metal,F);
                    City.Box(Bearing+Up(3.),FVector(9.9,4.92,.49),S>0.?Pink:Mint,EMat::Lamp,F);
                }
        }
    }

    void Span(int32 ID,int32 I,const TCHAR* Word,const TCHAR* Back,FColor Hue)
    {
        const auto& R=Network.Roads[ID];
        if(I<=0||I>=R.Path.Num()-1) return;
        const FVector Base=R.Path[I],F=(R.Path[I+1]-R.Path[I-1]).GetSafeNormal2D(),Axis=Right(F);
        const FVector Bridge=Base+Up(11.55);
        for(double S:{-1.,1.})
        {
            const FVector P=Base+Axis*(S*(R.Half+1.28));
            City.Solid(P+Up(5.45),FVector(.71,.79,14.),Ink,EMat::Metal,F,false);
            City.Box(P+Up(6.42),FVector(.97,1.03,4.61),Hue,EMat::Lamp,F);
            City.Board(Bridge+F*(S*.78),F*S,2.*R.Half+4.31,4.21,S>0.?Back:Word,Ink,Hue);
        }
        City.Box(Bridge,FVector(1.47,2.*R.Half+3.45,4.13),Purple,EMat::Metal,F,true);
        Data.Wall(Bridge,FVector(1.81,2.*R.Half+3.42,4.26),F,false);
    }
};
}

void FNetwork::Lay(FCity& City) const
{
    const int32 Old=City.Detail;
    City.Detail=0;
    FRibbonDeck Deck(City,*this);
    for(int32 I=0;I<RoadCount;++I) Deck.Road(I);
    Deck.Prism();
    Deck.Span(0,51,TEXT("PRISM  /  LUMEN BAY"),TEXT("EMBANKMENT"),Deck.Mint);
    Deck.Span(0,206,TEXT("LUMEN BAY"),TEXT("PRISM  /  A2"),Deck.Pink);
    Deck.Span(1,101,TEXT("LUMEN HEIGHTS"),TEXT("NEON HARBOR"),Deck.Pink);
    Deck.Span(1,328,TEXT("SUMMIT   166 M"),TEXT("NORTH FACE"),Deck.Mint);
    Deck.Span(1,415,TEXT("CUTWATER  >"),TEXT("HEAVEN ROAD"),Deck.Orange);
    Deck.Span(1,569,TEXT("SOUTH FACE"),TEXT("SUMMIT"),Deck.Pink);
    Deck.Span(3,33,TEXT("CUTWATER"),TEXT("HEAVEN ROAD"),Deck.Mint);
    Deck.Span(8,22,TEXT("LUMEN   MARINA"),TEXT("HARBOR   /   A2"),Deck.Mint);
    City.Detail=Old;
}
}
