#include "MotorAudio.h"
namespace OD {
namespace EngineCycle {
static constexpr float Sample=1.f/48000.f;
static float Loop(float P) {return P-FMath::FloorToFloat(P);}
static float Wave(float P) {return FMath::Sin(P*UE_TWO_PI);}
}
using namespace EngineCycle;
void FMotorAudio::FPowerUnit::Configure(const FSpec& V) {
    if(Model==V.Id&&Profile==V.Engine)return;
    Profile=V.Engine;Compressor=Spool=Vent=Surge=Port=0.f;
    Model=V.Id; Redline=FMath::Max(V.Redline,600.f);
    auto Class=[&](const TCHAR* Name){return V.Class==Name;};
    const bool Heavy=Profile==EEngineProfile::Diesel||V.Mass>3450||V.Ability==TEXT("tank");
    const bool Twin=Class(TEXT("Chopper"))||Class(TEXT("Cruiser"))||Class(TEXT("Cafe racer"));
    const bool Eight=Profile==EEngineProfile::Muscle||Class(TEXT("Stock"))||Class(TEXT("Muscle"))||Class(TEXT("Drag"))||Class(TEXT("Monster"));
    const bool Fast=Class(TEXT("Formula"))||Class(TEXT("Prototype"))||Class(TEXT("Hypercar"));
    if(V.Pedals())Source=ESource::Cycle;
    else if(V.Kind==EKind::Glider||V.Ability==TEXT("sail")||V.Ability==TEXT("icesail")||V.Ability==TEXT("proa"))Source=ESource::Sail;
    else if(V.Kind==EKind::Heli||V.Ability==TEXT("gyro"))Source=ESource::Rotor;
    else if(V.Kind==EKind::Jet)Source=ESource::Jet;
    else if(V.Kind==EKind::Sub)Source=ESource::Sub;
    else if(V.Kind==EKind::Plane)Source=ESource::Prop;
    else if(V.Kind==EKind::Hover)Source=ESource::Fan;
    else if(Class(TEXT("Electric"))||V.Ability==TEXT("ev")||V.Ability==TEXT("wheelbase"))Source=ESource::Electric;
    else if(V.Kind==EKind::Boat)Source=ESource::Water;
    else Source=Heavy?ESource::Diesel:ESource::Petrol;
    if(V.Kind==EKind::Bike)Cylinders=Twin?2:V.Power<50?1:V.Power>90?4:2;
    else if(V.Ability==TEXT("jetski"))Cylinders=3;
    else if(Source==ESource::Prop)Cylinders=V.Mass>2500?9:6;
    else if(Profile==EEngineProfile::Rotary)Cylinders=4;
    else if(Eight)Cylinders=8;
    else if(Fast)Cylinders=V.Power>920?12:10;
    else if(Heavy)Cylinders=V.Mass>12600?8:6;
    else if(V.Power<65)Cylinders=V.Mass<430?1:3;
    else Cylinders=V.Power>=485?8:V.Power>=271?6:4;
    Crossplane=Eight||Twin;
    Rasp=Heavy?.22f:Fast?.72f:Crossplane?.31f:.46f;
    if(Profile==EEngineProfile::Classic)Rasp=.27f;
    if(Profile==EEngineProfile::Race)Rasp=.77f;
    if(Profile==EEngineProfile::Rotary)Rasp=.68f;
    Pipe=FMath::Clamp(int(V.Length*48.f+V.Power*.03f),78,650);
    Gain=Source==ESource::Diesel?1.13f:Fast?.82f:.97f;
    // Small variations in the timing and pressure of separate exhaust ports
    // break up the regular comb of a mathematically identical pulse train.
    FRandomStream Random(FCrc::StrCrc32(*V.Id));
    float Start[12],Strength[12];
    for(int K=0;K<Cylinders;++K) {
        float Interval=K;
        if(Twin&&K)Interval=.795f;
        else if(Eight)Interval+=K%4==1?.085f:K%4==3?-.085f:0;
        Start[K]=(Interval+Random.FRandRange(-.012f,.012f))/Cylinders;
        Strength[K]=Random.FRandRange(.84f,1.f)*(Eight&&K%2?.75f:1.f);
    }
    const float Hardness=Profile==EEngineProfile::Classic?.56f:Fast?.89f:Heavy?.64f:1.f;
    double Base=0,Edge=0;
    for(int I=0;I<Size;++I) {
        const float T=I/float(Size);
        Body[I]=.19f*Wave(T*2)+.073f*Wave(T)+.063f*Wave(T*3);
        Bark[I]=0;
        for(int K=0;K<Cylinders;++K) {
            float A=Loop(T-Start[K])*Cylinders;
            if(A>2.1f)continue;
            const float Level=Strength[K];
            float Tail1=FMath::Exp(-A*3.56f);
            if(Profile==EEngineProfile::Rotary) {
                // Two rotor faces exit in turn. The wide exhaust port opens
                // later than a poppet valve and its strongest mode is higher.
                Body[I]+=Level*FMath::Exp(-A*2.06f)*(Wave(A)*1.1f+.32f*Wave(A*2.0f));
                Bark[I]+=Level*Tail1*(.45f*Wave(A*3.f)+.26f*Wave(A*5.f));
            } else if(Eight) {
                // Alternating banks feed separate manifolds. Pressure waves arrive
                // in unequal groups with two adjacent firings on the same side.
                constexpr int LeftBank[]={1,0,1,0,0,1,0,1};
                const float Bank=LeftBank[K]?1.26f:.63f;
                Body[I]+=Level*Bank*FMath::Exp(-A*2.65f)*(Wave(.54f*A)*1.28f+Wave(1.27f*A)*.21f);
            } else Body[I]+=Level*Tail1*(Wave(.72f*A)*1.51f+Wave(1.65f*A)*.39f);
            Bark[I]+=Level*Tail1*(Wave(2.7f*A)*.92f+Wave(4.43f*A)*.32f+Wave(7.5f*A)*.16f)*Hardness;
        }
        Base+=Body[I];Edge+=Bark[I];
    }
    for(int I=0;I<Size;++I){Body[I]-=float(Base/Size);Bark[I]-=float(Edge/Size);}
    Shift=Flames=0;Gear=1;
    FMemory::Memzero(Echo);
}
float FMotorAudio::FPowerUnit::Tone(const float* Waveform,float T) const {
    const float A=Loop(T)*Size;const int N=int(A);
    return FMath::Lerp(Waveform[N&(Size-1)],Waveform[(N+1)&(Size-1)],A-N);
}
void FMotorAudio::FPowerUnit::GearChange(int Next,float Gas) {
    if(Gear==Next)return;
    if(Source==ESource::Petrol||Source==ESource::Diesel) {
        Shift=FMath::Clamp(.35f+Load*.74f,0.f,1.f);
        Flames=Next>Gear?Gas*.95f:.18f;
    }
    Gear=Next;
}
float FMotorAudio::FPowerUnit::Voice(float RPM,float Gas,float Speed,float White,float Boost,float Rotor,float Induction) {
    Rev+=(RPM-Rev)*.0016f;
    if(Throttle-Gas>.51f&&Rev>Redline*.64f&&Source==ESource::Petrol)Flames=FMath::Max(.36f,Flames);
    if(Profile==EEngineProfile::Turbo&&Throttle-Gas>.23f&&Spool>.3f) {
        Vent=FMath::Max(Vent,(Throttle-Gas)*Spool);Surge=0;
    }
    Throttle=Gas;
    Load+=(Gas-Load)*.0013f;
    Pressure+=(Boost-Pressure)*.0012f;
    const float Ratio=FMath::Clamp(Rev/Redline,0.f,1.15f);
    IntakeNoise+=.23f*(White-IntakeNoise);
    Flow+=.055f*(White-Flow);
    const float Wobble=(.007f+.012f*(1-Ratio))*Flow;
    Cycle=Loop(Cycle+Rev*Sample/120.f*(1.f+Wobble));
    float A=0;
    switch(Source) {
        case ESource::Sail:return Flow*FMath::Min(.21f,.0034f*Speed);
        case ESource::Cycle: {
            // The freehub ratchets on the overrun. A loaded chain gives a
            // quieter, slower whirr that follows the crank instead.
            Whine=Loop(Whine+Speed*Sample*15.8f);
            Intake=Loop(Intake+Sample*(8.f+Ratio*76.f));
            const float Tick=FMath::Max(0.f,1.f-Whine*6.8f);
            const float Hub=(.044f+Tick*.32f)*(White-IntakeNoise)+.087f*Tick;
            const float Chain=.063f*IntakeNoise*(1.f+.82f*Wave(Intake))+.038f*Flow;
            return FMath::Lerp(Hub,Chain,FMath::Min(1.f,Load*3.6f))*FMath::Min(1.f,Speed*.43f);
        }
        case ESource::Jet:
            Intake=Loop(Intake+(146.f+687*Ratio)*Sample);
            Whine=Loop(Whine+(640.f+1740*Ratio)*Sample);
            return (.087f*Wave(Intake)+.041f*Wave(Whine)+Flow*2.1f+IntakeNoise*.46f)*(.32f+Load*.58f+Ratio*.37f+Pressure*.6f);
        case ESource::Rotor:
        case ESource::Fan:
            Intake=Loop(Intake+(Source==ESource::Rotor?9.f+11.f*FMath::Clamp(Rotor,0.f,1.f):13.f+27.f*Ratio)*Sample);
            Whine=Loop(Whine+(247.f+336*Ratio)*Sample);
            return (Wave(Intake*2)*.25f+.21f*Wave(Intake*4)+Flow*1.7f)*(.42f+.58f*FMath::Square(Wave(Intake)))+.063f*Wave(Whine)+.18f*Flow;
        case ESource::Sub:
            Intake=Loop(Intake+(27.f+Speed*2.5f)*Sample);
            return .09f*Wave(Intake)+.034f*Wave(Intake*4)+Flow*(.17f+Speed*.018f);
        case ESource::Electric:
            Whine=Loop(Whine+(68.f+Speed*10.2f)*Sample);
            Intake=Loop(Intake+(186.f+Speed*17.7f)*Sample);
            return (.18f*Wave(Whine)+.081f*Wave(Intake)+IntakeNoise*.14f)*(.085f+Load*.46f+Ratio*.46f);
        default:break;
    }
    const float Combustion=.32f+Load*.62f+Ratio*.22f;
    // Cylinder-to-cylinder pressure variation and valve noise are strongest
    // near idle and when the throttle opens. Keep inertial wobble below a semitone.
    const float Firing=Cycle*Cylinders;
    const float PressureEdge=Loop(Firing);
    if(PressureEdge<Piston)Chamber=White;
    Piston=PressureEdge;
    Grain+=(Chamber-Grain)*.057f;
    const float Pulse=1+Grain*(.11f+.12f*(1-Ratio));
    const float Exhaust=Pulse*(Tone(Body,Cycle)+Tone(Bark,Cycle)*Rasp*(.16f+Load*.62f+Ratio*.19f));
    const float Mechanical=IntakeNoise*(.038f+Ratio*.158f)+Flow*(.28f+.71f*Load+.37f*Pressure);
    A=Combustion*Exhaust*Gain*(1.f-.62f*Shift)+Mechanical;
    if(Source==ESource::Prop)A+=.26f*Wave(Cycle*4)+.64f*Flow;
    if(Source==ESource::Water)A=.72f*A+Flow*.43f;
    const float Back=Echo[(Head+1024-Pipe)&1023];
    Low+=.34f*(Back-Low);
    Echo[Head]=A+Low*.38f;
    Head=(Head+1)&1023;
    const float Branch=Echo[(Head+1024-int(Pipe*.783f))&1023];
    A+=.28f*Low+.18f*Branch;
    if(Crossplane)A+=.205f*Combustion*(Wave(Cycle*3.f)+.58f*Wave(Cycle*1.f));
    Mount+=(A-Mount)*(.013f+Ratio*.014f);
    PipeBody+=(A-PipeBody)*(.047f+Ratio*.032f);
    PipeTail+=(PipeBody-PipeTail)*.033f;
    Manifold+=(A-Manifold)*(.08f+.16f*Ratio+.11f*Load);
    A=Manifold*.51f+PipeBody*.76f+PipeTail*.24f+Mount*.59f;
    Whine=Loop(Whine+(180+Ratio*1360.f)*Sample);
    A+=.027f*Wave(Whine)*Load*Ratio+Pressure*(.64f*IntakeNoise+.051f*Wave(Whine));
    A+=Shift*(Flow*1.23f+Wave(Cycle*2)*.18f)+Flames*(IntakeNoise*.35f+Flow*.96f);
    if(Profile==EEngineProfile::Turbo) {
        // Drive the whistle from measured manifold pressure, separately from
        // the consumable boost. A lift under load briefly opens the bypass.
        Spool+=.001f*(Induction-Spool);
        Compressor=Loop(Compressor+(366.f+2750.f*Spool)*Sample);
        Surge=Loop(Surge+(12.f+Vent*19.f)*Sample);
        A+=Spool*Spool*(.028f*Wave(Compressor)+.14f*(IntakeNoise-Flow));
        A+=Vent*(.76f+.21f*Wave(Surge))*(1.32f*IntakeNoise+.23f*White);
        Vent*=.99979f;
    } else if(Profile==EEngineProfile::Rotary) {
        Port=Loop(Port+Rev*Sample/180.f);
        A=A*.83f+(.19f*Wave(Firing)+.075f*Wave(2.f*Firing)+.052f*Wave(Port))*(.32f+.6f*Load+.31f*Ratio);
    } else if(Profile==EEngineProfile::Diesel) {
        A+=FMath::Max(0.f,1.f-Piston*6.2f)*(.32f+.44f*Load)*(.54f*IntakeNoise+Wave(8*Firing)*.32f);
    } else if(Profile==EEngineProfile::Classic) {
        A+=Combustion*(.12f*Wave(Cycle*2)+.055f*Wave(Cycle*3))+.17f*Flow*(1-Load);
    } else if(Profile==EEngineProfile::Race) {
        A+=Load*Ratio*(.075f*Wave(Firing)+.039f*Wave(2*Firing)+.08f*IntakeNoise);
    }
    Shift*=.99928f;
    Flames*=.99941f;
    Old+=(A-Old)*.63f;
    return Old;
}
}
