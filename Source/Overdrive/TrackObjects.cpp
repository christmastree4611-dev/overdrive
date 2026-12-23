#include "Course.h"
#include "Geo.h"
#if !defined(OD_SIM_HARNESS)
#include "Components/PointLightComponent.h"
#endif

namespace OD {
FTransform FTrack::ObjectPose(const FTrackProp& P,const FTile& A,const FTile& B) {
    const FQuat Q=FQuat::Slerp(A.Q,B.Q,P.Along);
    const FVector Position=FMath::Lerp(A.P,B.P,double(P.Along))+Q.RotateVector({0,P.Side,P.Up});
    return FTransform(Q*FRotator(P.Pitch,P.Yaw,P.Roll).Quaternion(),Position,FVector(P.Scale));
}
void FTrack::ClearLights() {
#if !defined(OD_SIM_HARNESS)
    for(auto& Light:Lights)if(Light.IsValid())Light->DestroyComponent();
#endif
    Lights.Reset();
}
void FTrack::SpawnObjects(AActor* Owner) {
    const FColor Dark(27,36,54),Band(65,76,96),Ice(247,249,253);
    for(int I=0;I+1<Tiles.Num();++I)for(const auto& P:Tiles[I].Objects) {
        const auto Pose=ObjectPose(P,Tiles[I],Tiles[I+1]);
        const float K=P.Scale;
        const auto Hue=P.Tint();
        auto& H=Obstacles.AddDefaulted_GetRef();
        H.Tile=I;H.Kind=ETrap::Gantry;H.Width=Tiles[I].Half;
        H.Prop=P.Kind;H.Base=Pose.GetRotation();H.Origin=Pose.GetLocation();
        H.Phase=FMath::DegreesToRadians(P.Phase);H.Rate=P.Rate;
        FGeo Solid,Lit;
        auto Box=[&](double X,double Y,double Z,double L,double W,double V,FColor Color,bool Glow=false){
            if(Owner)(Glow?Lit:Solid).Box(FVector(X,Y,Z)*K,FQuat::Identity,FVector(L,W,V)*K,Color);
        };
        auto Bar=[&](FVector A,FVector B,float Size,FColor Col,bool Glow=false){
            if(Owner)(Glow?Lit:Solid).Beam(A*K,B*K,Size*K,Col);
        };
        if(P.Kind==EProp::Arch) {
            const double R=H.Width+.4,Ht=7;
            for(int J:{-1,1}) {
                const double S=J*R;
                Box(0,S,2.45,.54,.48,2.45,Dark);
                Box(0,S,.55,.68,.65,.55,Band);
                Bar({0,S,4.6},{0,S*.74,Ht},.53,Dark);
                for(int L:{-1,1}) {
                    Box(L*.552,S,2.73,.07,.23,1.78,Hue,true);
                    Bar({L*.53,S,4.6},{L*.53,S*.74,Ht},.13,Hue,true);
                }
                for(int N=1;N<=4;++N)Box(0,J*(R*.72-N),Ht+.4,.32,.31,.12,Hue,true);
            }
            Box(0,0,Ht,.49,R*.74,.35,Dark);
            Box(0,0,Ht-.36,.38,R*.74,.08,Hue,true);
            for(int J=-3;J<=3;++J)Box(-.51,J*.48,Ht,.044,.15,.21,Ice,true);
        } else if(P.Kind==EProp::Beacon) {
            Box(0,0,.28,.54,.54,.28,Dark);
            Box(0,0,2.65,.16,.16,2.65,Band);
            for(int J:{-1,1})Box(0,J*.18,2.8,.087,.036,1.82,Hue,true);
            Box(0,0,5.25,.38,.38,.65,Hue,true);
            Box(0,0,5.94,.49,.49,.08,Dark);
#if !defined(OD_SIM_HARNESS)
            if(Owner&&Lights.Num()<18) {
                auto* L=NewObject<UPointLightComponent>(Owner);
                L->SetMobility(EComponentMobility::Movable);
                L->SetCastShadows(false);L->SetIntensityUnits(ELightUnits::Candelas);
                L->SetLightColor(FLinearColor::FromSRGBColor(Hue));
                L->SetIntensity(420*K*K);L->SetAttenuationRadius(1640*K);
                L->SetSourceRadius(39.f*K);
                L->SetWorldLocation((H.Origin+H.Base.GetUpVector()*(5.25*K))*100.);
                L->RegisterComponent();Lights.Add(L);
            }
#endif
        } else if(P.Kind==EProp::Flags) {
            for(int J=0;J<3;++J) {
                const double X=J*3.75;
                const double Z=7.-J*.66;
                Box(X,0,.25,.45,.45,.25,Dark);
                Box(X,0,Z*.5,.068,.068,Z*.5,Ice);
                Box(X+.83,0,Z-2,.84,.04,2.,J%2?Dark:Hue);
                Box(X+.83,0,Z-3.66,.84,.062,.066,Ice,true);
                for(int N=0;N<3;++N)Bar({X+.29,-.05,Z-1.3-.45*N},{X+1.31,-.05,Z-.6-.45*N},.077,J%2?Hue:Dark,J%2!=0);
            }
        } else if(P.Kind==EProp::Arrow) {
            Box(0,0,2.3,.2,3.82,1.38,Dark);
            for(int J:{-1,1}) {
                Box(0,J*2.8,.7,.12,.14,.7,Band);
                Box(0,0,2.3+J*1.32,.23,3.82,.035,Ice,true);
                for(int L=-1;L<=1;++L)Bar({-.22,L*2.4-.74,2.3+J*.94},{-.22,L*2.4+.74,2.3},.17,Hue,true);
            }
        } else if(P.Kind==EProp::Hoop) {
            const double R=H.Width*.86;
            auto At=[&](int N){const double T=UE_DOUBLE_TWO_PI*N/44.;return FVector(0,FMath::Cos(T)*R,(FMath::Sin(T)+.43)*R);};
            for(int N=0;N<44;++N) {
                Bar(At(N),At(N+1),.28,Dark);
                Bar(At(N)-FVector(.32,0,0),At(N+1)-FVector(.32,0,0),.13,N%5?Hue:Ice,true);
            }
        } else if(P.Kind==EProp::Box||P.Kind==EProp::Divider||P.Kind==EProp::Pendulum) {
            const bool Crate=P.Kind==EProp::Box,Swing=P.Kind==EProp::Pendulum;
            const double X=Crate?1.35:.68,Y=Crate?1.35:Swing?1.51:3.6,Z=Crate?1.35:Swing?1.28:.85;
            H.Kind=Swing?ETrap::Swing:ETrap::Block;H.Half=FVector(X,Y,Z)*K;
            H.Origin+=H.Base.GetUpVector()*(Z*K);
            H.Span=FMath::Max(0.,H.Width-.8-Y*K-FMath::Abs(P.Side));
            Box(0,0,0,X,Y,Z,Crate?Band:Dark);
            for(int J:{-1,1}) {
                Box(0,J*(Y-.12),0,X+.05,.11,Z+.05,Hue);
                Box(0,0,J*(Z-.08),X+.03,Y+.01,.08,Hue,true);
                if(Crate)for(double L:{-1.,1.})Bar({J*(X+.02),-Y,-Z*L},{J*(X+.02),Y,Z*L},.095,Hue);
                else for(int N=-2;N<=2;++N)Bar({J*(X+.03),Y*N*.35-.18,-Z*.8},{J*(X+.03),Y*N*.35+.18,Z*.8},.12,Ice);
            }
            if(Swing) {
                H.Arm=FMath::Max(6.f*K,H.Span*1.21f);
                const double Height=H.Arm/K;
                for(int J:{-1,1}) {
                    Bar({0,J*Y*.69,Z},{0,0,Height},.074,Ice);
                    Bar({0,J*Y*.69,Z},{0,J*Y*.69*.66,Z+(Height-Z)*.34},.114,Hue,true);
                }
                Box(0,0,Height,.34,.29,.29,Hue,true);
            }
        } else if(P.Kind==EProp::Rotor) {
            H.Kind=ETrap::Rotor;
            H.Half=FVector(.47,H.Width*.78,.39)*K;
            H.Origin+=H.Base.GetUpVector()*(.78*K);
            Box(0,0,0,.47,H.Width*.78,.39,Dark);
            Box(0,0,0,.84,.84,.72,Band);
            for(int J:{-1,1}) {
                Box(J*.48,0,.19,.045,H.Width*.78,.12,Hue,true);
                Box(0,J*H.Width*.75,0,.61,.31,.54,Hue);
            }
        } else {
            H.Kind=ETrap::Zone;
            H.Half=FVector(4.2,2.1,1.95)*K;
            Box(0,0,.043,4.2,2.1,.035,Dark);
            for(int J:{-1,1})Box(0,J*2.,.087,4.2,.09,.012,Hue,true);
            if(P.Kind==EProp::Repair||P.Kind==EProp::Refill) {
                if(P.Kind==EProp::Repair) {
                    Box(0,0,.093,.49,1.47,.011,Hue,true);
                    Box(0,0,.096,1.97,.45,.012,Hue,true);
                } else {
                    for(int N=-2;N<=2;++N)Box(N*1.05,0,.095,.34,1.12,.012,Hue,true);
                    Box(2.98,0,.095,.25,.49,.01,Ice,true);
                }
            } else if(P.Kind==EProp::Jet) {
                for(int N=-1;N<=1;++N)for(int J:{-1,1})Bar({N*2.5+J*.84,P.Rate<0?1.45:-1.45,.1},{N*2.5,P.Rate<0?-1.45:1.45,.1},.085,Hue,true);
            } else {
                const double Sign=P.Kind==EProp::Brake?-1.:1.;
                for(int N=-1;N<=1;++N)for(int J:{-1,1})Bar({N*2.4-.88*Sign,J*1.44,.1},{N*2.4+.88*Sign,0,.1},.083,Hue,true);
                if(P.Kind==EProp::Bounce)for(int J:{-1,1})for(int N=0;N<3;++N)
                    Bar({.1+N*.73,J*2.,.14},{1.06+N*.73,J*2.,.85+N*.44},.068,Ice,true);
            }
        }
        H.P=H.Origin;H.Q=H.Base;
        if(Owner) {
            H.Mesh=Surface(Owner,H.Kind!=ETrap::Zone);
            H.Mesh->SetWorldLocationAndRotation(H.P*100,H.Q);
            Solid.Upload(H.Mesh.Get(),0,EMat::Matte);Lit.Upload(H.Mesh.Get(),1,EMat::Lamp);
            if(H.Kind==ETrap::Swing) {
                const double Height=H.Arm+H.Half.Z;
                const double Width=H.Width+FMath::Abs(P.Side)+1;
                const FVector Location=H.Origin+H.Base.GetUpVector()*H.Arm;
                const auto Orientation=H.Base;
                FGeo Beam,Stripes;
                Beam.Box({0,0,0},FQuat::Identity,FVector(.46,Width,.42),Dark);
                Stripes.Box({-.48,0,-.21},FQuat::Identity,FVector(.055,Width,.066),Hue);
                for(int J:{-1,1}) {
                    const double Y=J*Width;
                    Beam.Box({0,Y,-Height*.5},FQuat::Identity,FVector(.51,.41,Height*.5),Dark);
                    Beam.Beam({0,Y,-2.7},{0,Y-J*2.55,0},.24,Band);
                    Stripes.Beam({-.56,Y,-Height+.52},{-.56,Y,-1.8},.084,Hue);
                }
                auto& Support=Obstacles.AddDefaulted_GetRef();
                Support.Kind=ETrap::Gantry;Support.Mesh=Surface(Owner);
                Support.P=Support.Origin=Location;Support.Q=Support.Base=Orientation;
                Support.Mesh->SetWorldLocationAndRotation(Location*100,Orientation);
                Beam.Upload(Support.Mesh.Get(),0,EMat::Matte);Stripes.Upload(Support.Mesh.Get(),1,EMat::Lamp);
            }
        }
    }
}
void FTrack::ApplyZone(const FObstacle& H,FState& S,const FVector& Local) {
    if(FMath::Abs(Local.X)>H.Half.X||FMath::Abs(Local.Y)>H.Half.Y||Local.Z<-.35||Local.Z>H.Half.Z)return;
    const float Power=FMath::Clamp(FMath::Abs(H.Rate),.25f,3.f);
    if(H.Prop==EProp::Boost||H.Prop==EProp::Brake) {
        S.PadTime=.78f;S.PadPower=(H.Prop==EProp::Boost?1.f:-1.f)*Power;
    } else if(H.Prop==EProp::Repair) S.Repair();
    else if(H.Prop==EProp::Refill) S.Boost=1;
    else if(H.Prop==EProp::Jet) S.Vel+=H.Base.GetRightVector()*(FMath::Clamp(H.Rate,-3.f,3.f)*46./120.);
    else if(H.Prop==EProp::Bounce&&S.Grounded&&S.Speed>7.f) {
        const FVector Up=H.Base.GetUpVector();
        S.Vel+=Up*FMath::Max(0.,12.*Power-(Up|S.Vel));
        S.Grounded=false;S.JumpTime=0.f;S.JumpGravity=9.81f;
    }
}
}
