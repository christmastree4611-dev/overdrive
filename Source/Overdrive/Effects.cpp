#include "Session.h"
#include "AirshowSmoke.h"
#include "TransformTrail.h"
#include "MotorAudio.h"
#include "Geo.h"
#include "OverdriveGame.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace OD {
struct FSceneFX {
    struct FParticle {
        FVector P,V;
        FColor Color;
        float Time,Max,Width,Stretch;
        int Kind;
    };
    struct FTrace {
        FVector A,B,Side,Up;
        float Time;
    };
    UProceduralMeshComponent *Mist=nullptr,*Lights=nullptr,*Marks=nullptr;
    USpotLightComponent* Beam=nullptr;
    UPointLightComponent *Brake=nullptr,*Fire=nullptr;
    float FireAge=2.f;
    UMaterialInterface* Matte=nullptr;
    UMaterialInterface* Glow=nullptr;
    TArray<FParticle> Motes;
    TArray<FTrace> Lines;
    FDisplaySmoke Show;
    FTransformTrail Swaps;
    FRandomStream Rand{4108};
    FVector Last[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool WasSliding=false;
    float Rate=0,Tick=0,SparkWait=0,MarkWait=0;
    void Puff(FVector Position,FVector Velocity,FColor Tint,float Life,float Width,int Kind=0,float Stretch=1) {
        if(Motes.Num()<650) Motes.Add({Position,Velocity,Tint,Life,Life,Width,Stretch,Kind});
    }
    void Init(AActor* Owner) {
        Mist=Surface(Owner,false);Lights=Surface(Owner,false);Marks=Surface(Owner,false);
        Matte=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Mist.M_Mist"));
        Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Flare.M_Flare"));
        if(!Matte)Matte=Material(EMat::Unlit);
        if(!Glow)Glow=Material(EMat::Lamp);
        Mist->SetMaterial(0,Matte);Lights->SetMaterial(0,Glow);
        Beam=NewObject<USpotLightComponent>(Owner);
        Beam->SetupAttachment(Owner->GetRootComponent());
        Beam->SetCastShadows(false); Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetInnerConeAngle(15);Beam->SetOuterConeAngle(34);
        Beam->SetAttenuationRadius(7400); Beam->SetLightColor(FLinearColor(.85,.92,1));
        Beam->RegisterComponent();Beam->SetIntensity(0);
        Brake=NewObject<UPointLightComponent>(Owner);
        Brake->SetupAttachment(Owner->GetRootComponent());
        Brake->SetCastShadows(false);Brake->SetMobility(EComponentMobility::Movable);
        Brake->SetAttenuationRadius(262);Brake->SetLightColor(FLinearColor(1,.038,.006));
        Brake->RegisterComponent();Brake->SetIntensity(0);
        Fire=NewObject<UPointLightComponent>(Owner);
        Fire->SetupAttachment(Owner->GetRootComponent());
        Fire->SetCastShadows(false);Fire->SetMobility(EComponentMobility::Movable);
        Fire->SetAttenuationRadius(1420);Fire->SetLightColor(FLinearColor(1,.25,.024));
        Fire->RegisterComponent();Fire->SetIntensity(0);
    }
    static void Sprite(FGeo& G,FVector A,FVector X,FVector Y,FColor C,FVector N) {
        G.Face(A-X-Y,A+X-Y,A+X+Y,A-X+Y,C,N);
        for(int I=1;I<5;++I)G.C[G.C.Num()-I].A=C.A;
    }
    static void Upload(UProceduralMeshComponent* Mesh,UMaterialInterface* M,const FGeo& Data) {
        if(Data.P.IsEmpty()) {if(Mesh->GetNumSections())Mesh->ClearAllMeshSections();return;}
        Mesh->CreateMeshSection(0,Data.P,Data.I,Data.N,Data.UV,Data.C,TArray<FProcMeshTangent>(),false);
        Mesh->SetMaterial(0,M);
    }
};
void FSession::ShiftEffects(FRacer& R,int32 Previous) {
    if(!Fleet.IsValidIndex(Previous)||Fleet[Previous].Id==R.V.Id)return;
    const int Focus=Screen==EScreen::Replay?Watch:ViewSeat();
    if(&R==&Racers[Focus]) {
        ShiftAt=Total;
        if(EngineSound)EngineSound->Transform(R.V);
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_SWAP t=%.3f elapsed=%.3f old=%s new=%s velocity=%.2f"),Total,Elapsed,*Fleet[Previous].Id,*R.V.Id,R.S.Vel.Size());
    }
    if(FX&&!Headless)FX->Swaps.Start(*this,R,Previous);
}
void FSession::BurstAt(FVector P,FVector Direction,FColor C,int Quantity,float Power) {
    if(!FX)return;
    auto& Generator=FX->Rand;
    for(int J=0;J<Quantity;++J) {
        FVector U=Generator.VRand();
        U.Z=FMath::Abs(U.Z);
        FX->Puff(P,Direction+U*Power*Generator.FRandRange(.35f,1.f),C,Generator.FRandRange(.22f,.67f),Generator.FRandRange(.018f,.042f),1,6.6);
    }
}
void FSession::FusePop(FRacer& R) {
    if(Headless||!FX)return;
    const FVector Origin=R.S.Pos+R.S.Rot.GetUpVector()*R.V.Height*.68;
    const float Distance=FVector::Distance(Origin,CamPos);
    if(Distance>230)return;
    auto& E=*FX;
    auto& Rand=E.Rand;
    if(&R==&Me()||E.FireAge>.18f){
        E.FireAge=0;E.Fire->SetWorldLocation(Origin*100.);
        Shake=FMath::Max(Shake,FMath::Clamp(13.f/(Distance+4),.05f,1.f));
        if(EngineSound){
            EngineSound->FuseAge=0;
            EngineSound->FuseLevel=FMath::Clamp(26.f/(15.f+Distance),.12f,1.f);
            EngineSound->FuseCycle=0;
        }
    }
    BurstAt(Origin,FVector::UpVector*3,FColor(255,185,46),67,23);
    BurstAt(Origin,FVector::UpVector*2,FColor(255,79,13),32,11);
    for(int I=0;I<27;I++) {
        FVector Direction=Rand.VRand();Direction.Z=FMath::Abs(Direction.Z);
        FVector Point=Origin+Direction*Rand.FRandRange(.1f,1.2f);
        E.Puff(Point,Direction*Rand.FRandRange(1.7f,5.4f),FColor(255,I%3?84:176,18,198),Rand.FRandRange(.27f,.64f),Rand.FRandRange(.60f,1.44f),3);
        E.Puff(Point,FVector(0,0,3.1)+Direction*Rand.FRandRange(.4f,3.f),FColor(49,40,44,202),Rand.FRandRange(1.38f,2.56f),Rand.FRandRange(.46f,1.13f));
    }
}
void FSession::Effects(float Dt) {
    if(!FX){FX=MakeShared<FSceneFX>();FX->Init(Scene);}
    auto& E=*FX;
    auto& S=Me().S;
    auto& V=Me().V;
    bool Night=Daylight.Night>.48f;
    double Front=V.Length*.5;
    auto F=S.Rot.GetForwardVector(),Side=S.Rot.GetRightVector(),Up=S.Rot.GetUpVector();
    E.Beam->SetWorldLocationAndRotation((S.Pos+F*Front+Up*FMath::Max(.56f,V.Height*.55f))*100,S.Rot*FRotator(-3,0,0).Quaternion());
    // Cars use the two lamps on the body. The central searchlight is for aircraft and boats.
    const bool Search=(V.Air()||V.Sea()||Immersion>.04f)&&Screen!=EScreen::Creator&&Lamps!=2;
    const float BeamPower=Immersion>.04f?104000.f*Immersion:(Lamps==1||Climate.Lamps()?6400.f+12800.f*Daylight.Night:0.f);
    E.Beam->SetIntensity(Search?BeamPower:0.f);
    bool Braking=Me().Input.Brake>.12||Me().Input.Handbrake;
    E.Brake->SetWorldLocation((S.Pos-F*(Front+.24)+Up*.44)*100);
    E.Brake->SetIntensity(V.Air()||V.Sea()?(Braking?470.f:0.f):(Lamps!=2&&Night?18.f:0.f));
    if(E.FireAge<.58f){
        E.FireAge+=Dt;
        const float Fade=FMath::Max(0.f,1.f-E.FireAge/.58f);
        E.Fire->SetIntensity(28600.f*Fade*Fade*Fade);
    }
    E.Tick+=Dt;
    if(E.Tick<1.f/72)return;
    Dt=E.Tick;E.Tick=0;
    E.SparkWait-=Dt;
    E.Show.Step(*this,Dt);
    if(Shake>.22 && E.SparkWait<=0) {
        E.SparkWait=.23;
        BurstAt(S.Pos+F*Front+Up*.46,S.Vel*.46-F*2,FColor(255,165,38),21,11);
    }
    bool Sliding=S.Grounded && !S.InWater && S.Speed>5 && (FMath::Abs(S.Slip)>8 || Me().Input.Handbrake || FMath::Abs(S.Wheels[2].Slip)>.51f);
    bool Dirty=S.Surface==ESurface::Dirt||S.Surface==ESurface::Grass||S.Surface==ESurface::Gravel||S.Surface==ESurface::Sand;
    E.MarkWait-=Dt;
    if(Screen==EScreen::Drive) {
        for(int I=0;I<FMath::Min(8,Racers.Num());++I) {
            auto& R=Racers[I];
            auto& K=R.S;
            if(R.CameraBlocked||FVector::DistSquared(K.Pos,S.Pos)>125*125||R.Done||R.Out)continue;
            FVector Y=K.Rot.GetRightVector(),Z=K.Rot.GetUpVector(),X=K.Rot.GetForwardVector();
            bool Spray=K.InWater && K.Pos.Z> -1 && K.Speed>5;
            bool Smoke=I==0?Sliding:K.Grounded&&FMath::Abs(K.Slip)>11;
            bool Powder=K.Surface==ESurface::Snow&&K.Grounded&&K.Speed>3.5;
            bool Dust=I==0&&Dirty&&K.Grounded&&K.Speed>7;
            bool Wet=K.Grounded&&Rules.Wet>.2f&&K.Speed>10;
            bool Thruster=(K.Boosting&&!R.V.Pedals()&&R.V.Ability!=TEXT("icesail")) || (K.PadTime>.26&&K.PadPower>0&&K.Grounded);
            const bool SingleTrack=R.V.Kind==EKind::Bike&&R.V.Ability!=TEXT("sidecar");
            double Half=SingleTrack?0.:FMath::Min(5.f,R.V.Width*.36f);
            if(K.Damage>.001f&&!K.InWater&&R.V.HasTyres()&&!SingleTrack&&R.V.Kind!=EKind::Bike) {
                const float Leak=FMath::Clamp((.72f-K.DriveHealth(R.V))*2.8f,0.f,1.f);
                if(Leak>0&&E.Rand.FRand()<Dt*(9.f+24.f*Leak)) {
                    const double PortSide=K.Bend(0)>K.Bend(1)?-1.:1.;
                    const FVector Port=K.Pos+X*(R.V.Length*.36)+Z*(R.V.Height*.52)+Y*(PortSide*Half*.67);
                    const FVector Flow=K.Vel*.59+FVector::UpVector*(1.6+Leak)+E.Rand.VRand()*.53;
                    const FColor Tint=Leak>.72f?FColor(62,64,72,160):FColor(181,193,204,122);
                    E.Puff(Port+E.Rand.VRand()*.118,Flow,Tint,E.Rand.FRandRange(.51f,1.16f),.22f+.23f*Leak);
                }
                if(K.Grounded&&K.Speed>12.f&&!Powder) for(int Corner=0;Corner<4;Corner++) {
                    if(!K.Wheels[Corner].Contact||K.Puncture(Corner)<.72f||E.Rand.FRand()>Dt*18.f)continue;
                    const FVector Rim=K.Pos+X*(R.V.Wheelbase*(Corner<2?.5:-.5))+Y*((Corner%2?1.:-1.)*Half)+Z*.052;
                    const FVector Kick=Z*E.Rand.FRandRange(1.f,3.3f)+K.Vel*.23+E.Rand.VRand()*1.54;
                    E.Puff(Rim,Kick,FColor(255,189,58),E.Rand.FRandRange(.093f,.29f),.018f,1,6.3f);
                }
            }
            for(int Sign:{-1,1}) {
                FVector Back=K.Pos-X*(R.V.Wheelbase*.5)+Y*(Sign*Half)+Z*.14;
                if((Spray||Smoke||Dust||Wet||Powder)&&(!SingleTrack||Sign<0)) {
                    FColor Tint=Powder?FColor(232,246,255,156):Spray?FColor(220,252,255,170):Dust?FColor(203,160,107,118):Wet?FColor(165,209,232,92):FColor(215,217,230,112);
                    FVector Vel=Y*(Sign*E.Rand.FRandRange(.5,Spray||Powder?4.f:1.1f))+Z*E.Rand.FRandRange(.8f,Spray?4.7f:Powder?3.6f:2.f)+K.Vel*.18+E.Rand.VRand()*.76;
                    E.Puff(Back,Vel,Tint,E.Rand.FRandRange(.28f,Dust||Smoke||Powder?.97f:.62f),Spray?.64f:.5f);
                }
                if(K.Pos.Z<-.8&&K.InWater&&K.Speed>1.2) {
                    const FVector Port=K.Pos-X*R.V.Length*.46+Y*Sign*Half*.42+Z*.54;
                    E.Puff(Port+E.Rand.VRand()*.26,K.Vel*.06+FVector::UpVector*1.37+E.Rand.VRand()*.56,FColor(162,242,255,136),E.Rand.FRandRange(.45f,1.5f),.053f,3);
                }
                if(Thruster && !R.V.Sea()) {
                    const double Offset=R.V.Air()?R.V.Width*.067:R.V.Width*.25;
                    FVector Port=K.Pos-X*(R.V.Length*.47)+Z*(R.V.Height*.26)+Y*(Offset*Sign);
                    E.Puff(Port,K.Vel-X*19+E.Rand.VRand(),FColor(83,226,255,202),.118,.14,2,3.3);
                    E.Puff(Port-X*.18,K.Vel-X*17,FColor(44,91,252,185),.15,.15,2,4.6);
                }
                if(R.V.Air() && R.V.Kind!=EKind::Heli && K.Speed>54 && !(R.V.Ability==TEXT("aerobatic")&&K.Engaged)) {
                    E.Puff(K.Pos+Y*(Sign*R.V.Width*.47)+Z*(R.V.Height*.47),K.Vel*.07,FColor(228,248,255,59),1.45,.24,0,2.1);
                }
            }
        }
        if(Sliding && !Dirty && E.MarkWait<=0) {
            const bool One=V.Kind==EKind::Bike&&V.Ability!=TEXT("sidecar");
            for(int W=0;W<(One?1:2);++W) {
                FVector Now=S.Pos-F*(V.Wheelbase*.5)+Side*(One?0.:(2*W-1)*V.Width*.392)+Up*.04;
                if(E.WasSliding && FVector::Dist(E.Last[W],Now)<6)E.Lines.Add({E.Last[W],Now,Side*(One?V.Pedals()?.027:.073:.112),Up,Total});
                E.Last[W]=Now;
            }
            E.WasSliding=true;
            E.MarkWait=.026;
        } else if(!Sliding) E.WasSliding=false;
    }
    if(E.Lines.Num()>480) E.Lines.RemoveAt(0,E.Lines.Num()-480);
    bool Old=false;
    while(E.Lines.Num() && E.Lines[0].Time<Total-28) {E.Lines.RemoveAt(0);Old=true;}
    if(Sliding||Old) {
        FGeo Marks;
        for(auto& T:E.Lines)Marks.Face(T.A-T.Side,T.A+T.Side,T.B+T.Side,T.B-T.Side,FColor(24,27,35),T.Up);
        FSceneFX::Upload(E.Marks,Material(EMat::Rubber),Marks);
    }
    FGeo Soft,Flare;
    FVector CU=CamRot.GetUpVector(),CR=CamRot.GetRightVector(),CF=CamRot.GetForwardVector();
    for(int I=E.Motes.Num()-1;I>=0;--I) {
        auto& P=E.Motes[I];
        P.Time-=Dt;
        if(P.Time<=0){E.Motes.RemoveAtSwap(I);continue;}
        P.P+=P.V*Dt;P.V.Z-=(P.Kind==1?22:P.Kind==0?1.6:0)*Dt;
        float Fade=P.Time/P.Max;
        FColor Tint=P.Color;Tint.A=uint8(Tint.A*Fade);
        float Radius=P.Width*(P.Kind?1:2.6-1.7*Fade);
        FVector A=CR*Radius,B=CU*Radius;
        if(P.Stretch>1) {
            auto V0=P.Kind==2?F:P.V.GetSafeNormal();
            auto T=(CF^V0).GetSafeNormal();
            if(!T.IsNearlyZero()){A=T*Radius;B=(T^CF)*(P.Stretch*Radius);}
        }
        FSceneFX::Sprite(P.Kind?Flare:Soft,P.P,A,B,Tint,-CF);
    }
    E.Swaps.Draw(*this,Flare,Dt);
    E.Show.Draw(CamPos,CR,CU,CF,[&Soft](auto P,auto X,auto Y,auto Color,auto Norm){FSceneFX::Sprite(Soft,P,X,Y,Color,Norm);});
    if(Immersion>.05f) {
        // Positions wrap in world space so the particles reveal direction and speed.
        for(int J=0;J<380;++J) {
            auto Wrap=[](double A){return A-42.*FMath::FloorToDouble(A/42.+.5);};
            FVector V0(Wrap(J*7.138-CamPos.X),Wrap(J*17.579-CamPos.Y+.14*SimTime),Wrap(J*9.753-CamPos.Z+.34*SimTime));
            double D0=V0.Size();if((CF|V0)<1.5||D0>20||CamPos.Z+V0.Z>-.23)continue;
            const float Radius=.012f+.004f*(J%4);
            FSceneFX::Sprite(Flare,CamPos+V0,CR*Radius,CU*Radius,FColor(127,220,246,uint8(68.f*(1.-D0/20.))),-CF);
        }
    }
    if(Climate.Rain>.004f && CamPos.Z>0) {
        int Drops=FMath::RoundToInt(270.f*Climate.Rain);
        for(int J=0;J<Drops;++J) {
            double Dist=E.Rand.FRandRange(2.5f,19.f);
            FVector P=CamPos+(CF+CR*E.Rand.FRandRange(-1.35f,1.35f)+CU*E.Rand.FRandRange(-.72f,.72f))*Dist;
            FVector Drift=(FVector(.12,.015,-1)-S.Vel*.018)*.29;
            FSceneFX::Sprite(Soft,P,CR*(Dist*.0012),Drift,FColor(193,221,246,86),-CF);
        }
    }
    FSceneFX::Upload(E.Mist,E.Matte,Soft);
    FSceneFX::Upload(E.Lights,E.Glow,Flare);
}
}
