#include "VehicleRain.h"

namespace OD::Coachwork {
namespace Wiper {
constexpr double Foot=.032, Rest=.077, End=1.693;
static double Pivot(int I){return I?.534:.192;}
}

void FRainFilm::Build(FMesh& M,const FWindscreen& Shape,P View,double PanelX,double Intensity)
{
    Pane=Shape;
    Wetness=Sat(Intensity);
    Eye=View;
    DashX=PanelX+.047;
    Length[0]=FMath::Min(.681*Pane.Width,.891*Pane.Height);
    Length[1]=FMath::Min(.404*Pane.Width,.841*Pane.Height);
    const FFinish Link(57,63,74,EMat::Rubber),Edge(111,124,137,EMat::Rubber);
    // Local Y runs outwards along the arm. Blade and strut have different
    // stand-off distances, with the narrow blade following the glass curvature.
    for (int Side=0;Side<2;Side++)
    {
        const double Reach=Length[Side];
        const double Width=FMath::Clamp(Reach*.014,.007,.012);
        M.Rod(Link,O,X*.034,Width*1.49,8);
        M.Bar(Link,X*.028,P(.024,.554*Reach,.019),Width*1.639,Width*.91);
        M.Bar(Edge,P(.027,.062*Reach,.005),P(.025,.544*Reach,.023),Width*.641,Width*.333);
        M.Block(Charcoal,P(.016,.555*Reach,.008),P(.026,.041,.034));
        M.Surface(Rubber,10,1,[&](double U,double V){
            return P(.005,(.131+.869*U)*Reach,(V-.5)*Width*1.437);
        },[](double,double){return -X;});
        for (double Sign:{-1.,1.})
            M.Bar(Link,P(.014,.555*Reach,0),P(.006,(.555+.296*Sign)*Reach,0),Width,Width*.795);
    }
    auto& ArmSection=M.Sections.FindChecked(EMat::Rubber);
    for (const auto& V:ArmSection.ProcVertexBuffer)
    {
        ArmPoint.Add(V.Position*.01);
        ArmNormal.Add(V.Normal);
    }
    Arms.SetNumUninitialized(ArmPoint.Num());
    Normals.SetNumUninitialized(ArmPoint.Num());
    Sweep();
    for (int I=0;I<Arms.Num();I++)
    {
        auto& V=ArmSection.ProcVertexBuffer[I];
        V.Position=Arms[I]; V.Normal=Normals[I];
        V.Tangent.TangentX=((FMath::Abs(V.Normal.Z)>.98?Y:Z)^V.Normal).GetSafeNormal();
        ArmSection.SectionLocalBox+=V.Position;
    }

    const int Count=FMath::Clamp(int(258.*Pane.Width*Pane.Height),215,416);
    Drops.SetNum(Count);
    for (int I=0;I<Rings;I++)
    {
        const double Theta=Tau*I/Rings;
        Ellipse[I]=P(0.,FMath::Cos(Theta),FMath::Sin(Theta));
    }
    for (auto& D:Drops)
    {
        Spawn(D,0.);
        D.Age=D.Life*Random.FRand()*.791;
    }
    Water.SetNumUninitialized(Count*(Rings+1));
    Picture();
    auto& Film=M.Sections.FindOrAdd(EMat::Laminate);
    Film.ProcVertexBuffer.Reserve(Water.Num());
    Film.ProcIndexBuffer.Reserve(Count*Rings*3);
    // A dark meniscus with a narrow bright catchlight reads in daylight as
    // well as under street lamps. No full-screen tint is added.
    for (int I=0;I<Water.Num();I+=Rings+1)
    {
        FMesh::Point(Film,Water[I]*.01,-Pane.Normal,FColor(102,142,175,24));
        for (int K=0;K<Rings;K++)
        {
            const P Q=Ellipse[K];
            const P Normal=(-Pane.Normal+(Y*Q.Y+Pane.Up*Q.Z)*.476).GetSafeNormal();
            const FColor Tint=K==3?FColor(249,254,255,177):Q.Z>.25?FColor(145,185,204,94):
                Q.Z<-.25?FColor(6,16,23,105):FColor(32,57,79,62);
            FMesh::Point(Film,Water[I+1+K]*.01,Normal,Tint);
        }
        for (int K=0;K<Rings;K++)
            FMesh::Indices(Film,I,I+1+K,I+1+(K+1)%Rings,-Pane.Normal);
    }
}

P FRainFilm::OutsideDash(P Position) const
{
    // On low, steeply raked screens the top of the instrument binnacle can
    // extend into the pane. Keep the swipe behind the gauges on the same ray.
    const P Ray=Position-Eye;
    if (Ray.X<.074||Position.X>=DashX||Ray.Z>.166*Ray.X) return Position;
    const double Weight=Ease((.166-Ray.Z/Ray.X)*4.3);
    return Position+Ray*((DashX-Position.X)*Weight/Ray.X);
}

void FRainFilm::Sweep()
{
    const double Sine=FMath::Sin(Angle),Cosine=FMath::Cos(Angle);
    const P Along=Y*Cosine+Pane.Up*Sine,Across=Pane.Up*Cosine-Y*Sine;
    for (int I=0;I<Arms.Num();I++)
    {
        const int Side=I<Arms.Num()/2?0:1;
        const P V=ArmPoint[I],N=ArmNormal[I];
        const double U=Wiper::Foot+(V.Y*Sine+V.Z*Cosine)/Pane.Height;
        const double AcrossPane=Wiper::Pivot(Side)+(V.Y*Cosine-V.Z*Sine)/Pane.Width;
        Arms[I]=OutsideDash(Pane.Sample(U,AcrossPane)+Pane.Normal*V.X)*100.;
        Normals[I]=Pane.Normal*N.X+Along*N.Y+Across*N.Z;
    }
}

void FRainFilm::Spawn(FDrop& D,double Wait)
{
    D.V=.039+Random.FRand()*.922;
    D.U=.051+Random.FRand()*.891;
    D.Size=.00091+.00331*FMath::Square(Random.FRand());
    D.Age=-Wait;
    D.Life=.66+2.73*Random.FRand();
    D.Slip=.079+FMath::Square(D.Size/.00422);
}

void FRainFilm::Stream(const FState& S,double Dt,double Intensity)
{
    const P Local=S.Rot.UnrotateVector(S.Vel);
    const P Down=S.Rot.UnrotateVector(-Z);
    const double Air=Sat(Local.X/68.);
    Wetness=FMath::Clamp(Sat(Intensity),Wetness-Dt*.58,Wetness+Dt*1.194);
    const double Prior=Angle;
    // The motor always finishes its current stroke. Light drizzle lengthens
    // the rest between swipes. A downpour interrupts that rest immediately.
    const double Pause=(.021+4.3*FMath::Pow(1.-Wetness,4.))/(1.+Air*.493);
    Dwell=FMath::Min(Pause,Dwell-Dt);
    if (Phase>0.||(Dwell<=0.&&Wetness>.012))
    {
        Phase+=Dt*(.564+.484*Wetness*Wetness+Air*.193);
        if (Phase>=1.)
        {
            Phase=0.;
            Dwell=Pause;
        }
    }
    Angle=Lerp(Wiper::Rest,Wiper::End,.5-.5*FMath::Cos(Tau*Phase));
    const double Low=FMath::Min(Angle,Prior)-.008,High=FMath::Max(Angle,Prior)+.008;
    const double Flow=(Down|Pane.Up)*.079+Air*Air*.427;
    const double Drift=FMath::Clamp(Down.Y*.088-S.Lateral*.0041-Local.Y*.0059,-.213,.213);
    const double Recovery=.491+2.152*(1.-Wetness);
    for (auto& D:Drops)
    {
        D.Age+=Dt;
        if (D.Age<0.) continue;
        D.U+=D.Slip*Flow*Dt/Pane.Height;
        D.V+=D.Slip*(Drift+Air*(D.V-.5)*.169)*Dt/Pane.Width;
        bool Gone=D.Age>D.Life||D.U<.043||D.U>.952||D.V<.034||D.V>.966;
        for (int Side=0;Side<2&&!Gone;Side++)
        {
            const double Right=(D.V-Wiper::Pivot(Side))*Pane.Width;
            const double Up=(D.U-Wiper::Foot)*Pane.Height;
            const double Radial=Right*Right+Up*Up;
            if (Radial<FMath::Square(Length[Side]*.117)||Radial>FMath::Square(Length[Side]+.006)) continue;
            const double Theta=FMath::Atan2(Up,Right);
            Gone=Theta>=Low&&Theta<=High;
        }
        if (Gone) Spawn(D,.038+Random.FRand()*Recovery);
    }
}

void FRainFilm::Picture()
{
    int I=0;
    const double Density=1.093*FMath::Sqrt(Wetness);
    double Rank=.5;
    for (const auto& D:Drops)
    {
        // Each drop fades at a different threshold during weather changes.
        Rank=FMath::Frac(Rank+.61803398875);
        const double Visibility=Ease((Density-Rank)*11.);
        const P Surface=Pane.Sample(D.U,D.V);
        const P Center=OutsideDash(Surface)*100.;
        const double Projection=(Center.X-Eye.X*100.)/FMath::Max(.074,Surface.X-Eye.X);
        const double Size=D.Size*Visibility*Projection*Ease(D.Age*14.)*Ease((D.Life-D.Age)*6.);
        Water[I++]=Center;
        for (const auto& Q:Ellipse)
            Water[I++]=Center+(Y*Q.Y+Pane.Up*(Q.Z*(1.+.454*D.Slip)))*Size;
    }
}

bool FRainFilm::Step(const FState& S,double Dt,double Intensity)
{
    const double Delta=FMath::Clamp(Dt,0.,.117);
    double Time=Delta;
    while (Time>0.)
    {
        const double H=FMath::Min(Time,1./90.);
        Stream(S,H,Intensity);
        Time-=H;
    }
    Sweep();
    Delay-=Delta;
    if (Delay>0.) return false;
    Delay=FMath::Max(0.,Delay+1./30.);
    Picture();
    return true;
}
}
