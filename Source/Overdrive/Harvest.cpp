#include "Session.h"
#include "OverdriveGame.h"
namespace OD {
namespace Farmland {
using Field=FHarvestField;
constexpr float LoadRadius=8,DropRadius=7.5f;

static int NextRow(const FIsland& Island,bool Spray) {
    // In flight allow for the nozzle span. On the ground the straight cutter
    // covers one full row. Prefer a continuous pass to chasing lone stubble.
    int Best=0,Row=Spray?3:0;
    for(int I=Spray;I<Field::Rows-int(Spray);++I) {
        int Score=0;
        for(int J=I-int(Spray);J<=I+int(Spray);++J)
            Score+=32-int(FPlatformMath::CountBits(Island.HarvestMask(J)));
        if(Score>Best){Row=I;Best=Score;}
    }
    return Row;
}
}
void FSession::FieldReset(FRacer& R,bool Grid) {
    if(R.Next!=1)return;
    using namespace Farmland;
    auto& S=R.S;
    bool Fly=AirFieldJob();
    if(!Fly&&Island.HarvestCount()>=FieldTarget()){
        S.Pos=Route.Gates[1].P-FVector(25,0,0);
    }else if(Grid)S.Pos=Route.Gates[0].P;
    else {
        int Row=NextRow(Island,Fly);
        S.Pos=Field::Cell(Row*Field::Cols)-FVector(Fly?292.5:37.5,0,Fly?-18.:0.);
    }
    S.Pos.Z+=.12;
    S.Rot=FQuat::Identity;
    S.Vel=Fly?FVector::ForwardVector*(R.V.TopSpeed*.46):FVector::ZeroVector;
    if(Fly)S.GearDown=0;
}

void FSession::FieldStep(float Dt) {
    using namespace Farmland;
    auto& R=Me();auto& S=R.S;
    const bool Fly=R.V.Body==TEXT("dustbiplane")||R.V.Body==TEXT("crop");
    const bool Cutter=R.V.Ability==TEXT("combine");
    if(!Race) {
        if(!Cutter&&!Fly&&!FieldLive)return;
        const auto Center=FVector(Field::FirstX+80,Field::FirstY+33,Field::Level);
        const double Distance=FVector::Dist2D(Center,S.Pos);
        if(FieldLive&&(Distance>1180.||(!Cutter&&!Fly)||FieldAerial!=Fly)){
            Island.ResetHarvest(false);FieldLive=false;
            FieldFill=0;Me().Art.Payload(0);
        }
        if(!FieldLive){
            if(Distance>175||(!Cutter&&!Fly)||FMath::Abs(S.Pos.Z-Field::Level)>65.)return;
            FieldLive=true;FieldAerial=Fly;
            Island.ResetHarvest(true,Fly);
        }
    }
    if(Fly||Cutter) {
        const float H=S.Pos.Z-Field::Level;
        const bool Level=S.Rot.GetUpVector().Z>(Fly?.79:.9);
        int Added=0;
        if(!R.Foot.Active&&Level&&S.Engaged) {
            if(Fly&&H>=4&&H<=27&&S.Speed>17)Added=Island.TreatField(S.Pos,8.8f);
            if(Cutter&&S.Grounded&&S.Deployed>=.85f&&(S.Vel|S.Rot.GetForwardVector())>.4)
                Added=Island.TreatField(S.Pos+S.Rot.RotateVector(FVector(4.42,0,.14)),2.68f);
        }
        const int N=Island.HarvestCount(),Target=Race?FieldTarget():Field::Count;
        if(Added) {
            LastCut=SimTime;
            if((N-Added)/16!=N/16||(N-Added<Target&&N>=Target)){
                Tone(N<Target?600+N*.8f:1000,.12);
                if(Race)Split=Elapsed;
                if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_CROP touched=%d/%d time=%.2f height=%.2f"),N,Target,Elapsed,H);
            }
            if(Cutter&&N-Added<Target&&N>=Target)
                Notify(Race?TEXT("FULL   /   RAISE HEADER AND PARK AT LOAD"):TEXT("HARVEST COMPLETE"),3.f);
            if(Fly&&!Race&&N>=Target)Notify(TEXT("FIELD COMPLETE"),2.f);
        }
        FieldFill=Cutter?FMath::Min(1.f,float(N)/Target):0.f;
        if(!Race)return;
        R.Award=N;
        R.Distance=(Fly?Route.Length:Route.Gates[1].Distance)*FMath::Min(float(N)/Target,1.f);
        if(N<Target)return;
        if(!Fly) {
            if(FVector::DistSquared(S.Pos,Route.Gates[1].P)>LoadRadius*LoadRadius||
                S.Speed>=1.35f||S.Deployed>.16f||S.Engaged||!S.Grounded||!Level)return;
            // Transfer at a standstill so rotation into the loading lane is
            // never a free speed boost. The next car carries the actual load.
            R.Next=2;
            R.LastGate=Split=Elapsed;
            Change(R,Route.Gates[1].Change);
            R.S.Pos=Route.Gates[1].P+FVector::UpVector*.15;
            R.S.Rot=(Route.Gates[2].P-Route.Gates[1].P).GetSafeNormal2D().ToOrientationQuat();
            R.S.Vel=FVector::ZeroVector;
            R.S.Speed=0;
            R.AI=FPilotState();
            Cut=true;
            Notify(TEXT("GRAIN LOADED    /    DRIVE TO THE YELLOW GRATE"),3.f);
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_CROP transferred vehicle=%s time=%.2f"),*R.V.Id,Elapsed);
            return;
        }
    }else {
        if(!Race||R.Next!=Route.Gates.Num()-1)return;
        const double Range=FVector::Dist(S.Pos,Route.Gates.Last().P);
        R.Distance=FMath::Max(R.Distance,Route.Length-float(Range));
        if(Range>DropRadius||!S.Grounded||S.Rot.GetUpVector().Z<.91||S.Speed>1.4||S.Deployed<.70f)return;
        Unloaded=FMath::Min(1.f,Unloaded+.68f*Dt);
        FieldFill=1-Unloaded;
        if(!Headless&&Unloaded<1&&FMath::FRand()<Dt*24.f)
            BurstAt(S.Pos-S.Rot.GetForwardVector()*1.62+FVector::UpVector*.82,-S.Rot.GetForwardVector(),FColor(220,161,42),7,1.6f);
        if(Unloaded<1)return;
    }
    R.Done=true;R.Time=Elapsed+R.Penalty;R.LastGate=Elapsed;
    R.Distance=Route.Length;R.Next=Route.Gates.Num();
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_CROP finished cells=%d %.2fs load=%.2f"),Island.HarvestCount(),R.Time,FieldFill);
    WrapUp();
}

#if !UE_BUILD_SHIPPING
// Exercise the production control path, including physical header motion.
// Recovery lines up another row. The delivery uses the ordinary gate pilot.
void FSession::FieldControls(FRacer& R) {
    using namespace Farmland;
    auto& C=R.Input;auto& S=R.S;
    C={};
    if(R.Next==1&&S.Pos.X>Field::FirstX+Field::Length*Field::Cols+8.){
        Respawn(R);
    }
    if(R.Next==1&&AirFieldJob()){
        C.Special=!S.Engaged;C.Gas=.67f;
        C.Pitch=0;
        return;
    }
    if(R.Next==1&&Island.HarvestCount()<FieldTarget()){
        C.Special=!S.Engaged;
        C.Gas=S.Speed<9?.94f:.20f;
        return;
    }
    const auto& Gate=Route.Gates[R.Next];
    if(R.Next>1&&R.Next!=Route.Gates.Num()-1)Pilot(R,0,1.f/120.f);
    if(R.Next==Route.Gates.Num()-1){
        FVector Aim=S.Rot.UnrotateVector(Gate.P-S.Pos);
        C.Turn=FMath::Clamp(float(FMath::Atan2(Aim.Y,Aim.X))*1.5f,-1.f,1.f);
        C.Gas=S.Speed<13.f?.50f:0.f;
    }
    if(R.Next==1||R.Next==Route.Gates.Num()-1){
        double D=FVector::Dist2D(Gate.P,S.Pos);
        C.Special=(R.Next==1)?S.Engaged:D<DropRadius&&S.Speed<1.f&&!S.Engaged;
        if(D<5.8||D<2.8+S.Speed*S.Speed*.083) {
            C.Gas=0;C.Brake=S.Speed>.7;C.Handbrake=S.Speed<2;
        }else if(R.Next==1){C.Gas=.75f;}
    }
}
#endif
}
