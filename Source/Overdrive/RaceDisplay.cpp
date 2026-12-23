#include "RaceDisplay.h"
#include "DashShared.h"

namespace OD::Dash {
namespace {
const FLinearColor Shadow(.001f,.002f,.004f,.72f);
const FLinearColor Paper(1,1,1,1);
const FLinearColor Sky(.10f,.65f,1.f);

FString Ordinal(int Place) {
    const int Last=Place%10,Pair=Place%100;
    const TCHAR* Tail=Pair>=11&&Pair<=13?TEXT("th"):Last==1?TEXT("st"):Last==2?TEXT("nd"):Last==3?TEXT("rd"):TEXT("th");
    return Num(Place)+Tail;
}
void Strip(FPage& D,float X,float Y,float Width,float Height,float Opacity,bool Reverse=false) {
    constexpr int Steps=30;
    for(int I=0;I<Steps;++I) {
        float Alpha=(I+.5f)/Steps;
        D.Box(X+Width*I/Steps,Y,Width/Steps+.1f,Height,Dim(FLinearColor::Black,Opacity*(Reverse?1-Alpha:Alpha)));
    }
}
// Use the engine font at display resolution, with a narrower advance and a common baseline.
void PlaceText(FPage& D,const FString& Label,float Right,float Bottom) {
    FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::RoundToInt(121.f*D.Scale),TEXT("Bold"));
    const auto Extent=D.Measure->Measure(Label,Font);
    const float Narrow=FMath::Min(.645f,227.f*D.Scale/FMath::Max(1.f,float(Extent.X)));
    const FVector2D Origin(FMath::RoundToFloat(Right*D.Scale-Extent.X*Narrow),
        FMath::RoundToFloat(Bottom*D.Scale-Extent.Y*.80));
    FCanvasTextItem Glyph(Origin,FText::FromString(Label),Font,Paper);
    Glyph.Scale=FVector2D(Narrow,1);
    Glyph.EnableShadow(Shadow,FVector2D(1.4f,2.2f)*D.Scale);
    D.C->DrawItem(Glyph);
}
void LeadFeed(FPage& D,FSession& G,float Bottom) {
    if(G.Racers.Num()<2||G.Relay.Active||G.Hunt.Active||G.Qualifying||G.HotLap()||G.StyleRace()||G.Count>0||G.Me().Done)return;
    int Leader=INDEX_NONE;
    for(int I=0;I<G.Racers.Num();++I) {
        const auto& A=G.Racers[I];
        if(A.Out)continue;
        if(Leader==INDEX_NONE){Leader=I;continue;}
        const auto& B=G.Racers[Leader];
        if(A.Done?(!B.Done||A.Time<B.Time):(!B.Done&&A.Distance>B.Distance))Leader=I;
    }
    if(Leader<0)return;
    if(G.FeedCandidate!=Leader){G.FeedCandidate=Leader;G.FeedSince=G.Elapsed;}
    if(G.Elapsed>1.1f&&G.Elapsed-G.FeedSince>.38f&&G.FeedLeader!=Leader) {
        G.FeedLeader=Leader;G.FeedUntil=G.Elapsed+3.8f;
#if !UE_BUILD_SHIPPING
        if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_LEAD time=%.2f leader=%d rank=%d"),G.Elapsed,Leader,G.Rank());
#endif
    }
    if(!G.Racers.IsValidIndex(G.FeedLeader)||G.FeedUntil<=G.Elapsed)return;
    const float Opacity=FMath::Min(1.f,(G.FeedUntil-G.Elapsed)*3.5f);
    const float Y=Bottom-35;
    D.Box(24,Y,183,35,Dim(Shadow,.61f*Opacity));
    Strip(D,207,Y,49,35,.61f*Opacity,true);
    const auto& Name=G.Racers[G.FeedLeader].Name;
    const FSlateFontInfo Info(GEngine->GetLargeFont(),FMath::RoundToInt(18*D.Scale*.64f),TEXT("Regular"));
    const float Span=FMath::Min(113.f,float(D.Measure->Measure(Name,Info).X/D.Scale));
    D.Text(Name,34,Y+8,18,Dim(Sky,Opacity),0,113);
    D.Text(TEXT("entered 1st."),39+Span,Y+8,18,Dim(Paper,Opacity),0,101);
}
}
void RoadMeters(FPage& D,const FSession& G,const FRacer& R) {
    const auto& S=R.S;
    const auto& V=R.V;
    float Health=R.Foot.Active?1.f:1.f-S.Damage;
    const float Energy=R.Foot.Active?R.Foot.Stamina:V.Pedals()?S.Sprint:S.Boost;
    float Ability=-1;
    if(G.Combat&&G.Armed()) {
        const auto Pose=G.Combat->Pose(G,G.ViewSeat());
        if(Pose.Slot!=255){
            if(R.Foot.Active)Health=Pose.Shield/255.f;
            if(Pose.Counter||G.Combat->Showing())Ability=1.f-Pose.Counter/255.f;
        }
    }
    if(!R.Foot.Active&&Ability<0) {
        if(V.Pedals())Ability=S.HopCharge;
        else if(V.Ability==TEXT("jump"))Ability=1.f-S.AbilityTime/(V.Kind==EKind::Bike?1.1f:2.6f);
        else if(V.Ability==TEXT("quadboat"))Ability=1.f-S.AbilityTime/2.65f;
    }
    const float Y=D.Ht-27;
    D.Box(24,Y,232,15,Dim(Shadow,.89));
    auto Meter=[&](float X,float Width,float Value,FLinearColor Color){
        D.Box(X,Y+3,Width,9,Dim(Color,.24));
        D.Box(X,Y+3,Width*FMath::Clamp(Value,0.f,1.f),9,Color);
    };
    Meter(26,112,Health,Health<.22f?Hot:FLinearColor(.118f,.62f,.105f));
    Meter(140,Ability<0?114:60,Energy,FLinearColor(.025f,.42f,.88f));
    if(Ability>=0)Meter(202,52,Ability,FLinearColor(1.f,.60f,.055f));
}
void RaceDisplay(FPage& D,FSession& G,const FRacer& R) {
    if(!G.Race||G.Screen!=EScreen::Drive||G.Arena||G.BowlRace()||G.QuarryRace()||G.FieldTask())return;
    const float Right=D.W-22,TimeY=D.Ht-45;
    if(G.Racers.Num()>1&&!G.HotLap()&&!G.Hunt.Active&&!G.Qualifying)
        PlaceText(D,Ordinal(G.Rank()),Right-2,TimeY-8);
    const float Clock=G.Me().Done?G.Me().Time:G.Elapsed+G.Me().Penalty;
    const int Cs=FMath::Max(0,FMath::FloorToInt(Clock*100.f));
    const FString TimeLabel=FString::Printf(TEXT("%02d:%02d.%02d"),Cs/6000,(Cs/100)%60,Cs%100);
    Strip(D,Right-248,TimeY,248,33,.60f);
    D.Text(TEXT("TIME"),Right-172,TimeY+10,17,Paper);
    D.Text(TimeLabel,Right-7,TimeY+1,29,Paper,1,119);
    float FeedBottom=D.Ht-197;
    if(G.Route.Returns&&G.Count<=0&&!R.Done) {
        const auto Heading=R.S.Rot.GetForwardVector();
        float Nearest=470.f;
        for(const auto& Other:G.Racers) {
            if(&Other==&R||Other.Done||Other.Out||Other.Grace>0||(Other.S.Vel|Heading)>-5)continue;
            const FVector To=Other.S.Pos-R.S.Pos;
            const float Along=To|Heading;
            if(Along>To.Size()*.82&&Along<Nearest)Nearest=Along;
        }
        if(Nearest<470) {
            FeedBottom-=34;
            D.Box(24,FeedBottom,232,30,Shadow);
            D.Text(TEXT("ONCOMING"),33,FeedBottom+6,17,Nearest<120?Hot:Lemon);
            D.Text(FString::Printf(TEXT("%.0f m"),Nearest),245,FeedBottom+5,19,White,1);
        }
    }
    LeadFeed(D,G,FeedBottom);
}
}
