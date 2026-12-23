#pragma once
#include "PilotRig.h"

namespace Preview {
namespace PilotCheck {
using namespace OD;
using namespace OD::Coachwork;
namespace Rig=OD::RacingSuit;
static bool IsPose(const FString& Name) {return Name.StartsWith(TEXT("pose_"));}

static Rig::FSample Sample(const FString& Name,double Phase,double Slope)
{
    Rig::FSample Step;
    Step.Time=Phase*3.;
    Step.Phase=Tau*Phase;
    Step.Grounded=true;
    Step.Floor=P(-Slope*.461,0.,1.).GetSafeNormal();
    if (Name==TEXT("pose_idle")) Step.Glance=-13.;
    if (Name==TEXT("pose_walk")) Step.Speed=2.14;
    if (Name==TEXT("pose_run")) Step.Speed=4.47;
    if (Name==TEXT("pose_sprint")) Step.Speed=8.15;
    if (Name==TEXT("pose_strafe")) {Step.Speed=3.96;Step.Travel=Y;Step.RollLoad=.65;}
    if (Name==TEXT("pose_duck")) {Step.Crouch=1.;Step.Speed=1.59;}
    if (Name==TEXT("pose_land")) {Step.Landing=.92;Step.Speed=2.56;}
    if (Name==TEXT("pose_leap")) {Step.Speed=6.9;Step.Grounded=false;Step.Leap=1.;Step.Lift=.4;}
    if (Name==TEXT("pose_swim")) {Step.Speed=3.1;Step.Wet=1.;Step.Grounded=false;}
    if (Name==TEXT("pose_tread")) {Step.Wet=1.;Step.Grounded=false;}
    if (Name==TEXT("pose_seat")) {Step.Seated=true;Step.Glance=11.;}
    if (Name==TEXT("pose_aim"))
    {
        Step.Aim=1.;
        Step.Palms[1]={P(.293,.135,1.375),FQuat::Identity,true};
        Step.Palms[0]={P(.456,.056,1.375),FQuat(X,-.561),true};
    }
    Step.Wave=Sat(Step.Speed/3.8);
    return Step;
}

static void Check(const FString& Name)
{
    for (double Pitch:{-.9,0.,.9})
    {
        Rig::FPose Previous;
        for (int I=0;I<=128;I++)
        {
            const Rig::FSample S=Sample(Name,I/128.,Pitch);
            Rig::FPose Posture;
            Posture.Evaluate(S);
            auto At=[&](int Index){return Posture.Bone[Index].GetTranslation()*.01;};
            auto Require=[&](bool B,const char* Message)
            {
                if (B) return;
                std::printf("Invalid pose %ls frame %d %s\n",*Name,I,Message);
                std::exit(1);
            };
            for (const auto& T:Posture.Bone) Require(!T.ContainsNaN()&&T.GetRotation().IsNormalized(),"joint");
            if (I>0) for (int J=0;J<Rig::Parts;J++)
            {
                const double Delta=(Posture.Bone[J].GetTranslation()-Previous.Bone[J].GetTranslation()).Size();
                if (Delta>=15.) std::printf("  Joint %d moved %.3f cm on pitch %.3f\n",J,Delta,Pitch);
                Require(Delta<15.,"discontinuous stride");
            }
            Previous=Posture;
            if (S.Seated) Require((At(Rig::Hips)-P(-.05,0,.804)).Size()<.0001,"seat contact");
            for (int Side=0;Side<2;Side++)
            {
                const int L=Side*Rig::SideCount;
                Require(FMath::Abs((At(Rig::Calf+L)-At(Rig::Thigh+L)).Size()-.436)<.0001,"femur length");
                Require(FMath::Abs((At(Rig::Heel+L)-At(Rig::Calf+L)).Size()-.424)<.0001,"tibia length");
                Require(FMath::Abs((At(Rig::Cuff+L)-At(Rig::Arm+L)).Size()-.282)<.0001,"humerus length");
                if (S.Palms[Side].Attached) Require((At(Rig::Hand+L)-S.Palms[Side].Grip).Size()<.0001,"grip");
                if (S.Seated) Require(FMath::Abs(At(Rig::Heel+L).Z-.365)<.001,"chair footrest");
                if (!S.Grounded||S.Seated) continue;
                const auto Ground=[&](int Id,P Local){return (Posture.Bone[L+Id].TransformPosition(Local*100.)*.01)|S.Floor;};
                const double Clearance=FMath::Min3(Ground(Rig::Heel,P(-.06,0,-.078)),
                    Ground(Rig::Heel,P(.097,0,-.078)),Ground(Rig::Toe,P(.081,0,-.024)));
                Require(Clearance>-.031,"foot clipping");
            }
        }
    }
}

static void Draw(FDesign& D,double Phase,double Slope)
{
    Check(D.Spec.Id);
    FMesh Meshes[Rig::Parts];
    Rig::BuildSuit(Meshes,D.Appearance);
    Rig::FPose Posture;
    Posture.Evaluate(Sample(D.Spec.Id,Phase,Slope));
    for (int I=0;I<Rig::Parts;I++)
    {
        auto& Mesh=D.Add();
        Mesh=MoveTemp(Meshes[I]);
        for (auto& Pair:Mesh.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
        {
            V.Position=Posture.Bone[I].TransformPosition(V.Position);
            V.Normal=Posture.Bone[I].TransformVectorNoScale(V.Normal);
        }
    }
}
}
}
