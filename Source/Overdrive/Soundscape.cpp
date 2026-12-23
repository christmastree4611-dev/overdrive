#include "Session.h"
#include "MotorAudio.h"
#include "OverdriveGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/FileHelper.h"

namespace OD {
namespace Stereo {
constexpr float Step=1.f/48000.f;
static float Advance(float& Phase,float Hz) {
    Phase+=Hz*Step;
    if(Phase>=1)Phase-=1;
    return FMath::Sin(Phase*UE_TWO_PI);
}
static float Clip(float Value) {
    // Soft shoulder at -2.5 dB preserves the shape of a quiet motor.
    if(Value>.74f)return .74f+.26f*(Value-.74f)/(.26f+Value-.74f);
    if(Value<-.74f)return -.74f+.26f*(Value+.74f)/(.26f-Value-.74f);
    return Value;
}
}
float FMotorAudio::Noise() {
    Seed^=Seed<<13;Seed^=Seed>>17;Seed^=Seed<<5;
    return float(int32(Seed))/2147483648.f;
}
void FMotorAudio::Transform(const FSpec& Vehicle) {
    SweepTime=0;SweepBody=SweepEdge=SweepAir=0;
    SweepHz=Vehicle.Air()?742.f:Vehicle.Sea()?318.f:Vehicle.Kind==EKind::Bike?579.f:466.f;
}
void FMotorAudio::Mix(FSession& G,int16* Out,int Count,float Dt) {
    using namespace Stereo;
    const auto& R=G.Exhibiting()?G.Exhibit:G.Racers[G.ViewSeat()];
    const auto& S=R.S;
    const auto& V=R.V;
    const bool Viewing=G.Screen==EScreen::Replay||G.Screen==EScreen::Spectate||G.ViewSeat()!=0;
    const float Throttle=(Viewing&&!(G.Screen==EScreen::Replay&&G.PlaybackControls))?FMath::Clamp(.19f+S.Accel*.055f,.12f,.95f):R.Input.Gas;
    const float Spool=Viewing&&V.Engine==EEngineProfile::Turbo?Throttle*FMath::Clamp(S.Rpm/V.Redline*1.8f,0.f,1.f):S.Pressure;
    const float Demand=Viewing||V.Engine==EEngineProfile::Standard?Throttle:.69f*Throttle+.31f*S.MotorLoad;
    Motor.Configure(V);
    Motor.GearChange(S.Gear,Throttle);
    const auto& F=R.Foot;
    const FVector Listener=F.Active?F.Pos:S.Pos;
    const FVector Speed=F.Active?F.Vel:S.Vel;
    const FVector Right=G.CamRot.GetRightVector();
    const FVector ToCar=S.Pos-Listener;
    const float ParkGain=F.Active?float(1.4/(2.+ToCar.Size())):1.f;
    const float ParkPan=F.Active?.79f*float(Right|ToCar.GetSafeNormal()):0.f;
    const bool Indoor=!F.Active&&G.Opt.Camera==2&&G.Screen==EScreen::Drive;
    const float Effort=F.Active?FMath::Clamp((1-F.Stamina)*2.f+.24f*(F.Sprint?1.f:0.f),0.f,1.f):0.f;
    if(F.Active) {
        // Lock footfalls to the planted leg of the skeletal pose, including at low FPS.
        const int Side=F.Phase>UE_PI?1:0;
        const bool Touch=F.Grounded&&!Steps.Grounded&&F.Landing>.05f;
        const bool Swing=Steps.Side!=Side&&Steps.Active;
        if(F.Swimming) {
            if(!Steps.Wet)Steps.Water=1.5f;
            else if(Swing)Steps.Water=.17f+.78f*F.Stride;
        } else if(F.Grounded && (Touch||(Swing&&F.Stride>.09f))) {
            const FGround Floor=G.Island.Probe(F.Pos+FVector(0,0,.33),-FVector::UpVector,1.3);
            const bool Soft=Floor.Surface==ESurface::Grass||Floor.Surface==ESurface::Sand||
                Floor.Surface==ESurface::Dirt||Floor.Surface==ESurface::Gravel||Floor.Surface==ESurface::Snow;
            const float Weight=Touch?.75f+F.Landing:.54f*F.Stride*(1-F.Crouch*.62f)+(F.Sprint?.16f:0.f);
            Steps.Strike=Weight*(Soft?.6f:1.f);
            Steps.Scuff=Weight*(Soft?1.22f:.42f);
            Steps.PitchHz=(Soft?64.f:87.f)+(Side?4.f:-4.f)+8.f*Noise();
            Steps.Water=FMath::Max(Steps.Water,Weight*G.Rules.Wet*.38f);
            Steps.Pan=Touch?0.f:(Side?.12f:-.12f);
        }
        Steps.Side=Side;
    }
    Steps.Active=F.Active;
    Steps.Grounded=F.Grounded;
    Steps.Wet=F.Swimming;
    const bool Snow=S.Surface==ESurface::Snow;
    const bool Rural=Snow||S.Surface==ESurface::Grass||S.Surface==ESurface::Dirt||S.Surface==ESurface::Gravel||S.Surface==ESurface::Sand;
    const float Moving=FMath::Clamp(S.Speed/95.f,0.f,1.36f);
    const float RPM=FMath::Clamp(S.Rpm,420.f,28500.f);
    float Rolling=S.Grounded?FMath::Min(1.f,S.Speed/56.f):0;
    const float TextureLevel=Rural&&S.Grounded?S.Roughness*FMath::Min(1.f,S.Speed*.12f):0.f;
    const bool Coarse=S.Surface==ESurface::Gravel||S.Surface==ESurface::Dirt;
    const float Scatter=Coarse?FMath::Clamp(.004f+S.Speed*.00036f,.004f,.035f):.003f;
    float TrackBias[2];
    for(int I=0;I<2;++I)TrackBias[I]=FMath::Min(1.5f,.57f+25.f*(FMath::Abs(S.Wheels[I].Rut)+FMath::Abs(S.Wheels[I+2].Rut)));
    const float Wet=G.Rules.Wet*(1-G.Immersion);
    const float Rainfall=G.Climate.Clouds()*(1-G.Immersion);
    float WheelSlip=0;
    for(const auto& W:S.Wheels) if(W.Contact)WheelSlip=FMath::Max(WheelSlip,FMath::Abs(W.Slip));
    const float Tyre=V.Air()||V.Sea()||!S.Grounded?0.f:FMath::Clamp((FMath::Abs(S.Slip)-6)*.05f+
        FMath::Max(0.f,WheelSlip-.28f)*.93f,0.f,1.f)*FMath::Min(1.f,S.Speed*.27f);
    const float Level=G.Opt.Volume*.01f*(G.Live()||Viewing?1.f:.31f);
    const float Power=G.EngineMix*.01f,Ambience=G.WorldMix*.01f;
    if(!OldGround&&S.Grounded&&Velocity< -3.5f)Suspension=FMath::Clamp((-Velocity-3.5f)*.052f,0.f,1.f);
    OldGround=S.Grounded;
    Velocity=S.Vel.Z;
    if(G.Shake>.16f)Hit=FMath::Max(Hit,G.Shake*.92f);
    const bool Surface=S.InWater&&G.Immersion<.15;
    const float Cutoff=G.Immersion>.05?.067f:Indoor?.196f:.81f;
    const float After=G.Climate.StormAge(true);
    if(After<.14f&&After<WeatherAge)Storm=.88f*Rainfall;
    WeatherAge=After;
    // Only the strongest nearby sources use continuous oscillators. Relative
    // speed along the listening ray shifts pitch as opponents pass the camera.
    struct FNearby {float Gain=0,Position=0,Frequency=0,Wash=0;};
    FNearby Best[4];
    auto Pass=[&](const FRacer& Other) {
        if(&Other==&R||Other.Out||Other.Done)return;
        const FVector Separation=Other.S.Pos-Listener;
        if(Separation.SizeSquared()>5200.)return;
        const double Dist=FMath::Max(1.,Separation.Size());
        const FVector Unit=Separation/Dist;
        const float SpeedAlong=float((Other.S.Vel-Speed)|Unit);
        const float Ratio=FMath::Clamp(343.f/(343.f+FMath::Clamp(SpeedAlong,-155.f,155.f)),.69f,1.75f);
        FNearby Entry;
        Entry.Gain=(.13f+FMath::Min(.28f,Other.S.Speed*.006f))*float(8./(Dist+7.));
        Entry.Position=float((Right|Unit)*.87);
        Entry.Frequency=FMath::Clamp(Other.S.Rpm/60.f*(Other.V.Mass>2400?1.48f:2.09f)*Ratio,35.f,1450.f);
        if(Other.V.Pedals()||Other.V.Ability==TEXT("sail")||Other.V.Ability==TEXT("proa")||Other.V.Ability==TEXT("icesail")){
            Entry.Gain*=FMath::Min(.66f,Other.S.Speed*.054f);
            Entry.Frequency=Other.S.Speed*(Other.V.Pedals()?15.8f:1.1f)*Ratio;Entry.Wash=1.f;
        }
        for(auto& Target:Best)if(Entry.Gain>Target.Gain)Swap(Target,Entry);
    };
    if(!G.Qualifying)for(auto& P:G.Racers)Pass(P);
    if(!G.Race)G.VisitTraffic(Pass);
    for(int K=0;K<4;++K){
        Nearby[K].Volume=Best[K].Gain;Nearby[K].Pan=Best[K].Position;
        Nearby[K].Pitch=Best[K].Frequency;Nearby[K].WindTarget=Best[K].Wash;
    }
    const bool Servicing=G.InStint()&&R.Stint.Phase==FStint::Working&&(!G.FilmPause||G.Screen!=EScreen::Replay);
    const bool TerrainWarning=G.Screen==EScreen::Drive&&!F.Active&&S.PullUp>.18f;
    const float Boost=(S.Boosting&&!V.Pedals())||(S.PadTime>.1f&&S.PadPower>0)?1.f:0.f;
    for(int I=0;I<Count;++I) {
        float L=Noise(),H=Noise();
        const float White=(L+H)*.707f;
        const float MotorOut=Motor.Voice(RPM,Demand,S.Speed,White,Boost,S.Rotor,Spool);
        Gain+=(Level-Gain)*.0018f;
        WindL+=.09f*(L-WindL);WindR+=.09f*(H-WindR);
        Wind+=(Moving-Wind)*.001f;Slip+=(Tyre-Slip)*.0012f;
        Rumble+=.019f*(White-Rumble);
        Road+=(Rolling-Road)*.0013f;
        Weather+=(Rainfall-Weather)*.001f;
        Steps.DistanceGain+=.0014f*(ParkGain-Steps.DistanceGain);
        Steps.ParkingPan+=.0014f*(ParkPan-Steps.ParkingPan);
        const float Airflow=Steps.DistanceGain*(Wind*(R.V.Air()?.46f:.35f)+Motor.Pressure*.24f);
        const float Squeak=Advance(Squeal,465.f+S.Speed*2.6f+Rumble*430.f+Slip*321.f);
        const float Skid=.136f*Slip*(Snow?.72f*(WindL+WindR):Rural?1.2f*White:Squeak+WindL*1.4f);
        const float Contact=Road*(Snow?Rumble*.94f+(WindR+WindL)*.36f+White*.026f:Rural?Rumble*1.12f+White*.043f:Rumble*.61f+White*.015f+Wet*WindR*.092f);
        const float Debris=Advance(HitCycle,47.f+37.f*Hit)*(Hit*.21f+Suspension*.19f)+
            Hit*(White*.051f+Rumble*1.16f)+Suspension*WindR*.27f;
        Hit*=.99961f;Suspension*=.99951f;
        const float Source=Steps.DistanceGain*(MotorOut*.385f*Power+(Skid+Contact+Debris)*Ambience);
        float StepSound=0;
        if(F.Active||Steps.Strike+Steps.Water+Steps.Scuff+Steps.Breath>.0005f) {
            const float Bass=Advance(Steps.Pitch,Steps.PitchHz+Steps.Strike*47.f);
            Steps.Heel+=.061f*(White-Steps.Heel);
            Steps.Pebbles+=.34f*(White-Steps.Pebbles);
            Steps.Breath+=(Effort-Steps.Breath)*.00019f;
            const float Breathing=Advance(Steps.BreathPhase,.28f+.50f*Steps.Breath);
            StepSound=(Steps.Strike*(Bass*.145f+Steps.Heel*.31f)+
                Steps.Scuff*(Steps.Pebbles-Steps.Heel)*.162f+
                Steps.Water*(Rumble*.65f+Steps.Heel*.18f+Steps.Pebbles*.073f)+
                Steps.Breath*(.055f+.046f*Breathing)*Steps.Heel)*Ambience;
            Steps.Strike*=.99934f;Steps.Scuff*=.99953f;Steps.Water*=.999803f;
        }
        float Main=Source+StepSound+Rumble*Storm*1.48f*Ambience;
        Storm*=.999969f;
        const float BiasPan=Source*Steps.ParkingPan+StepSound*Steps.Pan;
        float Mix[2]={Main-BiasPan,Main+BiasPan};
        if(Servicing) {
            // Release the jacks, undo the locknuts, tighten the fresh set
            // and lower the car. Opposite sides start a little apart.
            const float U=R.Stint.Service;
            const float JackAir=FMath::Max(0.f,1.f-10.f*FMath::Min(FMath::Abs(U-.065f),FMath::Abs(U-.915f)));
            Valve+=.006f*(JackAir-Valve);
            const float Thunk=Advance(Jack,68.f+JackAir*39.f);
            for(int Side=0;Side<2;++Side){
                const float A=U-Side*.028f;
                const float P=FMath::Min(FMath::Abs(A-.204f),FMath::Abs(A-.701f));
                const float Work=FMath::Clamp((.108f-P)*53.f,0.f,1.f);
                Spindle[Side]+=(Work-Spindle[Side])*.0017f;
                const float NoiseSide=Side?H:L;
                Socket[Side]+=.39f*(NoiseSide-Socket[Side]);
                const float Rotor=Advance(DriverPhase[Side],479.f+Side*56.f+Spindle[Side]*(566.f+WindR*137.f));
                const float HitRate=Advance(Hammer[Side],53.f+Side*6.f+Spindle[Side]*38.f);
                const float Impulse=FMath::Max(0.f,HitRate*.89f+.09f);
                const float AirGun=Spindle[Side]*(Socket[Side]*.12f+Rotor*.039f+Impulse*Impulse*(Rotor*.084f+.24f*Socket[Side]));
                Mix[Side]+=Ambience*(AirGun+Valve*(.049f*NoiseSide+.089f*Thunk+.28f*Rumble));
            }
        } else {
            Valve=Spindle[0]=Spindle[1]=0;
        }
        if(TextureLevel>.0001f||Texture>.0001f){
            Texture+=(TextureLevel-Texture)*.0016f;
            // A load change excites the chassis. Loose stones hit each arch
            // independently, while snow and sand damp the higher frequencies.
            for(int Side=0;Side<2;++Side){
                const float NoiseSide=Side?H:L;
                Stones[Side]+=(NoiseSide-Stones[Side])*(Coarse?.27f:.08f);
                if(NoiseSide>1.f-Scatter)Chip[Side]=1.f;
                Chip[Side]*=Coarse?.981f:.968f;
                const float Spatter=(NoiseSide-Stones[Side])*Chip[Side]*(Coarse?.162f:.037f);
                const float Thud=Rumble*.82f+Stones[Side]*(Snow?.095f:.17f);
                Mix[Side]+=Texture*Ambience*TrackBias[Side]*(Thud+Spatter);
            }
        }
        for(auto& P:Nearby) {
            if(P.Volume<=0&&P.Current<.002f)continue;
            P.Current+=(P.Volume-P.Current)*.0017f;
            P.Frequency+=(P.Pitch-P.Frequency)*.0016f;
            P.Position+=(P.Pan-P.Position)*.001f;
            const float Fundamental=Advance(P.Phase,P.Frequency);
            P.WindMix+=(P.WindTarget-P.WindMix)*.0012f;
            const float Tone=Fundamental*.38f+.21f*FMath::Sin(UE_TWO_PI*P.Phase*2)+.37f*WindL;
            const float Wash=(WindR*.47f+White*.078f)*(.77f+.23f*Fundamental);
            const float Note=P.Current*FMath::Lerp(Tone,Wash,P.WindMix)*Power;
            Mix[0]+=Note*(1-P.Position);Mix[1]+=Note*(1+P.Position);
        }
        const float Hiss=Weather*.024f+(Surface?FMath::Min(.06f,S.Speed*.0016f):0.f);
        Mix[0]+=(Airflow*WindL*.58f+Hiss*L)*Ambience;
        Mix[1]+=(Airflow*WindR*.58f+Hiss*H)*Ambience;
        float TerrainTone=0;
        if(TerrainWarning||TerrainGain>.001f) {
            TerrainClock=TerrainWarning?FMath::Fmod(TerrainClock+Step,.88f):0.f;
            const float Burst=FMath::Fmod(TerrainClock,.18f);
            const bool On=TerrainWarning&&TerrainClock<.54f&&Burst<.116f;
            TerrainGain+=((On?.19f:0.f)-TerrainGain)*.004f;
            TerrainTone=Advance(TerrainPhase,845.f+880.f*Burst)*TerrainGain;
        }
        const float Mark=Advance(Signal,G.PitchTone>0?G.PitchTone:700.f);
        CountIn=G.Beep>0?FMath::Min(1.f,CountIn+.007f):FMath::Max(0.f,CountIn-.006f);
        const float Chime=(Mark+.18f*FMath::Sin(Signal*UE_TWO_PI*2))*.219f*CountIn*FMath::Clamp(G.Beep*36,0.f,1.f);
        G.Beep=FMath::Max(0.f,G.Beep-Step);
        float Sweep[2]={};
        if(SweepTime<.57f) {
            // A short bass drop and a moving band of noisy harmonics. The
            // destination vehicle determines the pitch of the trailing note.
            const float U=SweepTime/.57f;
            const float TailOff=1.f-U;
            const float Ease=FMath::Min(1.f,U*42.f)*TailOff*TailOff;
            const float Thump=Advance(SweepBody,43.f+118.f*TailOff*TailOff*TailOff*TailOff);
            const float Edge=Advance(SweepEdge,131.f+SweepHz*(1.f-TailOff*TailOff));
            const float Q=.065f+.18f*(1.f-FMath::Abs(.5f-U)*2.f);
            SweepAir+=(L-SweepAir)*Q;
            const float Wash=Ease*(.20f*Thump+.079f*Edge+.48f*SweepAir);
            const float Spread=.33f*FMath::Sin(UE_TWO_PI*U);
            Sweep[0]=Wash*(1.f-Spread);
            Sweep[1]=Wash*(1.f+Spread)+.023f*Ease*H;
            SweepTime+=Step;
        }
        if(FuseAge<1.2f) {
            const float Decay=1-FuseAge/1.2f;
            const float Attack=FMath::Max(0.f,1-6.5f*FuseAge);
            const float Pulse=Advance(FuseCycle,39.f+82.f*Attack);
            FuseWash+=(L-FuseWash)*(.071f+.3f*Attack);
            const float Pop=FuseLevel*Decay*Decay*(.39f*Pulse*Decay+1.32f*FuseWash+.16f*Attack*H);
            Mix[0]+=Pop;Mix[1]+=Pop;
            FuseAge+=Step;
        }
        Tail[EchoAt]=Main;
        for(int K=0;K<2;++K) {
            // Short cabin reflections, longer exterior slap and DC removal.
            const int Lag=Indoor?(K?211:169):(K?3391:2779);
            const float Echo=Tail[(EchoAt+8192-Lag)&8191]*(Indoor?.19f:.086f);
            Bias[K]+=.0019f*(Mix[K]+Echo-Bias[K]);
            Smoothing[K]+=Cutoff*(Mix[K]+Echo-Bias[K]-Smoothing[K]);
            const float Value=Clip(Gain*(Smoothing[K]+Chime+TerrainTone+Sweep[K])*1.42f);
            Out[I*2+K]=int16(FMath::Clamp(Value,-1.f,1.f)*32200);
        }
        EchoAt=(EchoAt+1)&8191;
    }
}
}
