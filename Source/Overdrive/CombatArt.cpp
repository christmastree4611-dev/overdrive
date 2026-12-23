#include "CombatPrivate.h"
#include "OverdriveGame.h"
#include "Geo.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace OD
{
void FCombatState::Sound(const FSession& Game,Arsenal::ECue Cue,FVector P,float Volume)
{
    if (Game.Headless || Game.Opt.Volume<=0 || Sounds.Num()>=22) return;
    const FVector Relative=Game.CamRot.UnrotateVector(P-Game.CamPos);
    const double Length=Relative.Size();
    if (Length>270) return;
    const float Scale=Volume/(1.f+float(Length)*.044f);
    const float Pan=float(Relative.Y/FMath::Max(6.,Length));
    Sounds.Add({Cue,Scale,float(SoundNoise.FRandRange(.92f,1.09f)),Pan});
}

namespace Arsenal
{
struct FTimbre
{
    float Length, Pitch, Decay, Noise, Body, Filter;
};
static void Audio(FCombatState& S,FSession& Game)
{
    // A short stereo mixer runs independently from the engine loop. Filtered
    // noise supplies the attack; a falling oscillator gives each sound weight.
    static constexpr FTimbre Voices[]={
        {.155f,433,215,.61f,.62f,.46f}, {.121f,284,173,.72f,.44f,.58f},
        {.39f,135,93,.78f,.76f,.22f},   {.53f,177,121,.98f,.33f,.17f},
        {.24f,1430,690,.22f,.54f,.74f}, {.16f,633,396,.61f,.47f,.31f},
        {.82f,92,56,1.3f,.77f,.13f},    {.44f,1203,1040,.19f,.62f,.36f},
        {.21f,603,350,.71f,.31f,.84f},  {.096f,985,218,.49f,.26f,.75f},
        {.14f,1290,70,.10f,.61f,.55f}
    };
    constexpr int32 Rate=24000;
    if (!S.Speaker.IsValid())
    {
        if (S.Sounds.IsEmpty()) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("nosound"))) { S.Sounds.Reset(); return; }
        auto* Stream=NewObject<USoundWaveProcedural>(Game.Driver);
        Stream->SetSampleRate(Rate);
        Stream->NumChannels=2;
        Stream->Duration=INDEFINITELY_LOOPING_DURATION;
        Stream->bLooping=false;
        Stream->SoundGroup=SOUNDGROUP_Effects;
        auto* Bus=NewObject<UAudioComponent>(Game.Driver);
        Bus->bAutoActivate=false;
        Bus->bIsUISound=true;
        Bus->SetSound(Stream);
        Bus->RegisterComponent();
        S.Wave=Stream;
        S.Speaker=Bus;
    }
    auto* Stream=S.Wave.Get();
    if (!Stream) return;
    const int32 Frames=FMath::Clamp(1632-Stream->GetAvailableAudioByteCount()/4,0,1632);
    if (!Frames) return;
    const float Master=.0071f*Game.Opt.Volume;
    TArray<int16,TInlineAllocator<3264>> Samples;
    Samples.SetNumUninitialized(Frames*2);
    for (int32 I=0;I<Frames;++I)
    {
        float L=0,R=0;
        for (int32 J=S.Sounds.Num()-1;J>=0;--J)
        {
            auto& Voice=S.Sounds[J];
            const auto& Mix=Voices[int32(Voice.Kind)];
            const float Age=Voice.Sample++/float(Rate), T=Age/Mix.Length;
            if (T>=1) { S.Sounds.RemoveAtSwap(J,1,EAllowShrinking::No); continue; }
            const float Noise=2.f*S.SoundNoise.FRand()-1.f;
            Voice.Low+=Mix.Filter*(Noise-Voice.Low);
            Voice.Phase+=UE_TWO_PI*Voice.Pitch*(Mix.Pitch-Mix.Decay*T)/Rate;
            const float Edge=Voice.Kind==ECue::Load?FMath::Abs(2.f*T-1.f):1.f;
            const float Curve=(1.f-T)*(1.f-T)*(1.f-T)*FMath::Min(Age*960.f,1.f);
            const float V=(Voice.Low*Mix.Noise+FMath::Sin(Voice.Phase)*Mix.Body)*Voice.Gain*Curve*Edge;
            L+=V*(1.f-.68f*Voice.Pan);
            R+=V*(1.f+.68f*Voice.Pan);
        }
        Samples[2*I]=int16(FMath::Clamp(L*Master,-1.f,1.f)*30000.f);
        Samples[2*I+1]=int16(FMath::Clamp(R*Master,-1.f,1.f)*30000.f);
    }
    Stream->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Frames*4);
    if (!S.Speaker->IsPlaying()) S.Speaker->Play();
}

static void Ring(FGeo& Glow,FVector C,FVector N,double Radius,double Width,FColor Color,int32 Sides=24)
{
    const FVector U=N.ToOrientationQuat().GetRightVector();
    const FVector V=N^U;
    FVector P=C+U*Radius;
    for (int32 I=1;I<=Sides;++I)
    {
        const double Angle=I*UE_DOUBLE_TWO_PI/Sides;
        const FVector B=C+(U*FMath::Cos(Angle)+V*FMath::Sin(Angle))*Radius;
        Glow.Beam(P,B,Width,Color);
        P=B;
    }
}

static void Handheld(FGeo& Hull,FGeo& Glow,const FFoot& P,const FDriver& D,float Clock)
{
    if (P.Swimming || P.Hands.Slot<0) return;
    static const FColor Casing(41,53,69),Grip(14,19,29),Alloy(140,168,193),White(222,231,236);
    const int32 Id=D.Slot, Group=Id/Variants;
    const bool Twin=FHandFrame::Twin(Id), Short=FHandFrame::Single(Id);
    const FColor Accent=Tints[Group];
    for (int Side:{1,-1})
    {
        if (Side<0 && !Twin) break;
        const FHandFrame H=Carry(P,Id,Side,D.Direction);
        const FQuat Q=H.Q;
        const double L=H.Length;
        const auto At=[&](double X,double Y=0.,double Z=.072){return H.Local(X,Y,Z);};
        if (FHandFrame::Tool(Id))
        {
            const bool Block=Id==21 || Id==23;
            Hull.Box(At(.04),Q,Block?FVector(.073,.082,.055):FVector(.047,.054,.061),Casing);
            Glow.Box(At(.041),Q,FVector(.074,.056,.018),Accent);
            Hull.Box(At(.041,0,.145),Q,FVector(.043,.026,.017),Alloy);
            continue;
        }
        if (FHandFrame::Melee(Id))
        {
            Hull.Beam(At(-.12,0,0),At(.49,0,0),.026,Grip);
            Hull.Box(At(.47,0,0),Q,FVector(.095,.067,Id==11?.17:.09),Alloy);
            Glow.Box(At(.47,0,0),Q,FVector(.099,.072,.046),Accent);
            Glow.Beam(At(.09,0,0),At(.347,0,0),.031,Accent);
            continue;
        }
        Hull.Box(H.Grip,Q,FVector(.027,.027,.081),Grip);
        Hull.Box(At(Short?.047:.116),Q,Short?FVector(.116,.033,.041):FVector(.181,.055,.055),Casing);
        Hull.Box(At(.052,0,Short?.114:.132),Q,FVector(.103,Short?.031:.052,.013),Alloy);
        if (!Short)
        {
            Hull.Box(At(-.151,0,.065),Q,FVector(.104,.045,.038),Alloy);
            Hull.Box(At(-.243,0,.048),Q,FVector(.022,.053,.085),Grip);
            Hull.Box(At(.089,0,-.053-.123*P.Hands.Reload),Q,FVector(.041,.032,.081),Grip);
            Glow.Box(At(.089,0,-.13-.123*P.Hands.Reload),Q,FVector(.043,.034,.011),Accent);
            Hull.Box(At(.22,0,.056),Q,FVector(.087,.057,.045),White);
        }
        for (int K:{-1,1})
            Glow.Box(At(.054,K*(Short?.033:.055)),Q,FVector(.087,.006,.012),Accent);
        if (Id==25)
        {
            for (int K=0;K<5;++K)
            {
                const double Angle=K*1.25664+Clock*(2.+D.Spin*16.);
                const double Y=.064*FMath::Cos(Angle),Z=.072+.064*FMath::Sin(Angle);
                Hull.Beam(At(.23,Y,Z),At(L,Y,Z),.023,Alloy);
            }
            Ring(Glow,At(L-.045),Q.GetForwardVector(),.082,.012,Accent,10);
        }
        else
        {
            const bool Heavy=Group==4 || Id==26;
            const double Rad=Heavy?.075:Short?.021:Group==2?.047:.034;
            Hull.Beam(At(Short?.118:.185),At(L),Rad,Alloy);
            Hull.Box(At(L-.043),Q,FVector(.045,Rad*1.17,Rad*1.17),Grip);
            Glow.Box(At(L-.061),Q,FVector(.011,Rad*1.23,Rad*1.23),Accent);
            if (Heavy) Ring(Glow,At(L+.004),Q.GetForwardVector(),Rad*.75,.01,Accent,10);
            if (Group==3)
            {
                Hull.Beam(At(-.074,0,.176),At(.107,0,.176),.04,Grip);
                Glow.Beam(At(-.078,0,.176),At(-.076,0,.176),.026,Accent);
                for (int K=0;K<3;++K) Glow.Box(At(.36+K*.073),Q,FVector(.012,.047,.047),Accent);
            }
        }
        if (D.Kick>.36f && (!Twin || (D.Shots%2?-1:1)==Side))
            Glow.Beam(At(L),At(L+.24*D.Kick),.043,FColor(255,232,132));
    }
}

static void Equipment(FGeo& Hull,FGeo& Glow,const FRacer& R,const FDriver& D,float Clock)
{
    static const FColor Casing(40,50,62),Steel(104,121,135),Grip(13,20,30);
    const auto& W=Rack[D.Slot];
    const int32 Group=D.Slot/Variants;
    const FColor Accent=Tints[Group];
    const FVector Up=R.Foot.Active?FVector::UpVector:R.S.Rot.GetUpVector(), Front=R.S.Rot.GetForwardVector();
    const FQuat Q=FRotationMatrix::MakeFromXZ(D.Direction,Up).ToQuat();
    const FVector F=Q.GetForwardVector(),U=Q.GetUpVector(),Y=Q.GetRightVector();
    const float Reload=D.Reload>0?FMath::Sin(UE_PI*D.Reload/W.Reload):0;
    const bool Heavy=Group==4;
    if (D.Cover>0 || D.Overload>0)
    {
        const FColor Color=D.Cover>0?FColor(52,234,225):FColor(255,105,55);
        Ring(Glow,Centre(R),Up,(R.Foot.Active?.74f:R.V.Width*.66f)+.18f*FMath::Sin(Clock*7),.024,Color,16);
    }
    if (R.Foot.Active) {Handheld(Hull,Glow,R.Foot,D,Clock);return;}
    if (R.V.Ability==TEXT("tank")) return;
    if (W.Style==EStyle::Ram || W.Style==EStyle::Hammer)
    {
        const FVector Mid=Centre(R)+Front*(R.V.Length*.5+(.13+D.Kick*.54));
        Hull.Box(Mid,R.S.Rot,FVector(.18,R.V.Width*.54,.23),Casing);
        Glow.Box(Mid+Front*.19,R.S.Rot,FVector(.021,R.V.Width*.51,.053),Accent);
        return;
    }
    if (Group==5 || D.Slot==29)
    {
        const FVector RackCenter=Centre(R)-Front*R.V.Length*.46+Up*.16;
        Hull.Box(RackCenter,R.S.Rot,FVector(.26,.48,.18),Casing);
        for (int32 J=-1;J<=1;++J)
            Glow.Box(RackCenter-Front*.27+R.S.Rot.GetRightVector()*(.26*J),R.S.Rot,FVector(.02,.075,.088),Accent);
        return;
    }
    const bool Pair=D.Slot==3 || Group==6 || R.V.Air();
    const float Scale=R.V.Kind==EKind::Bike?.54f:R.V.Air()?1.27f:Heavy?1.63f:1.f;
    for (int32 Sign:{-1,1})
    {
        if (!Pair && Sign>0) break;
        const FVector MountPoint=Mount(R,D,Sign);
        const FVector P=MountPoint-F*(D.Kick*.13*Scale);
        const auto Local=[&](float X,float Side,float Z){return P+(F*X+Y*Side+U*Z)*Scale;};
        Hull.Box(MountPoint-Up*.09,R.S.Rot,FVector(.19,.17,.105)*Scale,Grip);
        Hull.Box(P,Q,FVector(.26,.151,.143)*Scale,Casing);
        Hull.Box(Local(-.04,0,.117),Q,FVector(.15,.158,.037)*Scale,Steel);
        Glow.Box(Local(.018,0,.165),Q,FVector(.118,.056,.018)*Scale,Accent);
        // Reload separates the magazine and hinges the feed cover.
        Hull.Box(Local(-.12,.18+.19*Reload,-.064-.29*Reload),Q*FQuat(FVector::ForwardVector,.48*Reload),
                 FVector(.1,.046,.125)*Scale,Steel);
        Hull.Box(Local(-.12,0,.18+.09*Reload),Q*FQuat(FVector::RightVector,1.16*Reload),
                 FVector(.119,.111,.026)*Scale,Grip);
        if (W.Style==EStyle::Spin)
        {
            for (int32 K=0;K<5;++K)
            {
                const float Angle=K*1.25664f+Clock*(2+9.f*D.Spin);
                const FVector Offset=(U*FMath::Cos(Angle)+Y*FMath::Sin(Angle))*.084*Scale;
                Hull.Beam(P+Offset,Local(.86,0,0)+Offset,.028*Scale,Steel);
            }
        }
        else
        {
            const float Tube=Heavy?.12f:Group==0?.045f:.069f;
            Hull.Beam(Local(.11,0,0),Local(.79,0,0),Tube*Scale,Steel);
            Hull.Box(Local(.73,0,0),Q,FVector(.096,Tube*1.29,Tube*1.29)*Scale,Grip);
            Glow.Box(Local(.83,0,0),Q,FVector(.013,Tube*.77,Tube*.77)*Scale,Accent);
            if (Group==3)
                for (int32 J=0;J<4;++J)
                    Glow.Box(Local(.31+J*.103,0,0),Q,FVector(.012,.085,.085)*Scale,Accent);
        }
        if (D.Kick>.38f && (!Pair || (D.Shots%2?-1:1)==Sign))
            Glow.Beam(Local(.83,0,0),Local(.83+.47*D.Kick,0,0),.081*Scale,FColor(255,230,147));
    }
}

static void EmitSmoke(FGeo& G,const FSession& Game,const FShot& Cloud)
{
    const FVector Right=Game.CamRot.GetRightVector(),Up=Game.CamRot.GetUpVector();
    for (int32 I=0;I<13;++I)
    {
        const float T=Cloud.Time;
        const float Radius=(1.f+FMath::Min(T*1.71f,3.f))*(.83f+.19f*FMath::Sin(I*.82f));
        const FVector P=Cloud.P+Cloud.Q.RotateVector(FVector(FMath::Cos(I*3.6)*3.1,
            FMath::Sin(I*2.7)*(.7+T),1.+T*(.36+.22*FMath::Cos(float(I)))));
        const FVector X=Right*Radius,Y=Up*Radius;
        G.Face(P-X-Y,P+X-Y,P+X+Y,P-X+Y,FColor(108,142,160),-Game.CamRot.GetForwardVector());
        for (int32 K=1;K<=4;++K) G.C[G.C.Num()-K].A=uint8(FMath::Min(156.f,Cloud.Life*155.f));
    }
}

void Illustrate(FCombatState& S,FSession& Game,float Dt)
{
    Audio(S,Game);
    S.RenderWait-=Dt;
    if (S.RenderWait>0) return;
    S.RenderWait=1.f/90.f;
    if (!S.Display.IsValid())
    {
        S.Display=Surface(Game.Scene,false);
        S.Mist=Surface(Game.Scene,false);
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Mist.M_Mist"));
        S.Mist->SetMaterial(0,M?M:Material(EMat::Unlit));
    }
    const bool Live=Game.Screen==EScreen::Drive;
    if (Live!=S.Active)
    {
        S.Active=Live;
        S.Display->SetVisibility(Live);
        S.Mist->SetVisibility(Live);
    }
    if (!Live) return;
    FGeo Hull,Glow,Fog;
    for (int32 I=0;I<S.Drivers.Num() && I<Game.Racers.Num();++I)
    {
        const auto& R=Game.Racers[I];
        if (R.Out || FVector::DistSquared(Centre(R),Game.CamPos)>220.*220.) continue;
        const auto& D=S.Drivers[I];
        if(R.Foot.Active||R.V.Ability==TEXT("tank")||D.Trigger||D.Kick>0.f||D.Reload>0.f||
           (I==Game.ControlSeat()&&(S.Aim||S.Readout>0.f||Game.Opt.Weapons)))
            Equipment(Hull,Glow,R,D,Game.SimTime);
    }
    for (const FStreak& F:S.Trails)
    {
        const float T=F.Time/F.Life;
        if (F.Ring)
            Ring(Glow,F.A,F.B,F.Width*(1-T*T),.024+T*.042,F.Tint,F.Width>4?24:10);
        else Glow.Beam(F.A,F.B,F.Width*(.35+.66*T),F.Tint);
    }
    for (const FShot& Shot:S.Shots)
    {
        const auto Kind=Rack[Shot.Slot].Style;
        const auto Tint=Tints[Shot.Slot/Variants];
        const FVector Up=Shot.Q.GetUpVector();
        if (Kind==EStyle::Smoke) EmitSmoke(Fog,Game,Shot);
        else if (Kind==EStyle::Barricade)
        {
            Hull.Box(Shot.P+Up*.32,Shot.Q,FVector(.25,2,.42),FColor(21,27,44));
            for (int32 J=-3;J<=3;++J)
                Glow.Box(Shot.P+Up*.34+Shot.Q.GetRightVector()*(J*.55),
                         Shot.Q*FQuat(FVector::ForwardVector,.4),FVector(.26,.088,.38),Tint);
        }
        else if (Shot.Resting)
        {
            Hull.Box(Shot.P,Shot.Q,FVector(.27,.27,.12),FColor(49,45,64));
            Ring(Glow,Shot.P+Up*.14,Up,.28+.12*FMath::Sin(Shot.Time*19),.032,Tint,10);
        }
        else
        {
            const FVector F=Shot.Velocity.GetSafeNormal();
            const FQuat Q=F.ToOrientationQuat();
            Hull.Box(Shot.P,Q,FVector(.42,.146,.146),FColor(33,52,60));
            Glow.Box(Shot.P+F*.29,Q,FVector(.16,.159,.159),Tint);
            Glow.Beam(Shot.P-F*.47,Shot.P-F*1.89,.072,Tint);
        }
    }
    if (S.Gallery>0)
        for (const FDisc& Disc:S.Discs)
        {
            if (Disc.Cleared) continue;
            const FVector Normal=(Game.CamPos-Disc.P).GetSafeNormal();
            Ring(Glow,Disc.P,Normal,1.6,.088,FColor(198,255,65));
            Ring(Glow,Disc.P,Normal,.96,.052,FColor(58,250,177));
            Glow.Box(Disc.P,Normal.ToOrientationQuat(),FVector(.065,.27,.27),FColor(255,92,43));
        }
    auto* Display=S.Display.Get();
    if (Hull.P.IsEmpty()) Display->ClearMeshSection(0); else Hull.Upload(Display,0,EMat::Metal);
    if (Glow.P.IsEmpty()) Display->ClearMeshSection(1); else Glow.Upload(Display,1,EMat::Neon);
    if (S.Mist.IsValid())
    {
        if (Fog.P.IsEmpty())
        {
            if (S.Mist->GetNumSections()) S.Mist->ClearAllMeshSections();
        }
        else S.Mist->CreateMeshSection(0,Fog.P,Fog.I,Fog.N,Fog.UV,Fog.C,TArray<FProcMeshTangent>(),false);
    }
}

void Silence(FCombatState& S)
{
    if (S.Speaker.IsValid()) { S.Speaker->Stop(); S.Speaker->DestroyComponent(); }
    if (S.Display.IsValid()) S.Display->DestroyComponent();
    if (S.Mist.IsValid()) S.Mist->DestroyComponent();
}
}
}
