#pragma once
#include "DriveTypes.h"
#include "TrackProps.h"
#include "BezierRoad.h"
#include "DeckStyle.h"

class UProceduralMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class AActor;
namespace OD {
struct FIsland;
namespace Creation {inline const TCHAR* Shapes[]={TEXT("Straight"),TEXT("Curve"),TEXT("Spline"),TEXT("Boost"),TEXT("Loop"),TEXT("Jump"),TEXT("Roll"),TEXT("Wall"),TEXT("Pipe"),TEXT("Tube"),TEXT("Climb"),TEXT("Dive"),TEXT("Float"),TEXT("Slow"),TEXT("Beam"),TEXT("Helix"),TEXT("Tunnel"),TEXT("Spinner"),TEXT("Sweeper"),TEXT("Barrier"),TEXT("Slalom"),TEXT("Windmill"),TEXT("Drop"),TEXT("Gantry"),TEXT("Bezier"),TEXT("Plunge")};}
enum class EEvent : uint8 { City, Stunt, Transform, Chaos, Flight, Marine, Rally, Challenge, Custom };
enum class EMode : uint8 { Race, Trial, Drift, Drag, Duel, Roulette, Survival, Knockout, Speed, Armed, Teams, Pursuit, Mixed, Sumo, Crown, Football, Derby, Metro, Relay, Intercept, Showdown, Freestyle, DriftBattle, Breakaway };
inline bool DriftMode(EMode M){return M==EMode::Drift||M==EMode::DriftBattle;}
inline bool PointsMode(EMode M){return DriftMode(M)||M==EMode::Freestyle;}
inline EMode EditableMode(int M){return M>=21&&M<=23?EMode(M):EMode(FMath::Clamp(M,0,12));}
inline bool SoloField(EMode M){return M==EMode::Trial||M==EMode::Speed||M==EMode::Drift||M==EMode::Metro;}
inline bool IsArena(EMode Mode) {return Mode==EMode::Sumo||Mode==EMode::Crown||Mode==EMode::Football||Mode==EMode::Derby;}
struct FGate {
    FVector P=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    float Radius=12;
    FString Change;
    float Distance=0;
    bool Fast=false;
    FVector2D Launch=FVector2D::ZeroVector;
    float BankTarget=999;
    bool FixedRotation=false,Touchdown=false;
    int32 Tile=INDEX_NONE; // Construction sample for section playtests.
    bool HasBank() const {return BankTarget<=180.f;}
    FVector X() const {return Q.GetForwardVector();}
    FVector Y() const {return Q.GetRightVector();}
    FVector Z() const {return Q.GetUpVector();}
};
struct FPiece {
    FString Type=TEXT("Straight");
    float Length=120, Angle=0, Width=20, Bank=0;
    FString Change;
    FVector Shift=FVector::ZeroVector;
    float Yaw=0, Tilt=0;
    TArray<FTrackProp> Objects;
    FBezierRoad Path;
    FDeckStyle Style;
};
enum class ETrap : uint8 { None, Block, Slide, Rotor, Fan, Fall, Tunnel, Gantry, Lift, Swing, Zone };
struct FTile {
    FVector P=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    float Half=10, Pad=0, Gravity=1, Tube=0;
    bool Gap=false, Guard=true;
    float Guide=0, JumpRange=0;
    ETrap Trap=ETrap::None;
    float Phase=0, Offset=0;
    int32 Piece=0;
    bool Moving=false;
    FDeckStyle Style;
    TArray<FTrackProp> Objects;
};
// A face-to-face event has two directions of travel but a single physical road.
struct FReturnRoad {
    TArray<FGate> Line;
    TArray<FTile> Bridge;
    TArray<FString> Cars;
    TArray<float> Splits;
    int32 CarIndex(int Leg,int Count) const;
    float Expected(int Count) const;
    int32 Legs=2,Minutes=10,Sky=0;
    bool Intercept=false;
    void SpanBridge();
};
struct FCourse {
    FString Title, Tag, Vehicle=TEXT("apex"), Description, External;
    EEvent Group=EEvent::City;
    EMode Mode=EMode::Race;
    TSharedPtr<FCourse> Rival,Opposite;
    TSharedPtr<const FReturnRoad> Returns;
    TArray<int32> StageStarts;
    TArray<FString> StageNames;
    bool TransferAt(int Gate) const {return !StageStarts.IsEmpty()&&StageStarts.Contains(Gate+1);}
    int Stage(int Next)const {
        int I=0;
        while(I+1<StageStarts.Num()&&Next>StageStarts[I+1])++I;
        return I;
    }
    int StageEnd(int Index)const {return StageStarts.IsValidIndex(Index+1)?StageStarts[Index+1]-1:Gates.Num()-1;}
    int32 Minutes=0,DurationPreset=0;
    int32 LegSize()const {return Returns?Returns->Line.Num()-1:0;}
    int32 Legs()const {return Returns?(Gates.Num()-1)/LegSize():0;}
    int32 Leg(int32 Next)const {return Returns?FMath::Clamp(1+(Next-1)/LegSize(),1,Legs()):1;}
    const TArray<FTile>& Deck()const {return Returns&&Returns->Sky?Returns->Bridge:Tiles;}
    int32 LegsFor(int32 Preset)const;
    int32 ReturnMinutes(int Count)const {return FMath::RoundToInt(Returns->Expected(Count)/60.f);}
    void SetDuration(int32 Preset);
    TArray<FGate> Gates;
    TArray<FTile> Tiles;
    int32 Laps=1;
    bool Closed=false;
    float Length=0;
    bool BayArea=false;
    bool StuntRoad()const {return !Tiles.IsEmpty()||Tag==TEXT("inversion");}
    bool Cycling() const {return Tag==TEXT("cycle")||Tag==TEXT("bowl")||Tag==TEXT("pedals")||Tag==TEXT("trailhead");}
    bool Downs() const {return Tag==TEXT("belvedere")||Tag==TEXT("downsenduro")||Tag==TEXT("historic");}
    bool HasPits() const {return (Downs()||Tag==TEXT("starling")||Tag==TEXT("endurance")||Tag==TEXT("nightshift"))&&External.IsEmpty()&&Closed;}
    int RequiredStops(int Count) const {
        return Tag==TEXT("endurance")||Tag==TEXT("nightshift")||Tag==TEXT("downsenduro")?(Count-1)/4:0;
    }
    bool SoloJob() const {return Tag==TEXT("quarry")||Tag==TEXT("harvest")||Tag==TEXT("skyseed");}
    void Finish();
    void Add(FVector P,float R=13,FString To={});
};
struct FCatalog {
    TArray<FCourse> Events;
    TMap<int32,FString> Templates;
    void Load(const FIsland& Island);
    void Read(const FString& Json,const FIsland& Island);
};
struct FBlueprintTrack {
    FString Title=TEXT("My skyway"), Vehicle=TEXT("apex");
    FVector Start=FVector(-1600,100,245);
    float Heading=0;
    EMode Mode=EMode::Race;
    int32 CircuitLaps=2;
    TArray<FPiece> Parts;
    // An island layout uses the same slots, undo records, imports and
    // playtest path as a modular track. Only one representation is active.
    bool OnMap=false,Closed=false;
    TArray<FGate> Markers;
    FString Description,Tag;
    FString MapJson()const;
    FCourse MapCourse()const;
    int ObjectCount()const {int N=0;for(const auto& P:Parts)N+=P.Objects.Num();return N;}
    FCourse Build() const;
    FString ToJson() const;
    bool Import(const FString& Text);
    void Generate(int32 Seed,int32 Size,int32 Difficulty,int32 Changes,float Width);
};
struct FObstacle {
    ETrap Kind=ETrap::None;
    FVector P=FVector::ZeroVector, Half=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    FVector Origin=FVector::ZeroVector;
    FQuat Base=FQuat::Identity;
    float Phase=0, Width=0, T=0;
    float Rate=1,Span=0,Arm=0;
    double SwingAngle(double At)const {return FMath::Asin(FMath::Clamp(double(Span/Arm),0.,.99))*FMath::Sin(At*1.4*Rate+Phase);}
    EProp Prop=EProp::Count;
    int32 Tile=0;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
};
struct FTrack {
    TArray<FObstacle> Obstacles;
    void SpawnObstacles(AActor* Owner);
    TArray<TWeakObjectPtr<UPointLightComponent>> Lights;
    void SpawnObjects(AActor* Owner);
    static FTransform ObjectPose(const FTrackProp& P,const FTile& A,const FTile& B);
    void ClearLights();
#if !defined(OD_SIM_HARNESS)
    TWeakObjectPtr<UMaterialInstanceDynamic> Paving;
    float SurfaceWet=-1,SurfaceDark=-1;
    void Pavement(float Wetness,float Darkness);
#endif
    static void ApplyZone(const FObstacle& Object,FState& S,const FVector& Local);
    void Advance(float Clock,float Dt);
    void Render();
    float Impact(FState& S,const FSpec& V);
    float Avoid(const FVector& Position,const FVector& Forward,float Speed,float HalfWidth) const;
    TArray<FTile> Tiles;
    TMap<FIntVector,TArray<int32>> Cells;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    void Build(AActor* Root,const TArray<FTile>& In);
    FGround Probe(const FVector& Origin,const FVector& Down,float Max) const;
    float Constrain(FState& S,float HalfWidth) const;
};
const TCHAR* GroupName(EEvent Event);
const TCHAR* ModeName(EMode Mode);
}
