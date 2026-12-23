#include "IslandPrivate.h"
#include "IslandSurvey.h"
#include "IslandLumen.h"
#include "IslandWhitepine.h"
#include "IslandQuarry.h"
#include "IslandVale.h"
#include "IslandTandem.h"
#include "IslandPads.h"
#include "IslandStarlingPrivate.h"
#include "IslandBelvederePrivate.h"
#if !UE_BUILD_SHIPPING
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace OD::Aurora
{
void AuditRoads(FIsland& World)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("ODCheckRoads"))) return;
    Skyport::Audit(World);
    Starling::Audit(World);
    Belvedere::Audit(World);
    Belvedere::EstateAudit(World);
    int32 Total=0,Blocked=0,Unsupported=0,Buried=0,Steep=0;
    int32 WorstRoad=-1,WorstIndex=0;
    double MaxSlope=0.;
    const auto Sample=[&](const TArray<FVector>& Points,int32 ID,double Offset)
    {
        int32 Problems=0;
        for(int32 I=1;I<Points.Num();++I)
        {
            const FVector A=Points[I-1],B=Points[I],Side=Right(B-A).GetSafeNormal();
            // A road can be fully supported yet impossible to drive when
            // adjacent samples disagree about the grade at a nearby merge.
            if(ID>=0)
            {
                const double Rise=FMath::Abs(B.Z-A.Z);
                const double Slope=Rise/FMath::Max(.5,FVector::Dist2D(A,B));
                if(Slope>MaxSlope) { MaxSlope=Slope; WorstRoad=ID; WorstIndex=I; }
                if(Rise>.23&&Slope>.4&&++Steep<=6)
                    UE_LOG(LogTemp,Display,TEXT("OD_ROAD steep id=%d step=%d p=%s q=%s slope=%.3f"),
                           ID,I,*A.ToString(),*B.ToString(),Slope);
            }
            const int32 Steps=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(A,B)/3.));
            for(int32 J=0;J<Steps;++J)
                for(int32 Lane=-1;Lane<=1;++Lane)
                {
                    FVector P=FMath::Lerp(A,B,(J+.5)/Steps)+Side*(Lane*Offset);
                    if(ID>=336&&ID<=557&&Lane) {
                        // Surveyed streets follow the terrain across the entire width of the road.
                        const FVector Centre=P-Side*(Lane*Offset);
                        P.Z+=Survey::Level(P.X,P.Y)-Survey::Level(Centre.X,Centre.Y);
                    }
                    if(ID==58) P.Z-=SpeedwaySlope(P)*Lane*Offset;
                    if(ID==63)
                        P.Z+=FMath::Lerp(HighCrossfall(Points,I-1),HighCrossfall(Points,I),(J+.5)/Steps)*Lane*Offset;
                    if(ID==71)
                        P.Z+=FMath::Lerp(AlpineBank(Points,I-1),AlpineBank(Points,I),(J+.5)/Steps)*Lane*Offset;
                    if(ID>=75&&ID<=78)
                        P.Z+=FMath::Lerp(TidalSlope(Points,I-1,ID),TidalSlope(Points,I,ID),(J+.5)/Steps)*Lane*Offset;
                    if(ID>=Lumen::FirstRoad&&ID<Lumen::FirstRoad+Lumen::RoadCount)
                        P.Z+=FMath::Lerp(Lumen::Bank(Points,I-1,ID-Lumen::FirstRoad),
                            Lumen::Bank(Points,I,ID-Lumen::FirstRoad),(J+.5)/Steps)*Lane*Offset;
                    if(ID>=Whitepine::FirstRoad&&ID<Whitepine::FirstRoad+Whitepine::RoadCount)
                        P.Z+=FMath::Lerp(Whitepine::Bank(Points,I-1,ID-Whitepine::FirstRoad),
                            Whitepine::Bank(Points,I,ID-Whitepine::FirstRoad),(J+.5)/Steps)*Lane*Offset;
                    if(ID>=Basalt::FirstRoad&&ID<Basalt::FirstRoad+Basalt::Count)
                        P.Z+=FMath::Lerp(Basalt::Bank(Points,I-1,ID-Basalt::FirstRoad),
                            Basalt::Bank(Points,I,ID-Basalt::FirstRoad),(J+.5)/Steps)*Lane*Offset;
                    if(ID>=Vale::FirstRoad&&ID<Vale::FirstRoad+Vale::Count)
                        P.Z+=FMath::Lerp(Vale::Camber(Points,I-1,ID-Vale::FirstRoad),
                            Vale::Camber(Points,I,ID-Vale::FirstRoad),(J+.5)/Steps)*Lane*Offset;
                    if(ID==Tandem::First+1||ID==Tandem::First+2)
                        P.Z+=FMath::Lerp(Tandem::Camber(Points,I-1),
                            Tandem::Camber(Points,I),(J+.5)/Steps)*Lane*Offset;
                    if(ID==113||ID==114)
                        P.Z+=FMath::Lerp(CrosswindSlope(Points,I-1,ID==114),
                            CrosswindSlope(Points,I,ID==114),(J+.5)/Steps)*Lane*Offset;
                    if(ID==FStarling::GP)
                        P.Z+=FMath::Lerp(Starling::Bank(Points,I-1),
                            Starling::Bank(Points,I),(J+.5)/Steps)*Lane*Offset;
                    if(ID==FBelvedere::GP)
                        P.Z+=FMath::Lerp(Belvedere::Lap().Across[I-1].Z,
                            Belvedere::Lap().Across[I].Z,(J+.5)/Steps)*Lane*Offset;
                    if(ID==FBelvedere::Access) P.Z+=Belvedere::CrossSlope(P.X)*Lane*Offset;
                    if(ID==127)
                        P.Z+=FMath::Lerp(Belvedere::EstateTilt(I-1),
                            Belvedere::EstateTilt(I),(J+.5)/Steps)*Lane*Offset;
                    if(P.Z<0. && (ID==46||ID==57||ID==87||ID==98)) continue; // submerged slipways
                    ++Total;
                    const double TerrainZ=World.Terrain(P.X,P.Y);
                    const FGround Surface=World.Probe(P+Up(2.1),FVector::DownVector,4.2f);
                    const double Limit=(ID>=49&&ID<=53)||ID==45 ? .31+.19*FMath::Abs(Lane*Offset):.37;
                    const bool Covered=TerrainZ-P.Z>Limit;
                    const bool Gap=!Surface.Hit || FMath::Abs(Surface.Point.Z-P.Z)>Limit;
                    FVector Driver=Surface.Hit?Surface.Point+Up(.09):P;
                    const FVector Initial=Driver;
                    // A stationary probe never launches a breakaway or affects play.
                    FVector Velocity=FVector::ZeroVector;
                    const bool Wall=World.Resolve(Driver,Velocity,1.01f,2.04f)
                        && FVector::DistSquared2D(Driver,Initial)>.012;
                    if(!Wall && !Gap && !Covered) continue;
                    Blocked+=int32(Wall);
                    Unsupported+=int32(Gap&&!Covered);
                    Buried+=int32(Covered);
                    if(++Problems>3) continue;
                    UE_LOG(LogTemp,Display,TEXT("OD_ROAD issue id=%d lane=%d p=%s ground=%.2f terrain=%.2f displacement=%s"),
                        ID,Lane,*P.ToString(),Surface.Hit?Surface.Point.Z:-999.,TerrainZ,*(Driver-Initial).ToString());
                }
        }
        if(Problems) UE_LOG(LogTemp,Display,TEXT("OD_ROAD affected id=%d samples=%d"),ID,Problems);
    };
    // 65 reuses the banked lap and crosses a true air gap. Its two unique
    // pavement runs are sampled separately below, along with the merge.
    for(int32 I=0;I<World.Roads.Num();++I)
        if(I!=65)
            Sample(World.Roads[I],I,FMath::Min(6.5,double(World.RoadWidths[I])*.30));

    // Height-only coverage can miss centimetre-scale grass intrusions.
    // Test the actual tyre material along the full width of both bends.
    int32 Grass=0;
    for(double Sign:{-1.,1.})
        for(int32 I=0;I<=240;++I)
            for(double Lane:{-14.,-7.,0.,7.,14.})
            {
                const FVector D=Az(PI*I/480.);
                const FVector P(Sign*(2320.+D.X*(280.+Lane)),1520.+D.Y*(280.+Lane),5.);
                const FGround G=World.Probe(P,FVector::DownVector,2.f);
                if(!G.Hit||G.Surface!=ESurface::Asphalt) ++Grass;
            }
    UE_LOG(LogTemp,Display,TEXT("OD_BELTWAY samples=2410 nonAsphalt=%d"),Grass);

    // Gravity-independent traces on the permanent ocean stunts. Count only
    // intended contacts. A launch seam spanning open air must stay empty.
    int32 Inverted=0,UprightWalls=0,AirGaps=0,StuntChecks=0,StuntErrors=0;
    for(int32 Lane=0;Lane<FInversion::Count;++Lane)
    {
        const auto Path=FInversion::Path(Lane);
        for(int32 I=1;I<Path.Num();++I)
        {
            const FInversionFrame& A=Path[I-1];
            const FInversionFrame& B=Path[I];
            const FVector Upward=(A.Q.GetUpVector()+B.Q.GetUpVector()).GetSafeNormal();
            const FVector Side=(A.Q.GetRightVector()+B.Q.GetRightVector())*.5;
            for(double Lateral:{-9.,0.,9.})
            {
                const FVector Center=(A.P+B.P)*.5+Side*Lateral;
                const FGround Hit=World.Probe(Center+Upward*1.84,-Upward,3.68f);
                const bool Deck=Hit.Hit&&Hit.Surface==ESurface::Stunt;
                const bool Valid=Deck && Hit.Magnet>.99f && Hit.Guide>.99f &&
                    (Hit.Normal|Upward)>.95 && FVector::Dist(Hit.Point,Center)<.002 &&
                    FMath::Abs(Hit.Offset-Lateral)<.002;
                ++StuntChecks;
                if(A.Gap) ++AirGaps;
                else if(Upward.Z<-.99) ++Inverted;
                else if(FMath::Abs(Upward.Z)<.04) ++UprightWalls;
                if(A.Gap?!Deck:Valid) continue;
                if(++StuntErrors<=4)
                    UE_LOG(LogTemp,Display,TEXT("OD_INVERSION issue lane=%d tile=%d offset=%.1f p=%s"),
                           Lane,I,Lateral,*Center.ToString());
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("OD_INVERSION samples=%d walls=%d inverted=%d gaps=%d errors=%d"),
           StuntChecks,UprightWalls,Inverted,AirGaps,StuntErrors);

    // Use real deck probes at deliberately non-integral line crossings.
    // Both directions must measure the same distance at different tick rates.
    FSpeedSector TestTrap;
    for(int32 Heading:{1,-1})
    {
        const FVector Entry=FSpeedSector::Gate(Heading<0);
        const double Speed=Heading>0?106.713:78.915;
        const float Dt=Heading>0?1.f/73.f:1.f/121.f;
        const double Step=Speed*Dt;
        for(double Along=-7.123;Along<FSpeedSector::Length+4.;Along+=Step)
        {
            const double X=Entry.X+Heading*Along;
            const FVector Car(X,Entry.Y,FSpeedSector::Deck(X));
            const FGround Road=World.Probe(Car+Up(1.4),FVector::DownVector,2.8f);
            TestTrap.Measure(Road.Point,Road.Hit,Dt);
        }
    }
    TestTrap.Cancel();
    for(double X:{FSpeedSector::West-1.,FSpeedSector::West+1.,FSpeedSector::East+1.})
        TestTrap.Measure(FVector(X,FSpeedSector::CenterY,FSpeedSector::Deck(X)),true,.01f);
    const bool ValidTrap=TestTrap.Serial==2&&!TestTrap.Active&&FMath::Abs(TestTrap.BestEast-384.1668)<.01&&
        FMath::Abs(TestTrap.BestWest-284.094)<.01;
    UE_LOG(LogTemp,Display,TEXT("OD_CROSSWIND valid=%d serial=%d east=%.3f west=%.3f"),
           int32(ValidTrap),TestTrap.Serial,TestTrap.BestEast,TestTrap.BestWest);

    // Private approaches are absent from the route graph. Exercise the
    // alternating garage ramps and the roof jump as a separate elevation stack.
    Sample({{400.,246.,4.1},{459.,246.,4.14},{541.,246.,9.785},{554.,246.,9.785},
            {554.,354.,9.785},{541.,354.,9.785},{459.,354.,15.435},{446.,354.,15.435},
            {446.,246.,15.435},{459.,246.,15.435},{541.,246.,21.085},{554.,246.,21.085},
            {554.,300.,21.085},{452.,300.,21.085},{429.,300.,25.30}},-1,2.8);
    // Sweep both approaches and landings separately from the open air gaps.
    Sample({{2741.,320.,4.05},{2741.,202.,4.05},{2741.,112.,11.9},{2741.,40.,11.9},
            {2741.,20.,14.12}},-2,4.5);
    Sample({{2741.,8.,11.9},{2741.,-141.,11.9},{2741.,-231.,4.05},{2741.,-324.,4.05}},-3,4.5);
    Sample({{2853.,-324.,4.05},{2853.,-244.,4.05},{2853.,-156.,9.28},{2853.,-48.,9.28},
            {2853.,-28.,11.5}},-4,4.5);
    Sample({{2853.,-16.,9.28},{2853.,123.,9.28},{2853.,211.,4.05},{2853.,320.,4.05}},-5,4.5);
    Sample({{-1438.,2050.,14.},{-940.,2050.,14.},{-682.,2031.,14.}},-6,7.);
    Sample({{-55.,-390.,4.12},{-55.,-365.,4.18},{-55.,-341.,4.18},{-29.,-341.,4.18},
            {-10.,-341.,4.12}},-7,3.1);
    Sample({{-40.,-341.,4.18},{-40.,-326.,4.18}},-8,3.);
    Sample({{160.,-1172.,4.055},{160.,-1143.,4.055},{160.,-867.,4.05},{160.,-830.,4.05},
            {157.,-817.,4.},{148.,-806.,4.},{125.,-800.,4.},{0.,-800.,4.}},-21,8.1);
    for(int32 Bay=0;Bay<FCarMeet::Count;++Bay)
    {
        const FVector P=FCarMeet::Slot(Bay),Out=Az(FMath::DegreesToRadians(double(FCarMeet::Yaw(Bay))));
        Sample({P-Out*5.,P,P+Out*10.},-22,2.04);
    }
    Sample({{-400.,151.,4.1},{-433.,151.,4.1},{-439.12,152.22,4.1},{-444.31,155.69,4.1},
            {-447.78,160.88,4.1},{-449.,167.,4.1},{-449.,233.,4.1},{-447.78,239.12,4.1},
            {-444.31,244.31,4.1},{-439.12,247.78,4.1},{-433.,249.,4.1},{-400.,249.,4.1}},-14,5.7);
    {
        const FVector Center(459.,-59.,4.16);
        TArray<FVector> Ring;
        for(int32 I=0;I<=72;++I) Ring.Add(Center+Az(I*PI/36.)*20.);
        Sample(Ring,-15,5.6);
        Sample({{447.6,0.,4.14},{447.6,-24.,4.14},{442.,-43.,4.16},{439.,-59.,4.16}},-16,5.6);
        Sample({{479.,-59.,4.16},{476.,-43.,4.16},{470.4,-24.,4.14},{470.4,0.,4.14}},-17,5.6);
    }
    Sample({{-2290.,-370.,4.02},{-1200.,-370.,4.02}},-18,13.7);
    Sample({{-2005.,-96.,4.02},{-2005.,-370.,4.02}},-19,18.8);
    Sample({{-1655.,-96.,4.02},{-1655.,-370.,4.02}},-20,18.8);
    Sample({{2678.,-1930.,58.},{2678.,-1979.,57.98},{2714.,-2010.,58.08}},-21,4.5);
    Sample({{4064.,2938.,14.03},{4247.,2938.,14.03}},-24,22.);
    // The quay and upper ferry deck have independent exits to their
    // parking aisles, all away from the concentric turns.
    for(double Z:{6.4,31.9})
        for(double X:{3168.,3234.})
            Sample({{X,255.,Z},{X,462.,Z}},-31,4.);
    Sample({{3168.,462.,31.9},{3192.,462.,31.9}},-32,3.);
    Sample({{3234.,462.,31.9},{3258.,462.,31.9}},-32,3.);
    Sample({{2784.,1430.,4.046},{2872.,1430.,4.046}},-33,6.);
    Sample({{-2382.,-3610.,178.05},{-2270.,-3610.,178.05}},-36,6.);
    Sample({{-2310.,-3610.,178.05},{-2310.,-3557.,178.}},-37,6.);
    TArray<FVector> EastGrid;
    for(double X=2200.;X<=2520.;X+=5.)
        EastGrid.Add(FVector(X,814.,FMath::Lerp(8.20,4.012,Ramp(2410.,2520.,X))));
    Sample(EastGrid,-38,8.);
    Sample({{-3970.,786.,12.},{-3520.,786.,12.}},-39,8.);
    Sample({{-3749.,600.,12.},{-3749.,786.,12.}},-40,6.);
    Sample({{-3825.,684.,11.97},{-3825.,786.,12.}},-41,5.);
    Sample({{-3910.,876.,11.46},{-3880.,846.,11.46},{-3830.,804.,12.},{-3760.,753.,11.97},
            {-3710.,718.,11.97},{-3663.,700.,11.94}},-42,4.);
    // Check the entire cutter width and reserve enough room for both
    // wings of a crop duster on the minimum-altitude eastern approach.
    int32 LowPass=0,Obstructions=0;
    for(int32 Row=0;Row<FHarvestField::Rows;++Row)
    {
        const FVector Seed=FHarvestField::Cell(Row*FHarvestField::Cols);
        Sample({Seed-FVector(37.5,0.,0.),Seed+FVector(188.,0.,0.)},-43,2.7);
        for(double Along=-262.5;Along<418.;Along+=6.)
        {
            ++LowPass;
            FVector Q=Seed+FVector(Along,0.,3.1),Forward=FVector::ZeroVector;
            if(World.Resolve(Q,Forward,4.8f,3.3f,true)&&++Obstructions<=3)
                UE_LOG(LogTemp,Display,TEXT("OD_LOW_PASS blocked row=%d p=%s"),Row,*Q.ToString());
        }
    }
    UE_LOG(LogTemp,Display,TEXT("OD_LOW_PASS samples=%d blocked=%d"),LowPass,Obstructions);
    for(double S:{-1.,1.})
    {
        const FVector A=S>0.?FVector(2600.,814.,4.045):FVector(3030.,1750.,4.045);
        const FVector F=FVector::ForwardVector*S;
        TArray<FVector> Launch,Tray;
        Launch.Add(A-F*78.);
        for(int32 I=0;I<=16;++I)
        {
            const double T=I/16.;
            Launch.Add(A+F*(17.+104.*T)+Up(10.755*T*T*T));
            Tray.Add(A+F*(228.+112.*T)+Up(7.755*(1.-T)*(1.-T)));
        }
        Sample(Launch,-34,7.);
        Sample(Tray,-35,11.);
    }
    {
        const FVector Center(-906.,-948.,4.138);
        TArray<FVector> Ring;
        for(int32 I=0;I<=96;++I) Ring.Add(Center+Az(I*PI/48.)*36.5);
        Sample(Ring,-22,16.);
        Sample({{-906.,-800.,4.06},{-906.,-911.5,4.138}},-23,11.6);
    }
    Sample({{1018.,-171.,4.08},{1018.,-153.,5.32},{1018.,-117.,5.32},
            {1018.,-101.,4.08}},-9,3.1);
    Sample({{332.,541.,93.926},{70.,541.,93.926},{56.,541.,94.434},{42.,541.,95.956},
            {28.,541.,97.986}},-10,6.3);
    Sample({{-16.,541.,93.926},{-344.,541.,93.926}},-11,6.3);
    if(World.Roads.IsValidIndex(65))
    {
        TArray<FVector> Run;
        for(const FVector& P:World.Roads[65])
        {
            if(P.Y<530. || P.X< -364. || P.X>411.) continue;
            if(!Run.IsEmpty()&&P.X<0.&&Run.Last().X>0.)
            {
                Sample(Run,-12,6.5);
                Run.Reset();
            }
            Run.Add(P);
        }
        Sample(Run,-13,6.5);
    }
    UE_LOG(LogTemp,Display,TEXT("OD_ROAD_DONE roads=%d samples=%d blocked=%d unsupported=%d buried=%d"),
        World.Roads.Num(),Total,Blocked,Unsupported,Buried);
    UE_LOG(LogTemp,Display,TEXT("OD_ROAD_GRADE steep=%d max=%.4f road=%d step=%d"),Steep,MaxSlope,WorstRoad,WorstIndex);
    {
        int32 OpenRailing=0;
        for(int32 X=3060;X<=3740;++X)
        {
            FVector P(X,-2418.55,27.88),Velocity=FVector::ZeroVector;
            if(!World.Resolve(P,Velocity,1.03f,1.47f)||P.Y< -2418.45) ++OpenRailing;
        }
        for(int32 X=3390;X<=3720;++X)
        {
            FVector P(X,-2383.45,27.88),Velocity=FVector::ZeroVector;
            if(!World.Resolve(P,Velocity,1.03f,1.47f)||P.Y> -2383.55) ++OpenRailing;
        }
        UE_LOG(LogTemp,Display,TEXT("OD_RETURN_FENCE samples=1012 open=%d"),OpenRailing);
    }
    if(World.Roads.IsValidIndex(73))
    {
        // The lake and the snow trail share a few faces. Measure any step
        // across their material seam using the actual suspension query.
        const auto& Trail=World.Roads[72];
        int32 SnowSamples=0,IceSamples=0,Changes=0,Unexpected=0;
        double MaxStep=0.;
        for(double Offset:{-5.,0.,5.})
        {
            FGround Prior{};
            for(int32 I=1;I<Trail.Num();++I)
            {
                const FVector A=Trail[I-1],B=Trail[I],F=(B-A).GetSafeNormal2D();
                const FVector Point=(A+B)*.5+Right(F)*Offset;
                const FGround Hit=World.Probe(Point+Up(2.),FVector::DownVector,4.f);
                const bool Frozen=Hit.Surface==ESurface::Ice,Packed=Hit.Surface==ESurface::Snow;
                if(!Hit.Hit||(!Frozen&&!Packed)) ++Unexpected;
                else
                {
                    SnowSamples+=int32(Packed);
                    IceSamples+=int32(Frozen);
                    if(Prior.Hit&&Prior.Surface!=Hit.Surface)
                    {
                        ++Changes;
                        FGround L=Prior,R=Hit;
                        for(int32 Step=0;Step<10;++Step)
                        {
                            const FGround Mid=World.Probe((L.Point+R.Point)*.5+Up(2.),FVector::DownVector,4.f);
                            if(!Mid.Hit) { ++Unexpected; break; }
                            if(Mid.Surface==L.Surface) L=Mid;
                            else R=Mid;
                        }
                        MaxStep=FMath::Max(MaxStep,FMath::Abs(L.Point.Z-R.Point.Z));
                    }
                }
                Prior=Hit;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("OD_FROST snow=%d ice=%d crossings=%d unexpected=%d step_mm=%.2f"),
            SnowSamples,IceSamples,Changes,Unexpected,MaxStep*1000.);
    }

    const auto Ground=[&](double X,double Y)
    {
        const FGround Hit=World.Probe(FVector(X,Y,33.),FVector::DownVector,42.f);
        return Hit.Hit?Hit.Point.Z:-100.;
    };
    const bool Ready=!World.TryBascule(FVector(-1890.,2013.,12.),FVector(50.,0.,0.))
                     && !World.TryBascule(FVector(-1890.,2031.,12.),FVector(24.,0.,0.))
                     && World.TryBascule(FVector(-1890.,2031.,12.),FVector(52.,0.,0.));
    World.Advance(2.5f);
    const double Lip=Ground(-1482.,2031.),Gap=Ground(-1460.,2031.),Bypass=Ground(-1460.,2013.);
    World.SetBridgeAge(-1.f);
    const double Closed=Ground(-1460.,2031.);
    UE_LOG(LogTemp,Display,TEXT("OD_LIFT ready=%d lip=%.2f gap=%.2f bypass=%.2f closed=%.2f"),
        Ready?1:0,Lip,Gap,Bypass,Closed);
    FVector Foot(-85.,-349.,4.18);
    int32 Stops=0;
    for(int32 I=0;I<240;++I)
    {
        FVector Next=Foot+FVector::RightVector*.1,Vel=FVector::RightVector*4.;
        World.Resolve(Next,Vel,.31f,1.81f,true);
        const FGround Level=World.Probe(Next+Up(.48),FVector::DownVector,1.27f);
        if(!Level.Hit||Next.Y<Foot.Y+.085||FMath::Abs(Level.Point.Z-Foot.Z)>.28) ++Stops;
        Foot=Level.Hit?Level.Point:Next;
    }
    UE_LOG(LogTemp,Display,TEXT("OD_STAIRS stops=%d landing=%.2f y=%.1f"),Stops,Foot.Z,Foot.Y);
    const auto Walk=[&](FVector& Passenger,FVector Target)
    {
        const FVector Delta=(Target-Passenger).GetSafeNormal2D();
        const int32 N=FMath::RoundToInt(FVector::Dist2D(Passenger,Target)*6.);
        for(int32 I=0;I<N;++I)
        {
            FVector Next=Passenger+Delta/6.,Velocity=Delta*4.;
            World.Resolve(Next,Velocity,.31f,1.81f,true);
            const FGround Level=World.Probe(Next+Up(.48),FVector::DownVector,1.27f);
            if(!Level.Hit||FMath::Abs(Level.Point.Z-Passenger.Z)>.28||
                FVector::DistSquared2D(Next,Passenger+Delta/6.)>.001) return false;
            Passenger=Level.Point;
        }
        return true;
    };
    for(bool Finish:{false,true})
    {
        const FVector Tower(Finish?-2794.:-5074.,Finish?3440.:3400.,FInversion::Level);
        const FVector F=Finish?-FVector::ForwardVector:FVector::ForwardVector;
        FVector Guest=Tower+F*27.;
        if(!Walk(Guest,Tower+F*11.)||FMath::Abs(Guest.Z-Tower.Z-3.36)>.06||
           !Walk(Guest,Tower+F*27.)||FMath::Abs(Guest.Z-Tower.Z)>.06)
            UE_LOG(LogTemp,Display,TEXT("OD_INVERSION gallery stuck p=%s"),*Guest.ToString());
    }
    {
        FVector Walker(-106.65,1276.,180.97);
        const bool Terrace=Walk(Walker,FVector(-123.,1276.,186.57))&&FMath::Abs(Walker.Z-186.57)<.025&&
                           Walk(Walker,FVector(-106.65,1276.,180.97))&&FMath::Abs(Walker.Z-180.97)<.025;
        int32 Parking=0;
        for(int32 J=0;J<9;++J)
        {
            FVector Car(-102.32+5.36*J,1325.,181.04),Velocity=FVector::ZeroVector;
            const FGround Base=World.Probe(Car+Up(.7),FVector::DownVector,1.3f);
            if(Base.Hit&&FMath::Abs(Base.Point.Z-180.97)<.02&&!World.Resolve(Car,Velocity,1.28f,2.24f)) ++Parking;
        }
        UE_LOG(LogTemp,Display,TEXT("OD_MIRADOR stairs=%d visitor=%s parking=%d/9"),Terrace,*Walker.ToString(),Parking);
    }
    {
        FVector Visitor(6240.,-265.,79.);
        const bool Museum=Walk(Visitor,FVector(6240.,-212.,79.17))&&
            Walk(Visitor,FVector(6219.,-212.,79.17))&&Walk(Visitor,FVector(6261.,-212.,79.17))&&
            Walk(Visitor,FVector(6240.,-212.,79.17))&&Walk(Visitor,FVector(6240.,-265.,79.));
        UE_LOG(LogTemp,Display,TEXT("OD_RECORD_HALL walk=%d visitor=%s"),Museum,*Visitor.ToString());
    }
    int32 TramAccess=0,TramSchedule=0;
    for(int32 Line=0;Line<2;++Line)
    {
        for(int32 Stop=0;Stop<FTram::Count;++Stop)
        {
            FVector Passenger=FTram::Entrance(Stop,Line);
            const FVector Platform=FTram::Station(Stop,Line);
            if(!Walk(Passenger,Passenger+FVector(39.,0.,0.)) ||
               !Walk(Passenger,Platform-FVector(36.,0.,0.)) || !Walk(Passenger,Platform) ||
               FMath::Abs(Passenger.Z-Platform.Z)>.08) ++TramAccess;
        }
        int32 Seen=0;
        for(int32 Second=0;Second<236;++Second)
        {
            const int32 Stop=FTram::AtStop(float(Second),Line);
            if(Stop==INDEX_NONE) continue;
            Seen|=1<<Stop;
            const FVector Car=FTram::Position(float(Second),Line);
            if(FMath::Abs(Car.X-FTram::Station(Stop,Line).X)>.01) ++TramSchedule;
        }
        if(Seen!=(1<<FTram::Count)-1) ++TramSchedule;
    }
    UE_LOG(LogTemp,Display,TEXT("OD_TRANSIT inaccessible=%d scheduleErrors=%d"),TramAccess,TramSchedule);
    int32 NoBoarding=0,WrongStop=0,CableHits=0;
    for(int32 K=0;K<2;++K)
    {
        FVector Passenger=FGondola::Entrance(K);
        const FVector Station=FGondola::Stop(K);
        const FVector Turn(Passenger.X,Station.Y,Station.Z);
        if(!Walk(Passenger,Turn)||!Walk(Passenger,Station)||FMath::Abs(Passenger.Z-Station.Z)>.081)
        {
            UE_LOG(LogTemp,Display,TEXT("OD_GONDOLA stair=%d stopped=%s"),K,*Passenger.ToString());
            ++NoBoarding;
        }
        int32 Seen=0;
        for(int32 Step=0;Step<448;++Step)
        {
            const float Time=Step*.25f;
            FVector P=FGondola::Position(Time,K),Velocity=FVector::ZeroVector;
            const int32 Dock=FGondola::AtStop(Time,K);
            if(Dock>=0)
            {
                const FVector Stop=FGondola::Stop(Dock);
                if(FMath::Abs(P.X-Stop.X)>.01||FMath::Abs(P.Z-Stop.Z)>.01) ++WrongStop;
                Seen|=1<<Dock;
            }
            if(World.Resolve(P,Velocity,2.43f,3.45f)) ++CableHits;
        }
        if(Seen!=3) ++WrongStop;
    }
    UE_LOG(LogTemp,Display,TEXT("OD_GONDOLA inaccessible=%d scheduleErrors=%d collisions=%d"),NoBoarding,WrongStop,CableHits);
    int32 LiftSteps=0,LiftPeriods=0,LiftClearance=0;
    for(int32 K=0;K<2;++K)
    {
        FVector Passenger=FChairlift::Entrance(K);
        const FVector P=FChairlift::Stop(K);
        if(!Walk(Passenger,P)||FMath::Abs(Passenger.Z-P.Z)>.03) ++LiftSteps;
    }
    for(int32 K=0;K<576;++K)
    {
        const float T=K*.25f;
        int32 Boarding[2]={};
        for(int32 I=0;I<FChairlift::Count;++I)
        {
            const int32 Stop=FChairlift::AtStop(T,I);
            if(Stop>=0) ++Boarding[Stop];
        }
        const int32 Expected=K%48<24?1:0;
        if(Boarding[0]!=Expected||Boarding[1]!=Expected) ++LiftPeriods;
        FVector P=FChairlift::Position(T,0)+Up(.17),Velocity=FVector::ZeroVector;
        if(World.Resolve(P,Velocity,1.87f,2.26f)&&++LiftClearance<=4)
            UE_LOG(LogTemp,Display,TEXT("OD_CHAIR collision t=%.2f p=%s"),T,*P.ToString());
    }
    UE_LOG(LogTemp,Display,TEXT("OD_CHAIR inaccessible=%d scheduleErrors=%d collisions=%d"),LiftSteps,LiftPeriods,LiftClearance);
    int32 BoothAccess=0;
    for(int32 Bay=0;Bay<FCarMeet::Count;++Bay)
    {
        const FVector Switch=FCarMeet::WalkUp(Bay);
        FVector Visitor=Switch+FVector(Bay<5?8.:-8.,0.,0.);
        if(!Walk(Visitor,Switch)||FMath::Abs(Visitor.Z-Switch.Z)>.035) ++BoothAccess;
    }
    FVector DJ(160.,-1201.,4.055);
    if(!Walk(DJ,FVector(160.,-1209.,5.435))||FMath::Abs(DJ.Z-5.435)>.035) ++BoothAccess;
    UE_LOG(LogTemp,Display,TEXT("OD_MEET inaccessible=%d stage=%.3f"),BoothAccess,DJ.Z);
    int32 Picks=0,Misses=0;
    const auto Pick=[&](FVector Origin,FVector End,bool bWater)
    {
        ++Picks;
        const FGround G=World.PickSurface(Origin,End-Origin,float(FVector::Dist(Origin,End)+1.),bWater);
        if(G.Hit&&FVector::DistSquared(G.Point,End)<.0004) return;
        if(++Misses<=3)
            UE_LOG(LogTemp,Display,TEXT("OD_PICK miss origin=%s expected=%s actual=%s"),*Origin.ToString(),*End.ToString(),*G.Point.ToString());
    };
    // Compare the creator against tyre support at every elevation, including
    // stacked decks. Ignore the moving trains, excluded from saved gates.
    for(const auto& Route:World.Roads)
        for(int32 I=0;I<Route.Num();I+=13)
        {
            const FVector O=Route[I]+Up(2.1);
            if(FMath::Abs(O.Y-200.)<10.&&O.Z>18.) continue;
            const FGround G=World.Probe(O,FVector::DownVector,12.f);
            if(G.Hit) Pick(O,G.Point,true);
        }
    for(double X=-5042.5;X<=5042.5;X+=151.)
        for(double Y=-4139.1;Y<=4139.1;Y+=211.)
        {
            const FVector O(X,Y,780.);
            Pick(O,FVector(X,Y,World.HeightAt(X,Y)),true);
        }
    for(double Y=-3663.;Y<3700.;Y+=198.)
    {
        // The northwestern quadrant contains the Whitepine massif. Use the
        // opposite ocean for that latitude to keep unobstructed water rays.
        const double Side=Y< -2690.?1.:-1.;
        const bool WestDecks=(Y>1300.&&Y<1800.)||Y>3200.;
        const bool NorthDeck=Y< -3000.;
        if(WestDecks||NorthDeck)
        {
            // These rays used to reach open water. The Inversion apron,
            // Tern and Starling now intercept them. Check the first surface
            // against tyre support before sampling the open channel.
            const FVector Origin(Side*4218.,Y+73.,424.);
            for(bool Water:{false,true})
            {
                const FVector End(Side*5130.,Y,Water?0.:World.Terrain(Side*5130.,Y));
                const FGround Hit=World.PickSurface(Origin,End-Origin,float(FVector::Dist(Origin,End)+1.),Water);
                ++Picks;
                if(!Hit.Hit||Hit.Point.Z<1.||FMath::Abs(Hit.Point.Z-World.HeightAt(Hit.Point.X,Hit.Point.Y))>.04)
                {
                    if(++Misses<=3)
                        UE_LOG(LogTemp,Display,TEXT("OD_PICK coastal deck miss y=%.2f hit=%s"),Y,*Hit.Point.ToString());
                }
            }
        }
        const bool WesternChannel=WestDecks||FMath::Abs(Y)<1290.;
        const double ShoreX=WesternChannel?-5320.:NorthDeck?5355.:5130.*Side;
        const FVector O(WesternChannel?-5340.:NorthDeck?5360.:4218.*Side,Y+(WestDecks?-861.:NorthDeck?861.:73.),424.);
        Pick(O,FVector(ShoreX,Y,0.),true);
        const double BedZ=World.Terrain(ShoreX,Y);
        Pick(O,FVector(ShoreX,Y,BedZ),false);
    }
    UE_LOG(LogTemp,Display,TEXT("OD_PICK samples=%d misses=%d"),Picks,Misses);
}
}
#endif
