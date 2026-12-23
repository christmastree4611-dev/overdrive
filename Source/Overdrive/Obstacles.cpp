#include "Course.h"
#include "Geo.h"

namespace OD {
void FTrack::SpawnObstacles(AActor* Owner) {
    const FColor Red(246,59,31),Lime(216,255,55),Black(31,41,57),White(245,248,252);
    for(int I=0;I+1<Tiles.Num();++I) {
        auto& A=Tiles[I];
        if(A.Trap==ETrap::None||A.Trap==ETrap::Tunnel)continue;
        FObstacle& H=Obstacles.AddDefaulted_GetRef();
        H.Tile=I;H.Kind=A.Trap;H.Base=A.Q;H.Phase=A.Phase;
        H.Width=A.Half;
        H.Origin=A.P;
        double R=A.Half;
        FGeo Body,Light;
        auto Box=[&](FGeo& G,double X,double Y,double Z,FVector Size,FColor C) {
            if(Owner) G.Box(FVector(X,Y,Z),FQuat::Identity,Size,C);
        };
        if(A.Trap==ETrap::Fall) {
            auto& B=Tiles[I+1];
            H.Half=FVector(FVector::Dist(A.P,B.P)*.5-.025,R,.23);
            H.Origin=(A.P+B.P)*.5-A.Q.GetUpVector()*.23;
            Box(Body,0,0,0,H.Half,I%2?Black:FColor(64,73,89));
            for(int K:{-1,1}) {
                Box(Light,0,K*(R-.32),.235,FVector(H.Half.X,.25,.02),Red);
                Box(Body,0,K*(R-.13),.71,FVector(H.Half.X,.13,.48),Red);
            }
            for(int K=-3;K<=3;++K) Box(Body,0,K*R/4,.24,FVector(.14,R/16,.02),Lime);
        } else if(A.Trap==ETrap::Gantry) {
            Box(Body,0,0,7.,FVector(.45,R,.68),Black);
            Box(Light,-.48,0,6.38,FVector(.08,R,.075),Lime);
            for(int K:{-1,1}) {
                Box(Body,0,K*R,3.5,FVector(.42,.34,3.5),Black);
                for(int J=0;J<7;++J) Box(Light,-.5,K*(R-1-J*.92),6.97,FVector(.04,.19,.46),J%2?White:Lime);
            }
        } else if(A.Trap==ETrap::Rotor||A.Trap==ETrap::Fan) {
            bool Wheel=A.Trap==ETrap::Fan;
            H.Half=FVector(.46,R*.86,.48);
            H.Origin+=H.Base.GetUpVector()*(Wheel?R*.69:.68);
            Box(Body,0,0,0,H.Half,Red);
            Box(Body,0,0,0,FVector(.88,.9,.84),Black);
            for(int K:{-1,1}) {
                Box(Light,K*.46,0,.34,FVector(.03,H.Half.Y,.075),Lime);
                Box(Light,0,K*H.Half.Y,0,FVector(.51,.11,.51),White);
                for(int J=0;J<6;++J) Box(Body,0,K*H.Half.Y*(J+.36)/6.,0,FVector(.47,H.Half.Y*.037,.49),Black);
            }
        } else {
            H.Half=FVector(1.05,FMath::Clamp(R*.29,1.8,4.4),1.17);
            H.Origin+=H.Base.GetUpVector()*H.Half.Z;
            if(A.Trap==ETrap::Block)H.Origin+=H.Base.GetRightVector()*FMath::Clamp(double(A.Phase),-1.,1.)*R*.33;
            Box(Body,0,0,0,H.Half,Red);
            for(int J=-2;J<=2;++J)if(Owner)Body.Box(FVector(0,H.Half.Y*J*.395,0),FQuat(FVector::ForwardVector,.34),FVector(1.065,H.Half.Y*.082,1.09),Black);
            Box(Light,0,0,H.Half.Z,FVector(1.12,H.Half.Y,.048),Lime);
            Box(Light,-1.09,0,-.86,FVector(.045,H.Half.Y,.06),Red);
        }
        H.P=H.Origin;H.Q=H.Base;
        if(Owner) {
            H.Mesh=Surface(Owner);
            H.Mesh->SetWorldLocationAndRotation(H.P*100,H.Q);
            Body.Upload(H.Mesh.Get(),0,EMat::Matte);Light.Upload(H.Mesh.Get(),1,EMat::Lamp);
        }
    }
}
void FTrack::Advance(float Clock,float Dt) {
    for(auto& H:Obstacles) {
        if(H.Kind==ETrap::Fall) {
            if(H.T<0)H.T=FMath::Min(0.f,H.T+Dt);
            if(H.T<=0)continue;
            H.T+=Dt;
            float Delay=H.T-.76f;
            float D=FMath::Clamp(Delay*Delay*17.f,0.f,45.f);
            if(Delay<=0)D=0;
            if(Delay>1.75f)D=45*FMath::Clamp((2.35f-Delay)/.6f,0.f,1.f);
            if(Delay>=2.35f)H.T=0;
            Tiles[H.Tile].Offset=-D;
            H.P=H.Origin-H.Base.GetUpVector()*D;
            continue;
        }
        H.T=Clock;
        if(H.Kind==ETrap::Swing) {
            H.Q=H.Base*FQuat(FVector::ForwardVector,H.SwingAngle(Clock));
            H.P=H.Origin+(H.Base.GetUpVector()-H.Q.GetUpVector())*H.Arm;
        }
        if(H.Kind==ETrap::Slide) H.P=H.Origin+H.Base.GetRightVector()*((H.Width-H.Half.Y-1)*FMath::Sin(Clock*1.57+H.Phase));
        if(H.Kind==ETrap::Rotor)H.Q=H.Base*FQuat(FVector::UpVector,Clock*1.92*H.Rate+H.Phase);
        if(H.Kind==ETrap::Fan)H.Q=H.Base*FQuat(FVector::ForwardVector,Clock*1.42+H.Phase);
    }
}
void FTrack::Render() {
    for(auto& H:Obstacles) if(H.Kind!=ETrap::Zone&&H.Kind!=ETrap::Block&&H.Kind!=ETrap::Gantry&&H.Mesh.IsValid()) H.Mesh->SetWorldLocationAndRotation(H.P*100,H.Q);
}
float FTrack::Impact(FState& S,const FSpec& V) {
    double Worst=0;
    for(auto& H:Obstacles) {
        if(H.Kind==ETrap::Gantry||FVector::DistSquared(H.P,S.Pos)>FMath::Max(FMath::Square(H.Width*2.+8),H.Half.SizeSquared()*2.+16.))continue;
        FVector R=H.Q.UnrotateVector(S.Pos-H.P);
        if(H.Kind==ETrap::Zone){ApplyZone(H,S,R);continue;}
        if(H.Kind==ETrap::Fall) {
            if(H.T==0&&FMath::Abs(R.X)<H.Half.X+1 && FMath::Abs(R.Y)<H.Width && R.Z<1.55&&R.Z>-1) H.T=.001f;
            continue;
        }
        double Radius=FMath::Clamp(V.Width*.47,.38,2.5);
        FVector Center=R+H.Q.UnrotateVector(S.Rot.GetUpVector())*(V.Height*.46);
        FVector Closest=Center.ComponentMin(H.Half).ComponentMax(-H.Half);
        FVector N=Center-Closest;
        double D=N.Size();
        if(D>Radius)continue;
        N=H.Q.RotateVector(N.GetSafeNormal(.00001,FVector(-1,0,0)));
        FVector TipVelocity=FVector::ZeroVector;
        if(H.Kind==ETrap::Slide)TipVelocity=H.Base.GetRightVector()*((H.Width-H.Half.Y-1)*1.57*FMath::Cos(H.T*1.57+H.Phase));
        if(H.Kind==ETrap::Rotor)TipVelocity=(H.Base.GetUpVector()^(S.Pos-H.P))*(1.92*H.Rate);
        if(H.Kind==ETrap::Swing) {
            const double X=H.T*1.4*H.Rate+H.Phase;
            const double Omega=FMath::Asin(FMath::Clamp(double(H.Span/H.Arm),0.,.99))*H.Rate*1.4*FMath::Cos(X);
            TipVelocity=(H.Base.GetForwardVector()^(S.Pos-H.Origin-H.Base.GetUpVector()*H.Arm))*Omega;
        }
        if(H.Kind==ETrap::Fan)TipVelocity=(H.Base.GetForwardVector()^(S.Pos-H.P))*1.42;
        double Loss=(TipVelocity-S.Vel)|N;
        S.Pos+=N*(Radius-D+.005);
        if(Loss<0)continue;
        FVector Side=H.Base.GetRightVector()*FMath::Sign(R.Y>=0?1.:-1.);
        S.Vel+=N*(1.14*Loss);
        S.Vel+=Side*FMath::Min(11.,Loss*.29);
        S.Omega+=H.Base.GetUpVector()*FMath::Clamp(R.Y*.5,-1.,1.);
        Worst=FMath::Max(Worst,Loss);
    }
    return float(Worst);
}
float FTrack::Avoid(const FVector& Position,const FVector& Forward,float Speed,float HalfWidth) const {
    double Closest=FMath::Clamp(Speed*1.52+15,26.,145.);
    float Plan=0;
    for(const auto& H:Obstacles) {
        if(H.Kind==ETrap::Gantry || H.Kind==ETrap::Zone || H.Kind==ETrap::Fall)continue;
        FVector D=H.P-Position;
        double Ahead=D|Forward;
        if(Ahead<-.6 || Ahead>Closest || FMath::Abs(D|H.Base.GetRightVector())>H.Width*1.8 || FMath::Abs(D|H.Base.GetUpVector())>H.Width)continue;
        double Arrival=H.T+Ahead/FMath::Max(8.f,Speed);
        double Lateral=H.Base.GetRightVector()|(H.P-Tiles[H.Tile].P);
        if(H.Kind==ETrap::Slide)Lateral=(H.Width-H.Half.Y-1)*FMath::Sin(Arrival*1.57+H.Phase);
        if(H.Kind==ETrap::Swing)Lateral=(H.Base.GetRightVector()|(H.Origin-Tiles[H.Tile].P))+H.Arm*FMath::Sin(H.SwingAngle(Arrival));
        double Side=Lateral>0?-1:1;
        if(H.Kind==ETrap::Rotor)Side=FMath::Sin(Arrival*1.92*H.Rate+H.Phase)>0?-1:1;
        if(H.Kind==ETrap::Fan)Side=FMath::Sin(Arrival*2.84+2*H.Phase)>0?1:-1;
        Plan=Side*FMath::Max(0.,H.Width-1.15-HalfWidth)*(H.Kind==ETrap::Rotor?.96:.69);
        Closest=Ahead;
    }
    return Plan;
}
}
