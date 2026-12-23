#include "Session.h"
#include "FilmPose.h"
#include "CargoFrame.h"
#include "OreFrame.h"
#include "OverdriveGame.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/BufferArchive.h"
#include "Serialization/MemoryReader.h"
#include "HAL/FileManager.h"

namespace OD {
namespace Footage {
struct FFieldFrame {
    uint32 Rows[FHarvestField::Rows]{};
    float Load=0;
    void Capture(const FSession& Game) {
        for(int I=0;I<FHarvestField::Rows;++I)Rows[I]=Game.Island.HarvestMask(I);
        Load=Game.FieldFill;
    }
    int Cells() const {
        int N=0;
        for(uint32 M:Rows)N+=FPlatformMath::CountBits(M);
        return N;
    }
    void Pose(FSession& Game,const FFieldFrame& Other,float U) const {
        for(int I=0;I<FHarvestField::Rows;++I)Game.Island.SetHarvestMask(I,U<.5f?Rows[I]:Other.Rows[I]);
        Game.FieldFill=FMath::Lerp(Load,Other.Load,U);
    }
};
static_assert(sizeof(FFieldFrame)==52);
struct FSample {
    float Clock=0,X=0,Y=0,Z=0,QX=0,QY=0,QZ=0,QW=1;
    float Speed=0,Dist=0,Steer=0,Spin=0,Rpm=0,Lean=0,Deployment=0;
    int32 Car=0;
    FVector P() const {return FVector(X,Y,Z);}
    FQuat Q() const {return FQuat(QX,QY,QZ,QW).GetNormalized();}
    bool Valid(int FleetSize) const {
        return Car>=0 && Car<FleetSize && Clock>=0 && Clock<=1e5 && P().SizeSquared()<1e9 &&
            FMath::IsFinite(QX+QY+QZ+QW+Speed+Dist+Steer+Spin+Rpm+Lean+Deployment);
    }
};
static_assert(sizeof(FSample)==64);
static FString Folder(const FSession& Session) {
    return (Session.Bench?FPaths::ProjectDir()/TEXT("BuildLogs"):Session.SaveRoot())/TEXT("Replays");
}
static FString Path(const FSession& S,bool PB) {
    if(PB&&S.HotLap())return S.SaveRoot()/TEXT("LapTimes")/(S.TimingKey()+TEXT(".odr"));
    return Folder(S)/(PB?FString::Printf(TEXT("Best_%08x_%d.odr"),FCrc::StrCrc32(*(S.Rolling()||DriftMode(S.Route.Mode)||S.InStint()||S.GateRule||S.RecoveryRule||S.Route.Rival||S.Route.Returns||S.Custom||!S.Route.External.IsEmpty()?S.ResultKey():S.Route.Title)),S.TotalLaps):FString(TEXT("Last.odr")));
}
struct FRecording {
    bool Controls=true;
    TArray<FSample> Frames;
    TArray<FRig> Rig;
    TArray<FVisual> Looks;
    TArray<float> Penalties,FirstPass;
    TArray<FMatch> Match;
    TArray<FHaulFrame> Trailers;
    TArray<FOreFrame> Ore;
    TArray<FFieldFrame> Crops;
    TArray<FClimateFrame> Skies;
    TArray<FStintFrame> Tyres;
    TMap<int32,int32> StyleCache;
    FString Layout;
    int32 Drivers=0,Event=-1;
    uint32 RouteId=0;
    int32 Height=0,Wet=0;
    float Period=1.f/24.f;
    float Length()const {return Frames.Num()?Frames.Last().Clock:0;}
    void Thin() {
        // Decimate long events in whole grid frames, preserving the entire race.
        const int N=Frames.Num()/Drivers;
        if(N<48000&&Frames.Num()<768000)return;
        int Write=0;
        for(int I=0;I<N;I+=2) {
            for(int K=0;K<Drivers;++K) {
                if(Tyres.Num())Tyres[Write]=Tyres[I*Drivers+K];
                Frames[Write]=Frames[I*Drivers+K];Rig[Write]=Rig[I*Drivers+K];++Write;
            }
            if(Match.Num())Match[I/2]=Match[I];
            if(Trailers.Num())Trailers[I/2]=Trailers[I];
            if(Ore.Num())Ore[I/2]=Ore[I];
            if(Crops.Num())Crops[I/2]=Crops[I];
            Skies[I/2]=Skies[I];
            Penalties[I/2]=Penalties[I];
        }
        Frames.SetNum(Write,EAllowShrinking::No);Rig.SetNum(Write,EAllowShrinking::No);
        if(Tyres.Num())Tyres.SetNum(Write,EAllowShrinking::No);
        if(Match.Num())Match.SetNum(Write/Drivers,EAllowShrinking::No);
        if(Trailers.Num())Trailers.SetNum(Write/Drivers,EAllowShrinking::No);
        if(Ore.Num())Ore.SetNum(Write/Drivers,EAllowShrinking::No);
        if(Crops.Num())Crops.SetNum(Write/Drivers,EAllowShrinking::No);
        Skies.SetNum(Write/Drivers,EAllowShrinking::No);
        Penalties.SetNum(Write/Drivers,EAllowShrinking::No);
        Period*=2;
    }
    int Style(FSession& S,const FRacer& R,int Index) {
        const int32 Key=int32(&R-S.Racers.GetData())*S.Fleet.Num()+Index;
        if(auto* Found=StyleCache.Find(Key))return *Found;
        int I=Looks.AddDefaulted();Looks[I].Capture(S,R);StyleCache.Add(Key,I);
        return I;
    }
    bool Save(const FString& File,bool OnlyPlayer) {
        if(Frames.Num()<Drivers*2||Drivers<1||Rig.Num()!=Frames.Num())return false;
        FBufferArchive B;
        const bool Hauling=!OnlyPlayer&&!Trailers.IsEmpty();
        const bool Quarry=!OnlyPlayer&&!Ore.IsEmpty();
        const bool Farm=!OnlyPlayer&&!Crops.IsEmpty();
        int32 Version=0x4f445239,Total=Frames.Num()/Drivers,Num=OnlyPlayer?1:Drivers;
        int32 Attachment=Farm?3:Quarry?2:Hauling?1:Tyres.Num()?4:0;
        FTCHARToUTF8 Utf(*Layout);
        int32 Bytes=Utf.Length(),Styles=Looks.Num(),Sports=OnlyPlayer?0:Match.Num();
        B<<Version<<Event<<RouteId<<Num<<Total<<Height<<Wet<<Bytes<<Styles<<Sports<<Attachment;
        if(Bytes)B.Serialize((void*)Utf.Get(),Bytes);
        B.Serialize(Looks.GetData(),Styles*sizeof(FVisual));
        auto Write=[&](auto& Array) {
            const int Stride=sizeof(Array[0]);
            if(OnlyPlayer)for(int I=0;I<Total;++I) B.Serialize(&Array[I*Drivers],Stride);
            else B.Serialize(Array.GetData(),int64(Array.Num())*Stride);
        };
        if(OnlyPlayer) {
            for(int I=0;I<Total;++I) {
                FSample Player=Frames[I*Drivers];
                Player.Clock+=Penalties[I];B.Serialize(&Player,sizeof(Player));
            }
        } else Write(Frames);
        Write(Rig);
        if(Sports)B.Serialize(Match.GetData(),Sports*sizeof(FMatch));
        if(Hauling)B.Serialize(Trailers.GetData(),Trailers.Num()*sizeof(FHaulFrame));
        if(Quarry)B.Serialize(Ore.GetData(),Ore.Num()*sizeof(FOreFrame));
        if(Farm)B.Serialize(Crops.GetData(),Crops.Num()*sizeof(FFieldFrame));
        B.Serialize(Skies.GetData(),Skies.Num()*sizeof(FClimateFrame));
        if(Attachment==4)Write(Tyres);
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
        const auto Temp=File+TEXT(".writing");
        return FFileHelper::SaveArrayToFile(B,*Temp)&&IFileManager::Get().Move(*File,*Temp,true,false,false,true);
    }
    bool Load(const FString& File,const FSession& S,FCourse* Decoded=nullptr) {
        const int64 Size=IFileManager::Get().FileSize(*File);
        if(Size<28||Size>96*1024*1024)return false;
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()!=Size)return false;
        FMemoryReader B(Bytes);
        int Version=0,Total=0;B<<Version<<Event<<RouteId<<Drivers<<Total<<Height<<Wet;
        const bool Legacy=Version==0x4f445232;
        const bool Corners=Version>=0x4f445237;
        const bool WeatherTrack=Version>=0x4f445238;
        Controls=Version>=0x4f445239;
        const int64 RigBytes=Controls?sizeof(FRig):Corners?36:32;
        if(Version<0x4f445232||Version>0x4f445239||Drivers<1||Drivers>16||Total<2||Total>60000||Height<0||Height>3||Wet<0||Wet>2)return false;
        int32 TextSize=0,Styles=0,Sports=0;
        if(!Legacy) {
            if(Size<40)return false;
            B<<TextSize<<Styles<<Sports;
            if(TextSize<0||TextSize>3000000||Styles<1||Styles>16384||(Sports&&Sports!=Total))return false;
        }
        int32 Attachment=0;
        if(Corners){
            if(Size<44)return false;
            B<<Attachment;
            if(Attachment<0||Attachment>(WeatherTrack?4:3))return false;
        }
        const bool Hauling=Version==0x4f445234||Attachment==1;
        const bool Quarry=Version==0x4f445235||Attachment==2;
        const bool Farm=Version==0x4f445236||Attachment==3;
        const int64 Count=int64(Drivers)*Total;
        const int64 Expected=B.Tell()+TextSize+Styles*sizeof(FVisual)+Count*(sizeof(FSample)+(Legacy?0:RigBytes))+Sports*sizeof(FMatch)+(Hauling?Total*sizeof(FHaulFrame):0)+(Quarry?Total*sizeof(FOreFrame):0)+(Farm?Total*sizeof(FFieldFrame):0)+(WeatherTrack?Total*sizeof(FClimateFrame):0)+(Attachment==4?Count*sizeof(FStintFrame):0);
        if(Size!=Expected)return false;
        if(TextSize) {
            FUTF8ToTCHAR String(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()+B.Tell()),TextSize);
            Layout=FString(String.Length(),String.Get());B.Seek(B.Tell()+TextSize);
            FCourse Check;
            if(Hauling||Quarry||Farm||Attachment==4||!S.ExternalCourse(Layout,Check)||FCrc::StrCrc32(*Check.Title)!=RouteId||Sports)return false;
            if(Decoded)*Decoded=MoveTemp(Check);
        } else {
            // Disambiguate recorded events that originally shared titles.
            const TCHAR* Alias=Event==23?TEXT("Runway Relay"):Event==65?TEXT("Split Second"):
                Event==93?TEXT("Closing Time"):Event==247?TEXT("Pinwheel"):Event==266?TEXT("Cloud Nine"):nullptr;
            if(Alias&&RouteId==FCrc::StrCrc32(Alias)&&S.Library.Events.IsValidIndex(Event))
                RouteId=FCrc::StrCrc32(*S.Library.Events[Event].Title);
            if(!S.Library.Events.IsValidIndex(Event)||FCrc::StrCrc32(*S.Library.Events[Event].Title)!=RouteId)
                Event=S.Library.Events.IndexOfByPredicate([&](const FCourse& C){return FCrc::StrCrc32(*C.Title)==RouteId;});
            if(!S.Library.Events.IsValidIndex(Event)||IsArena(S.Library.Events[Event].Mode)!=(Sports!=0))return false;
            if(Hauling&&(S.Library.Events[Event].Tag!=TEXT("haul")||Drivers>HaulCapacity))return false;
            if(Quarry!=(S.Library.Events[Event].Tag==TEXT("quarry"))||(Quarry&&Drivers!=1))return false;
            if(Farm!=(S.Library.Events[Event].SoloJob()&&!Quarry)||(Farm&&Drivers!=1))return false;
            if(Attachment==4&&!S.Library.Events[Event].HasPits())return false;
            if(Decoded)*Decoded=S.Library.Events[Event];
        }
        TArray<int32> Vehicles;
        if(!Legacy) {
            Looks.SetNum(Styles);B.Serialize(Looks.GetData(),Styles*sizeof(FVisual));
            TMap<uint32,int32> Index;
            for(int I=0;I<S.Fleet.Num();++I)Index.Add(FCrc::StrCrc32(*S.Fleet[I].Id),I);
            for(const auto& Look:Looks) {
                auto* Model=Index.Find(Look.Model);
                if(!Look.Valid()||!Model)return false;
                Vehicles.Add(*Model);
            }
        }
        Frames.SetNumUninitialized(Count);B.Serialize(Frames.GetData(),Count*sizeof(FSample));
        if(!Legacy){
            Rig.SetNum(Count);
            if(RigBytes==sizeof(FRig))B.Serialize(Rig.GetData(),Count*sizeof(FRig));
            else for(auto& Pose:Rig){Pose=FRig();B.Serialize(&Pose,RigBytes);}
        }
        if(Sports) {
            Match.SetNum(Sports);B.Serialize(Match.GetData(),Sports*sizeof(FMatch));
            for(const auto& M:Match)if(!M.Valid())return false;
        }
        if(Hauling) {
            Trailers.SetNum(Total);B.Serialize(Trailers.GetData(),Total*sizeof(FHaulFrame));
            for(const auto& F:Trailers)if(!Cargo::Valid(F,Drivers))return false;
        }
        if(Quarry) {
            Ore.SetNum(Total);B.Serialize(Ore.GetData(),Total*sizeof(FOreFrame));
            for(const auto& RockFrame:Ore)if(!RockFrame.Valid())return false;
        }
        if(Farm) {
            Crops.SetNum(Total);B.Serialize(Crops.GetData(),Total*sizeof(FFieldFrame));
            for(const auto& Crop:Crops)if(!FMath::IsFinite(Crop.Load)||Crop.Load<0||Crop.Load>1)return false;
        }
        if(WeatherTrack) {
            Skies.SetNum(Total);B.Serialize(Skies.GetData(),Total*sizeof(FClimateFrame));
            for(const auto& Air:Skies)if(!Air.Valid())return false;
            if(Attachment==4){
                Tyres.SetNum(Count);
                B.Serialize(Tyres.GetData(),Count*sizeof(FStintFrame));
                for(const auto& Frame:Tyres)if(!Frame.Valid())return false;
            }
        }
        for(int I=0;I<Frames.Num();++I) {
            if(!Legacy) {
                if(!Looks.IsValidIndex(Rig[I].Skin)||Rig[I].Surface>uint8(ESurface::Snow))return false;
                Frames[I].Car=Vehicles[Rig[I].Skin];
            }
            if(!Frames[I].Valid(S.Fleet.Num())||(I>0&&Frames[I].Clock<Frames[I-1].Clock))return false;
        }
        if(Drivers==1) {
            float Best=0;
            for(auto& F:Frames){Best=FMath::Max(Best,F.Dist);FirstPass.Add(Best);}
        }
        return !B.IsError();
    }
    float AtDistance(float D) const {
        if(D<=0||FirstPass.Num()<2)return 0;
        int L=0,H=FirstPass.Num()-1;
        while(L+1<H) {const int M=(L+H)/2;if(FirstPass[M]<D)L=M;else H=M;}
        const float T=FMath::Clamp((D-FirstPass[L])/FMath::Max(.001f,FirstPass[H]-FirstPass[L]),0.f,1.f);
        return FMath::Lerp(Frames[L].Clock,Frames[H].Clock,T);
    }
    int Interpolate(float At,FRacer& R,int Seat,int* Style=nullptr,FArena* Arena=nullptr,FTowWorld* Tow=nullptr,FSession* Game=nullptr) const {
        int L=0,H=Frames.Num()/Drivers-1;
        while(L+1<H) {int M=(L+H)/2;if(Frames[M*Drivers].Clock<At)L=M;else H=M;}
        auto& A=Frames[L*Drivers+Seat];auto& B=Frames[H*Drivers+Seat];
        auto& S=R.S;
        float U=FMath::Clamp((At-A.Clock)/FMath::Max(.0001f,B.Clock-A.Clock),0.f,1.f);
        if(Tyres.Num())Tyres[(U<.5f?L:H)*Drivers+Seat].Apply(R,Seat);
        if(!Seat&&Tow&&Trailers.Num())Tow->Apply(Cargo::Blend(Trailers[L],Trailers[H],U));
        if(!Seat&&Game&&Skies.Num()){
            Game->Climate.Restore(Skies[L],Skies[H],U);
            Game->Rules.Wet=Game->Climate.Water;
        }
        if(!Seat&&Game&&Ore.Num())Game->Island.PlaybackOre(Ore[L],Ore[H],U);
        if(!Seat&&Game&&Crops.Num())Crops[L].Pose(*Game,Crops[H],U);
        if(!Seat&&Arena&&Match.Num())Match[L].Pose(Match[H],U,*Arena);
        if(FVector::DistSquared(A.P(),B.P())>40*40 || A.Car!=B.Car) U=U>.51?1.f:0.f;
        S.Pos=FMath::Lerp(A.P(),B.P(),U);S.Rot=FQuat::Slerp(A.Q(),B.Q(),U);
        S.Steer=FMath::Lerp(A.Steer,B.Steer,U);S.Lean=FMath::Lerp(A.Lean,B.Lean,U);
        S.Speed=FMath::Lerp(A.Speed,B.Speed,U);S.Vel=S.Rot.GetForwardVector()*S.Speed;
        S.Deployed=FMath::Lerp(A.Deployment,B.Deployment,U);
        S.Rpm=FMath::Lerp(A.Rpm,B.Rpm,U);R.Distance=FMath::Lerp(A.Dist,B.Dist,U);
        for(auto& W:S.Wheels) W.Spin=FMath::Lerp(A.Spin,B.Spin,U);
        if(!Rig.IsEmpty()) {
            Rig[L*Drivers+Seat].Pose(Rig[H*Drivers+Seat],U,R);
            if(Style)*Style=Rig[(U<.5?L:H)*Drivers+Seat].Skin;
        }
        return U<.5?A.Car:B.Car;
    }
};
}
struct FRunVideo {
    Footage::FRecording Live,Best;
    FRacer Echo;
    TArray<FState> Last;
    TArray<FStint> Stints;
    TArray<int> IDs,LastLooks;
    TArray<FControls> Inputs;
    TArray<uint8> Flags;
    TArray<float> Highlights;
    Footage::FMatch SavedMatch;
    FHaulFrame SavedHaul;
    FOreFrame SavedOre{};
    Footage::FFieldFrame SavedField;
    float Next=0;
    FClimate SavedClimate;
};
void FSession::ClearFilm() {
    if(Tape&&Tape->Echo.Actor) {
        Tape->Echo.Art.Clear();
        Tape->Echo.Actor->Destroy();
    }
    Tape.Reset();HasGhost=false;Watch=0;
}
void FSession::RecordStart() {
    ClearFilm();
    if(Practice() || Qualifying || Online || (Bench&&Test!=TEXT("film")&&Test!=TEXT("ghost")&&!(HotLap()&&Test==TEXT("auto"))))return;
    Tape=MakeShared<FRunVideo>();
    auto& L=Tape->Live;
    L.Drivers=Racers.Num();L.Event=Event;L.RouteId=FCrc::StrCrc32(*Route.Title);L.Wet=Opt.Weather;L.Height=Opt.Hour;
    L.Layout=Custom?Draft.ToJson():Route.External;
    if(!BowlRace()&&!WorkZone()&&!Arena&&!Relay.Active&&!Hunt.Active&&Opt.Ghost&&Tape->Best.Load(Footage::Path(*this,true),*this)&&
       Tape->Best.Drivers==1&&Tape->Best.RouteId==L.RouteId&&Tape->Best.Layout==L.Layout) {
        HasGhost=true;
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_GHOST frames=%d duration=%.2f"),Tape->Best.Frames.Num(),Tape->Best.Length());
        if(!Headless)Tape->Echo.Actor=Anchor();
    }
}
void FSession::RecordStep(bool Freeze) {
    if(!Tape||Tape->Live.Drivers!=Racers.Num()||(!Freeze&&Elapsed<Tape->Next))return;
    auto& L=Tape->Live;
    L.Thin();
    Tape->Next=Elapsed+L.Period;
    L.Penalties.Add(Me().Penalty);
    L.Skies.Add(Climate.Frame());
    if(Arena)L.Match.AddDefaulted_GetRef().Capture(*Arena);
    if(Tow&&Route.Tag==TEXT("haul"))L.Trailers.Add(Tow->Capture());
    if(QuarryRace())Island.CaptureOre(L.Ore.AddDefaulted_GetRef());
    if(FieldRace())L.Crops.AddDefaulted_GetRef().Capture(*this);
    for(auto& R:Racers) {
        auto& K=R.S;
        auto& T=L.Frames.AddDefaulted_GetRef();
        T.Clock=Elapsed;T.X=K.Pos.X;T.Y=K.Pos.Y;T.Z=K.Pos.Z;
        T.QX=K.Rot.X;T.QY=K.Rot.Y;T.QZ=K.Rot.Z;T.QW=K.Rot.W;
        T.Speed=K.Speed;T.Dist=R.Distance;T.Steer=K.Steer;T.Lean=K.Lean;
        T.Spin=K.Wheels[0].Spin;T.Rpm=K.Rpm;T.Car=Id(R.V.Id);T.Deployment=K.Deployed;
        if(InStint())L.Tyres.AddDefaulted_GetRef().Capture(R);
        L.Rig.AddDefaulted_GetRef().Capture(R,L.Style(*this,R,T.Car));
    }
}
void FSession::RecordEnd() {
    if(!Tape)return;
    // A provisional finish already captured the player's crossing.
    if(Tape->Live.Frames.IsEmpty()||Tape->Live.Frames.Last().Clock+Me().Penalty<Me().Time-.001f||StyleRace()||Arena||Relay.Active||Hunt.Active||Me().Out)RecordStep(true);
    if(Tape->Echo.Actor) Tape->Echo.Actor->SetActorHiddenInGame(true);
    if(!Tape->Live.Save(Footage::Path(*this,false),false))Notify(TEXT("Replay save failed"));
    if(NewBest&&!HotLap()&&!BowlRace()&&!Arena&&!Relay.Active&&!Hunt.Active&&!WorkZone())Tape->Live.Save(Footage::Path(*this,true),true);
}
void FSession::CutGhost(float From,float To,int Lap) {
    if(!Tape||Tape->Live.Drivers!=1||To-From<1.f)return;
    // Cut at the actual stripe. Keep the full replay intact for the camera
    // director, and use local lap distance and time for subsequent chases.
    auto& All=Tape->Live;
    Footage::FRecording Clip;
    Clip.Event=All.Event;Clip.RouteId=All.RouteId;Clip.Layout=All.Layout;
    Clip.Drivers=1;Clip.Looks=All.Looks;Clip.Height=All.Height;Clip.Wet=All.Wet;
    for(int Index=0;Index<All.Frames.Num();++Index) {
        const auto& Source=All.Frames[Index];
        if(Source.Clock<From-.001f||Source.Clock>To+.012f)continue;
        auto Sample=Source;
        Sample.Clock=FMath::Clamp(Source.Clock-From,0.f,To-From);
        if(Clip.Frames.Num()&&Sample.Clock<Clip.Frames.Last().Clock+.0001f)continue;
        Sample.Dist=FMath::Clamp(Source.Dist-(Lap-1)*Route.Length,0.f,Route.Length);
        Clip.FirstPass.Add(Clip.FirstPass.Num()?FMath::Max(Clip.FirstPass.Last(),Sample.Dist):0.f);
        Clip.Frames.Add(Sample);Clip.Rig.Add(All.Rig[Index]);Clip.Skies.Add(All.Skies[Index]);
        Clip.Penalties.Add(0);
        if(All.Tyres.Num())Clip.Tyres.Add(All.Tyres[Index]);
    }
    if(Clip.Frames.Num()<2)return;
    Clip.Frames[0].Clock=Clip.Frames[0].Dist=0;
    Clip.Frames.Last().Clock=To-From;
    Clip.Frames.Last().Dist=Clip.FirstPass.Last()=Route.Length;
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_LAP_GHOST lap=%d seconds=%.3f frames=%d start=%.1f end=%.1f"),Lap,Clip.Length(),Clip.Frames.Num(),Clip.Frames[0].Dist,Clip.Frames.Last().Dist);
    if(!Clip.Save(Footage::Path(*this,true),true))Notify(TEXT("Lap ghost could not be saved"));
    Tape->Best=MoveTemp(Clip);
    HasGhost=true;
    if(!Headless&&!Tape->Echo.Actor)Tape->Echo.Actor=Anchor();
}
void FSession::GhostTick(float Dt) {
    if(!HasGhost||!Tape)return;
    auto& E=Tape->Echo;
    int Style=-1;
    const float Time=HotLap()?Elapsed-Me().LapStart:Elapsed+Me().Penalty;
    const float Meters=HotLap()?Me().Distance-(Me().Lap-1)*Route.Length:Me().Distance;
    int K=Tape->Best.Interpolate(Time,E,0,&Style);
    GhostDelta=Meters-E.Distance;
    GhostTime=Time-Tape->Best.AtDistance(Meters);
    if(!E.Actor)return;
    E.Actor->SetActorHiddenInGame(!Opt.Ghost || Time>Tape->Best.Length() || FVector::DistSquared(Me().S.Pos,E.S.Pos)<2.7*2.7);
    if(E.V.Id!=Fleet[K].Id) {
        if(Tape->Best.Looks.IsValidIndex(Style))Tape->Best.Looks[Style].Build(*this,E,K);
        else {E.V=Fleet[K];E.Art.Clear();E.Art.Build(E.Actor,E.V,E.V.Paint);}
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Echo.M_Echo"));
        TInlineComponentArray<UProceduralMeshComponent*> Parts(E.Actor);
        for(auto* P:Parts) {P->SetCastShadow(false);if(M)for(int I=0;I<P->GetNumSections();++I)P->SetMaterial(I,M);}
    }
    E.Actor->SetActorLocationAndRotation(E.S.Pos*100,E.S.Rot);
    E.Art.Update(E.S,Dt);
}
void FSession::Review(bool Saved) {
    if(Online)return;
    FromGallery=Saved;
    const auto PriorSky=Climate;
    if(Saved) {
        auto Loaded=MakeShared<FRunVideo>();
        FCourse Recorded;
        if(!Loaded->Live.Load(Footage::Path(*this,false),*this,&Recorded)){Notify(TEXT("Finish an event to record a replay"));return;}
        ClearFilm();ClearRacers();StartMode=0;Qualifying=false;RaceSlots.Reset();GridCars.Reset();Parade.Reset();Splits.Reset();
        Tape=Loaded;
        Climate.SetTime(Tape->Live.Height);Climate.SetRain(Tape->Live.Wet);Rules.Wet=Climate.Water;
        Route=MoveTemp(Recorded);
        if(IsArena(Route.Mode)){Arena=MakeShared<FArena>();Arena->Start(*this);}
        Race=Finished=true;
        if(QuarryRace())Island.ResetQuarry(1371,true);
        if(FieldRace()){FieldLive=true;FieldAerial=AirFieldJob();Island.ResetHarvest(true,FieldAerial);}
        Track.Build(Scene,Route.Deck());
        Racers.SetNum(Tape->Live.Drivers);
        for(int I=1;I<Racers.Num();++I) {
            if(!Headless)Racers[I].Actor=Anchor();
            Racers[I].Name=FString::Printf(TEXT("DRIVER %02d"),I+1);
        }
    }
    if(!Tape||Tape->Live.Frames.Num()<2)return;
    Tape->Stints.Reset();Tape->Last.Reset();Tape->IDs.Reset();Tape->Flags.Reset();Tape->Inputs.Reset();Tape->LastLooks.Init(-1,Racers.Num());
    if(Arena)Tape->SavedMatch.Capture(*Arena);
    if(Tow&&Tape->Live.Trailers.Num())Tape->SavedHaul=Tow->Capture();
    if(Tape->Live.Ore.Num())Island.CaptureOre(Tape->SavedOre);
    if(Tape->Live.Crops.Num())Tape->SavedField.Capture(*this);
    for(auto& R:Racers){
        Tape->Stints.Add(R.Stint);Tape->Last.Add(R.S);Tape->IDs.Add(Id(R.V.Id));
        Tape->Flags.Add(int(R.Out)|(R.Team<<1));Tape->Inputs.Add(R.Input);
    }
    OldCamera=Opt.Camera;Opt.Camera=4;
    PlaybackControls=Tape->Live.Controls;
    FilmSpeed=1;FilmHead=0;FilmLength=Tape->Live.Length();Watch=0;FilmPause=CleanReplay=false;
    FilmView=0;FilmZoom=1;FilmPitch=.34f;FilmAzimuth=0;Cut=true;
    auto& Marks=Tape->Highlights;
    Marks.Reset();Marks.Add(0);
    const auto& Rec=Tape->Live;
    const int N=Rec.Frames.Num()/Rec.Drivers;
    for(int I=1;I<N;++I) {
        const int K=I*Rec.Drivers,J=K-Rec.Drivers;
        const float Moment=Rec.Frames[K].Clock;
        bool Mark=Rec.Frames[J].Car!=Rec.Frames[K].Car;
        if(!Rec.Rig.IsEmpty()) {
            Mark|=(Rec.Rig[J].Flags&1)&&!(Rec.Rig[K].Flags&1)&&Rec.Frames[K].Speed>12;
            Mark|=Rec.Rig[K].Damage>Rec.Rig[J].Damage+12;
        }
        if(Rec.Tyres.Num())Mark|=((Rec.Tyres[K].State>>2)&3)==FStint::Working&&((Rec.Tyres[J].State>>2)&3)!=FStint::Working;
        if(Rec.Crops.Num())Mark|=Rec.Crops[I].Cells()/32>Rec.Crops[I-1].Cells()/32;
        if(Rec.Ore.Num())Mark|=Rec.Ore[I].Loads()>Rec.Ore[I-1].Loads();
        if(Rec.Match.Num()) {
            const auto& A=Rec.Match[I-1].Field;const auto& B=Rec.Match[I].Field;
            Mark|=A.Goals[0]!=B.Goals[0]||A.Goals[1]!=B.Goals[1];
            for(int D=0;D<Rec.Drivers;++D)Mark|=!(Rec.Rig[J+D].Flags&32)&&(Rec.Rig[K+D].Flags&32);
        }
        if(Mark&&Moment>Marks.Last()+3.1f)Marks.Add(Moment-1.6f);
    }
    if(FilmLength>Marks.Last()+3.f)Marks.Add(FilmLength-2.5f);
    Tape->SavedClimate=PriorSky;
    Menu(EScreen::Replay);
    if(PC){PC->bShowMouseCursor=false;PC->SetInputMode(FInputModeGameOnly());}
    if(Bench&&!Tape->Live.Looks.IsEmpty()){
        const auto Look=FTuning::FromStyle(Tape->Live.Looks[0].Style);
        UE_LOG(LogTemp,Display,TEXT("OD_STYLE_READ wing=%d tyres=%d brakes=%d ride=%d exhaust=%d bumper=%d suit=%d"),Look.Wing,Look.Tyres,Look.Brakes,Look.Ride,Look.Exhaust,Look.Bumper,Look.Outfit);
    }
    if(Bench&&Tape->Live.Tyres.Num())UE_LOG(LogTemp,Display,TEXT("OD_STINT_REPLAY samples=%d marks=%d stops=%d"),Tape->Live.Tyres.Num(),Marks.Num(),Tape->Live.Tyres.Last().Stops);
    if(Bench&&Tape->Live.Crops.Num())UE_LOG(LogTemp,Display,TEXT("OD_FIELD_REPLAY cells=%d marks=%d frames=%d"),Tape->Live.Crops.Last().Cells(),Marks.Num(),Tape->Live.Crops.Num());
    if(Bench&&Tape->Live.Ore.Num())UE_LOG(LogTemp,Display,TEXT("OD_YARD_REPLAY ore=%d marks=%d frames=%d"),Tape->Live.Ore.Last().Loads(),Marks.Num(),Tape->Live.Ore.Num());
    UE_LOG(LogTemp,Display,TEXT("OD_REPLAY playing %.2f seconds %d drivers %d samples look=%d layout=%d ball=%d loads=%d event=%s"),FilmLength,Tape->Live.Drivers,Tape->Live.Frames.Num(),Tape->Live.Looks.Num(),Tape->Live.Layout.Len(),Tape->Live.Match.Num(),Tape->Live.Trailers.Num(),*Route.Title);
}
void FSession::ReviewEnd() {
    Opt.Camera=OldCamera;
    Climate=Tape->SavedClimate;Rules.Wet=Climate.Water;
    if(FromGallery) {
        FreeDrive();Menu(EScreen::Home,9);
    } else {
        if(Arena)Tape->SavedMatch.Pose(Tape->SavedMatch,0,*Arena);
        if(Tow&&Tape->Live.Trailers.Num())Tow->Apply(Tape->SavedHaul);
        if(Tape->Live.Ore.Num())Island.PlaybackOre(Tape->SavedOre,Tape->SavedOre,0);
        if(Tape->Live.Crops.Num())Tape->SavedField.Pose(*this,Tape->SavedField,0);
        for(int I=0;I<Racers.Num();++I){
            auto& R=Racers[I];R.Stint=Tape->Stints[I];R.S=Tape->Last[I];R.Input=Tape->Inputs[I];
            R.Out=Tape->Flags[I]&1;R.Team=Tape->Flags[I]>>1;Vehicle(R,Tape->IDs[I],true);
            if(R.Actor)R.Actor->SetActorHiddenInGame(R.Out&&I!=0);
        }
        Menu(EScreen::Results);
    }
    Watch=0;CleanReplay=false;
}
void FSession::FilmMarker(int32 Direction) {
    if(!Tape||Tape->Highlights.IsEmpty())return;
    const auto& Marks=Tape->Highlights;
    float At=Direction<0?Marks.Last():Marks[0];
    if(Direction>0){for(float T:Marks)if(T>FilmHead+.3f){At=T;break;}}
    else {for(float T:Marks)if(T<FilmHead-.65f)At=T;}
    FilmHead=At;Cut=true;
}
FString FSession::ReplayLens() const {
    static const TCHAR* Labels[]={TEXT("Director"),TEXT("Trackside"),TEXT("Pursuit"),TEXT("Aerial"),TEXT("Orbit")};
    static const TCHAR* Normal[]={TEXT("Chase"),TEXT("Bonnet"),TEXT("Cockpit"),TEXT("Long chase")};
    return Opt.Camera==4?Labels[FilmView]:Normal[FMath::Clamp(Opt.Camera,0,3)];
}
void FSession::DirectReplay(FVector Focus,double Size,bool OnDeck) {
    if(!Tape)return;
    const auto& Car=Racers[Watch];
    const auto& S=Car.S;
    const double Side=FMath::Fmod(FilmHead,10.f)<5.f?1.:-1.;
    const FVector Up=OnDeck?S.Rot.GetUpVector():FVector::UpVector;
    const FVector Forward=FVector::VectorPlaneProject(S.Vel,Up).GetSafeNormal(.1,S.Rot.GetForwardVector());
    const FVector Right=(Up^Forward).GetSafeNormal(.0001,S.Rot.GetRightVector());
    const int ClipIndex=FMath::FloorToInt(FilmHead/5.f);
    static const int Sequence[]={2,1,3,2,4,1,2,3};
    int Angle=FilmView?FilmView:Sequence[ClipIndex%UE_ARRAY_COUNT(Sequence)];
    const double Phase=FMath::Fmod(FilmHead,5.f)/5.;
    if(Angle==1&&S.Speed<6)Angle=4;
    FVector Target=Focus;
    if(Angle==1) {
        // The camera waits beside the recorded line, panning and widening as the car passes.
        FRacer Fix;
        Tape->Live.Interpolate(FMath::Min(FilmLength,(ClipIndex+.52f)*5.f),Fix,Watch);
        const FVector Vertical=OnDeck?Fix.S.Rot.GetUpVector():FVector::UpVector;
        const FVector Tangent=Fix.S.Vel.GetSafeNormal(.05,Fix.S.Rot.GetForwardVector());
        CamPos=Fix.S.Pos+Vertical*(3.25*Size)+(Vertical^Tangent).GetSafeNormal()*(Side*8.4*Size);
        if((CamPos-Focus).SizeSquared()>FMath::Square(160.+Size*14.)||((Vertical|Up)<.7&&OnDeck))Angle=2;
    }
    if(Angle==2) {
        const double Dolly=FilmView?-.63:.85-Phase*1.64;
        const double Lift=1.35+FMath::Sin(Phase*UE_DOUBLE_PI)*1.16;
        CamPos=Focus+(Forward*(Dolly*8.)+Right*(Side*6.75)+Up*Lift)*Size;
        Target+=Forward*(Size*.68);
    } else if(Angle==3) {
        CamPos=Focus+Up*(Size*16.+S.Speed*.16)-Forward*(Size*7.)+Right*(Side*9.);
        Target+=Forward*(Size*2.+S.Speed*.06);
        if(Arena&&Arena->Mode==EMode::Football) {
            Target=FMath::Lerp(Focus,Arena->Ball,.49);
            CamPos=Target+FVector(4,-32,29+FVector::Dist(Focus,Arena->Ball)*.46);
        }
    } else if(Angle==4) {
        const double A=FilmView?FilmAzimuth:FilmHead*.71f;
        const double R=10.6*Size;
        CamPos=Focus+(-Forward*FMath::Cos(A)+Right*FMath::Sin(A))*(R*FMath::Cos(FilmPitch))+Up*(R*FMath::Sin(FilmPitch));
    }
    CamPos=Island.ClipCamera(Focus,CamPos);
    const double Distance=FVector::Distance(CamPos,Target);
    const float Zoom=Angle==3?61.f:Angle==1?FMath::Clamp(float(100.*Size*5./FMath::Max(Distance,1.)),12.f,78.f):54.f;
    CamFov=FMath::Clamp(Zoom*FilmZoom,9.f,106.f);
    CamRot=FRotationMatrix::MakeFromXZ(Target-CamPos,Up).ToQuat();
}
void FSession::ReviewTick(float Dt) {
    auto Hit=[&](FKey A,FKey B){return PC->WasInputKeyJustPressed(A)||PC->WasInputKeyJustPressed(B);};
    if(Hit(EKeys::Escape,EKeys::Gamepad_FaceButton_Right)){ReviewEnd();return;}
    if(Hit(EKeys::Tab,EKeys::Gamepad_RightShoulder)){Watch=(Watch+1)%Racers.Num();Cut=true;}
    if(Hit(EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Bottom))FilmPause=!FilmPause;
    if(Hit(EKeys::F1,EKeys::Gamepad_FaceButton_Left))CleanReplay=!CleanReplay;
    if(Hit(EKeys::LeftBracket,EKeys::Gamepad_LeftTrigger))FilmMarker(-1);
    if(Hit(EKeys::RightBracket,EKeys::Gamepad_RightTrigger))FilmMarker(1);
    if(Hit(EKeys::Q,EKeys::Gamepad_LeftShoulder)){FilmView=(FilmView+4)%5;Opt.Camera=4;Cut=true;}
    if(Hit(EKeys::E,EKeys::Gamepad_FaceButton_Top)){FilmView=(FilmView+1)%5;Opt.Camera=4;Cut=true;}
    if(PC->WasInputKeyJustPressed(EKeys::Home)){FilmHead=0;Cut=true;}
    if(PC->WasInputKeyJustPressed(EKeys::End)){FilmHead=FilmLength;FilmPause=true;Cut=true;}
    if(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))FilmZoom=FMath::Max(.58f,FilmZoom*.9f);
    if(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))FilmZoom=FMath::Min(2.4f,FilmZoom*1.12f);
    float DX,DY;PC->GetInputMouseDelta(DX,DY);
    const float X=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX),Y=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    if(FMath::Abs(X)+FMath::Abs(Y)>.25f||PC->IsInputKeyDown(EKeys::RightMouseButton)) {
        FilmView=4;Opt.Camera=4;
        FilmAzimuth+=DX*.007f+X*Dt*2.2f;
        FilmPitch=FMath::Clamp(FilmPitch+DY*.006f+Y*Dt*1.6f,-.11f,1.54f);
    }
    if(Hit(EKeys::W,EKeys::Gamepad_DPad_Up))FilmSpeed=FMath::Min(4.f,FilmSpeed*2);
    if(Hit(EKeys::S,EKeys::Gamepad_DPad_Down))FilmSpeed=FMath::Max(.125f,FilmSpeed*.5f);
    if(Hit(EKeys::A,EKeys::Gamepad_DPad_Left))FilmHead=FMath::Max(0.f,FilmHead-4);
    if(Hit(EKeys::D,EKeys::Gamepad_DPad_Right))FilmHead=FMath::Min(FilmLength,FilmHead+4);
    if(Hit(EKeys::C,EKeys::Gamepad_Special_Left)){Opt.Camera=(Opt.Camera+1)%5;Cut=true;}
    if(!FilmPause)FilmHead+=Dt*FilmSpeed;
    if(FilmHead>FilmLength){FilmHead=0;Cut=true;}
    Track.Advance(FilmHead,FilmPause?0.f:Dt*FilmSpeed);
    for(int I=0;I<Racers.Num();++I) {
        auto& R=Racers[I];
        int Style=-1;
        int K=Tape->Live.Interpolate(FilmHead,R,I,&Style,Arena.Get(),Tow.Get(),this);
        if(R.V.Id!=Fleet[K].Id||Style!=Tape->LastLooks[I]){
            const int Previous=(!Cut&&!FilmPause&&R.V.Id!=Fleet[K].Id&&Tape->LastLooks[I]>=0)?Id(R.V.Id):-1;
            if(Tape->Live.Looks.IsValidIndex(Style))Tape->Live.Looks[Style].Build(*this,R,K);
            else Vehicle(R,K,true);
            if(Previous>=0)ShiftEffects(R,Previous);
            Tape->LastLooks[I]=Style;
        }
        R.Art.SetCockpit(I==Watch&&Opt.Camera==2);
    }
}
}
