#include "VehicleTornPanel.h"

namespace OD::Coachwork::Damage {
FTransform FTornStrip::Pose(double Ride) const
{
    const FQuat Fall(Out,-Sign*Roll);
    const FQuat Swing(Z,-Sign*Twist);
    return FTransform(Swing*Fall,(Pivot+Z*Ride)*100.);
}

void FTornStrip::Advance(const FState& S,double Dt)
{
    if (Seed==0||Dt<=0.) return;
    const P Down=S.Rot.UnrotateVector(-Z);
    const P Velocity=S.Rot.UnrotateVector(S.Vel);
    const P Acceleration(S.Accel,S.Lateral,0.);
    const double Wind=Sat(Velocity.SizeSquared()/3600.);
    const double Air=Wind*FMath::Clamp(-(Velocity|Out)/50.,-.7,1.);
    const double Bump=FMath::Clamp(-(Acceleration|Out)*.009,-.316,.316);
    double Remaining=FMath::Min(Dt,.117);
    while (Remaining>0.)
    {
        const double H=FMath::Min(Remaining,1./100.);
        Time+=H;
        const double Flutter=.069*Wind*FMath::Sin((24.+Seed%7)*Time);
        const double Hang=.157-Severity*Down.Z*.613+Air*.117+Flutter;
        const double Swing=.081+Severity*.177+(Down|Out)*.219+Air*.194+Bump;
        Speed+=((FMath::Clamp(Hang,-.231,Limit)-Roll)*102.-Speed*6.7)*H;
        Roll+=Speed*H;
        if (Roll>Limit) {Roll=Limit; Speed*=-.21;}
        TwistSpeed+=((FMath::Clamp(Swing,.023,.637)-Twist)*141.-TwistSpeed*8.1)*H;
        Twist+=TwistSpeed*H;
        if (Twist<.013) {Twist=.013; TwistSpeed*=-.28;}
        Remaining-=H;
    }
}

bool FStripSearch::Begin(const FShape& Shape,bool Front)
{
    const FDent* Best=nullptr;
    for (const FDent& Hit:Shape.Hits)
    {
        if ((Hit.At.X>=0.)!=Front||Hit.Out.Z>.21||Hit.Energy<.018) continue;
        if (!Best||Hit.Energy>Best->Energy) Best=&Hit;
    }
    if (!Best) return false;
    Unit=Shape.Unit;
    Out=Best->Out;
    const int Axis=FMath::Abs(Out.X)>FMath::Abs(Out.Y)?1:0;
    Sign=Best->At[Axis]*Best->Across[Axis]<0.?-1.:1.;
    Along=Best->Across*Sign;
    Severity=Sat((Best->Energy-.083)*2.394);
    Torn=Best->Energy>=.127;
    Seed=Best->Seed;
    Step=.051*Unit;
    Start=Best->At-Along*(Step*16.);
    Start.Z=FMath::Clamp(Start.Z,.247*Shape.Size.Z,.47*Shape.Size.Z)-Step*5.;
    return true;
}

P FStripSearch::Position(int I,int J) const
{
    return Start+Along*(Step*I)+Z*(Step*J)+Out*Grid[I][J].Depth;
}

void FStripSearch::Collect(const FSheet& Sheet,const FProcMeshSection& Mesh,const FSurface& Surface,P Origin)
{
    if (!Seed||!Sheet.Paint||Sheet.Lamp) return;
    const auto& Indices=Mesh.ProcIndexBuffer;
    const P Offset=Origin-Start;
    auto Project=[&](int Id)
    {
        const P Q=Surface.Positions[Id]*.01+Offset;
        return P((Q|Along)/Step,Q.Z/Step,Q|Out);
    };
    for (int K=0;K+2<Indices.Num();K+=3)
    {
        const int I0=Indices[K],I1=Indices[K+1],I2=Indices[K+2];
        const P A=Project(I0),B=Project(I1),C=Project(I2);
        if (FMath::Max3(A.Z,B.Z,C.Z)<-.694*Unit||FMath::Min3(A.Z,B.Z,C.Z)>.228*Unit) continue;
        const int X0=FMath::Max(0,FMath::CeilToInt(FMath::Min3(A.X,B.X,C.X)));
        const int X1=FMath::Min(Across-1,FMath::FloorToInt(FMath::Max3(A.X,B.X,C.X)));
        if (X1<X0) continue;
        const int Y0=FMath::Max(0,FMath::CeilToInt(FMath::Min3(A.Y,B.Y,C.Y)));
        const int Y1=FMath::Min(Up-1,FMath::FloorToInt(FMath::Max3(A.Y,B.Y,C.Y)));
        if (Y1<Y0) continue;
        const P AB=B-A,AC=C-A;
        const double Area=AB.X*AC.Y-AB.Y*AC.X;
        if (FMath::Abs(Area)<.00001) continue;
        if (((Surface.Normals[I0]+Surface.Normals[I1]+Surface.Normals[I2])|Out)<.361) continue;
        for (int I=X0;I<=X1;I++) for (int J=Y0;J<=Y1;J++)
        {
            const double U=((I-A.X)*AC.Y-(J-A.Y)*AC.X)/Area;
            const double V=((J-A.Y)*AB.X-(I-A.X)*AB.Y)/Area;
            if (U<-.001||V<-.001||U+V>1.001) continue;
            const double Depth=A.Z+AB.Z*U+AC.Z*V;
            FCell& Cell=Grid[I][J];
            if (Depth<=Cell.Depth||Depth<-.694*Unit||Depth>.228*Unit) continue;
            Cell.Depth=Depth;
            Cell.Paint=Sheet.Baseline[I0].Tone;
        }
    }
}

bool FStripSearch::Build(FMesh& Loose,FMesh& Backing,FTornStrip& Strip) const
{
    if (!Seed) return false;
    // Track both layers of a scrape across the crushed panel. Terminate at
    // seams/depth discontinuities rather than bridging an open wheel arch.
    const FFinish Primer(38,39,44,EMat::Glass),Steel(181,186,188,EMat::Glass);
    for (int J=2;J<Up-1;J++)
    {
        const int Begin=3+(J*7+Seed%4)%8;
        const int End=Across-1-(J*3+Seed%3)%5;
        auto Streak=[&](int I)
        {
            const double Rise=.003*FMath::Sin(Seed+I*1.74+J)+(.0016+.0004*J)*(I-12);
            return Position(I,J)+Unit*(Out*.008+Z*Rise);
        };
        auto SizeAt=[&](int I)
        {
            return Unit*(.005+.005*Severity)*(.86+.34*FMath::Sin(3.*I+J))*
                FMath::Min(1.,.14+.48*FMath::Min(I-Begin,End-I));
        };
        for (int I=Begin;I<End;I++)
        {
            const double Depth=Grid[I][J].Depth;
            if (Depth< -10.||FMath::Abs(Depth-Grid[I+1][J].Depth)>Step*1.35) continue;
            const P A=Streak(I),B=Streak(I+1),U=Z*SizeAt(I),V=Z*SizeAt(I+1);
            Backing.Quad(Primer,A-U,B-V,B+V,A+U,Out);
            const P Lift=Out*(.002*Unit);
            if ((J+I+Seed)%7) Backing.Quad(Steel,A+Lift,B+Lift,B+Lift+V*.83,A+Lift+U*.83,Out);
        }
    }
    if (!Torn) return false;
    int First=0,Last=-1,Row=0;
    double Best=0.;
    const int WidthLimit=7+FMath::RoundToInt(Severity*7.);
    for (int J=1;J<Up-1;J++)
    {
        int Count=0;
        for (int I=0;I<Across;I++)
        {
            const double Depth=Grid[I][J].Depth;
            const bool Clear=Depth> -10.&&FMath::Abs(Grid[I][J-1].Depth-Depth)<Step*1.51&&
                FMath::Abs(Grid[I][J+1].Depth-Depth)<Step*1.51;
            if (!Clear) {Count=0;continue;}
            if (Count&&FMath::Abs(Depth-Grid[I-1][J].Depth)>Step*1.73) Count=0;
            Count=FMath::Min(WidthLimit,Count+1);
            if (Count<5||I<8) continue;
            const int StartI=I-Count+1;
            const P Root=Position(StartI,J);
            if (Root.Z<.134*Unit||Root.Z<.11) continue;
            const double Score=Count-.35*FMath::Abs(I-16)-.14*FMath::Abs(J-4)+.51*Depth/Unit;
            if (Score<=Best) continue;
            First=StartI; Last=I; Row=J; Best=Score;
        }
    }
    if (Last<=First) return false;
    const P Pivot=Position(First,Row);
    const double Length=(Last-First)*Step;
    if (Strip.Seed!=Seed)
    {
        Strip={};
        Strip.Speed=2.49+Severity*2.7;
        Strip.TwistSpeed=1.49+Severity*1.3;
        Strip.Twist=.063;
    }
    Strip.Seed=Seed;
    Strip.Pivot=Pivot;
    Strip.Out=Out;
    Strip.Sign=Sign;
    Strip.Severity=Severity;
    // Include both the curled tail and the bottom lip in the sag envelope.
    Strip.Limit=FMath::Asin(Sat((Pivot.Z-.133*Unit)/(Length+.061*Unit)))*.94;
    Strip.Roll=FMath::Min(Strip.Roll,Strip.Limit);
    const FFinish Liner(23,25,29,EMat::Glass),Edge(136,141,144,EMat::Gloss),Raw(61,69,79,EMat::Gloss);
    auto Mount=[&](int I,int J){return Position(I,Row+J)+Out*.007;};
    auto Skin=[&](int I,int J)
    {
        const double T=double(I-First)/(Last-First);
        const double Curl=FMath::Sin(Seed+I*1.691+J*.614)*.008;
        const double Fray=I==Last&&J==0?.048:0.;
        return Mount(I,J)-Pivot+Unit*(Out*(T*T*(.074+J*.021)+Curl*T)+Along*Fray+
            Z*(T*Curl*1.27-.034*T*T));
    };
    for (int I=First;I<Last;I++)
    {
        for (int J=-1;J<1;J++)
        {
            FFinish Surface=Carbon;
            Surface.Color=Grid[I][J+Row].Paint;
            const P A=Skin(I,J),B=Skin(I+1,J),C=Skin(I+1,J+1),D=Skin(I,J+1);
            const P Depth=Out*.009*Unit;
            Loose.Quad(Surface,A,B,C,D,Out);
            Loose.Quad(Raw,A-Depth,B-Depth,C-Depth,D-Depth,-Out);
            Backing.Quad(Liner,Mount(I,J),Mount(I+1,J),Mount(I+1,J+1),Mount(I,J+1),Out);
            if (I==Last-1) Loose.Bar(Edge,B-Depth*.5,C-Depth*.5,.017*Unit,.014*Unit);
        }
        const P Top=Skin(I,1),Next=Skin(I+1,1);
        Loose.Bar(I>Last-4?Edge:Raw,Top,Next,.014*Unit,.013*Unit);
        Loose.Bar(Raw,Skin(I,-1),Skin(I+1,-1),.017*Unit,.021*Unit);
        if ((I-First)%4==1)
        {
            const P Tab=Mount(I,0);
            Backing.Rod(Liner,Tab,Tab+Out*.014*Unit,.018*Unit,6);
        }
    }
    Loose.Rod(Raw,-Out*.029*Unit,Out*.017*Unit,.027*Unit,7);
    Loose.Rod(Edge,Out*.016*Unit,Out*.024*Unit,.012*Unit,6);
    return true;
}
}
