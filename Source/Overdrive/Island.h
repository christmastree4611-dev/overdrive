#pragma once
#include "DriveTypes.h"
#include "IslandSpeed.h"

class AActor;

namespace OD
{
struct FIslandData;

// Both the artwork and the contact solver use the same rotor clock. Slalom
// returns west-to-east centres, including the clear approach and exit gates.
struct FWindFarm
{
    static constexpr int32 Pairs=11,Count=2*Pairs;
    static constexpr double Span=62.;
    static FVector Hub(int32 Id);
    static double Angle(int32 Id,float Time);
    static TArray<FVector> Slalom();
    static float Contact(FState& S,const FSpec& V,float Time,float Dt);
};

// Permanent ocean test lanes. A Gap marks the unsupported span immediately
// after its frame. Frames use the local tyre coordinate system, even at a
// vertical tangent or with the complete vehicle on the underside of a deck.
struct FInversionFrame
{
    FVector P;
    FQuat Q;
    float Boost=0.f,JumpRange=0.f;
    bool Gap=false;
};
struct FInversion
{
    static constexpr int32 Count=3;
    static constexpr double Half=15.,Level=28.;
    static FVector Start(int32 Lane) { return FVector(-4850.,3310.+180.*Lane,Level); }
    static TArray<FInversionFrame> Path(int32 Lane);
};

// Rows run east from FirstX. One 32-bit mask per row records both
// harvest and crop-dusting progress for snapshots and replay.
struct FHarvestField
{
    static constexpr int32 Rows=12,Cols=32,Count=Rows*Cols;
    static constexpr double FirstX=-3890.,FirstY=852.,Level=11.46,Length=5.,Width=5.5;
    static FVector Cell(int32 Index)
    {
        return FVector(FirstX+Length*(Index%Cols+.5),FirstY+Width*(Index/Cols+.5),Level);
    }
    static FVector Start() { return FVector(FirstX-35.,FirstY+.5*Width,Level); }
};

// The sorting apron is level. Its west service entrance and the parked
// loader face the yellow intake. Loose ore exists only during the solo job.
struct FQuarry
{
    static constexpr int32 Count=8;
    static constexpr double Level=9.06;
    static FVector Center() { return FVector(-2260.,-3150.,Level); }
    static FVector Start() { return FVector(-2308.,-3150.,Level); }
    static FVector Goal() { return FVector(-2204.,-3150.,Level); }
    static FVector GoalHalf() { return FVector(7.,22.,0.); }
};

// An open detachable chair crosses the valley every 12 seconds. During
// Dwell a chair moves slowly around the terminal. Position is the footrest.
struct FChairlift
{
    static constexpr int32 Count=12;
    static constexpr float Dwell=6.f,Ride=66.f,Period=144.f;
    static FVector Stop(int32 Station);
    static FVector Entrance(int32 Station);
    static FVector Position(float Time,int32 Seat);
    static FVector Forward(float Time,int32 Seat);
    static int32 AtStop(float Time,int32 Seat);
    static FTransform View(float Time,int32 Seat);
};

// The Pearl Pier showcase. The west five and east five both face the
// central lane, which runs south off the pier towards Pearl Boulevard.
struct FCarMeet
{
    static constexpr int32 Count=10;
    static constexpr float ExitYaw=90.f;
    static FVector Slot(int32 I) { return FVector(I<5?126.:194.,-1147.-13.*(I%5),4.055); }
    static float Yaw(int32 I) { return I<5?15.f:165.f; }
    static FVector WalkUp(int32 I)
    {
        return Slot(I)+(I<5?FVector(1.62,-2.39,0.):FVector(-.22,2.88,0.));
    }
    static FVector Exit() { return FVector(160.,-1160.,4.055); }
};

// Eastbound Vector jumps. The speed is a launch recommendation in km/h.
// Launch and Target lie on the driving surfaces. Ring is the airborne centre.
struct FJumpPark
{
    static constexpr double ApproachX=1640.;
    static int32 Lane(FVector Pos);
    static FVector Launch(int32 Index);
    static FVector Ring(int32 Index);
    static float Radius(int32 Index);
    static FVector Target(int32 Index);
    static float Speed(int32 Index);
};

struct FJumpResult
{
    // Serial advances once when a valid jump touches down. Distances are
    // in metres. Best records the longest jump in each of the three lanes.
    int32 Serial=0,Lane=INDEX_NONE;
    bool Active=false,ThroughRing=false;
    float Distance=0.f,Miss=0.f,Best[3]={};
};

// Independent per-driver meter. The island adds physical scoreboards for
// the local player, while LAN rivals can use the same crossing rules.
struct FJumpMeter
{
    FJumpResult State;
    void Measure(const FVector& Pos,bool Grounded);

private:
    FVector Previous=FVector::ZeroVector;
    int32 Armed=INDEX_NONE;
    bool Flew=false;
};

// The two Lumen cable cars exchange stations every 56 seconds. Position is
// the cabin floor. Stop is the shared platform for either track, Entrance is
// at the foot of the stairs. View returns an inside camera in metres.
struct FGondola
{
    static constexpr float Dwell=10.f,Ride=46.f,Period=112.f;
    static FVector Stop(int32 Station);
    static FVector Entrance(int32 Station);
    static FVector Position(float Time,int32 Car);
    static int32 AtStop(float Time,int32 Car);
    static FTransform View(float Time,int32 Car);
};

// The platform and train floor share a height. AtStop reports a station
// only while boarding is possible. Both trains use the island clock.
struct FTram
{
    static constexpr int32 Count=5;
    static const TCHAR* Name(int32 Stop);
    static FVector Station(int32 Stop,int32 Line=0);
    static FVector Entrance(int32 Stop,int32 Line=0);
    static FVector Position(float Time,int32 Line);
    static int32 AtStop(float Time,int32 Line);
};

// Shared positions for the three podiums, their consoles and the service bay.
// Slot indices are zero-based. Time is the same clock as FIsland::Tick.
struct FShowroom
{
    static constexpr float Range=3.2f,GarageRange=5.4f,ExitYaw=-90.f;
    static FVector Stand(int32 I) { return FVector(-75.,-355.+I*14.,4.37); }
    static float Yaw(int32 I,float Time) { return 37.f+62.f*I+Time*(I==1?-11.f:11.f); }
    static FVector Switch(int32 I) { return FVector(-67.,-355.+I*14.,4.18); }
    static FVector Garage() { return FVector(-40.,-326.,4.18); }
    static FVector Exit() { return FVector(-55.,-375.,4.18); }
};

// Port Aurora. All public positions and distances use metres. Constructing without an
// owner builds the exact same road graph and collision database for headless runs.
struct FIsland
{
    void Build(AActor* Owner);
    void Advance(float Dt);
    // Cedar Cut's right-hand launch lane. Age is -1 while the deck is flat.
    bool TryBascule(FVector Pos,FVector Vel);
    float BridgeAge() const;
    void SetBridgeAge(float Age);
    void Weigh(FVector VehiclePos,float MassKg);
    void ShowSector(const FSpeedSector& Result);
    // Pass a negative slot outside the pit sequence. Service=1 shows
    // the release signal with the tools and the crew clear of the car.
    void ShowPits(int32 Slot,float Approach,float Service,const FSpec* Spec=nullptr,const FState* Driver=nullptr);
    void SetStartLights(float Count,bool Race);
    void MeasureJump(const FVector& Pos,bool Grounded);
    const FJumpResult& JumpResult() const;
    // PushQuarry is called after each vehicle physics step. Movement of
    // stones and vehicle reactions are resolved together at that rate.
    void ResetQuarry(int32 Seed,bool Active);
    bool QuarryActive() const;
    int32 QuarryScore() const;
    bool QuarryDelivered(int32 Index) const;
    FVector QuarryRock(int32 Index) const;
    void PushQuarry(const FSpec& V,FState& S,float Dt);
    void CaptureOre(struct FOreFrame& Frame) const;
    void PlaybackOre(const struct FOreFrame& A,const struct FOreFrame& B,float U);
    void ResetHarvest(bool Active,bool Spraying=false);
    // Ground or altitude limits are set by the caller. Return the new hits.
    int32 TreatField(FVector Center,float Radius);
    int32 HarvestCount() const;
    bool HarvestDone(int32 Index) const;
    uint32 HarvestMask(int32 Row) const;
    void SetHarvestMask(int32 Row,uint32 Mask);
    // Distance to a red or amber stop line, 1e6 if the route is clear.
    static float StopDistance(FVector Pos,FVector Forward,float Time);
    void Tick(float Time, FVector ViewPos, float Wet=0.f, float Darkness=0.f);
    FGround Probe(const FVector& Origin, const FVector& Down, float Range) const;
    // Long picking ray for the course editor. Hits decks, roofs and terrain.
    // Set bWater false to see through the surface and pick the seabed.
    FGround PickSurface(FVector Origin,FVector Direction,float Range,bool bWater=true) const;
    bool Resolve(FVector& Pos, FVector& Vel, float Radius, float Height,bool bWalker=false) const;
    void BlastProps(FVector Center, float Radius, float Speed=21.f) const;
    FVector ClipCamera(const FVector& Focus,const FVector& Desired,float Margin=.22f) const;
    float HeightAt(double X, double Y) const;
    // Constant-time terrain/seabed sample, independent of traffic and structures.
    float Terrain(double X,double Y) const;
    const TCHAR* DistrictName(double X, double Y) const;

    TArray<TArray<FVector>> Roads;
    TArray<float> RoadWidths;

private:
    TSharedPtr<FIslandData> Data;
};
}
