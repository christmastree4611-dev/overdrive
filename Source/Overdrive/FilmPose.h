#pragma once
#include "Session.h"
#include "Arena.h"
#include "RiderFrame.h"
namespace OD::Footage {
// Compact, versioned playback-only data. It never enters the physics solver.
struct FVisual {
    uint32 Model=0;
    FColor Paint=FColor::White;
    uint64 Style=0;
    void Capture(const FSession&,const FRacer& R) {
        Model=FCrc::StrCrc32(*R.V.Id);Paint=R.V.Paint;Style=R.Appearance.StyleCode();
    }
    bool Valid()const {return FTuning::FromStyle(Style).StyleCode()==Style;}
    void Build(FSession& G,FRacer& R,int Index)const {
        R.Art.Clear();R.V=G.Fleet[Index];R.V.Paint=Paint;
        R.Appearance=FTuning::FromStyle(Style);
        if(!G.Headless&&R.Actor)R.Appearance.Dress(R);
    }
};
static_assert(sizeof(FVisual)==16);
struct FRig {
    int16 Velocity[3]={};
    int16 Travel[6]={};
    int16 Rotor=0;
    uint16 Skin=0,Flags=0;
    int8 Gear=1,Trim=0;
    uint8 Damage=0,Boost=0,Brake=0,GearDown=0,Transition=0,Surface=0;
    uint8 Corner[4]{}; // v7 extension, after the original 32-byte prefix
    FRiderFrame Rider;
    uint8 Throttle=0;
    int8 Steering=0,Pitch=0,Roll=0;
    static int8 Stick(float F){return int8(FMath::RoundToInt(FMath::Clamp(F,-1.f,1.f)*127));}
    static uint8 Byte(float F) {return uint8(FMath::RoundToInt(FMath::Clamp(F,0.f,1.f)*255));}
    static int16 Short(double V) {return int16(FMath::RoundToInt(FMath::Clamp(V,-32767.,32767.)));}
    void Capture(const FRacer& R,uint16 Style) {
        const auto& S=R.S; Skin=Style;
        if(R.V.Pedals())Rider.Capture(S);
        Throttle=Byte(R.AppliedDrive.Gas);Steering=Stick(R.AppliedDrive.Turn);
        Pitch=Stick(R.AppliedDrive.Pitch);Roll=Stick(R.AppliedDrive.Roll);
        for(int I=0;I<3;++I)Velocity[I]=Short(S.Vel[I]*32.);
        for(int I=0;I<6;++I) {
            const auto& W=I>=4?S.Tandem[I-4]:S.Wheels[I];
            Travel[I]=Short(W.Travel*1000);
            if(W.Contact)Flags|=1<<(I+8);
        }
        Flags|=int(S.Grounded)|(S.InWater<<1)|(S.GearRetracted<<2)|(S.Boosting<<3)|(S.Engaged<<4)|(R.Out<<5)|((R.Team==1)<<6)|(R.AppliedDrive.Handbrake<<7);
        for(int I=0;I<4;++I)Corner[I]=Byte(S.CornerDamage[I]);
        Gear=S.Gear;Damage=Byte(S.Damage);Boost=Byte(S.Boost);Brake=Byte(R.AppliedDrive.Brake);
        Transition=Byte(S.Transition);GearDown=Byte(S.GearDown);Surface=uint8(S.Surface);
        Rotor=Short(S.Rotor*2048);
        if(FMath::Abs(S.Trim)>1.f)Flags|=1<<14;
        Trim=FMath::Clamp(FMath::RoundToInt(S.Trim*((Flags&(1<<14))?1:127)),-127,127);
    }
    void Pose(const FRig& Next,float T,FRacer& R) const {
        auto& S=R.S;
        auto Mix=[T](int A,int B){return A+(B-A)*T;};
        const FRig& K=T>.5f?Next:*this;
        for(int I=0;I<3;++I) S.Vel[I]=Mix(Velocity[I],Next.Velocity[I])/32.;
        for(int I=0;I<6;++I) {
            auto& W=I>=4?S.Tandem[I-4]:S.Wheels[I];
            W.Travel=Mix(Travel[I],Next.Travel[I])*.001f;
            W.Contact=(K.Flags&(1<<(I+8)))!=0;W.Spin=S.Wheels[0].Spin;
        }
        S.Grounded=K.Flags&1;S.InWater=K.Flags&2;S.GearRetracted=K.Flags&4;
        S.Boosting=K.Flags&8;S.Engaged=K.Flags&16;R.Out=K.Flags&32;R.Team=(K.Flags>>6)&1;
        Rider.Apply(S,Next.Rider,T);
        R.Input.Gas=Mix(Throttle,Next.Throttle)/255;
        R.Input.Turn=Mix(Steering,Next.Steering)/127;
        R.Input.Pitch=Mix(Pitch,Next.Pitch)/127;R.Input.Roll=Mix(Roll,Next.Roll)/127;
        R.Input.Handbrake=K.Flags&128;R.Input.Brake=Mix(Brake,Next.Brake)/255;
        for(int I=0;I<4;++I)S.CornerDamage[I]=Mix(Corner[I],Next.Corner[I])/255;
        S.Surface=ESurface(K.Surface);S.Gear=K.Gear;S.Damage=Mix(Damage,Next.Damage)/255;
        S.Boost=Mix(Boost,Next.Boost)/255;S.Trim=FMath::Lerp(Trim/((Flags&(1<<14))?1.f:127.f),Next.Trim/((Next.Flags&(1<<14))?1.f:127.f),T);S.Rotor=Mix(Rotor,Next.Rotor)/2048;
        S.GearDown=Mix(GearDown,Next.GearDown)/255;S.Transition=Mix(Transition,Next.Transition)/255;
    }
};
static_assert(sizeof(FRig)==44&&offsetof(FRig,Corner)==32&&offsetof(FRig,Rider)==36);
struct FMatch {
    FArenaFrame Field;
    float Clock=0,Radius=0;
    float Spin[4]={};
    void Capture(const FArena& A) {
        A.Save(Field,false);Clock=A.Clock;Radius=A.Ring;
        Spin[0]=A.Spin.X;Spin[1]=A.Spin.Y;Spin[2]=A.Spin.Z;Spin[3]=A.Spin.W;
    }
    bool Valid()const {
        return Clock>=0&&Clock<7200&&Radius>0&&Radius<200&&FMath::Abs(Field.X)<200&&FMath::Abs(Field.Y)<200&&
            FMath::Abs(Field.Z)<180&&FMath::IsFinite(Spin[0]+Spin[1]+Spin[2]+Spin[3]+Field.VX+Field.VY+Field.VZ+Field.Pause);
    }
    FQuat Q()const{return FQuat(Spin[0],Spin[1],Spin[2],Spin[3]).GetNormalized();}
    void Pose(const FMatch& B,double U,FArena& A)const {
        const FVector P(Field.X,Field.Y,Field.Z),W(B.Field.X,B.Field.Y,B.Field.Z);
        if((W-P).Size()>16.)U=U>.5?1.:0.;
        A.Clock=FMath::Lerp(Clock,B.Clock,U);A.Ring=FMath::Lerp(Radius,B.Radius,U);
        A.Ball=A.Origin+FMath::Lerp(P,W,U);A.Spin=FQuat::Slerp(Q(),B.Q(),U);
        const auto& K=U>.5?B.Field:Field;
        A.Pause=K.Pause;A.Velocity=FVector(K.VX,K.VY,K.VZ);A.FocusDriver=K.Possession<16?K.Possession:-1;
        A.Goals[0]=K.Goals[0];A.Goals[1]=K.Goals[1];
    }
};
static_assert(sizeof(FMatch)==56);
}
