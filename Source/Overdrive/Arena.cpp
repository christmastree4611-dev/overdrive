#include "Arena.h"
#include "Session.h"
#include "OverdriveGame.h"

namespace OD {
const TCHAR* FArena::Hint() const {
    switch(Mode) {
        case EMode::Sumo:return TEXT("Stay inside the shrinking ring. Last vehicle standing wins.");
        case EMode::Crown:return TEXT("Stay closest to the beacon inside the zone. First to 25 seconds wins.");
        case EMode::Football:return TEXT("Hit the ball into the opposite goal. First to three wins.");
        default:return TEXT("Ram rivals with your nose. Protect the sides and rear.");
    }
}
void FArena::Start(FSession& Game) {
    Mode=Game.Route.Mode;
    Origin=Game.Route.Gates[0].P;
    Duration=Mode==EMode::Football?150.f:Mode==EMode::Crown?105.f:Mode==EMode::Derby?100.f:82.f;
    Ring=Mode==EMode::Football?90:Mode==EMode::Sumo?66:54;
    Ball=Origin+FVector(0,0,2.26);
    if(!Game.Headless)SetupVisuals(Game);
}
bool FArena::Floor(const FVector& P,const FVector& Down,float Reach,FGround& Out) const {
    if(Down.Z>-.012)return false;
    const double Dist=(Origin.Z-P.Z)/Down.Z;
    if(Dist<-.48||Dist>Reach)return false;
    FVector A=P+Down*Dist;
    FVector V=A-Origin;
    if(Mode==EMode::Football?(FMath::Abs(V.X)>83||FMath::Abs(V.Y)>52):V.SizeSquared2D()>(Ring+.2)*(Ring+.2))return false;
    Out.Hit=true;Out.Point=A;Out.Normal=FVector::UpVector;Out.Grip=Mode==EMode::Football?1.11f:1.06f;Out.Surface=ESurface::Asphalt;
    return true;
}
void FArena::Place(FSession& Game,FRacer& R,bool Grid) {
    if(R.Done||R.Out)return;
    const int I=int(&R-Game.Racers.GetData());
    auto& S=R.S;S=FState();
    if(Mode==EMode::Football) {
        int Pair=0;
        for(int J=0;J<I;++J)if(Game.Racers[J].Team==R.Team)++Pair;
        const double Dir=R.Team==0?1.:-1.;
        const int Round=Goals[0]+Goals[1];
        const double Stagger=Round==0?0.:(Round%2?-1.:1.)*FMath::Min(8.,3.+Round*1.3);
        const double X=Pair==0?26.+Stagger*Dir:Pair%3==1?54.:Pair%3==2?40.:63.;
        const double Y=Pair==0?Stagger*1.2:Pair%2?(-11.-Pair*2.8):(11.+Pair*2.8);
        S.Pos=Origin+FVector(-Dir*X,Y*Dir,.14);
        S.Rot=(Ball-S.Pos).GetSafeNormal2D().ToOrientationQuat();
    } else {
        const double Angle=UE_DOUBLE_PI+UE_DOUBLE_TWO_PI*I/Game.Racers.Num();
        const double Radius=Grid?Ring*.77:Ring*.68;
        S.Pos=Origin+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,.16);
        S.Rot=(Origin-S.Pos).GetSafeNormal2D().ToOrientationQuat();
    }
    R.Input={};R.Grace=Grid?.41f:1.32f;R.Blocked=0;
    if(Grid) {R.Award=Mode==EMode::Derby?100.f:0.f;R.Time=R.Distance=0;}
    else {S.Boost=.15f;R.Penalty+=1.5f;}
    Turn[I]=Cooldown[I]=Hold[I]=0;
    if(I==0) Game.Cut=true;
}
FVector FArena::Crown() const {
    double T=FMath::Max(0.f,Clock-6.f);
    return Origin+FVector(29.*FMath::Sin(T*.192),23.*FMath::Sin(T*.247),0);
}
FVector FArena::Objective(const FSession& G) const {
    if(Mode==EMode::Football)return Ball;
    if(Mode==EMode::Crown)return Crown();
    double Best=DBL_MAX;
    FVector Aim=Origin;
    for(int I=1;I<G.Racers.Num();++I) {
        auto& R=G.Racers[I];if(R.Out)continue;
        const double D=FVector::DistSquared2D(R.S.Pos,G.Me().S.Pos);
        if(D<Best){Best=D;Aim=R.S.Pos;}
    }
    return Aim;
}
void FArena::Drive(FSession& G,int32 I,float Dt) {
    auto& R=G.Racers[I];auto& S=R.S;
    auto& C=R.Input;C=FControls();
    if(R.Done||R.Out||Pause>.12f){C.Brake=1;return;}
    const FVector P=S.Pos;
    const float Speed=S.Speed;
    const FVector Facing=S.Rot.GetForwardVector();
    FVector Goal=Origin;
    float Pace=34.f;
    if(Mode==EMode::Football) {
        double Dir=R.Team==0?1.:-1.;
        const FVector Net=Origin+FVector(Dir*78.,0,1.5);
        const FVector Own=Origin-FVector(Dir*70.,0,-1.5);
        double D=FVector::Dist2D(P,Ball);
        const FVector Lead=Ball+Velocity*FMath::Clamp(D/70.,.035,.68);
        const FVector Aim=(Net-Lead).GetSafeNormal2D();
        const double Behind=(P-Ball)|Aim;
        int Teammates=0,Nearer=0;
        for(auto& Friend:G.Racers) if(&Friend!=&R&&Friend.Team==R.Team) {
            ++Teammates;
            if(FVector::Dist2D(Friend.S.Pos,Ball)+3<D)++Nearer;
        }
        if(Teammates>0&&Nearer>=Teammates&&D>18) {
            Goal=FMath::Lerp(Own,Lead,.31);
            Goal.Y+=FMath::Sin(I*4.35)*5;Pace=22;
        } else if(Nearer>=1&&D>30) {
            Goal=Lead-Aim*14.+FVector(0,(I%3==0?-14.:14.),0);
        } else if(Behind>2.&&D<27) {
            const double Side=(P.Y-Ball.Y)>0?1.:-1.;
            Goal=Lead-Aim*10.+FVector(0,Side*(D<12?8.:4.),0);
            Pace=18.f;
        } else {
            Goal=Lead-Aim*FMath::Clamp((D-7.)*.43,0.,9.);
            Pace=37;
        }
        Goal.X=FMath::Clamp(Goal.X,Origin.X-74.,Origin.X+74.);
        Goal.Y=FMath::Clamp(Goal.Y,Origin.Y-43.,Origin.Y+43.);
    } else if(Mode==EMode::Crown) {
        Goal=Crown();
        const double Gap=FVector::Dist2D(P,Goal);
        FVector Next=Origin+FVector(29.*FMath::Sin(FMath::Max(0.f,Clock-5.3f)*.192),23.*FMath::Sin(FMath::Max(0.f,Clock-5.3f)*.247),0);
        Goal=Next+FVector(1.35*FMath::Sin(3.5*I+Clock*.84),1.65*FMath::Cos(I*2.5+Clock*.86),0);
        if(FocusDriver>=0&&FocusDriver!=I&&Gap<27.) {
            const auto& Other=G.Racers[FocusDriver];
            Goal=FMath::Lerp(Other.S.Pos+Other.S.Vel*.25,Goal,.38);
            Pace=25;
        } else Pace=FMath::Clamp(float(Gap*.77),5.f,28.f);
    } else {
        double Best=DBL_MAX;
        for(int J=0;J<G.Racers.Num();++J) {
            auto& Enemy=G.Racers[J];
            if(J==I||Enemy.Out||Enemy.Grace>.7f)continue;
            FVector Gap=Enemy.S.Pos-P;
            const double Dist=Gap.Size2D();
            const double Dot=Facing|Gap.GetSafeNormal2D();
            const double Grade=Dist+(1-Dot)*21.+9.*FMath::Sin(I*7.01+J*2.1)-FVector::Dist2D(Enemy.S.Pos,Origin)*.25;
            if(Grade<Best) {Best=Grade;Goal=Enemy.S.Pos+Enemy.S.Vel*FMath::Clamp(Dist/64.,.05,.62);}
        }
        const FVector Radial=P-Origin;
        const float Edge=Ring-Radial.Size2D();
        if(Mode==EMode::Sumo&&Edge<8.+Speed*.6&&(Radial|S.Vel)>0) {
            Goal=Origin;Pace=FMath::Max(7.f,Edge*1.2f);
        } else if(Mode==EMode::Sumo&&FVector::Dist2D(Goal,Origin)>Ring-2)
            Goal=Origin+(Goal-Origin).GetSafeNormal2D()*FMath::Max(0.f,Ring-2.f);
    }
    const FVector Local=S.Rot.UnrotateVector(Goal-P);
    double Angle=FMath::Atan2(Local.Y,Local.X);
    const double Gap=Local.Size2D();
    if(Speed<2.5&&Gap>4)Hold[I]+=Dt;
    else Hold[I]=0;
    if(Turn[I]<=0&&(Hold[I]>.9||((FMath::Abs(Angle)>2.3&&Speed<4)&&Gap<14))) {
        Turn[I]=.82;Hold[I]=0;
    }
    const double Skill=G.Opt.Skill==0?.72:G.Opt.Skill==1?.9:1.09;
    Pace*=Skill;
    if(Turn[I]>0) {
        Turn[I]-=Dt;C.Brake=1;C.Turn=Local.Y>0?-1:1;
    } else {
        C.Turn=FMath::Clamp(float(Angle*1.8),-1.f,1.f);
        if(FMath::Abs(Angle)>1.55)Pace=FMath::Min(Pace,9.f);
        else if(FMath::Abs(Angle)>.68)Pace=FMath::Min(Pace,17.f);
        if(Mode==EMode::Crown&&Gap<3)Pace=2;
        C.Gas=FMath::Clamp((Pace-Speed)*.24f+.28f,0.f,1.f);
        C.Brake=FMath::Clamp((Speed-Pace-1.2f)*.21f,0.f,1.f);
        C.Handbrake=FMath::Abs(Angle)>1.54&&Speed>8&&Speed<16;
        C.Boost=Gap>12&&FMath::Abs(Angle)<.19&&Pace>21&&Speed>7&&Speed<Pace&&S.Boost>.14;
    }
}
void FArena::Bump(FSession& G,FRacer& A,FRacer& B,FVector N,double Speed,double Ratio) {
    if(Speed<3||Pause>0||G.Finished)return;
    const int I=int(&A-G.Racers.GetData()),J=int(&B-G.Racers.GetData());
    const double FrontA=FMath::Max(0.,N|A.S.Rot.GetForwardVector());
    const double FrontB=FMath::Max(0.,-N|B.S.Rot.GetForwardVector());
    double Bonus=Mode==EMode::Sumo?.52:Mode==EMode::Crown?.28:.085;
    A.S.Vel-=N*(Speed*Ratio*Bonus);B.S.Vel+=N*(Speed*(1.-Ratio)*Bonus);
    if(Mode==EMode::Derby) {
        auto Hit=[&](FRacer& R,int K,double Bias,double Front){
            if(Cooldown[K]>0)return;
            Cooldown[K]=.5f;
            R.Award=FMath::Max(0.f,R.Award-float((Speed-2.5)*Bias*(2.86-1.62*Front)));
            if(!G.Headless) G.BurstAt(R.S.Pos+FVector::UpVector*.65,R.S.Vel*.18,FColor(255,152,38),10,5);
        };
        Hit(A,I,Ratio,FrontA);Hit(B,J,1-Ratio,FrontB);
    }
}
float FArena::Score(const FRacer& R) const {
    switch(Mode) {
        case EMode::Sumo:return R.Out?R.Time:Clock;
        case EMode::Football:return Goals[R.Team];
        default:return R.Award;
    }
}
int32 FArena::PlaceOf(const FSession& G,const FRacer& R) const {
    int32 N=1;
    if(Mode==EMode::Football)return Goals[R.Team]>=Goals[1-R.Team]?1:2;
    for(const auto& P:G.Racers)if(&P!=&R&&(Score(P)>Score(R)+.001f||
        (Mode==EMode::Sumo&&!P.Out&&(R.Out||FVector::DistSquared2D(P.S.Pos,Origin)<FVector::DistSquared2D(R.S.Pos,Origin)))||
        (Mode==EMode::Derby&&R.Out&&P.Out&&P.Time>R.Time)))++N;
    return N;
}
void FArena::Finish(FSession& G) {
    if(G.Finished)return;
    for(auto& R:G.Racers) {
        if(!R.Out){R.Done=true;R.Time=Clock;}
        R.Place=PlaceOf(G,R);
    }
    if(G.Bench) for(int I=0;I<G.Racers.Num();++I) {
        const auto& P=G.Racers[I];
        UE_LOG(LogTemp,Display,TEXT("OD_SPORT seat=%d time=%.2f points=%.1f active=%d speed=%.1f up=%.2f x=%.1f y=%.1f z=%.1f"),I,P.Time,P.Award,!P.Out,P.S.Speed,P.S.Rot.GetUpVector().Z,P.S.Pos.X-Origin.X,P.S.Pos.Y-Origin.Y,P.S.Pos.Z-Origin.Z);
    }
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_ARENA mode=%d clock=%.2f winnerPlace=%d score=%.2f goals=%d/%d"),int(Mode),Clock,G.Me().Place,Score(G.Me()),Goals[0],Goals[1]);
    G.WrapUp();
}
}
