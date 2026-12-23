#pragma once
#include "Island.h"
#include "ODMaterials.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

class USpotLightComponent;

namespace OD
{
namespace Aurora
{
namespace Sakura { struct FGarden; }
constexpr double Grid = 20.0;
constexpr int32 NX = 660, NY = 420;
constexpr double X0 = -5400, Y0 = -4200, Grade = 3.95;
constexpr double Bin = 64.0;
constexpr double UpCutoff = 0.0001;

inline FIntPoint Bucket(double X, double Y)
{
    return FIntPoint(FMath::FloorToInt(X / Bin), FMath::FloorToInt(Y / Bin));
}
inline double Ramp(double A, double B, double T)
{
    const double R = FMath::Clamp((T-A) / (B-A), 0., 1.);
    return R*R*(3.-2.*R);
}
inline FColor RGB(uint32 C)
{
    return FColor(uint8(C >> 16), uint8(C >> 8), uint8(C), 255);
}
inline FColor Shade(FColor C, double K)
{
    return FColor(uint8(FMath::Clamp(C.R*K,0.,255.)),uint8(FMath::Clamp(C.G*K,0.,255.)),
                  uint8(FMath::Clamp(C.B*K,0.,255.)), C.A);
}
inline FColor Mix(FColor A, FColor B, double T)
{
    T = FMath::Clamp(T, 0., 1.);
    return FColor(uint8(A.R+(B.R-A.R)*T), uint8(A.G+(B.G-A.G)*T), uint8(A.B+(B.B-A.B)*T),255);
}
inline FVector Right(FVector F) { return FVector(-F.Y,F.X,0.); }
inline FVector Az(double A) { return FVector(FMath::Cos(A),FMath::Sin(A),0.); }
inline FVector Up(double H) { return FVector(0.,0.,H); }
inline FVector Flat(double X,double Y) { return FVector(X,Y,4.); }

// A ruled strip in a moving frame, independent of XY projection. Vertical
// and inverted lanes can occupy the same map cell as another road.
struct FStuntPatch
{
    FVector P,Step,Y,Turn,T0,T1;
    float Boost=0.f,Jump=0.f;
    void Trace(const FVector& O,const FVector& D,double& Best,FGround& Hit) const;
};
struct FCell
{
    TArray<int32> Faces;
    TArray<int32> Strips;
    TArray<int32> Barriers;
    TArray<int32> Props;
    TArray<int32> Lights;
};
struct FLampSource
{
    FVector P;
    FColor Hue;
    float Candela,Reach;
    int32 Prop;
    bool Indoor=false;
};
struct FLampSlot
{
    TWeakObjectPtr<USpotLightComponent> Spot;
    int32 Source;
};
struct FBankPatch
{
    FVector Base,Forward,Side,Twist;
    float StartCurve=0.f,EndCurve=0.f;
    void Refine(FGround& Hit,FVector Ray) const;
};
struct FFace
{
    FVector A, E1, E2, N;
    double InvArea;
    ESurface Surface;
    float Magnet=0.f, Boost=0.f;
    int32 Patch=INDEX_NONE;
    bool Contains(FVector P) const
    {
        const FVector D=P-A;
        const double U=(D.X*E2.Y-D.Y*E2.X)*InvArea;
        const double V=(E1.X*D.Y-E1.Y*D.X)*InvArea;
        return U>=-0.00001 && V>=-0.00001 && U+V<=1.00001;
    }
};
struct FBarrier
{
    FVector C, Half, X;
};
struct FRotor
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    float Phase, Speed;
    int32 Turbine=INDEX_NONE;
};
struct FAttraction
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    FVector Center;
    double Radius,Angle,Speed;
};
struct FFloater
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    FVector Center,Axis;
    double Length;
};
struct FBascule
{
    TWeakObjectPtr<UProceduralMeshComponent> Decks[4];
    FVector Hinge=FVector(-1544.,2031.,14.);
    FVector JackBase=FVector(-1508.,2031.,8.61);
    int32 FirstFace=INDEX_NONE;
    float Age=-1.f;
    double Pose=0.;
    bool Dirty=false;
    FQuat Tilt() const { return FQuat(FVector::RightVector,-.166*Pose); }
    FVector Tongue() const { return Hinge+FVector(64.+40.*Pose,0.,-1.92*Ramp(0.,.16,Pose)); }
};
struct FPitRig
{
    enum : int32 { Outline,Guide,Hold,Release,Jack,Crew=6,Upper=10,Boom=14,Pad=15,Count=17 };
    TWeakObjectPtr<UProceduralMeshComponent> Mesh[Count];
    bool Active=false;
};
struct FBalance
{
    TWeakObjectPtr<UProceduralMeshComponent> Screen;
    TArray<FVector> Positions;
    int32 Shown=-1,Record=-1;
    void PaintDigits(int32 First,int32 Second,int32 HighestPower,int32 Third=-1);
};
struct FSignalGroup
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Positions;
    TArray<uint8> Direction;
    int32 Phase=INDEX_NONE;
};
struct FFountain
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Positions;
    FVector Center=FVector::ZeroVector;
    float Last=-1.f;
};
enum class EProp : uint8 { Cone, Drum, Post, Fence, Sign, Bench, Hydrant, Waste, Guide, Lamp, Crate, Tree,
    Cafe, Menu, Urn, Barrow, Paddock, Hay, Orchard };
struct FPropVertex
{
    FVector3f P,N;
};
struct FPavementActor
{
    FVector Start,Front,Position;
    double Length,Speed,Offset,Scale,Phase;
    int32 First[13]={};
};
struct FFootway
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FPavementActor> Actors;
    TArray<FPropVertex> Rest;
    TArray<FVector> Positions,Normals;
    FVector Center;
    float Last=-100.f;
    bool Visible=false;
};
struct FFish
{
    FVector Pivot;
    double Length,Phase;
    int32 First,Last;
};
struct FSchool
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FFish> Fish;
    TArray<FPropVertex> Rest;
    TArray<FVector> Positions,Normals;
    FVector Center=FVector::ZeroVector;
    double Phase=0.,Speed=.15;
    float LastSwim=-1.f;
    bool bVisible=false;
};
// Each street furniture cell is a single section. Its rest vertices never
// change and the render buffers only need to update after a nearby impact.
struct FPropBatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FPropVertex> Rest;
    TArray<FVector> Positions, Normals;
    bool bDirty=false;
};
struct FLooseProp
{
    FVector Home=FVector::ZeroVector, P=FVector::ZeroVector, Vel=FVector::ZeroVector, Omega=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    FVector Axis=FVector::ForwardVector;
    double Radius=.42, Half=.68, Drag=.012, HalfSpan=0.;
    double BreakSpeedSq=.49;
    int32 Batch=INDEX_NONE, First=0, Last=0;
    int32 FirstPiece=0, Pieces=0;
    float Age=0.f;
    bool Dirty=false;
};
struct FChunk
{
    TMap<EMat,FProcMeshSection> Sections;
    FProcMeshSection Paving,Masonry,Frost,Steel;
};
struct FDetailTile
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    FVector Center;
    double DrawRange;
    bool InScene=false;
};
struct FRoute
{
    TArray<FVector> Points;
    double Width=16.;
    int32 Style=2;
};
struct FOre
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    FVector P=FVector::ZeroVector,V=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    double Radius=.84,Mass=420.,Age=0.;
    bool Delivered=false;
};

struct FSortYard
{
    FOre Loads[FQuarry::Count];
    bool Enabled=false,Dirty=false;
    int32 Score=0;
    float LastLift=0.f;
    void Render();
};
struct FCropStrip
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Standing;
    TArray<FColor> Gold;
    uint32 Mask=0;
    bool Dirty=false;
    void Render(bool Spraying);
};

struct FFieldPlot
{
    FCropStrip Strips[FHarvestField::Rows];
    bool Active=false,Spraying=false;
    int32 Score=0;
};

struct FPass
{
    TArray<FVector> Path,RightEdge;
    double Half=9.;
    ESurface Material=ESurface::Dirt;
};
TArray<FVector> Ribbon(const TArray<FVector>& Control,bool Loop,double Spacing=11.);
double SpeedwaySlope(FVector P);
void SmoothBank(FGround& Ground,FVector Ray);
double HighCrossfall(const TArray<FVector>& Path,int32 I);
double AlpineBank(const TArray<FVector>& Path,int32 I);
double TidalSlope(const TArray<FVector>& Path,int32 I,int32 ID);
double CrosswindSlope(const TArray<FVector>& Path,int32 I,bool Spur);
#if !UE_BUILD_SHIPPING
void AuditRoads(FIsland& World);
#endif
}

struct FIslandData
{
    TSharedPtr<Aurora::Sakura::FGarden> Garden;
    TArray<float> Height;
    TMap<FIntPoint,Aurora::FCell> Index;
    TArray<Aurora::FFace> Surfaces;
    TArray<Aurora::FStuntPatch> Strips;
    TArray<Aurora::FBankPatch> Banks;
    TArray<Aurora::FBarrier> Walls;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Meshes;
    TArray<Aurora::FDetailTile> Tiles;
    TArray<TWeakObjectPtr<UActorComponent>> SFInstances;
    FVector LastStreamPos=FVector::ZeroVector;
    bool bPrimed=false,bPrefetch=false;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Windows;
    TArray<Aurora::FRotor> Rotors;
    TArray<Aurora::FAttraction> Attractions;
    TArray<Aurora::FFloater> Floaters;
    Aurora::FBascule Bascule;
    Aurora::FBalance Balance;
    FJumpMeter Jumps;
    Aurora::FSortYard Quarry;
    Aurora::FFieldPlot Field;
    Aurora::FBalance JumpDisplays[3];
    Aurora::FBalance SpeedDisplays[3];
    Aurora::FPitRig PitRig;
    TWeakObjectPtr<UProceduralMeshComponent> StartLights[12];
    int32 StartPhase=0;
    TArray<Aurora::FSignalGroup> Signals;
    Aurora::FFountain Fountain;
    void FountainSpray(float Time,FVector ViewPos);
    void ChangeLights(float Time);
    TWeakObjectPtr<UProceduralMeshComponent> Podiums[3];
    TWeakObjectPtr<UProceduralMeshComponent> Shuttles[6];
    TWeakObjectPtr<UProceduralMeshComponent> CableCars[2],CableDoors[4];
    TWeakObjectPtr<UProceduralMeshComponent> Chairs[FChairlift::Count];
    FVector Trains[2]={FVector::ZeroVector,FVector::ZeroVector};
    void Transit(float Time);
    void RenderLift();
    TArray<Aurora::FSchool> Schools;
    TArray<Aurora::FFootway> Footways;
    void AnimateCrowds(float Time,FVector ViewPos);
    bool CrowdContact(FVector& Pos,FVector& Vel,double Radius,double HeightLimit) const;
    bool bViewingFish=false;
    TArray<Aurora::FLooseProp> Loose;
    TArray<int32> Active;
    TArray<int32> DirtyProps;
    TArray<Aurora::FPropBatch> Batches;
    TArray<Aurora::FLampSource> LightSources;
    TArray<Aurora::FLampSlot> LampPool;
    FVector LastLightPos=FVector::ZeroVector;
    bool bLightDirty=true;
    float LastDarkness=-1.f;
    TWeakObjectPtr<UMaterialInstanceDynamic> Tarmac, Paving, Glass, Soil, Sea, Brick, Frost, Steel;
    float Wetness=-1.f, LightLevel=-1.f;
    bool bNight=false;
    TWeakObjectPtr<UProceduralMeshComponent> Ocean;
    TArray<FVector> WaterPositions, WaterNormals;
    TArray<FVector2D> DepthUV;
    TArray<FColor> WaterColors;
    float LastWaveTime=-10.f;
    FVector LastWavePos=FVector::ZeroVector;

    void Water(AActor* Owner,float Time,FVector ViewPos,float Wet);
    void Swim(float Time,FVector ViewPos);
    void Launch(int32 ID,FVector Velocity,FVector Spin);
    void MarkProp(int32 ID);
    void UploadProps();
    void StreamDetail(FVector ViewPos);
    void StreetLight(FVector Point,FColor Hue,float Candela,float Reach,int32 Prop=INDEX_NONE,bool Indoor=false);
    void CreateLamps(AActor* Owner);
    void ReleaseLamps();
    void LightStreets(FVector ViewPos,float Darkness);

    double Bed(double X,double Y,FVector* N=nullptr) const;
    ESurface BedType(double X,double Y,double Z) const;
    FGround Trace(const FVector& O,const FVector& D,double Range) const;
    void TraceDeck(FIntPoint Key,const FVector& O,const FVector& D,double& Best,FGround& Result) const;
    void Face(FVector A,FVector B,FVector C,ESurface S,float Magnet=0.f,float Boost=0.f);
    void Floor(FVector A,FVector B,FVector C,FVector D,ESurface S=ESurface::Asphalt,float Magnet=0.f,float Boost=0.f)
    {
        Face(A,B,C,S,Magnet,Boost);
        Face(A,C,D,S,Magnet,Boost);
    }
    void Wall(FVector C,FVector Size,FVector X=FVector::ForwardVector,bool bRoof=true);
    void BankedFloor(FVector A,FVector B,FVector C,FVector D,ESurface Surface=ESurface::Asphalt,
                     float StartCurve=0.f,float EndCurve=0.f)
    {
        const int32 First=Surfaces.Num();
        Floor(A,B,C,D,Surface);
        const int32 Patch=Banks.Add({A,B-A,D-A,C-B-D+A,StartCurve,EndCurve});
        for(int32 I=First;I<Surfaces.Num();++I) Surfaces[I].Patch=Patch;
    }
};

namespace Aurora
{
struct FCity
{
    FIsland& Map;
    FIslandData& D;
    AActor* Owner;
    TMap<FIntVector,FChunk> Chunks;
    TMap<FIntPoint,int32> PropCells;
    TArray<FRoute> Scenic;
    TArray<FVector> HighPath,HighAccess;
    TArray<FPass> Passes;
    FPass Alpine[4];
    FPass Tidal[3];
    FRandomStream Gen{571409};
    int32 Detail=0;
    bool bPaving=false;
    bool bMasonry=false;
    bool bFrost=false;
    bool bSteel=false;
    bool bTerrain=false;
    int32 PropKey=0;
    int32 TotalVertices=0;
    int32 TotalTriangles=0;

    FCity(FIsland& World,FIslandData& Data,AActor* InOwner) : Map(World), D(Data), Owner(InOwner) {}
    void Flush();
    FProcMeshSection& Section(FVector P, EMat M);
    uint32 Vertex(FProcMeshSection& S,FVector P,FVector N,FColor Color);
    void Tri(FVector A,FVector B,FVector C,FColor Tint,EMat M=EMat::Matte);
    void Quad(FVector A,FVector B,FVector C,FVector E,FColor Tint,EMat M=EMat::Matte);
    void Box(FVector C,FVector Size,FColor Tint,EMat M=EMat::Matte,FVector X=FVector::ForwardVector,bool bBottom=false);
    void Solid(FVector C,FVector Size,FColor Tint,EMat M=EMat::Matte,FVector X=FVector::ForwardVector,bool bRoof=true)
    {
        Box(C,Size,Tint,M,X);
        D.Wall(C,Size,X,bRoof);
    }
    void Slab(FVector C,FVector Size,FColor Tint,EMat M=EMat::Matte,ESurface S=ESurface::Asphalt);
    void Stripe(FVector A,FVector B,double Width,FColor Tint,EMat M=EMat::Matte);
    void Pole(FVector A,FVector B,double R1,double R2,FColor Tint,int32 Sides=6,EMat M=EMat::Matte);
    void Ring(FVector P,double R,double W,FColor Tint,int32 Sides=48,EMat M=EMat::Matte);
    void Landscape();
    void Roads();
    void Downtown();
    void Promenade();
    void CarMeet();
    void Ferry();
    void CutSpillway();
    void Spillway();
    void QuarryEarthworks();
    void QuarryDistrict();
    void SortingYard();
    void InversionHub();
    void InversionPoint();
    void WindFarm();
    void CrosswindRoad();
    void SectorBoards();
    void StartBoard(FVector Origin,int32 Venue);
    void Crowds();
    void PlanHighline();
    void Highline();
    void SoundCut();
    void NorthSound();
    void PlanTidal(const TArray<FVector>& Approach);
    bool TideJoin(FVector P,int32 Skip=-1,double Extra=0.) const;
    void TidalLink();
    void AlpinePlan();
    void Frostline();
    bool HighlineLot(FVector Base,FVector& Size,int32 Style);
    void Garage(FVector Base);
    void Banner(FVector P,FVector Out,int32 Style);
    void Beltway();
    void Outskirts();
    void OutlyingTerrain();
    void AirStation();
    void Farm();
    void Lake();
    void IslandForests();
    void Speedway();
    void Causeways();
    void CedarLift();
    void Crawl();
    void Inspection();
    void JumpPark();
    void Paddock();
    void Showroom();
    void LightRail();
    void AirTrial();
    void StackRush();
    void Palms(FVector P, double H);
    void Pine(FVector P, double H);
    bool Open(FVector P,double Buffer,int32 First=0,int32 Last=MAX_int32) const;
    void Boulder(FVector P,double R,bool Desert);
    void Windmill(FVector P,double H);
    void Wilderness();
    void Building(FVector Base, FVector Size, int32 Style);
    void ShopGlass(FVector Left,FVector End,double H,FColor Tint,int32 Design);
    bool Landmark(FVector Base,FVector Size,int32 Style);
    bool Skyline(FVector Base);
    bool Neighborhood(FVector Base,FVector Size,int32 Style);
    void ParkFeatures(FVector Block);
    void ShadeTree(FVector P,double H,double Angle);
    void Light(FVector P,FVector Arm,double H);
    void Text(FVector C,FVector Out,const TCHAR* Word,double Height,FColor Color,EMat M=EMat::Lamp);
    void Paint(FVector C,FVector Facing,const TCHAR* Word,double Height,FColor Color);
    void Letters(FVector C,FVector Across,FVector Vertical,FVector N,const TCHAR* Word,double Height,FColor Color,EMat M);
    void Board(FVector C,FVector Out,double Width,double Height,const TCHAR* Word,FColor Panel,FColor Ink);
    void Signal(FVector Center,FVector Forward);
    void RoadMask(FVector Start,double Edge,double From,double To);
    void RoadLine(FVector A,FVector B,double Width,FColor Hue);
    void Curb(FVector P,FVector Out,int32 Style);
    void Roof(FVector P,FVector Size,int32 Style);
    void LeisureRoof(FVector Top,FVector Size,int32 Style);
    void Sidewalk(FVector P,FVector Out,int32 Style,bool bTerrace=true);
    void Parasol(FVector P,double H,FColor Cloth);
    void Bistro(FVector Base,FVector Out,FVector Facade,FColor Hue);
    void Bench(FVector P,FVector Out);
    void Lane(const TArray<FVector>& Polyline,double Width,int32 Style);
    void Course();
    void Airport();
    void Concourse();
    void Airliner(FVector P,FVector F,FColor Livery);
    void Apron();
    void GrandPrix();
    void Terminal();
    void Hills();
    void CutRoads();
    void Viaduct(const TArray<FVector>& Line,bool Main);
    void Tunnel();
    void Beach();
    void Pier();
    void Floating(FVector P,FVector Axis,FColor Accent,bool Yacht);
    void Marina();
    void Reef();
    void School(FVector Center,int32 Seed);
    void BankTest();
    void TestSigns();
    void ShoreTrails();
    void RallyEarthworks();
    void RallyScenery();
    void Badlands();
    void Loose(FVector P,EProp Type,FVector Axis=FVector::ForwardVector,const TCHAR* Word=TEXT("STOP"),
               FColor Hue=FColor::White,double Scale=1.);
};
}
}
