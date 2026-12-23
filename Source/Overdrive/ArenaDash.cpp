#include "DashShared.h"
#include "Arena.h"
namespace OD::Dash {
static void Oval(FPage& D,FVector2D C,double R,FLinearColor Color,float Width=2) {
    FVector2D Last=C+FVector2D(R,0);
    for(int I=1;I<=56;++I) {
        const double Angle=I*UE_DOUBLE_TWO_PI/56;
        FVector2D P=C+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*R;
        D.Line(Last.X,Last.Y,P.X,P.Y,Color,Width);Last=P;
    }
}
static void Outline(FPage& D,EMode Mode,FVector2D C,double Unit,double R) {
    if(Mode==EMode::Football) {
        float X=C.X,Y=C.Y,W=Unit*78,H=Unit*48;
        D.Box(X-W,Y-H,W*2,H*2,FLinearColor(.019,.09,.076,.63));
        D.Line(X,Y-H,X,Y+H,Ash,1.6);
        Oval(D,C,Unit*14,Ash,1.6);
        for(int Side:{-1,1}) {
            const auto Color=Side<0?Mint:Hot;
            D.Line(X,Y-H,X+W*Side,Y-H,Color,2);
            D.Line(X,Y+H,X+W*Side,Y+H,Color,2);
            D.Line(X+W*Side,Y-H,X+W*Side,Y+H,Color,2);
            D.Line(X+W*Side,Y-Unit*14,X+W*Side,Y+Unit*14,Color,6);
            D.Line(X+60*Unit*Side,Y-Unit*23,X+60*Unit*Side,Y+Unit*23,Ash);
            for(int Edge:{-1,1})D.Line(X+60*Unit*Side,Y+Edge*Unit*23,X+W*Side,Y+Edge*Unit*23,Ash);
        }
    } else {
        Oval(D,C,Unit*R,Mode==EMode::Sumo?Hot:Mint,3);
        Oval(D,C,Unit*R*.87,Dim(Ash,.42));
        Oval(D,C,Unit*R*.44,Dim(Ash,.32));
    }
}
void ArenaSketch(FPage& D,EMode Mode,float X,float Y) {
    const double R=Mode==EMode::Sumo?66.:54.,Unit=Mode==EMode::Football?2.15:102./R;
    FVector2D C(X,Y);
    Outline(D,Mode,C,Unit,R);
    for(int I=0;I<6;++I) {
        const double A=UE_DOUBLE_TWO_PI*I/6.;
        const double PX=Mode==EMode::Football?((I%2?1.:-1.)*(I<2?56.:112.)):FMath::Cos(A)*76;
        const double PY=Mode==EMode::Football?(I<2?0.:I<4?-42.:42.):FMath::Sin(A)*76;
        D.Box(X+PX-6,Y+PY-6,12,12,I==0?Lemon:Mode==EMode::Football&&I%2==0?Mint:Hot);
    }
    if(Mode==EMode::Football)Oval(D,C,6.,White,7);
    else if(Mode==EMode::Crown)Oval(D,C+FVector2D(14,19),22,Lemon,4);
    else for(int I=0;I<6;++I) {
        const double A=UE_DOUBLE_TWO_PI*I/6.;
        D.Line(X+FMath::Cos(A)*58,Y+FMath::Sin(A)*58,X+FMath::Cos(A)*30,Y+FMath::Sin(A)*30,Dim(White,.68),2.5);
    }
}
FString ArenaMetric(const FArena& A,const FRacer& R) {
    switch(A.Mode) {
        case EMode::Derby:return R.Out?TEXT("OUT"):FString::Printf(TEXT("%d%%"),FMath::CeilToInt(R.Award));
        case EMode::Football:return R.Team?TEXT("EMBER"):TEXT("LAGOON");
        case EMode::Sumo:return R.Out?FString::Printf(TEXT("%.1f s"),R.Time):TEXT("SAFE");
        default:return FString::Printf(TEXT("%.1f s"),R.Award);
    }
}
void ArenaHud(FPage& D,FSession& G) {
    auto& A=*G.Arena;auto& R=G.Me();
    const float Mid=D.W*.5f,U=45,Y=D.Ht-242;
    const bool Ball=A.Mode==EMode::Football,Zone=A.Mode==EMode::Crown;
    const double Unit=Ball?1.5:79./FMath::Max(24.f,A.Ring);
    FVector2D C(U+131,Y+89);
    D.Box(U,Y,262,201,Dim(Ink,.87));
    auto Project=[&](FVector P){return C+FVector2D(P.X-A.Origin.X,P.Y-A.Origin.Y)*Unit;};
    Outline(D,A.Mode,C,Unit,A.Ring);
    int Live=0;
    if(Zone)Oval(D,Project(A.Crown()),11*Unit,Lemon,3);
    for(int I=G.Racers.Num()-1;I>=0;--I) {
        const auto& P=G.Racers[I];if(P.Out)continue;
        ++Live;
        auto M=Project(P.S.Pos);
        if(I==G.ViewSeat()) {
            FVector F=P.S.Rot.GetForwardVector();
            FVector2D V=FVector2D(F.X,F.Y).GetSafeNormal(),W(-V.Y,V.X);
            for(int Side:{-1,1}) {
                auto Tip=M+V*7,Base=M-V*5+W*Side*6;
                D.Line(Tip.X,Tip.Y,Base.X,Base.Y,Lemon,4);
            }
        } else D.Box(M.X-3.5,M.Y-3.5,7,7,Ball&&!P.Team?Mint:Hot);
    }
    if(Ball)Oval(D,Project(A.Ball),3,White,4);
    D.Text(G.Route.Title.ToUpper(),U+131,Y+176,17,White,.5,238);
    int Seconds=FMath::Max(0,FMath::CeilToInt(A.Duration-A.Clock));
    FString Watch=FString::Printf(TEXT("%d:%02d"),Seconds/60,Seconds%60);
    D.Box(Mid-76,43,152,63,Panel);
    D.Text(Watch,Mid,53,40,Seconds<=10?Hot:White,.5);
    if(Ball) {
        for(int Side:{0,1}) {
            float Base=Mid+(Side?80:-283);
            auto Tone=Side?Hot:Mint;
            D.Box(Base,43,203,63,Panel);D.Box(Base,43,203,4,Tone);
            D.Text(Side?TEXT("EMBER"):TEXT("LAGOON"),Base+(Side?66:14),62,22,Tone);
            D.Text(Num(A.Goals[Side]),Base+(Side?31:170),50,47,White,.5);
            if(R.Team==Side) {D.Box(Base+45,106,113,23,Panel);D.Text(TEXT("YOUR TEAM"),Base+102,110,15,Tone,.5);}
        }
    } else {
        D.Box(45,39,314,89,Panel);D.Box(45,39,5,89,Mint);
        D.Text(FString(ModeName(A.Mode)).ToUpper(),62,51,19,Mint);
        FString Label=Zone?FString::Printf(TEXT("%.1f / 25 s"),R.Award):A.Mode==EMode::Sumo?
            FString::Printf(TEXT("%.0f m   RING"),A.Ring):ArenaMetric(A,R)+TEXT("   ARMOUR");
        D.Text(Label,62,76,34,White,0,281);
        float Fraction=Zone?R.Award/25.f:A.Mode==EMode::Sumo?A.Ring/66.f:R.Award/100.f;
        D.Bar(45,128,314,5,Fraction,Fraction<.25f?Hot:Lemon);
        D.Box(D.W-299,39,254,89,Panel);
        D.Text(Zone?TEXT("P")+Num(G.Rank())+TEXT("   /   ")+Num(G.Racers.Num()):Num(Live)+TEXT("  LEFT"),D.W-62,49,32,White,1);
        FString State=Zone?(A.FocusDriver==-2?FString(TEXT("CONTESTED")):A.FocusDriver==-1?FString(TEXT("ZONE OPEN")):
            G.Racers.IsValidIndex(A.FocusDriver)?G.Racers[A.FocusDriver].Name.ToUpper()+TEXT("   SCORES"):FString()):G.Route.Title.ToUpper();
        D.Text(State,D.W-62,91,18,Zone&&A.FocusDriver==0?Lemon:Mint,1,215);
    }
    if(R.Out) {
        D.Box(Mid-232,D.Ht-95,464,52,Panel);
        D.Text(TEXT("OUT   /   WATCHING  ")+G.Racers[G.ViewSeat()].Name.ToUpper(),Mid,D.Ht-83,24,Hot,.5);
    } else if(G.Count>0||G.Go>0||A.Pause>0) {
        FString Label=A.Pause>0?TEXT("GOAL"):G.Count>3?TEXT("READY"):G.Count>0?Num(FMath::CeilToInt(G.Count)):TEXT("GO");
        D.Text(Label,Mid,D.Ht*.24f,107,Lemon,.5);
        D.Box(Mid-326,D.Ht*.24f+113,652,43,Dim(Ink,.82));
        D.Text(A.Hint(),Mid,D.Ht*.24f+123,21,White,.5,625);
    } else {
        FVector P=A.Objective(G);
        if(A.Mode==EMode::Sumo&&FVector::Dist2D(R.S.Pos,A.Origin)>A.Ring*.78)P=A.Origin;
        const FVector U0=R.S.Rot.UnrotateVector(P-R.S.Pos);
        if(U0.Size2D()>5.) {
            const double Theta=FMath::Atan2(U0.Y,U0.X);
            FVector2D Aim(FMath::Sin(Theta),-FMath::Cos(Theta)),Right(-Aim.Y,Aim.X);
            FVector2D Mark(Mid,157.);
            D.Box(Mid-77,132,154,49,Dim(Ink,.77));
            Mark.X-=48;
            for(int Side:{-1,1}) {
                auto Tip=Mark+Aim*12,Base=Mark-Aim*8+Right*10*Side;
                D.Line(Tip.X,Tip.Y,Base.X,Base.Y,Lemon,4);
            }
            D.Text(Num(FMath::RoundToInt(U0.Size2D()))+TEXT(" m"),Mid+18,143,24,White,.5);
        }
    }
}
}
