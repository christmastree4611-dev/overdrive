#include "Session.h"
#include "MotorAudio.h"
#include "OverdriveGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryWriter.h"
namespace OD {
void FMotorAudio::Capture(const int16* Samples,int Num,const FString& Path,bool End) {
#if !UE_BUILD_SHIPPING
    if(Probe.Num()<48000*4*22)Probe.Append(reinterpret_cast<const uint8*>(Samples),Num*4);
    if(!End||Probe.Num()<4096)return;
    double Energy=0,LeftRight=0,Hi=0;
    const auto* MixData=reinterpret_cast<const int16*>(Probe.GetData());
    int Frames=Probe.Num()/4;
    for(int I=0;I<Frames;++I) {
        double L=MixData[I*2]/32768.,R=MixData[I*2+1]/32768.;
        Energy+=(L*L+R*R)*.5;
        LeftRight+=FMath::Square(L-R);
        Hi=FMath::Max3(Hi,FMath::Abs(L),FMath::Abs(R));
    }
    TArray<uint8> Wave;
    FMemoryWriter Writer(Wave);
    auto Four=[&](const char* Word){Writer.Serialize((void*)Word,4);};
    auto DWord=[&](int32 V){Writer<<V;};
    auto Short=[&](int16 V){Writer<<V;};
    Four("RIFF");DWord(36+Probe.Num());Four("WAVE");Four("fmt ");DWord(16);Short(1);Short(2);
    DWord(48000);DWord(192000);Short(4);Short(16);Four("data");DWord(Probe.Num());
    Writer.Serialize(Probe.GetData(),Probe.Num());
    IFileManager::Get().MakeDirectory(*Path,true);
    const bool Saved=FFileHelper::SaveArrayToFile(Wave,*(Path/TEXT("Driving.wav")));
    UE_LOG(LogTemp,Display,TEXT("OD_MIX seconds=%.2f peak=%.4f rms=%.4f stereo=%.4f saved=%d"),Frames/48000.,Hi,FMath::Sqrt(Energy/Frames),FMath::Sqrt(LeftRight/Frames),Saved);
    Probe.Reset();
#endif
}
void FSession::SoundTick(float Dt) {
    if(!Sound) {
        if(FParse::Param(FCommandLine::Get(),TEXT("nosound"))) return;
        Sound=NewObject<USoundWaveProcedural>(Driver);
        Sound->SetSampleRate(48000);Sound->NumChannels=2;Sound->Duration=INDEFINITELY_LOOPING_DURATION;
        Sound->bLooping=false;Sound->SoundGroup=SOUNDGROUP_Effects;
        Audio=NewObject<UAudioComponent>(Driver);
        Audio->bAutoActivate=false;Audio->bIsUISound=true;
        Audio->SetSound(Sound);Audio->RegisterComponent();
        EngineSound=MakeShared<FMotorAudio>();
    }
    constexpr int Target=3072;
    int32 Frames=FMath::Clamp(Target-Sound->GetAvailableAudioByteCount()/4,0,Target);
    if(Frames<=0)return;
    TArray<int16,TInlineAllocator<Target*2>> Samples;
    Samples.SetNumUninitialized(Frames*2);
    EngineSound->Mix(*this,Samples.GetData(),Frames,Dt);
    Sound->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Frames*4);
    if(!Audio->IsPlaying())Audio->Play();
#if !UE_BUILD_SHIPPING
    if(Bench&&!MixDone&&FParse::Param(FCommandLine::Get(),TEXT("ODMix"))) {
        MixDone=Total>TestTime-.12f||Finished;
        EngineSound->Capture(Samples.GetData(),Frames,SaveRoot(),MixDone);
    }
#endif
}
}
