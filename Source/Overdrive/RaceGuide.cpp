#include "DashShared.h"
namespace OD::Dash {
static void Direct(FPage& D,const FSession& Game,const FString& Action,const FString& Extra,FLinearColor Accent) {
    const float Y=Game.Opt.Telemetry?(Game.Relay.Active||Game.Hunt.Active)?556.f:Game.GapRace()||Game.FuseRace()?531.f:Game.Route.Rival?517.f:424.f:Game.Hunt.Active?277.f:Game.Relay.Active?265.f:Game.GapRace()||Game.FuseRace()?252.f:Game.Route.Rival?239.f:Game.Route.Mode==EMode::Metro?232.f:Game.Route.Mode==EMode::Teams?183.f:143.f;
    D.Box(45,Y,337,52,Dim(Ink,.82));
    D.Box(45,Y,5,52,Accent);
    D.Text(Action,63,Y+11,25,Accent,0,205);
    D.Text(Extra,366,Y+15,18,White,1,104);
}
static void Direction(FPage& D,const FSession& G) {
    const auto& R=G.Racers[G.ViewSeat()];
    if(G.WrongWay>.85f) {
        D.Box(D.W*.5f-159,198,318,71,Panel);
        D.Text(TEXT("WRONG WAY"),D.W*.5f,204,30,Hot,.5);
        D.Text(G.Bound(EKeys::R).GetDisplayName().ToString().ToUpper()+TEXT("   Recover at the previous gate"),D.W*.5f,241,17,White,.5,286);
        return;
    }
    const auto& Route=G.CourseFor(R);
    if(!G.TurnGuide||!Route.Gates.IsValidIndex(R.Next)||R.Out||R.Done)return;
    const auto& Gates=Route.Gates;
    const auto& S=R.S;
    const FVector Delta=Gates[R.Next].P-S.Pos;
    if(!Route.StageStarts.IsEmpty()) {
        const int Section=Route.Stage(R.Next);
        const int End=Route.StageEnd(Section);
        const float Left=FMath::Max(0.f,Gates[End].Distance-R.Distance);
        const bool Next=Left<260&&Section+1<Route.StageNames.Num();
        const auto Label=Next?FString(TEXT("NEXT   "))+Route.StageNames[Section+1]:Route.StageNames[Section];
        Direct(D,G,Label.ToUpper(),Left<1000?FString::Printf(TEXT("%.0f m"),Left):FString::Printf(TEXT("%.2f km"),Left*.001f),Next?Lemon:Mint);
        return;
    }
    if(R.V.Air()||R.V.Kind==EKind::Sub) {
        const double Height=Delta.Z;
        if(FMath::Abs(Height)<(R.V.Air()?16.:4.))return;
        const bool Rise=Height>0;
        FString To=FString::Printf(TEXT("%+.0f m"),Height);
        Direct(D,G,Rise?TEXT("CLIMB"):R.V.Air()?TEXT("DESCEND"):TEXT("DIVE"),To,Mint);
        return;
    }
    if(Route.Returns) {
        const int End=Route.Leg(R.Next)*Route.LegSize();
        const auto& Gate=Gates[End];
        const float Range=FMath::Max(0.f,Gate.Distance-R.Distance);
        if(!G.Opt.Telemetry&&Range>280)return;
        const FString Message=End==Gates.Num()-1?TEXT("FINISH"):Gate.Change==TEXT("?")?TEXT("MYSTERY CAR"):
            G.Fleet[G.Id(Gate.Change)].Name.ToUpper();
        Direct(D,G,End==Gates.Num()-1?Message:TEXT("NEXT   ")+Message,Range>=1000?FString::Printf(TEXT("%.2f km"),Range*.001f):FString::Printf(TEXT("%.0f m"),Range),Range<280?Lemon:Mint);
        return;
    }
    if(Route.Tag==TEXT("rebound")&&!Gates[R.Next].Change.IsEmpty()) {
        Direct(D,G,TEXT("REBOUND"),FString::Printf(TEXT("%.0f m"),Delta.Size()),Lemon);return;
    }
    if(Route.StuntRoad()||R.V.Sea()||S.Speed<4)return;
    // Integrate the next few road samples. Slow bends on a highway stay
    // unobtrusive while a hairpin tucked behind a short gate gets called early.
    double Distance=Delta.Size2D();
    double Max=FMath::Clamp(double(S.Speed)*4.8+58.,75.,530.);
    if(Distance>Max)return;
    double Bend=0,Span=0;
    double First=Distance;
    FVector Prev=(Gates[R.Next].P-Gates[R.Next-1].P).GetSafeNormal2D();
    if(Prev.IsNearlyZero())return;
    for(int J=R.Next;J<Gates.Num()&&Distance<=Max;++J) {
        if(!Gates[J].Change.IsEmpty()||!Gates[J].Launch.IsNearlyZero())break;
        const int K=J+1==Gates.Num()&&R.Lap<G.TotalLaps&&Route.Closed?1:J+1;
        if(K>=Gates.Num())break;
        const FVector V=Gates[K].P-Gates[J].P;
        const FVector Next=V.GetSafeNormal2D();
        if(Next.IsNearlyZero())break;
        const double Angle=FMath::Atan2((Prev^Next).Z,FMath::Clamp(Prev|Next,-1.,1.));
        if(FMath::Abs(Bend)<.02)First=Distance;
        if(Angle*Bend<-.02||Span>110.)break;
        Bend+=Angle;
        if(FMath::Abs(Bend)>.85)break;
        Prev=Next;
        Distance+=V.Size2D();
        if(FMath::Abs(Bend)>.02)Span+=V.Size2D();
    }
    const double Degrees=FMath::RadiansToDegrees(FMath::Abs(Bend));
    if(Degrees<29.)return;
    const double Radius=FMath::Clamp((Span+23.)/FMath::Max(.3,FMath::Abs(Bend)),10.,165.);
    const double Grip=R.V.Grip*(1.-G.Rules.Wet*.18)*(G.Route.Group==EEvent::Rally?.76:1.);
    const double Target=FMath::Clamp(FMath::Sqrt(9.81*Grip*Radius)*1.22,10.,52.);
    const double Stopping=(S.Speed*S.Speed-Target*Target)/(19.*FMath::Max(.61,Grip*R.V.Brake));
    const bool Caution=S.Speed>Target+3.&&First<Stopping+S.Speed*.5+Gates[R.Next].Radius*.44;
    const TCHAR* Label=Degrees>150?TEXT("TURN BACK"):Degrees>110?(Bend>0?TEXT("HARD RIGHT"):TEXT("HARD LEFT")):
        Bend>0?TEXT("RIGHT"):TEXT("LEFT");
    FString DistanceLabel=FString::Printf(TEXT("%.0f m"),First);
    FString Call=Caution?FString(TEXT("BRAKE   "))+Label:FString(Label);
    Direct(D,G,Call,DistanceLabel,Caution?Hot:Degrees>80?Lemon:Mint);
}

void RaceGuide(FPage& D,FSession& G) {
    if(!G.Race||G.Arena||G.Finished||G.Count>0||G.Screen!=EScreen::Drive)return;
    Direction(D,G);
    if(G.Armed()&&G.Combat&&G.Combat->Showing())return;
    const auto& Self=G.Me();
    struct FTag {float X,Y;};
    TArray<FTag,TInlineAllocator<16>> Used;
    const float Focal=.5f*D.W/FMath::Tan(FMath::DegreesToRadians(G.CamFov*.5f));
    for(int I=1;I<G.Racers.Num();++I) {
        const auto& R=G.Racers[I];if(R.Out||R.Done||R.CameraBlocked)continue;
        const FVector P=R.S.Pos+R.S.Rot.GetUpVector()*R.V.Height+FVector::UpVector*.65;
        FVector V=G.CamRot.UnrotateVector(P-G.CamPos);
        if(V.X<7.||V.SizeSquared()>115*115||FMath::Abs(V.Z)>V.X*.45)continue;
        const float X=D.W*.5f+V.Y*Focal/V.X,Y=D.Ht*.5f-V.Z*Focal/V.X-29;
        if(X<76||X>D.W-76||Y<200||Y>D.Ht*.68||FVector::DistSquared2D(Self.S.Pos,P)<14)continue;
        bool Clash=false;
        for(auto K:Used)if(FMath::Abs(K.X-X)<111&&FMath::Abs(K.Y-Y)<33){Clash=true;break;}
        if(Clash)continue;
        Used.Add({X,Y});
        const auto Color=G.Route.Mode==EMode::Teams?(R.Team?Hot:Mint):R.NetSlot>=0?Lemon:White;
        D.Box(X-50,Y,100,24,Dim(Ink,.72));
        D.Text(R.Name.ToUpper(),X,Y+3,16,Color,.5,89);
        D.Line(X-4,Y+26,X,Y+30,Color,1.8);D.Line(X+4,Y+26,X,Y+30,Color,1.8);
    }
}
}
