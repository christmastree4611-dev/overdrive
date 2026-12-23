#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
constexpr double BendRadius=.52;
constexpr double TurnLength=BendRadius*PI;

// Outbound and return traffic share one narrow stadium-shaped pavement route.
// All occupants of a circuit have the same speed and distinct starting offsets.
void Walk(const FPavementActor& Person,double Time,FVector& Position,FVector& Forward)
{
    const FVector F=Person.Front,S=Right(F);
    if(Person.Length<.1)
    {
        Position=Person.Start;
        Forward=F;
        return;
    }
    const double Half=Person.Length+TurnLength;
    const double Travel=FMath::Fmod(Person.Offset+Person.Speed*Time,2.*Half);
    const bool Reverse=Travel>Half;
    const double D=Travel-(Reverse?Half:0.);
    const FVector A=Reverse?Person.Start+F*Person.Length:Person.Start;
    const double Dir=Reverse?-1.:1.;
    if(D<=Person.Length)
    {
        Forward=F*Dir;
        Position=A+Forward*D-S*(BendRadius*Dir);
    }
    else
    {
        const double Heading=(D-Person.Length)/BendRadius;
        Forward=(F*FMath::Cos(Heading)+S*FMath::Sin(Heading))*Dir;
        Position=A+F*(Dir*Person.Length)-Right(Forward)*BendRadius;
    }
}

struct FStreetLife
{
    FCity& City;
    FFootway& Batch;
    FProcMeshSection& Section;
    FRandomStream Wardrobe;
    explicit FStreetLife(FCity& In,int32 Seed)
        :City(In),Batch(City.D.Footways[City.PropKey]),
         Section(City.Section(FVector::ZeroVector,EMat::Matte)),Wardrobe(Seed){}

    void Person(FVector P,FVector Face,double Length,double Speed,double Offset)
    {
        FPavementActor& Figure=Batch.Actors.AddDefaulted_GetRef();
        Figure.Position=Figure.Start=P;
        Figure.Front=Face;
        Figure.Length=Length;
        Figure.Speed=Speed;
        Figure.Offset=Offset;
        Figure.Scale=Wardrobe.FRandRange(.924f,1.095f);
        Figure.Phase=Wardrobe.FRandRange(.05f,6.28f);
        const auto Part=[&](int32 I){Figure.First[I]=Section.ProcVertexBuffer.Num();};
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector;
        const FColor Cloth[]={RGB(0xE94D3C),RGB(0x1C8C86),RGB(0xFFD562),RGB(0x28558D),
            RGB(0xEFE6D3),RGB(0xA44573),RGB(0x436544),RGB(0x9ACEDB),RGB(0x3A3D4D)};
        const FColor Denim[]={RGB(0x1A2842),RGB(0x9A7048),RGB(0x4D6571),RGB(0x363238)};
        const FColor Tones[]={RGB(0xFAC69A),RGB(0x9A5933),RGB(0xC17F54),RGB(0x754636),RGB(0xEBAE7B)};
        const FColor Jacket=Cloth[Wardrobe.RandRange(0,8)],Trousers=Denim[Wardrobe.RandRange(0,3)];
        const FColor Skin=Tones[Wardrobe.RandRange(0,4)],Ink=RGB(0x191B23),White=RGB(0xE8E6DD);
        const FColor Hair=Wardrobe.FRand()<.7f?RGB(0x3D2823):RGB(0xAA7041);
        const bool Cap=Wardrobe.FRand()<.36f,Shorts=Wardrobe.FRand()<.26f;
        const bool Glasses=Wardrobe.FRand()<.33f;
        const double Width=Wardrobe.FRandRange(.92f,1.08f);
        // Tapered elliptical rings for the torso, face and hair. The whole
        // group shares one section and a small set of rigid joint transforms.
        const auto Tube=[&](double A,double B,double Xr,double Yr,double Xb,double Yb,FColor Tint)
        {
            const auto VertexAt=[&](double Phase,double DX,double DY,double Z)
            {
                return FVector(DX*FMath::Cos(Phase),DY*FMath::Sin(Phase)*Width,Z);
            };
            for(int32 K=0;K<8;++K)
            {
                const double U=K*PI*.25,V=(K+1)*PI*.25;
                City.Quad(VertexAt(U,Xr,Yr,A),VertexAt(V,Xr,Yr,A),VertexAt(V,Xb,Yb,B),VertexAt(U,Xb,Yb,B),Tint);
            }
        };
        Part(0);
        Tube(.794,.967,.122,.161,.128,.152,Trousers);
        Tube(.932,1.334,.135,.16,.138,.216,Jacket);
        Tube(1.334,1.413,.138,.216,.104,.153,Jacket);
        Tube(1.413,1.426,.104,.153,.062,.061,Jacket);
        City.Pole(Up(1.357),Up(1.528),.071,.065,Skin,6);
        if(Wardrobe.FRand()<.36f)
        {
            const FColor Bag=Cloth[Wardrobe.RandRange(0,8)];
            City.Box(Up(1.178)-X*.157,FVector(.157,.27,.33),Bag,EMat::Matte,X,true);
            City.Box(Up(1.109)-X*.238,FVector(.043,.231,.144),Shade(Bag,.68));
            for(double S:{-1.,1.})
                City.Pole(Up(1.423)+Y*S*.124,Up(1.18)+Y*S*.123+X*.13,.026,.023,Ink,4);
        }
        Part(1);
        Tube(1.47,1.568,.081,.064,.111,.088,Skin);
        Tube(1.568,1.68,.111,.088,.1,.096,Skin);
        Tube(1.645,1.717,.117,.094,.113,.104,Cap?Jacket:Hair);
        Tube(1.717,1.765,.113,.104,.006,.006,Cap?Jacket:Hair);
        City.Box(Up(1.621)-X*.075,FVector(.079,.154,.145),Hair);
        if(Cap) City.Box(Up(1.663)+X*.124,FVector(.147,.183,.021),Jacket);
        else if(Wardrobe.FRand()<.37f)
            City.Pole(Up(1.64)-X*.092,Up(1.341)-X*.174,.09,.058,Hair,6);
        for(double S:{-1.,1.})
        {
            City.Box(Up(1.594)+X*.101+Y*(S*.039),Glasses?FVector(.026,.074,.041):FVector(.009,.018,.012),Ink);
            City.Box(Up(1.56)+Y*(S*.088),FVector(.037,.024,.069),Skin);
        }
        City.Box(Up(1.562)+X*.112,FVector(.028,.031,.043),Shade(Skin,.91));

        for(int32 K=0;K<2;++K)
        {
            const double Sign=K?-1.:1.;
            const FVector Leg=Y*(Sign*.096),Arm=Y*(Sign*.216);
            Part(2+5*K);
            City.Pole(Leg+Up(.449),Leg+Up(.924),.081,.101,Trousers,6);
            Part(3+5*K);
            City.Pole(Leg+Up(.047),Leg+Up(.499),.047,.077,Shorts?Skin:Trousers,6);
            Part(4+5*K);
            City.Box(Leg+X*.046+Up(.057),FVector(.253,.123,.108),Ink,EMat::Matte,X,true);
            City.Box(Leg+X*.046+Up(.022),FVector(.264,.127,.036),White);
            Part(5+5*K);
            City.Pole(Arm+Up(1.025),Arm+Up(1.349),.058,.084,Jacket,6);
            Part(6+5*K);
            City.Pole(Arm+Up(.776),Arm+Up(1.083),.043,.058,Skin,5);
            City.Pole(Arm+Up(.685),Arm+Up(.816),.046,.049,Skin,5);
        }
        Part(12);
    }

    void Route(FVector A,FVector B,int32 Count,double Speed)
    {
        const double Span=FVector::Dist2D(A,B);
        const FVector F=(B-A).GetSafeNormal2D();
        for(int32 I=0;I<Count;++I)
            Person(A,F,Span,Speed,(I+.27)*2.*(Span+TurnLength)/Count);
    }

    void Finish()
    {
        int32 N=Section.ProcVertexBuffer.Num();
        Batch.Rest.Reserve(N);
        Batch.Positions.SetNumUninitialized(N);
        Batch.Normals.SetNumUninitialized(N);
        for(const auto& V:Section.ProcVertexBuffer)
            Batch.Rest.Add({FVector3f(V.Position*.01),FVector3f(V.Normal)});
    }
};
}

void FCity::Crowds()
{
    if(!Owner) return;
    const auto Group=[&](FVector Center,int32 Seed,auto Draw)
    {
        Detail=17;
        PropKey=D.Footways.AddDefaulted();
        FStreetLife People(*this,Seed);
        People.Batch.Center=Center;
        Draw(People);
        People.Finish();
        Detail=0;
    };
    for(int32 I=0;I<2;++I)
    {
        const double Y=I?-341.:-459.,S=I?-1.:1.;
        Group(FVector(59.,Y,8.),8246+I,[&](FStreetLife& People)
        {
            const FVector Street(59.,Y+S*33.6,4.135),West(25.4,Y,4.135);
            const FVector Terrace(59.,Y+S*30.78,13.005);
            People.Route(Street-FVector::ForwardVector*24.,Street+FVector::ForwardVector*24.,5,1.31);
            People.Route(West-FVector::RightVector*24.,West+FVector::RightVector*24.,4,1.14);
            People.Route(Terrace-FVector::ForwardVector*23.,Terrace+FVector::ForwardVector*23.,5,1.24);
            for(double K:{-1.,1.})
            {
                const FVector Stall=Street+FVector(13.6*K,2.01*S,0.);
                People.Person(Stall,FVector::RightVector*S,0.,0.,0.);
                People.Person(Stall+FVector(1.11*K,0.,0.),FVector::RightVector*S,0.,0.,0.);
            }
        });
    }
    Group(FCarMeet::Exit(),6171,[&](FStreetLife& People)
    {
        for(int32 I=0;I<FCarMeet::Count;++I)
        {
            const FVector Out=I<5?FVector::ForwardVector:-FVector::ForwardVector;
            People.Person(FCarMeet::Slot(I)-Out*17.3+Up(.26),Out,0.,0.,0.);
        }
        for(double X:{117.16,202.84})
            People.Route(FVector(X,-1200.,4.055),FVector(X,-1145.,4.055),6,1.29);
        People.Person(FVector(160.,-1213.52,5.435),FVector::RightVector,0.,0.,0.);
    });
    Group(FVector(6240.,-206.,79.166),37126,[&](FStreetLife& People)
    {
        for(double Dsign:{-1.,1.})
        {
            const double X=6240.+Dsign*11.16;
            People.Route(FVector(X,-220.,79.166),FVector(X,-192.,79.166),4,.88);
            People.Person(FVector(6240.+Dsign*8.84,-207.47,79.166),FVector::RightVector,0.,0.,0.);
            People.Person(FVector(6240.+Dsign*21.42,-204.23,79.166),FVector::ForwardVector*Dsign,0.,0.,0.);
        }
    });
    Group(FVector(6435.,1065.,32.),43192,[&](FStreetLife& People)
    {
        People.Route(FVector(6327.,1065.1,32.),FVector(6543.,1065.1,32.),9,1.41);
        for(double X:{6337.5,6376.5,6428.5,6480.5,6520.})
        {
            People.Person(FVector(X-3.8,1057.1,32.),FVector::RightVector,0.,0.,0.);
            People.Person(FVector(X-2.9,1058.3,32.),-FVector::RightVector,0.,0.,0.);
        }
    });
    Group(FVector(6420.,1140.,32.),51983,[&](FStreetLife& People)
    {
        for(double D:{-1.,1.})
        {
            const FVector O(6420.,1140.+D*25.3,32.);
            People.Route(O-FVector::ForwardVector*40.,O+FVector::ForwardVector*40.,6,1.17);
            for(int32 K=-2;K<2;++K)
                People.Person(O+FVector(K*10.+5.,D*-9.3,0.),FVector::ForwardVector,0.,0.,0.);
        }
    });
    Group(FVector(-101.,1341.,181.132),46685,[&](FStreetLife& People)
    {
        People.Route(FVector(-141.,1339.65,181.132),FVector(-54.,1339.65,181.132),7,1.18);
        People.Person(FVector(-91.,1343.89,181.132),FVector::RightVector,0.,0.,0.);
        People.Person(FVector(-119.12,1345.03,181.132),FVector::ForwardVector,0.,0.,0.);
        People.Person(FVector(-118.07,1344.52,181.132),-FVector::ForwardVector,0.,0.,0.);
    });
    Group(FVector(-59.,-423.,4.135),7411,[&](FStreetLife& People)
    {
        const FVector N=-FVector::RightVector;
        for(double Side:{-1.,1.})
        {
            for(int32 K=0;K<4;++K)
                People.Person(FVector(-59.+Side*(5.94+(K%2?.47:-.11)),-424.64+K*1.52,4.135),
                              N,0.,0.,0.);
            People.Person(FVector(-59.+Side*15.27,-425.66,4.135),N,0.,0.,0.);
            People.Person(FVector(-59.+Side*16.37,-425.31,4.135),N,0.,0.,0.);
        }
        People.Route(FVector(-82.,-418.04,4.135),FVector(-36.,-418.04,4.135),6,1.29);
    });
}
}

namespace OD
{
using namespace Aurora;

void FIslandData::AnimateCrowds(float Time,FVector ViewPos)
{
    for(FFootway& Batch:Footways)
    {
        auto* Mesh=Batch.Mesh.Get();
        if(!Mesh) continue;
        const double RangeSq=FVector::DistSquared(Batch.Center,ViewPos);
        if(RangeSq>216.*216.)
        {
            if(Batch.Visible) Mesh->SetVisibility(false);
            Batch.Visible=false;
            continue;
        }
        const float Interval=RangeSq<59.*59.?.028f:RangeSq<117.*117.?.049f:.096f;
        if(Batch.Visible&&FMath::Abs(Time-Batch.Last)<Interval) continue;
        Batch.Last=Time;
        if(!Batch.Visible) Mesh->SetVisibility(true);
        Batch.Visible=true;
        for(FPavementActor& Person:Batch.Actors)
        {
            FVector F;
            Walk(Person,Time,Person.Position,F);
            const FVector Offset=(Person.Position-Batch.Center)*100.;
            const FQuat Facing(FVector::UpVector,FMath::Atan2(F.Y,F.X));
            const double Scale=Person.Scale*100.;
            const bool Moving=Person.Speed>.01;
            const double Clock=Time*Person.Speed/(1.27*Person.Scale)+Person.Phase;
            const double Cycle=Clock-FMath::FloorToDouble(Clock);
            const double Stride=Moving?FMath::Cos(Cycle*2.*PI):0.;
            const double Breath=FMath::Sin(Person.Phase+1.87*Time);
            const FVector Sway(.011*Breath,.024*Stride,.017-.036*Stride*Stride+.006*Breath);
            const auto Part=[&](int32 Slot,FVector Pivot,FVector Current,FQuat Joint)
            {
                const FQuat Q=Facing*Joint;
                const FVector Base=Offset+(Facing.RotateVector(Current)-Q.RotateVector(Pivot))*Scale;
                for(int32 K=Person.First[Slot];K<Person.First[Slot+1];++K)
                {
                    const auto& Rest=Batch.Rest[K];
                    Batch.Positions[K]=Base+Q.RotateVector(FVector(Rest.P))*Scale;
                    Batch.Normals[K]=Q.RotateVector(FVector(Rest.N));
                }
            };
            const FQuat Chest(FVector::UpVector,.106*Stride+.031*Breath);
            const FQuat Gaze(FVector::UpVector,.37*FMath::Sin(Time*.75+Person.Phase)+.09*Stride);
            Part(0,Up(.91),Up(.91)+Sway,Chest);
            Part(1,Up(1.48),Up(1.48)+Sway,Gaze);
            for(int32 K=0;K<2;++K)
            {
                const double Sign=K?-1.:1.;
                const FVector RightAxis=FVector::RightVector;
                const FVector Leg=RightAxis*(Sign*.096),Arm=RightAxis*(Sign*.216);
                const int32 First=2+K*5;
                // Keep the support foot planted while the opposite foot clears
                // the kerb. Solve a two-link leg against those ankle targets.
                const double Phase=FMath::Fmod(Cycle*2.+K,2.);
                const double T=Phase<1.?Phase:Phase-1.;
                const double Swing=Moving&&Phase>1.?FMath::Sin(T*PI):0.;
                const double Reach=Moving?.3175*(Phase<1.?1.-2.*T:2.*Ramp(0.,1.,T)-1.):.054*Sign;
                const FVector Hip=Leg+Up(.906)+Sway;
                const FVector Shoe=Leg+FVector(Reach,0.,.072+.134*Swing);
                const FVector Axis=Shoe-Hip;
                const double Bend=FMath::Sqrt(FMath::Max(.0001,.454*.454-.25*Axis.SizeSquared()));
                const FVector Knee=(Hip+Shoe)*.5+FVector(-Axis.Z,0.,Axis.X).GetSafeNormal()*Bend;
                const auto Rotation=[&](FVector V){return FQuat(RightAxis,-FMath::Atan2(V.X,-V.Z));};
                Part(First,Leg+Up(.906),Hip,Rotation(Knee-Hip));
                Part(First+1,Leg+Up(.484),Knee,Rotation(Shoe-Knee));
                Part(First+2,Leg+Up(.072),Shoe,FQuat(RightAxis,.29*Swing*FMath::Cos(T*PI)));
                const FVector Shoulder=Chest.RotateVector(Arm)+Up(1.329)+Sway;
                const double HandPhase=.43*Sign*Stride+.043*Breath;
                const FQuat Sleeve(RightAxis,HandPhase+.11);
                const FVector Elbow=Shoulder+Sleeve.RotateVector(-Up(.263));
                const double RestPose=Moving?.22:(.61+.56*FMath::Sin(Time*1.23+Person.Phase+K));
                Part(First+3,Arm+Up(1.329),Shoulder,Sleeve);
                Part(First+4,Arm+Up(1.066),Elbow,FQuat(RightAxis,HandPhase-RestPose));
            }
        }
        Mesh->UpdateMeshSection(0,Batch.Positions,Batch.Normals,{},{},{});
    }
}

bool FIslandData::CrowdContact(FVector& Pos,FVector& Vel,double Radius,double HeightLimit) const
{
    bool Hit=false;
    for(const FFootway& Batch:Footways)
    {
        if(!Batch.Visible||FVector::DistSquared2D(Pos,Batch.Center)>76.*76.) continue;
        for(const FPavementActor& Person:Batch.Actors)
        {
            if(Pos.Z>Person.Position.Z+1.71*Person.Scale||Pos.Z+HeightLimit<Person.Position.Z) continue;
            const double Reach=Radius+.253*Person.Scale;
            const double Sq=FVector::DistSquared2D(Pos,Person.Position);
            if(Sq>=Reach*Reach) continue;
            const FVector N=Sq>1.e-8?(Pos-Person.Position).GetSafeNormal2D():Right(Person.Front);
            Pos+=N*(Reach-FMath::Sqrt(Sq)+.001);
            Vel-=N*FMath::Min(0.,Vel|N);
            Hit=true;
        }
    }
    return Hit;
}
}
