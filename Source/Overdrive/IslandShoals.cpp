#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::School(FVector Center,int32 Seed)
{
    if(!Owner) return;
    FRandomStream Rand(29103+Seed);
    const int32 LastDetail=Detail;
    Detail=7;
    PropKey=D.Schools.AddDefaulted();
    FSchool& SchoolData=D.Schools[PropKey];
    SchoolData.Center=Center;
    SchoolData.Phase=Rand.FRandRange(0.f,2.f*PI);
    SchoolData.Speed=Rand.FRandRange(.12f,.23f);
    auto& S=Section(FVector::ZeroVector,EMat::Matte);
    const FColor Silver=RGB(0xDBEEF1);
    const FColor Body[]={RGB(0x27CED2),RGB(0xFF981A),RGB(0xFF657D),RGB(0x4BA6FC)};
    const FColor Accent[]={RGB(0x15457F),RGB(0xE73617),RGB(0x602789),RGB(0x212B76)};
    const int32 Kind=Seed%4;
    for(int32 I=0;I<14;++I)
    {
        const FVector Origin=FVector(10.5-I*1.5,(I%2?2.1:-2.1)+Rand.FRandRange(-3.f,3.f),Rand.FRandRange(-2.8f,2.8f));
        const double Length=Rand.FRandRange(1.35f,2.85f);
        const int32 First=S.ProcVertexBuffer.Num();
        const auto Point=[&](double X,double Y,double Z)
        {
            return Origin+FVector(X,Y,Z)*Length;
        };
        const FVector Nose=Point(.45,0.,-.012),Tail=Point(-.31,0.,.02);
        const FVector A[]={Point(.14,0.,.19),Point(.14,-.117,0.),Point(.14,0.,-.18),Point(.14,.117,0.)};
        const FVector B[]={Point(-.11,0.,.135),Point(-.11,-.08,0.),Point(-.11,0.,-.132),Point(-.11,.08,0.)};
        const FColor Skin=Mix(Body[Kind],Silver,Rand.FRandRange(.02f,.26f));
        for(int32 J=0;J<4;++J)
        {
            const int32 K=(J+1)%4;
            const bool Top=J==0 || J==3;
            Tri(Nose,A[J],A[K],Top?Skin:Silver);
            Quad(A[J],B[J],B[K],A[K],Top?Shade(Skin,.86):Mix(Skin,Silver,.45));
            Tri(B[J],Tail,B[K],Top?Accent[Kind]:Skin);
        }
        Tri(A[0],Point(-.04,0.,.295),B[0],Accent[Kind]);
        for(double Side:{-1.,1.})
        {
            Tri(Tail,Point(-.59,0.,Side*.22),Point(-.42,0.,.01),Skin);
            Tri(Point(.11,Side*.103,-.04),Point(-.07,Side*.22,-.12),Point(-.01,Side*.082,-.01),Accent[Kind]);
            Tri(Point(.265,Side*.076,.015),Point(.215,Side*.115,.018),Point(.235,Side*.091,.075),RGB(0x111F2A));
        }
        SchoolData.Fish.Add({Origin*100.,Length*100.,Rand.FRandRange(0.f,2.f*PI),First,S.ProcVertexBuffer.Num()});
    }
    const int32 Count=S.ProcVertexBuffer.Num();
    SchoolData.Rest.Reserve(Count);
    SchoolData.Positions.SetNumUninitialized(Count);
    SchoolData.Normals.SetNumUninitialized(Count);
    for(const FProcMeshVertex& V:S.ProcVertexBuffer)
        SchoolData.Rest.Add({FVector3f(V.Position),FVector3f(V.Normal)});
    Detail=LastDetail;
}
}

namespace OD
{
using namespace Aurora;

// The broad turn follows a tangent to the orbit. Each fish has a separate
// wave travelling down its spine, with the strongest response in the tail.
void FIslandData::Swim(float Time,FVector ViewPos)
{
    if(!bViewingFish && ViewPos.Z>-.2) return;
    bViewingFish=ViewPos.Z<-.2;
    for(auto& Group:Schools)
    {
        auto* Mesh=Group.Mesh.Get();
        if(!Mesh) continue;
        const bool Visible=bViewingFish && FVector::DistSquared(ViewPos,Group.Center)<210.*210.;
        if(!Visible)
        {
            if(Group.bVisible) Mesh->SetVisibility(false);
            Group.bVisible=false;
            continue;
        }
        const double Angle=Time*Group.Speed+Group.Phase;
        const FVector Center=Group.Center+Az(Angle)*16.+Up(1.6*FMath::Sin(1.45*Angle));
        Mesh->SetWorldLocationAndRotation(Center*100.,FQuat(FVector::UpVector,Angle+.5*PI));
        if(Group.bVisible && FMath::Abs(Time-Group.LastSwim)<.033f) continue;
        Group.LastSwim=Time;
        if(!Group.bVisible) Mesh->SetVisibility(true);
        Group.bVisible=true;
        for(const auto& Fish:Group.Fish)
        {
            const double Phase=Time*(7.+Fish.Length*.009)+Fish.Phase;
            const FVector Bob=Up(34.*FMath::Sin(.24*Phase));
            const double Yaw=.072*FMath::Sin(Phase);
            for(int32 I=Fish.First;I<Fish.Last;++I)
            {
                const FPropVertex& Rest=Group.Rest[I];
                const FVector Local=FVector(Rest.P)-Fish.Pivot;
                const double Weight=FMath::Clamp(-1.8*Local.X/Fish.Length,0.,1.);
                const FQuat Rot(FVector::UpVector,Yaw+.51*Weight*Weight*FMath::Sin(Phase-.86*Weight));
                Group.Positions[I]=Fish.Pivot+Rot.RotateVector(Local)+Bob;
                Group.Normals[I]=Rot.RotateVector(FVector(Rest.N));
            }
        }
        Mesh->UpdateMeshSection(0,Group.Positions,Group.Normals,{},{},{});
    }
}
}
