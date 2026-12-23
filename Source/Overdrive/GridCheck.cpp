#include "Session.h"

#if !UE_BUILD_SHIPPING
#include "HAL/PlatformMisc.h"
#include "Misc/Parse.h"

namespace OD {
// -nullrhi -ODTest=gridcheck -ODCases=0,10,22 -ODBots=5 -ODSkill=1
// Run only the requested events with the production controller, contacts,
// checkpoint and transformation code. Bench mode keeps personal records intact.
void CheckGrid(FSession& Game,const TCHAR* CommandLine,const FString& ForcedVehicle)
{
    FString Cases;
    if (!FParse::Value(CommandLine,TEXT("ODCases="),Cases,false))
        Cases=FString::FromInt(FMath::Max(0,Game.TestEvent));
    TArray<FString> Ids;
    Cases.ParseIntoArray(Ids,TEXT(","));
    FParse::Value(CommandLine,TEXT("ODSkill="),Game.Opt.Skill);
    Game.Opt.Skill=FMath::Clamp(Game.Opt.Skill,0,2);
    Game.Opt.Laps=1;
    FParse::Value(CommandLine,TEXT("ODLaps="),Game.Opt.Laps);
    Game.Opt.Laps=FMath::Clamp(Game.Opt.Laps,0,30);
    Game.SetWeather();
    float Duration=0;
    FParse::Value(CommandLine,TEXT("ODDuration="),Duration);
    int32 Failures=0,TraceSeat=-1;
    FParse::Value(CommandLine,TEXT("ODTraceSeat="),TraceSeat);
    for (const FString& Entry:Ids)
    {
        int32 Id=FCString::Atoi(*Entry);
        if(FParse::Param(CommandLine,TEXT("ODGenerated"))) {
            Game.Seed=Id;
            FParse::Value(CommandLine,TEXT("ODGenSize="),Game.GenSize);
            Game.GenSize=FMath::Clamp(Game.GenSize,2,24);
            Game.GenCircuit=!FParse::Param(CommandLine,TEXT("ODGenSprint"));
            Game.GenVehicle=ForcedVehicle.IsEmpty()?TEXT("apex"):ForcedVehicle;
            Game.GenAltitude=2;Game.GenTurns=2;
            FParse::Value(CommandLine,TEXT("ODGenObstacles="),Game.GenHazards);
            FParse::Value(CommandLine,TEXT("ODGenShift="),Game.GenShifts);
            FParse::Value(CommandLine,TEXT("ODGenSurface="),Game.GenSurface);
            Game.GenSurface=FMath::Clamp(Game.GenSurface,0,6);
            if(Game.GenSurface){Game.GenNeon=1;Game.GenRails=3;}
            Game.Draft=Game.NewCourse();
            const FString Raw=Game.Draft.ToJson();
            FBlueprintTrack Read;
            FCourse C;
            const bool Imported=Game.ExternalCourse(Raw,C,&Read)&&C.Closed==Game.GenCircuit;
            UE_LOG(LogTemp,Display,TEXT("OD_GENERATED seed=%d car=%s closed=%d tiles=%d objects=%d bytes=%d roundtrip=%d length=%.2f"),Id,*Game.GenVehicle,C.Closed,C.Tiles.Num(),Read.ObjectCount(),Raw.Len(),Imported,C.Length);
            if(!Imported){++Failures;continue;}
            Id=Game.Library.Events.Add(MoveTemp(C));
        }
        if (!Entry.IsNumeric() || !Game.Library.Events.IsValidIndex(Id))
        {
            UE_LOG(LogTemp,Warning,TEXT("OD_GRID invalid event %s"),*Entry);
            ++Failures;
            continue;
        }
        const auto& Course=Game.Library.Events[Id];
        Game.Event=Id;
        Game.Selected=Game.Id(ForcedVehicle.IsEmpty()?Course.Vehicle:ForcedVehicle);
        Game.SimTime=0;
        if(Course.Rival&&FParse::Param(CommandLine,TEXT("ODSwap")))Game.Selected=Game.Id(Course.Rival->Vehicle);
        Game.BeginRace(Id);
        Game.Count=0;
        if(Game.Rolling())Game.RunIn(0);
        if(Game.Qualifying) {
            bool Invalidate=FParse::Param(CommandLine,TEXT("ODInvalidate"));
            for(int K=0;K<120*900&&!Game.Finished;++K) {
                if(Invalidate&&Game.Me().Next>=3){Game.Respawn(Game.Me());Invalidate=false;}
                if(!Game.Me().Done&&!Game.Me().Out)Game.Pilot(Game.Me(),0,1.f/120.f);
                Game.SimStep(1.f/120.f);
            }
            if(!Game.Finished||Game.RaceSlots.Num()!=Game.Racers.Num()){++Failures;continue;}
            const int Expected=Game.Me().Place;
            Game.Action(0,true);
            if(Game.Qualifying||Game.Finished||Game.GridSlot(0)+1!=Expected){++Failures;continue;}
            Game.Count=0;
            if(Game.Rolling())Game.RunIn(0);
        }
        const float Pace=FMath::Max(8.f,Game.Me().V.TopSpeed*.23f);
        const float Limit=Duration>0?Duration:Game.BowlRace()?102.f:Game.Arena?180.f:60.f+Game.Route.Length*Game.TotalLaps/Pace;
        const int32 Steps=FMath::CeilToInt(120.f*FMath::Clamp(Limit,1.f,3600.f));
        bool TestReset=Game.HotLap()&&FParse::Param(CommandLine,TEXT("ODInvalidate"));
        for (int32 I=0;I<Steps && !Game.Finished;++I)
        {
            if(!Game.Arena&&!Game.BowlRace()) {
                auto& Driver=Game.Racers[Game.ControlSeat()];
                if(TestReset&&Driver.Lap==2&&Driver.Next>=3){TestReset=false;Game.Respawn(Driver);}
                if(!Driver.Done&&!Driver.Out&&!Game.NextGate(Driver).Touchdown)Game.Pilot(Driver,Game.ControlSeat(),1.f/120.f);
            }
            Game.SimStep(1.f/120.f);
            if(I%20==0&&Game.Racers.IsValidIndex(TraceSeat)) {
                const auto& Subject=Game.Racers[TraceSeat];
                const auto& S=Subject.S;
                UE_LOG(LogTemp,Display,TEXT("OD_TRACE c=%d s=%d g=%d t=%.2f %s p=%.1f,%.1f,%.1f v=%.1f,%.1f,%.1f yaw=%.1f steer=%.2f floor=%d"),
                    Id,TraceSeat,Subject.Next,Game.Elapsed,*Subject.V.Id,S.Pos.X,S.Pos.Y,S.Pos.Z,S.Vel.X,S.Vel.Y,S.Vel.Z,S.Rot.Rotator().Yaw,Subject.Input.Turn,S.Grounded);
            }
        }
        const auto& Driver=Game.Me();
        if(Course.Rival||Course.Opposite) {
            for(int K=0;K<Game.Racers.Num();++K) {
                const auto& Racer=Game.Racers[K];
                UE_LOG(LogTemp,Display,TEXT("OD_SHOWDOWN case=%d seat=%d vehicle=%s time=%.3f gate=%d/%d progress=%.3f"),Id,K,*Racer.V.Id,Racer.Time,
                    Racer.Next-1,Game.CourseFor(Racer).Gates.Num()-1,Racer.Distance/Game.Route.Length/Game.TotalLaps);
            }
        }
        float FieldPenalty=0;
        for (const auto& Bot:Game.Racers) if (&Bot!=&Driver) FieldPenalty+=Bot.Penalty;
        const TCHAR* Verdict=Driver.Done?TEXT("finish"):Driver.Out?TEXT("out"):TEXT("timeout");
        if (!Driver.Done && !((Game.Arena||Game.GapWon())&&Game.Finished)) ++Failures;
        UE_LOG(LogTemp,Display,TEXT("OD_GRID case=%d result=%s gate=%d/%d lap=%d/%d elapsed=%.2f penalty=%.1f bots=%d fieldPenalty=%.1f event=%s"),
            Id,Verdict,Driver.Next-1,Game.CourseFor(Driver).Gates.Num()-1,Driver.Lap,Game.TotalLaps,
            Game.Elapsed,Driver.Penalty,Game.Racers.Num()-1,FieldPenalty,*Course.Title);
    }
    UE_LOG(LogTemp,Display,TEXT("OD_GRID_DONE cases=%d failed=%d"),Ids.Num(),Failures);
    FPlatformMisc::RequestExitWithStatus(false,Failures || Ids.IsEmpty()?1:0);
}
}
#endif
