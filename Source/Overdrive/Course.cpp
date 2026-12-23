#include "Course.h"
#include "Island.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"

namespace OD {
const TCHAR* GroupName(EEvent V) {
    static const TCHAR* Labels[]={TEXT("Street"),TEXT("Stunt"),TEXT("Transform"),TEXT("Chaos"),TEXT("Flight"),TEXT("Water"),TEXT("Rally"),TEXT("Skill"),TEXT("Workshop"),TEXT("Long races")};
    return Labels[int32(V)];
}
const TCHAR* ModeName(EMode V) {
    static const TCHAR* Labels[]={TEXT("Race"),TEXT("Time trial"),TEXT("Drift"),TEXT("Drag"),TEXT("Face to face"),TEXT("Roulette"),TEXT("Survival"),TEXT("Elimination"),TEXT("Speed trap"),TEXT("Combat"),TEXT("Teams"),TEXT("Pursuit"),TEXT("Trucks vs karts"),TEXT("Sumo"),TEXT("King of the hill"),TEXT("Vehicle football"),TEXT("Demolition derby"),TEXT("Transit race"),TEXT("Relay"),TEXT("Interception"),TEXT("Showdown"),TEXT("Freestyle"),TEXT("Drift battle"),TEXT("Breakaway")};
    return Labels[int32(V)];
}
void FCourse::Add(FVector P,float R,FString To) {
    auto& M=Gates.AddDefaulted_GetRef();
    M.P=P; M.Radius=R; M.Change=MoveTemp(To);
}
// Island layouts can draw their own random gates. When none were authored,
// distribute them by driving distance so a dense spline and a sparse map
// produce the same pacing. Leave a braking zone before the finish.
static void RouletteMarkers(FCourse& C) {
    if(C.Mode!=EMode::Roulette||!C.Tiles.IsEmpty()||C.Gates.Num()<3||
        C.Gates.ContainsByPredicate([](const FGate& G){return !G.Change.IsEmpty();}))return;
    const float Length=FMath::Clamp(C.Length*.24f,60.f,350.f);
    float Next=Length;
    int Added=0;
    for(int I=1;I+1<C.Gates.Num();++I) {
        auto& G=C.Gates[I];
        if(G.Distance<Next||C.Length-G.Distance<Length*.38f)continue;
        G.Change=TEXT("?");Next=G.Distance+Length;++Added;
    }
    if(!Added)C.Gates[C.Gates.Num()/2].Change=TEXT("?");
}
void FCourse::Finish() {
    if(Gates.Num()<2) return;
    if(Closed && !Gates.Last().P.Equals(Gates[0].P,1)) Gates.Add(FGate(Gates[0]));
    Length=0;
    for(int32 I=0;I<Gates.Num();++I) {
        FGate& M=Gates[I];
        if(I) Length+=float((Gates[I-1].P-M.P).Size());
        M.Distance=Length;
        if(Tag==TEXT("inversion"))M.Fast=I!=0&&M.FixedRotation;
        if(M.Touchdown){M.Q=FRotator(-90,0,0).Quaternion();M.FixedRotation=true;Tag=TEXT("pads");}
        if(Tiles.IsEmpty()&&!M.FixedRotation) {
            const FVector Before=I?(M.P-Gates[I-1].P).GetSafeNormal():FVector::ZeroVector;
            const FVector After=I+1<Gates.Num()?(Gates[I+1].P-M.P).GetSafeNormal():(Closed?(Gates[1].P-M.P).GetSafeNormal():Before);
            FVector D=(After+Before).GetSafeNormal();
            if(D.IsNearlyZero()) D=After;
            M.Q=D.ToOrientationQuat();
        }
    }
    RouletteMarkers(*this);
}

FCourse FBlueprintTrack::Build() const {
    if(OnMap)return MapCourse();
    FCourse Result;
    Result.Mode=Mode;Result.Title=Title; Result.Vehicle=Vehicle; Result.Group=EEvent::Custom;
    FVector P=Start;
    FQuat Q=FRotator(0,Heading,0).Quaternion();
    double Since=0,ShuffleLength=0;
    auto Gate=[&](float Half,bool Fast,const FString& Change=FString()) {
        if(Result.Gates.Num() && Result.Gates.Last().P.Equals(P,.01)) {
            if(!Change.IsEmpty()) Result.Gates.Last().Change=Change;
            return;
        }
        Result.Add(P,Half+2,Change);
        Result.Gates.Last().Q=Q;
        Result.Gates.Last().Fast=Fast;
        Result.Gates.Last().Tile=Result.Tiles.Num()-(Result.Tiles.Num()&&Result.Tiles.Last().P.Equals(P,.001)?1:0);
        Since=0;
    };
    for(const FPiece& Part:Parts) {
        const FString& T=Part.Type;
        if(!Part.Shift.IsNearlyZero()) {
            if(Result.Tiles.Num())Result.Tiles.Last().Gap=true;
            P+=Q.RotateVector(Part.Shift);
            Since=200;
        }
        if(Part.Yaw!=0 || Part.Tilt!=0)Q=(Q*FRotator(Part.Tilt,Part.Yaw,0).Quaternion()).GetNormalized();
        const bool Loop=T==TEXT("Loop"), Roll=T==TEXT("Roll"), Wall=T==TEXT("Wall"), Jump=T==TEXT("Jump");
        const bool Plunge=T==TEXT("Plunge");
        bool Fast=Loop||Roll||Wall||Jump||Plunge;
        const bool CustomCurve=T==TEXT("Bezier");
        const FVector Origin=P;
        FBezierSamples Samples;
        double Length=CustomCurve?Samples.Measure(Part.Path):Part.Length;
        double Radius=FMath::Clamp(double(Part.Width*.5),2.3,32.);
        if(Loop) Length=FMath::Max(Length,245.);
        if(Roll||Wall) Length=FMath::Max(Length,275.);
        if(Jump) Length=FMath::Max(Length,165.);
        if(Plunge)Length=FMath::Max(Length,650.);
        if(Result.Gates.IsEmpty() || !Part.Change.IsEmpty() || Fast) Gate(Radius,Fast,Part.Change);
        if(!Part.Change.IsEmpty())ShuffleLength=0;
        if(Mode==EMode::Roulette&&ShuffleLength>295&&!Fast&&Part.Change.IsEmpty()) {
            Gate(Radius,false,TEXT("?"));ShuffleLength=0;
        }
        ShuffleLength+=Length;
        int32 SourceIndex=int32(&Part-Parts.GetData());
        FQuat StartQ=Q;
        int32 N=FMath::Max(1,FMath::CeilToInt(Length/(Fast?2.45:4.8)));
        const double Ds=Length/N;
        double Bend=FMath::DegreesToRadians(double(Part.Angle));
        auto Ease=[](double U){ U=FMath::Clamp(U,0.,1.);return U*U*(3-2*U); };
        auto Frame=[&](double U) {
            double Yaw=0,Pitch=0,Bank=0;
            if(CustomCurve) {
                const auto Tangent=Part.Path.Direction(Samples.Parameter(U)).GetSafeNormal(.00001,FVector::ForwardVector);
                Bank=FMath::DegreesToRadians(double(Part.Bank))*4*U*(1.-U);
                return (StartQ*Tangent.ToOrientationQuat()*FQuat(FVector::ForwardVector,Bank)).GetNormalized();
            }
            if(T==TEXT("Spline")) {
                // Cubic Hermite interpolation of entry/exit tangent and elevation.
                Yaw=Bend*Ease(U);
                Pitch=FMath::DegreesToRadians(double(Part.Bank))*FMath::Sin(UE_DOUBLE_TWO_PI*U);
                Bank=FMath::Sign(Bend)*FMath::Min(.72,FMath::Abs(Bend)*.35)*FMath::Square(FMath::Sin(UE_DOUBLE_PI*U));
            }
            if(T==TEXT("Curve")||T==TEXT("Helix")) {
                Yaw=Bend*U;
                Bank=FMath::DegreesToRadians(double(Part.Bank))*4*U*(1-U);
                if(T==TEXT("Helix")) Pitch=FMath::Sin(UE_DOUBLE_PI*U)*.18;
            }
            if(T==TEXT("Climb")||T==TEXT("Dive")) Pitch=(T==TEXT("Dive")?-1:1)*FMath::Sin(UE_DOUBLE_PI*U)*FMath::DegreesToRadians(FMath::Clamp(FMath::Abs(double(Part.Angle)),5.,46.));
            if(Plunge) {
                // Ease over the crest and allow a larger radius to pull out at speed.
                const double Transit=Ease(FMath::Min(U/.16,(1.-U)/.23));
                Pitch=-Transit*FMath::DegreesToRadians(FMath::Clamp(FMath::Abs(double(Part.Angle)),22.,80.));
                Bank=FMath::DegreesToRadians(double(Part.Bank))*FMath::Sin(UE_DOUBLE_TWO_PI*U)*Transit;
            }
            if(Loop) {
                Pitch=UE_DOUBLE_TWO_PI*U;
                double Drift=(2*Radius+8)*(1-FMath::Cos(UE_DOUBLE_TWO_PI*U))/Length;
                FQuat A=FQuat(FVector::RightVector,-Pitch)*FQuat(FVector::UpVector,FMath::Atan(Drift));
                return (StartQ*A).GetNormalized();
            }
            if(Roll) Bank=UE_DOUBLE_TWO_PI*Ease(U);
            if(Wall) Bank=UE_DOUBLE_HALF_PI*Ease(FMath::Min(U,1-U)*3.55);
            if(Jump) {
                // Eased takeoff, ballistic gap, descending catch tray, level exit.
                if(U<.24) Pitch=.255*Ease(U/.24);
                else if(U<.50) Pitch=.255-.51*Ease((U-.24)/.26);
                else if(U<.74) Pitch=-.255*(1-Ease((U-.50)/.24));
            }
            return (StartQ*FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,-Pitch)*FQuat(FVector::ForwardVector,Bank)).GetNormalized();
        };
        for(int32 J=0;J<N;++J) {
            double U=double(J)/N;
            Q=Frame(U);
            FTile& A=Result.Tiles.AddDefaulted_GetRef();
            A.P=P; A.Q=Q; A.Half=Radius;A.Piece=SourceIndex;
            if(T==TEXT("Tunnel"))A.Trap=ETrap::Tunnel;
            if(T==TEXT("Drop")&&U>.22&&U<.76){ A.Trap=ETrap::Fall; A.Moving=true; }
            if(T==TEXT("Slalom") && (J==N/4||J==N/2||J==3*N/4)) {
                A.Trap=ETrap::Block;A.Phase=J==N/2?-1:1;
            }
            if(J==N/2){
                if(T==TEXT("Sweeper"))A.Trap=ETrap::Slide;
                if(T==TEXT("Spinner"))A.Trap=ETrap::Rotor;
                if(T==TEXT("Windmill"))A.Trap=ETrap::Fan;
                if(T==TEXT("Barrier"))A.Trap=ETrap::Block;
                if(T==TEXT("Gantry"))A.Trap=ETrap::Gantry;
                if(T!=TEXT("Slalom"))A.Phase=Part.Angle*.0174533;
            }
            A.Tube=T==TEXT("Tube")?1.f:T==TEXT("Pipe")?.5f:0;
            A.Style=Part.Style;
            A.Guard=A.Style.Edge?A.Style.Edge!=2:T!=TEXT("Beam")&&!Jump;
            A.Gap=Jump && U>.236 && U<.5;
            A.Guide=Plunge?(U>.15&&U<.79?.38f:.85f):Fast?1.f:0.f;
            A.JumpRange=Jump && U>.13 && U<.27?float(Length*.43):0.f;
            if(T==TEXT("Boost") || (Loop && (U<.18 || U>.88)) || (Jump && U<.14)) A.Pad=1;
            if(T==TEXT("Slow")) A.Pad=-1;
            if(T==TEXT("Float")) A.Gravity=.32f;
            if(A.Style.Gravity)A.Gravity=A.Style.Gravity*.01f;
            if(Since>=(CustomCurve?36:Fast?42:92) && (!Jump || U>.80) && Length*(1-U)>19) Gate(Radius,Fast);
            if(CustomCurve)P=Origin+StartQ.RotateVector(Part.Path.At(Samples.Parameter((J+1.)/N)));
            else P+=Frame((J+.5)/N).GetForwardVector()*Ds;
            Since+=Ds;
        }
        for(auto Object:Part.Objects) {
            const float Dist=FMath::Clamp(Object.Along,0.f,1.f)*N;
            const int Local=FMath::Min(FMath::FloorToInt(Dist),N-1);
            Object.Along=Dist-Local;
            Result.Tiles[Result.Tiles.Num()-N+Local].Objects.Add(Object);
        }
        Q=Frame(1);
        if(Fast) Gate(Radius,true);
        if(Result.Tiles.Num()>20000) break;
    }
    if(Result.Tiles.IsEmpty()) return Result;
    float R=Result.Tiles.Last().Half;
    Gate(R,false);
    // A joined circuit must share position and tangent with the grid.
    const auto& First=Result.Tiles[0];
    if(Result.Gates.Num()>3&&P.Equals(First.P,.12)&&(Q.GetForwardVector()|First.Q.GetForwardVector())>.99&&
        (Q.GetUpVector()|First.Q.GetUpVector())>.975) {
        FTile Last;Last.P=First.P;Last.Q=First.Q;Last.Half=First.Half;Last.Piece=-1;
        Result.Tiles.Add(MoveTemp(Last));Result.Closed=true;Result.Laps=CircuitLaps;
        Result.Finish();return Result;
    }
    // Provide space for braking after the finish line.
    for(int32 I=0;I<=17;++I) {
        FTile& Tile=Result.Tiles.AddDefaulted_GetRef();
        Tile.P=P+Q.GetForwardVector()*(I*5.);Tile.Q=Q;Tile.Half=R;Tile.Piece=-1;
    }
    Result.Finish();
    return Result;
}

void FBlueprintTrack::Generate(int32 Seed,int32 Size,int32 Difficulty,int32 Changes,float Width) {
    FRandomStream Random(Seed);
    Parts.Reset();
    Title=FString::Printf(TEXT("Altitude %05d"),Seed);
    auto Add=[&](FString T,float L,float A=0,float B=0) {
        Parts.Add({T,L,A,Width,B,{}});
    };
    Add(TEXT("Straight"),180);
    float Dir=0;
    for(int32 I=0;I<Size;++I) {
        int32 Choice=Random.RandRange(0,4+Difficulty*2);
        if(Choice<=1) {
            float A=(Dir>35?-1:Dir<-35?1:(Random.RandRange(0,1)?1:-1))*Random.FRandRange(28,45+Difficulty*7);
            Dir+=A;
            Add(TEXT("Curve"),FMath::Abs(A)*(3.6f-Difficulty*.36f),A,A*.46f);
        } else if(Choice==2) Add(TEXT("Climb"),Random.FRandRange(135,290),Random.FRandRange(8,18));
        else if(Choice==3) Add(TEXT("Tube"),Random.FRandRange(175,400));
        else if(Choice==4) { Add(TEXT("Boost"),55); Add(TEXT("Loop"),Random.FRandRange(265,408)); }
        else if(Choice==5) Add(TEXT("Roll"),Random.FRandRange(330,510));
        else if(Choice==6) Add(TEXT("Wall"),430);
        else if(Choice==7) {Add(TEXT("Boost"),55);Add(TEXT("Jump"),175);}
        else if(Choice==8) Add(TEXT("Pipe"),250);
        else Add(TEXT("Helix"),1080,360,38);
        Add(TEXT("Straight"),Random.FRandRange(85,159));
        if(Changes>0 && (I+1)%Changes==0) {
            static const TCHAR* Pool[]={TEXT("apex"),TEXT("arrow"),TEXT("nova"),TEXT("behemoth"),TEXT("comet"),TEXT("talon"),TEXT("rift")};
            Parts.Last().Change=Pool[Random.RandRange(0,UE_ARRAY_COUNT(Pool)-1)];
        }
    }
}

FCourse FBlueprintTrack::MapCourse() const {
    FCourse Result;
    Result.Title=Title;Result.Mode=Mode;Result.Vehicle=Vehicle;Result.Group=EEvent::Custom;
    Result.Closed=Closed&&Markers.Num()>2;Result.Laps=Result.Closed?CircuitLaps:1;
    Result.Gates=Markers;Result.Tag=Tag;Result.Description=Description;
    Result.Finish();
    return Result;
}

FString FBlueprintTrack::MapJson() const {
    FString Raw;
    auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Raw);
    Writer->WriteObjectStart();
    Writer->WriteValue(TEXT("version"),3);Writer->WriteValue(TEXT("title"),Title);
    Writer->WriteValue(TEXT("vehicle"),Vehicle);Writer->WriteValue(TEXT("mode"),int32(Mode));
    Writer->WriteValue(TEXT("closed"),Closed);Writer->WriteValue(TEXT("laps"),Closed?CircuitLaps:1);
    if(!Description.IsEmpty())Writer->WriteValue(TEXT("description"),Description);
    if(!Tag.IsEmpty())Writer->WriteValue(TEXT("tag"),Tag);
    Writer->WriteArrayStart(TEXT("gates"));
    auto Value=[&](double D){Writer->WriteValue(FMath::RoundToDouble(D*1000.)*.001);};
    for(const FGate& Marker:Markers) {
        const bool Full=Marker.FixedRotation||Marker.HasBank()||Marker.Touchdown;
        if(Full) {Writer->WriteObjectStart();Writer->WriteArrayStart(TEXT("position"));}
        else Writer->WriteArrayStart();
        Value(Marker.P.X);Value(Marker.P.Y);Value(Marker.P.Z);
        if(Full) {
            Writer->WriteArrayEnd();
            Writer->WriteValue(TEXT("radius"),Marker.Radius);
            if(!Marker.Change.IsEmpty())Writer->WriteValue(TEXT("vehicle"),Marker.Change);
            if(Marker.Touchdown)Writer->WriteValue(TEXT("touchdown"),true);
            if(Marker.HasBank())Writer->WriteValue(TEXT("bankTarget"),Marker.BankTarget);
            if(Marker.FixedRotation) {
                FRotator Angles=Marker.Q.Rotator();
                Writer->WriteArrayStart(TEXT("rotation"));
                Value(Angles.Pitch);Value(Angles.Yaw);Value(Angles.Roll);Writer->WriteArrayEnd();
            }
        } else {
            Value(Marker.Radius);
            if(!Marker.Change.IsEmpty()||!Marker.Launch.IsNearlyZero())Writer->WriteValue(Marker.Change);
        }
        if(!Marker.Launch.IsNearlyZero()) {
            if(Full)Writer->WriteArrayStart(TEXT("launch"));else Writer->WriteArrayStart();
            Value(Marker.Launch.X);Value(Marker.Launch.Y);Writer->WriteArrayEnd();
        }
        if(Full)Writer->WriteObjectEnd();else Writer->WriteArrayEnd();
    }
    Writer->WriteArrayEnd();Writer->WriteObjectEnd();Writer->Close();
    return Raw;
}

FString FBlueprintTrack::ToJson() const {
    if(OnMap)return MapJson();
    auto J=MakeShared<FJsonObject>();
    J->SetNumberField(TEXT("version"),2);
    J->SetNumberField(TEXT("laps"),CircuitLaps);
    if(Mode!=EMode::Race)J->SetNumberField(TEXT("mode"),int32(Mode));
    J->SetStringField(TEXT("title"),Title);
    J->SetStringField(TEXT("vehicle"),Vehicle);
    J->SetNumberField(TEXT("yaw"),Heading);
    TArray<TSharedPtr<FJsonValue>> Origin;
    for(double V:{Start.X,Start.Y,Start.Z}) Origin.Add(MakeShared<FJsonValueNumber>(V));
    J->SetArrayField(TEXT("origin"),Origin);
    TArray<TSharedPtr<FJsonValue>> Rows;
    for(const auto& P:Parts) {
        auto A=MakeShared<FJsonObject>();
        A->SetStringField(TEXT("type"),P.Type);
        A->SetNumberField(TEXT("length"),P.Length);
        A->SetNumberField(TEXT("angle"),P.Angle);
        A->SetNumberField(TEXT("width"),P.Width);
        A->SetNumberField(TEXT("bank"),P.Bank);
        if(!P.Change.IsEmpty()) A->SetStringField(TEXT("vehicle"),P.Change);
        if(!P.Shift.IsNearlyZero()) {
            TArray<TSharedPtr<FJsonValue>> Delta;
            for(double Value:{P.Shift.X,P.Shift.Y,P.Shift.Z})Delta.Add(MakeShared<FJsonValueNumber>(Value));
            A->SetArrayField(TEXT("offset"),Delta);
        }
        if(P.Yaw!=0)A->SetNumberField(TEXT("yaw"),P.Yaw);
        if(P.Tilt!=0)A->SetNumberField(TEXT("pitch"),P.Tilt);
        if(P.Type==TEXT("Bezier"))P.Path.Write(A);
        P.Style.Write(A);
        FTrackProp::Write(A,P.Objects);
        Rows.Add(MakeShared<FJsonValueObject>(A));
    }
    J->SetArrayField(TEXT("parts"),Rows);
    FString Raw;
    FJsonSerializer::Serialize(J,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Raw));
    return Raw;
}

static bool ReadXYZ(const TArray<TSharedPtr<FJsonValue>>& A,FVector& V) {
    if(A.Num()<3) return false;
    for(int32 I=0;I<3;++I) if(!A[I]->TryGetNumber(V[I]) || !FMath::IsFinite(V[I]) || FMath::Abs(V[I])>5000000) return false;
    return true;
}
bool FBlueprintTrack::Import(const FString& Text) {
    TSharedPtr<FJsonObject> J;
    if(Text.Len()>750000 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),J) || !J.IsValid()) return false;
    const TArray<TSharedPtr<FJsonValue>> *Rows,*O;
    if(!J->TryGetArrayField(TEXT("parts"),Rows) || Rows->Num()>200 || Rows->IsEmpty()) return false;
    FBlueprintTrack Next;
    J->TryGetStringField(TEXT("title"),Next.Title);
    int32 Rule=0;J->TryGetNumberField(TEXT("mode"),Rule);Next.Mode=EditableMode(Rule);
    Next.Title=Next.Title.Left(42);
    J->TryGetStringField(TEXT("vehicle"),Next.Vehicle);
    J->TryGetNumberField(TEXT("yaw"),Next.Heading);
    J->TryGetNumberField(TEXT("laps"),Next.CircuitLaps);Next.CircuitLaps=FMath::Clamp(Next.CircuitLaps,1,30);
    if(J->TryGetArrayField(TEXT("origin"),O) && !ReadXYZ(*O,Next.Start)) return false;
    if(Next.Start.Size()>18000) return false;
    int TotalObjects=0;
    for(auto& R:*Rows) {
        if(R->Type!=EJson::Object) return false;
        auto A=R->AsObject();
        FPiece& P=Next.Parts.AddDefaulted_GetRef();
        if(!A->TryGetStringField(TEXT("type"),P.Type)) return false;
        bool Known=false;for(const auto* Shape:Creation::Shapes)if(P.Type==Shape){Known=true;break;}if(!Known)return false;
        if(!P.Style.Read(A)||!FTrackProp::Read(A,P.Objects)||(TotalObjects+=P.Objects.Num())>256)return false;
        A->TryGetNumberField(TEXT("length"),P.Length);
        A->TryGetNumberField(TEXT("angle"),P.Angle);
        A->TryGetNumberField(TEXT("width"),P.Width);
        A->TryGetNumberField(TEXT("bank"),P.Bank);
        A->TryGetStringField(TEXT("vehicle"),P.Change);
        if(P.Type==TEXT("Bezier")){if(!P.Path.Read(A))return false;P.Length=P.Path.Length();}
        A->TryGetNumberField(TEXT("yaw"),P.Yaw);A->TryGetNumberField(TEXT("pitch"),P.Tilt);
        if(A->TryGetArrayField(TEXT("offset"),O) && !ReadXYZ(*O,P.Shift))return false;
        if(P.Shift.Size()>1000 || FMath::Abs(P.Yaw)>360||FMath::Abs(P.Tilt)>180)return false;
        if(P.Length<10||P.Length>3000||P.Width<4||P.Width>64||FMath::Abs(P.Angle)>1080||FMath::Abs(P.Bank)>180) return false;
    }
    *this=MoveTemp(Next);
    return true;
}
bool FBezierRoad::Read(const TSharedPtr<FJsonObject>& Row,double Scale,bool Flip,bool YUp) {
    const TArray<TSharedPtr<FJsonValue>> *Handles,*XYZ;
    if(!Row->TryGetArrayField(TEXT("handles"),Handles)||Handles->Num()!=3)return false;
    for(int J=0;J<3;++J) {
        if(!(*Handles)[J]->TryGetArray(XYZ)||!ReadXYZ(*XYZ,Point[J]))return false;
        if(YUp)Swap(Point[J].Y,Point[J].Z);
        if(Flip)Point[J].Y=-Point[J].Y;
        Point[J]*=Scale;
    }
    return Valid();
}
void FBezierRoad::Write(const TSharedPtr<FJsonObject>& Row)const {
    TArray<TSharedPtr<FJsonValue>> Handles;
    for(const auto& P:Point) {
        TArray<TSharedPtr<FJsonValue>> XYZ;
        for(double V:{P.X,P.Y,P.Z})XYZ.Add(MakeShared<FJsonValueNumber>(V));
        Handles.Add(MakeShared<FJsonValueArray>(XYZ));
    }
    Row->SetArrayField(TEXT("handles"),Handles);
}
void FCatalog::Read(const FString& Text,const FIsland& Island) {
    TArray<TSharedPtr<FJsonValue>> Entries;
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Entries)) return;
    for(auto& E:Entries) {
        if(E->Type!=EJson::Object) continue;
        auto J=E->AsObject();
        FCourse C;
        const TArray<TSharedPtr<FJsonValue>> *Rows;
#if !defined(OD_SIM_HARNESS)
        int32 LaneNumber=0;
        int32 WindLine=0;
        if(J->TryGetArrayField(TEXT("stages"),Rows)) {
            // A portal links two distant starting lines. Only the part you
            // drive counts towards distance, standings and the course record.
            if(Rows->Num()<2||Rows->Num()>32)continue;
            for(const auto& Name:*Rows) {
                FString Title;
                if(!Name->TryGetString(Title))break;
                const auto* Stage=Events.FindByPredicate([&](const FCourse& Part){return Part.Title==Title;});
                if(!Stage||!Stage->Tag.IsEmpty()||Stage->Mode!=EMode::Race||Stage->Gates.Num()<2||
                   !Stage->Tiles.IsEmpty()||Stage->Returns||!Stage->StageStarts.IsEmpty())break;
                if(C.Gates.IsEmpty())C.Vehicle=Stage->Vehicle;
                else C.Gates.Last().Change=Stage->Vehicle;
                C.StageStarts.Add(C.Gates.Num());C.StageNames.Add(Title);
                C.Gates.Append(Stage->Gates);
                for(int I=C.StageStarts.Last();I<C.Gates.Num();++I)C.Gates[I].Distance+=C.Length;
                C.Length+=Stage->Length;
            }
            if(C.StageNames.Num()!=Rows->Num()||C.Gates.Num()>8192)continue;
        }else if(J->TryGetNumberField(TEXT("windSlalom"),WindLine)) {
            // Keep flight markers tied to the actual gaps between blade discs.
            const auto Line=FWindFarm::Slalom();
            double Radius=34;
            J->TryGetNumberField(TEXT("windRadius"),Radius);
            double Smooth=0;J->TryGetNumberField(TEXT("windSmooth"),Smooth);
            for(int32 K=0;K<Line.Num();++K) {
                const FVector Gate=Line[WindLine<0?Line.Num()-K-1:K];
                C.Add(FMath::Lerp(Gate,FVector(Gate.X,3860.,164.),FMath::Clamp(Smooth,0.,1.)),FMath::Clamp(Radius,18.,36.));
            }
            C.Finish();
        }else if(J->TryGetNumberField(TEXT("inversionLane"),LaneNumber)) {
            // Use the actual tyre frames so standing, banked and inverted
            // checkpoint resets all resolve onto the same strip of steel.
            const auto Line=FInversion::Path(LaneNumber);
            if(Line.Num()<2)continue;
            C.Tag=TEXT("inversion");
            auto Place=[&](int32 I){
                C.Add(Line[I].P,FInversion::Half+1);
                auto& Gate=C.Gates.Last();
                Gate.FixedRotation=true;Gate.Q=Line[I].Q;
            };
            Place(0);
            int SinceGap=12;
            for(int I=1;I<Line.Num()-5;++I){
                SinceGap=Line[I-1].Gap?0:SinceGap+1;
                if(I%12!=0||SinceGap<4||Line[I].Gap||Line[I].JumpRange>0)continue;
                Place(I);
            }
            Place(Line.Num()-1);
            C.Finish();
            if(J->TryGetArrayField(TEXT("deckSwaps"),Rows)){
                for(const auto& V:*Rows) {
                    const TArray<TSharedPtr<FJsonValue>>* Pair;
                    double At=0;FString VehicleId;
                    if(!V->TryGetArray(Pair)||Pair->Num()!=2||!(*Pair)[0]->TryGetNumber(At)||!(*Pair)[1]->TryGetString(VehicleId))continue;
                    for(int I=1;I<C.Gates.Num()-1;++I)
                        if(C.Gates[I].Distance>=At){C.Gates[I].Change=VehicleId;break;}
                }
            }
        }else
#endif
        if(J->TryGetArrayField(TEXT("parts"),Rows)) {
            FString Raw;
            FJsonSerializer::Serialize(J.ToSharedRef(),TJsonWriterFactory<>::Create(&Raw));
            FBlueprintTrack BP;
            if(!BP.Import(Raw)) continue;
            C=BP.Build();
            if(C.Gates.Num()>=2&&C.Length>=20)Templates.Add(Events.Num(),MoveTemp(Raw));
        } else if(J->TryGetArrayField(TEXT("gates"),Rows)) {
            double Scale=1;
            J->TryGetNumberField(TEXT("metresPerUnit"),Scale);
            bool YUp=false,Flip=false;
            J->TryGetBoolField(TEXT("yUp"),YUp);
            J->TryGetBoolField(TEXT("flipY"),Flip);
            for(auto& Row:*Rows) {
                const TArray<TSharedPtr<FJsonValue>>* Values;
                FVector P;
                if(!Row->TryGetArray(Values)||!ReadXYZ(*Values,P)) continue;
                if(YUp) Swap(P.Y,P.Z);
                if(Flip) P.Y=-P.Y;
                P*=Scale;
                if(P.Size()>24000) continue;
                double R=13;
                FString Vehicle;
                if(Values->Num()>3) (*Values)[3]->TryGetNumber(R);
                if(Values->Num()>4) (*Values)[4]->TryGetString(Vehicle);
                C.Add(P,FMath::Clamp(R*Scale,2.,230.),Vehicle);
                const TArray<TSharedPtr<FJsonValue>>* Velocity;
                if(Values->Num()>5&&(*Values)[5]->TryGetArray(Velocity)&&Velocity->Num()==2) {
                    double Forward=0,Up=0;
                    if((*Velocity)[0]->TryGetNumber(Forward)&&(*Velocity)[1]->TryGetNumber(Up))
                        C.Gates.Last().Launch=FVector2D(FMath::Clamp(Forward*Scale,0.,150.),FMath::Clamp(Up*Scale,0.,100.));
                }
            }
            J->TryGetBoolField(TEXT("closed"),C.Closed);
            C.Finish();
        } else {
            int32 Road=-1;
            if(!J->TryGetNumberField(TEXT("road"),Road) || !Island.Roads.IsValidIndex(Road)) continue;
            auto Line=Island.Roads[Road];
            const TArray<TSharedPtr<FJsonValue>>* Links;
            if(J->TryGetArrayField(TEXT("roadLinks"),Links))for(const auto& Extra:*Links){
                int32 Index=-1;
                if(!Extra->TryGetNumber(Index)||!Island.Roads.IsValidIndex(Index)||Line.IsEmpty())break;
                const auto& More=Island.Roads[Index];
                if(More.Num()<2)break;
                if(FVector::DistSquared(Line.Last(),More[0])<=9.) {
                    Line.Append(More.GetData()+1,More.Num()-1);
                    continue;
                }
                // A slip road can merge partway through a loop. Follow the
                // matching tangent around it, starting from the junction.
                if(Line.Num()<2||FVector::DistSquared(More.Last(),More[0])>4.)break;
                const int Span=More.Num()-1;
                int Join=0;
                for(int I=1;I<Span;++I)
                    if(FVector::DistSquared(Line.Last(),More[I])<FVector::DistSquared(Line.Last(),More[Join]))Join=I;
                if(FVector::DistSquared(Line.Last(),More[Join])>36.)break;
                const int Step=((Line.Last()-Line.Last(1))|(More[(Join+1)%Span]-More[(Join+Span-1)%Span]))>=0?1:-1;
                for(int I=1;I<=Span;++I)Line.Add(More[(Join+Span+I*Step)%Span]);
            }
            if(Line.Num()<2) continue;
            double Offset=0;
            if(J->TryGetNumberField(TEXT("roadOffset"),Offset)&&Offset>0.) {
                double Meters=0.;
                int First=0;
                while(First+2<Line.Num()&&Meters<Offset) {
                    Meters+=FVector::Dist(Line[First],Line[First+1]);
                    ++First;
                }
                if(First)Line.RemoveAt(0,First,EAllowShrinking::No);
            }
            double EndAt=0;
            if(J->TryGetNumberField(TEXT("roadLimit"),EndAt)&&EndAt>35) {
                double Length=0;
                for(int I=1;I<Line.Num();++I) {
                    Length+=FVector::Dist(Line[I-1],Line[I]);
                    if(Length>=EndAt){Line.SetNum(I+1);break;}
                }
            }
            double GateSize=Road==58?24.:(Road>=63&&Road<=65)?15.:19.,StepLength=0;
            J->TryGetNumberField(TEXT("roadGateRadius"),GateSize);
            J->TryGetNumberField(TEXT("roadGateStep"),StepLength);
            const float Radius=float(FMath::Clamp(GateSize,3.,70.));
            // Parallel start roads share sample indices, including at flyovers.
            // Select identical gates so neither line has a distance advantage.
            int32 TwinRoad=INDEX_NONE;
            if(J->TryGetNumberField(TEXT("oppositeRoad"),TwinRoad)) {
                if(!Island.Roads.IsValidIndex(TwinRoad)||Island.Roads[TwinRoad].Num()!=Line.Num())continue;
                C.Opposite=MakeShared<FCourse>();
            }
            auto AddRoadSample=[&](int I){
                C.Add(Line[I],Radius);
                if(C.Opposite)C.Opposite->Add(Island.Roads[TwinRoad][I],Radius);
            };
            AddRoadSample(0);
            int32 GroupId=0;J->TryGetNumberField(TEXT("group"),GroupId);
            bool Rally=GroupId==int32(EEvent::Rally);
            bool Technical=Road==59||Road==63||Road==64||Road==65||(Road>=71&&Road<=73)||(Road>=75&&Road<=82)||(Road>=88&&Road<=92);
            int Start=0;
            double Arc=0;
            for(int32 I=1;I<Line.Num()-1;++I) {
                Arc+=FVector::Dist(Line[I],Line[I-1]);
                const auto Exit=(Line[I+1]-Line[I-1]).GetSafeNormal2D();
                const double HeadingDot=(Line[Start+1]-Line[Start]).GetSafeNormal2D() | Exit;
                bool Due=StepLength>0?Arc>=FMath::Clamp(StepLength,12.,180.):Technical?Arc>=38.:Rally?(Arc>=72. || (Arc>=35. && HeadingDot<.88)):FVector::Dist(Line[I],C.Gates.Last().P)>82.;
                // Different stacked levels can share the finish's XY position.
                const bool EndRoom=StepLength>0
                    ? I<Line.Num()-6||FVector::Dist(Line[I],Line.Last())>12.
                    : FVector::Dist(Line[I],Line.Last())>25.;
                if(Due && EndRoom) {
                    AddRoadSample(I);Start=I;Arc=0;
                }
            }
            AddRoadSample(Line.Num()-1);
            // Leave the sampled road at its true end. A hand-placed set of
            // gates can continue a drive into open water or through the air.
            if(J->TryGetArrayField(TEXT("roadExit"),Rows))for(const auto& Row:*Rows) {
                const TArray<TSharedPtr<FJsonValue>>* V;
                FVector P;
                if(!Row->TryGetArray(V)||V->Num()<4||!ReadXYZ(*V,P)||P.Size()>24000.)continue;
                double Size=14;FString Change;
                if(!(*V)[3]->TryGetNumber(Size)||!FMath::IsFinite(Size))continue;
                if(V->Num()>=5)(*V)[4]->TryGetString(Change);
                if(FVector::DistSquared(C.Gates.Last().P,P)>4.)
                    C.Add(P,float(FMath::Clamp(Size,2.,230.)),Change);
            }
            J->TryGetBoolField(TEXT("closed"),C.Closed);
            C.Finish();
        }
        if(C.Gates.Num()<2||C.Length<20) continue;
        J->TryGetStringField(TEXT("title"),C.Title);
        J->TryGetStringField(TEXT("vehicle"),C.Vehicle);
        J->TryGetStringField(TEXT("description"),C.Description);
        J->TryGetBoolField(TEXT("bayArea"),C.BayArea);
        J->TryGetStringField(TEXT("tag"),C.Tag);
        int32 G=0,M=0;
        J->TryGetNumberField(TEXT("group"),G);
        J->TryGetNumberField(TEXT("mode"),M);
        J->TryGetNumberField(TEXT("laps"),C.Laps);
        C.Group=EEvent(FMath::Clamp(G,0,8));
        C.Mode=EMode(FMath::Clamp(M,0,23));
        // Distances keep authored swaps attached to their piece of road even
        // if gate spacing or the underlying road tessellation changes.
        if(J->TryGetArrayField(TEXT("roadChanges"),Rows)) {
            for(const auto& Row:*Rows) {
                const TArray<TSharedPtr<FJsonValue>>* Values;
                double At=0;FString Next;
                if(!Row->TryGetArray(Values)||Values->Num()!=2||!(*Values)[0]->TryGetNumber(At)||
                   !(*Values)[1]->TryGetString(Next)||Next.IsEmpty()||At<=0||At>=C.Length)continue;
                for(int I=1;I+1<C.Gates.Num();++I)if(C.Gates[I].Distance>=At) {
                    C.Gates[I].Change=Next;break;
                }
            }
        }
        RouletteMarkers(C);
        if(C.Tag==TEXT("pads")) {
            if(C.Mode!=EMode::Trial||!J->TryGetArrayField(TEXT("padGates"),Rows)||Rows->IsEmpty())continue;
            bool Valid=true;
            for(const auto& V:*Rows) {
                int32 I=0;
                if(!V->TryGetNumber(I)||I<1||!C.Gates.IsValidIndex(I)){Valid=false;break;}
                auto& Pad=C.Gates[I];
                Pad.Touchdown=true;
                Pad.Q=FRotator(-90,0,0).Quaternion();
                Pad.FixedRotation=true;
            }
            if(!Valid)continue;
        }
        if(C.Tag==TEXT("airshow")) {
            if((C.Mode!=EMode::Trial&&C.Mode!=EMode::Race)||!J->TryGetArrayField(TEXT("bankTargets"),Rows)||Rows->Num()!=C.Gates.Num())continue;
            bool Valid=true;
            for(int I=0;I<Rows->Num();++I) {
                double BankAngle=0;
                if(!(*Rows)[I]->TryGetNumber(BankAngle)||!FMath::IsFinite(BankAngle)||FMath::Abs(BankAngle)>180.){Valid=false;break;}
                C.Gates[I].BankTarget=BankAngle;
            }
            if(!Valid)continue;
        }
        if(C.Mode==EMode::Showdown) {
            auto Other=MakeShared<FCourse>();
            if(!J->TryGetStringField(TEXT("challenger"),Other->Vehicle)||!J->TryGetArrayField(TEXT("chase"),Rows))continue;
            Other->Title=C.Title;Other->Mode=C.Mode;Other->Closed=C.Closed;Other->Laps=C.Laps;
            for(const auto& Row:*Rows) {
                const TArray<TSharedPtr<FJsonValue>>* Values;
                FVector P;
                if(!Row->TryGetArray(Values)||!ReadXYZ(*Values,P)||P.Size()>24000)continue;
                double Radius=44;
                if(Values->Num()>3)(*Values)[3]->TryGetNumber(Radius);
                Other->Add(P,FMath::Clamp(Radius,2.,230.));
            }
            Other->Finish();
            if(Other->Gates.Num()<2||Other->Length<30)continue;
            Other->Group=Other->Gates[0].P.Z>22.?EEvent::Flight:Other->Gates[0].P.Z<2?EEvent::Marine:EEvent::City;
            C.Rival=MoveTemp(Other);
        }
        C.Laps=C.Closed?FMath::Clamp(C.Laps,1,30):1;
        if(C.Opposite){
            auto& B=*C.Opposite;
            B.Vehicle=C.Vehicle;B.Title=C.Title;B.Mode=C.Mode;B.Group=C.Group;
            B.Closed=C.Closed;B.Laps=C.Laps;B.Finish();
            if(C.Mode!=EMode::Breakaway||FMath::Abs(C.Length-B.Length)>.2f)continue;
        }
        int32 Minutes=0,Legs=0;
        if(J->TryGetNumberField(TEXT("minutes"),Minutes))C.Minutes=FMath::Clamp(Minutes,1,120);
        if(C.Mode==EMode::Duel && C.Tag==TEXT("rebound") && !C.Closed && C.Minutes &&
           J->TryGetNumberField(TEXT("legs"),Legs) && Legs>=2 && Legs<=64 && C.Gates.Num()<=160 &&
           J->TryGetArrayField(TEXT("swaps"),Rows) && !Rows->IsEmpty()) {
            auto Way=MakeShared<FReturnRoad>();
            Way->Legs=Legs;Way->Minutes=C.Minutes;Way->Line=MoveTemp(C.Gates);
            J->TryGetBoolField(TEXT("intercept"),Way->Intercept);
            int32 Sky=0;
            if(J->TryGetNumberField(TEXT("sky"),Sky)&&Sky>0&&Sky<=3) {
                Way->Sky=Sky;Way->SpanBridge();
            }
            for(auto& Entry:*Rows) {
                FString Car;
                if(Entry->TryGetString(Car)&&!Car.IsEmpty())Way->Cars.Add(Car);
            }
            if(Way->Cars.IsEmpty())continue;
            if(J->TryGetArrayField(TEXT("splits"),Rows)&&Rows->Num()==Way->Cars.Num()+1) {
                for(const auto& Time:*Rows) {
                    double Seconds;
                    if(!Time->TryGetNumber(Seconds)||Seconds<5||Seconds>500){Way->Splits.Reset();break;}
                    Way->Splits.Add(float(Seconds));
                }
            }
            C.Returns=Way;C.SetDuration(0);
        }
        Events.Add(MoveTemp(C));
    }
}
void FCatalog::Load(const FIsland& Island) {
    Events.Reset();Templates.Reset();
    FString Data;
    if(FFileHelper::LoadFileToString(Data,*(FPaths::ProjectContentDir()/TEXT("Data/Events.json")))) Read(Data,Island);
    if(Events.IsEmpty()) {
        FBlueprintTrack Track;Track.Generate(50,5,1,0,22);
        Events.Add(Track.Build());
    }
}
}
