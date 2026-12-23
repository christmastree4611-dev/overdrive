#pragma once
#include "DriveTypes.h"

namespace OD {
class FMotorAudio {
public:
    enum class ESource:uint8 { Petrol, Diesel, Electric, Jet, Rotor, Prop, Water, Sub, Sail, Cycle, Fan };
    // The four-stroke cycle contains the actual number and spacing of impulses.
    // Tables change only on a vehicle switch. Phase, load and resonators continue
    // at the audio sample rate, independently of the game frame rate.
    struct FPowerUnit {
        static constexpr int Size=2048;
        FString Model;
        ESource Source=ESource::Petrol;
        EEngineProfile Profile=EEngineProfile::Standard;
        float Compressor=0,Spool=0,Vent=0,Surge=0,Port=0;
        float Body[Size]={},Bark[Size]={};
        int Cylinders=4,Pipe=213,Gear=1;
        float Redline=7000,Gain=.85f;
        float Rev=1050,Load=.1f,Throttle=0,Pressure=0;
        float Cycle=0,Intake=0,Whine=0,Flames=0,Shift=0;
        float Flow=0,IntakeNoise=0,Old=0,Low=0,Mount=0,PipeBody=0,PipeTail=0;
        float Chamber=0,Piston=0,Grain=0,Manifold=0,Rasp=.4f;
        bool Crossplane=false;
        float Echo[1024]={};int Head=0;
        void Configure(const FSpec& V);
        void GearChange(int Next,float Gas);
        float Voice(float RPM,float Gas,float Speed,float Noise,float Boost,float Rotor,float Induction=0);
        float Tone(const float* Wave,float T) const;
    } Motor;
    void Transform(const FSpec& Vehicle);
    float FuseAge=2,FuseLevel=0,FuseCycle=0,FuseWash=0;
    float SweepTime=1,SweepBody=0,SweepEdge=0,SweepAir=0,SweepHz=405;
    struct FPass {
        float Pan=0,Volume=0,Pitch=0,Phase=0,Current=0,Frequency=0,Position=0,WindTarget=0,WindMix=0;
    } Nearby[4];
    float Texture=0,Stones[2]={},Chip[2]={};
    float Jack=0,Valve=0,DriverPhase[2]={},Hammer[2]={},Socket[2]={},Spindle[2]={};
    float Rumble=0,Road=0,WindL=0,WindR=0,Wind=0,Slip=0,Squeal=0;
    float GearClack=0,Suspension=0,Hit=0,HitCycle=0,Velocity=0;
    float Weather=0,RainL=0,RainR=0,Storm=0,Air=0,WeatherAge=0;
    float TerrainPhase=0,TerrainClock=0,TerrainGain=0;
    float Smoothing[2]={},Limit=1,Signal=0,CountIn=0,Gain=0,Bias[2]={};
    float Tail[8192]={};int EchoAt=0;
    struct FSteps {
        int Side=-1;
        float Strike=0, Scuff=0, Water=0, Pitch=0, PitchHz=88, Breath=0, BreathPhase=0;
        float Pan=0, Pebbles=0, Heel=0, DistanceGain=1, ParkingPan=0;
        bool Active=false, Wet=false, Grounded=false;
    } Steps;
    bool OldGround=false;
    uint32 Seed=774881;
    float Noise();
    void Mix(struct FSession& Game,int16* Samples,int Count,float Dt);
    TArray<uint8> Probe;
    void Capture(const int16* Samples,int Num,const FString& Path,bool End);
};
}
