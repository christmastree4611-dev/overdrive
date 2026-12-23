#include "LapBook.h"
#include "Session.h"
#include "Misc/FileHelper.h"
#include "Serialization/BufferArchive.h"
#include "Serialization/MemoryReader.h"

namespace OD {
namespace {
constexpr uint32 TimingVersion=0x4C505331;
void DeriveSections(float (&Out)[3],const TArray<float>& Plot,int Cells) {
    for(int K=0;K<3;++K)Out[K]=Plot[(K+1)*Cells]-Plot[K*Cells];
}
float CurrentDistance(const FCourse& C,const FRacer& R) {
    // Entry into the gate radius precedes the centre of the checkpoint.
    // Project back onto the approach until the car reaches the new segment.
    const auto& A=C.Gates[R.Next-1];const auto& B=C.Gates[R.Next];
    const FVector AB=B.P-A.P;
    const FVector offset=R.S.Pos-A.P;
    float Along=float((offset|AB)/FMath::Max(.001,AB.Size()));
    if(Along<=0&&R.Next>1) {
        const auto Prev=(A.P-C.Gates[R.Next-2].P).GetSafeNormal();
        Along=FMath::Min(0.f,float(offset|Prev));
    }
    return FMath::Clamp(A.Distance+Along,0.f,B.Distance);
}
}
FString FSession::TimingKey()const {
    // Index on performance settings and course geometry. Paint, driver and
    // starting lap count must never split otherwise comparable attempts.
    const auto& V=Me().V;
    uint32 Shape=FCrc::StrCrc32(*Route.Title);
    for(const auto& G:Route.Gates) {
        const int32 Tag[]={FMath::RoundToInt(G.P.X*10),FMath::RoundToInt(G.P.Y*10),
                           FMath::RoundToInt(G.P.Z*10),FMath::RoundToInt(G.Radius*10)};
        Shape=FCrc::MemCrc32(Tag,sizeof(Tag),Shape);
    }
    const float Setup[]={V.Mass,V.Power,V.Grip,V.TopSpeed,V.Torque,V.Aero,V.Bias,V.Travel,V.Brake,V.Diff,V.Spring,
        V.Drag,V.Ratio,V.Steer,V.ComHeight,V.CamberFront,V.CamberRear,V.ToeFront,V.ToeRear,V.TorqueFront,V.BrakeFront,
        V.SpringFront,V.SpringRear,V.DamperFront,V.DamperRear,V.WingFront,V.WingRear,float(V.Drive),float(V.Engine),float(Opt.Gravity),float(Opt.Boost),
        float(GateRule),float(Opt.Assist),float(Qualifying),InStint()?float(TyreUse):0.f,HotLap()?1.f:0.f};
    Shape=FCrc::MemCrc32(Setup,sizeof(Setup),Shape);
    if(Custom||!Route.External.IsEmpty())Shape=FCrc::StrCrc32(*(Custom?Draft.ToJson():Route.External),Shape);
    return FString::Printf(TEXT("Lap_%08X_%s"),Shape,*V.Id);
}
void FLapBook::Read() {
    TArray<uint8> Bytes;
    const int Expected=8+(Cells*3+1)*4+12;
    if(IFileManager::Get().FileSize(*File)!=Expected||!FFileHelper::LoadFileToArray(Bytes,*File))return;
    FMemoryReader Reader(Bytes);
    int32 Length=0;uint32 Magic=0;
    Reader<<Magic<<Length;
    if(Magic!=TimingVersion||Length!=Cells*3+1)return;
    TArray<float> Loaded;Loaded.SetNumUninitialized(Length);
    Reader.Serialize(Loaded.GetData(),Length*4);
    float Sections[3]{};Reader.Serialize(Sections,12);
    if(Reader.IsError()||Loaded[0]!=0||Loaded.Last()<1.f||Loaded.Last()>86400)return;
    for(int I=1;I<Length;++I)if(!(Loaded[I]>=Loaded[I-1]&&Loaded[I]<=86400.f))return;
    for(float Value:Sections)if(!(Value>0&&Value<Loaded.Last()))return;
    Reference=MoveTemp(Loaded);
    DeriveSections(Best.Section,Reference,Cells);Best.Time=Reference.Last();
    for(int I=0;I<3;++I)Purple[I]=Sections[I];
}
bool FLapBook::Write()const {
    if(Reference.Num()!=Cells*3+1)return false;
    FBufferArchive Bytes;
    int32 Length=Reference.Num();uint32 Magic=TimingVersion;
    Bytes<<Magic<<Length;
    for(float Time:Reference)Bytes<<Time;
    for(float Time:Purple)Bytes<<Time;
    const auto Temp=File+TEXT(".writing");
    auto& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(File),true);
    return FFileHelper::SaveArrayToFile(Bytes,*Temp)&&Files.Move(*File,*Temp,true,false,false,true);
}
void FLapBook::Begin(int Compound) {
    Plot.SetNumZeroed(Cells*3+1);
    Current=FLapTimes();Current.Tyre=Compound;
    Next=1;Last=Stamp=0;Delta=0;Ready=false;Sector=0;
}
void FLapBook::Advance(float U,float T) {
    if(T<0||U<0)return;
    const float Index=FMath::Min(U,1.f)*Cells*3;
    if(Index>Last) {
        while(Next<=Index&&Next<Plot.Num()) {
            Plot[Next]=FMath::Lerp(Stamp,T,FMath::Clamp((Next-Last)/(Index-Last),0.f,1.f));
            if(Next%Cells==0) {
                const int K=Next/Cells-1;
                Sector=K+1;Current.Section[K]=Plot[Next]-Plot[Next-Cells];
                if(Current.Clean&&(!Purple[K]||Current.Section[K]<Purple[K]))Current.Improved|=1<<K;
                At=T;Recent=Current.Section[K];
                Change=Best.Time>0?Recent-Best.Section[K]:0;
            }
            ++Next;
        }
        Last=Index;Stamp=T;
    }
    Ready=Current.Clean&&Best.Time>0&&T>.1f;
    if(Ready) {
        const int A=FMath::Clamp(int(Index),0,Reference.Num()-2);
        Delta=T-FMath::Lerp(Reference[A],Reference[A+1],FMath::Clamp(Index-A,0.f,1.f));
    }
}
void FSession::GetTiming() {
    Splits.Reset();
    if(Online||Practice()||!StartOptions(Route))return;
    Splits=MakeShared<FLapBook>();
    auto& B=*Splits;
    B.Key=TimingKey();
    B.File=SaveRoot()/TEXT("LapTimes")/(B.Key+TEXT(".odl"));
    B.Cells=FMath::Clamp(FMath::RoundToInt(Route.Length/9.f),30,4096);
    if(!Bench||Test==TEXT("film")||Test==TEXT("ghost")||(HotLap()&&Test==TEXT("auto")))B.Read();
    B.Begin(InStint()?Me().S.Tyres.Compound:-1);
    if(HotLap())PB=B.Best.Time;
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_CLOCK start=%d model=%s cells=%d previous=%.3f key=%s"),StartMode,*Me().V.Id,B.Cells*3,B.Best.Time,*B.Key);
}
void FSession::LoseLap(FRacer& R) {
    if(!Splits||&R!=&Me()||R.Done||R.Out)return;
    auto& B=*Splits;
    B.Current.Clean=false;B.Ready=false;B.Current.Improved=0;
    R.Art.Split(0,false);
}
void FSession::LapTick() {
    if(!Splits||Count>0||Finished||Me().Done||Me().Out)return;
    auto& R=Me();auto& B=*Splits;
    if(R.Stint.InLane()){
        LoseLap(R);
        return;
    }
    if(!Route.Gates.IsValidIndex(R.Next)||R.Next<1)return;
    const float U=CurrentDistance(Route,R)/Route.Length;
    B.Advance(FMath::Clamp(U,0.f,.99999f),Elapsed-R.LapStart);
    if(!Headless)R.Art.Split(B.Delta,B.Ready);
}
void FSession::LapPass(FRacer& R,int Gate,float Crossing) {
    if(!Splits||&R!=&Me()||Gate!=Route.Gates.Num()-1)return;
    auto& B=*Splits;
    const float Duration=Crossing-R.LapStart;
    if(HotLap())RecordStep(true);
    B.Advance(1.f,Duration);
    B.Current.Time=Duration;
    B.Current.Clean&=Duration>1&&B.Sector==3&&B.Current.Section[0]>0&&B.Current.Section[1]>0&&B.Current.Section[2]>0;
    if(B.Current.Clean) {
        if(!R.BestLap||Duration<R.BestLap)R.BestLap=Duration;
        for(int K=0;K<3;++K)if(B.Current.Improved&(1<<K)){
            B.Purple[K]=B.Current.Section[K];B.Dirty=true;
        }
        if(!B.Best.Time||Duration<B.Best.Time) {
            B.Best=B.Current;B.Reference=B.Plot;B.Personal=B.Dirty=true;
            if(HotLap())CutGhost(R.LapStart,Crossing,R.Lap);
        }
    }
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_LAP lap=%d clean=%d time=%.3f S1=%.3f S2=%.3f S3=%.3f best=%.3f ideal=%.3f mask=%d"),R.Lap,B.Current.Clean,Duration,B.Current.Section[0],B.Current.Section[1],B.Current.Section[2],B.Best.Time,B.Purple[0]+B.Purple[1]+B.Purple[2],B.Current.Improved);
    B.History.Add(B.Current);B.Report=HotLap();
    if(B.Dirty)SaveLap();
    if(R.Lap<TotalLaps)B.Begin(InStint()?R.S.Tyres.Compound:-1);
    R.Art.Split(0,false);
}
void FSession::SaveLap(){
    if(!Splits||!Splits->Dirty||!Splits->Best.Time)return;
    if(Bench&&Test!=TEXT("film")&&Test!=TEXT("ghost"))return;
    if(Splits->Write())Splits->Dirty=false;
    else Notify(TEXT("Lap time could not be saved"));
}
}
