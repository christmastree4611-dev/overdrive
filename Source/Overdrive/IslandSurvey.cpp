#include "IslandSurvey.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

namespace OD::Aurora::Survey
{
namespace {
struct FStreet {FString Name;TArray<FVector2f> Nodes;TArray<uint8> Kerbs;};
struct FParcel {FVector2f Vert[3];float Park;};
struct FAtlas {
    float North[21][15]={},South[129][131]={};
    TArray<FStreet> Streets;
    TArray<FParcel> Blocks;
    TArray<FFrontage> Lots;
    TArray<FVector2f> Canopy;
    FAtlas() {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/CitySurvey.bin")))) {
            UE_LOG(LogTemp,Error,TEXT("Missing CitySurvey.bin"));return;
        }
        FMemoryReader Data(Bytes);
        uint32 Magic=0,Count=0,Triangles=0,Sites=0,Plants=0;
        Data<<Magic<<Count<<Triangles<<Sites<<Plants;
        if(Magic!=0x42524653||Count>1000||Triangles>100000||Sites>30000||Plants>30000)return;
        Data.Serialize(North,sizeof(North));Data.Serialize(South,sizeof(South));
        for(uint32 K=0;K<Count;++K){
            ANSICHAR Name[41]={};uint32 N=0;
            Data.Serialize(Name,40);Data<<N;
            if(N<2||N>30000||int64(N)*9>Data.TotalSize()-Data.Tell()){Streets.Reset();return;}
            FStreet& Road=Streets.AddDefaulted_GetRef();Road.Name=ANSI_TO_TCHAR(Name);
            Road.Nodes.SetNumUninitialized(N);Data.Serialize(Road.Nodes.GetData(),N*8);
            Road.Kerbs.SetNumUninitialized(N);Data.Serialize(Road.Kerbs.GetData(),N);
        }
        static_assert(sizeof(FParcel)==28&&sizeof(FFrontage)==24&&sizeof(FVector2f)==8);
        if(Data.TotalSize()-Data.Tell()!=Triangles*28+Sites*24+Plants*8){Streets.Reset();return;}
        Blocks.SetNumUninitialized(Triangles);Data.Serialize(Blocks.GetData(),Triangles*28);
        Lots.SetNumUninitialized(Sites);Data.Serialize(Lots.GetData(),Sites*24);
        Canopy.SetNumUninitialized(Plants);Data.Serialize(Canopy.GetData(),Plants*8);
        UE_LOG(LogTemp,Display,TEXT("OD_SURVEY streets=%d lots=%d trees=%d"),Streets.Num(),Lots.Num(),Canopy.Num());
    }
};
const FAtlas& Grid(){static const FAtlas Data;return Data;}
FVector Point(double X,double Y){return {X,Y,Level(X,Y)};}
FVector Point(FVector2f P){return Point(P.X,P.Y);}
}
TConstArrayView<FFrontage> Buildings(){return Grid().Lots;}
TConstArrayView<FVector2f> Trees(){return Grid().Canopy;}
double Contour(int Col,int Row){return Grid().North[Col][Row];}
bool Covers(double X,double Y){return X>=9591&&X<=12209&&Y>=1951&&Y<=4529;}
double Level(double X,double Y) {
    const auto& H=Grid().South;
    double U=FMath::Clamp((X-9600.)*.05,0.,130.),V=FMath::Clamp((Y-1960.)*.05,0.,128.);
    const int I=FMath::Min(129,int(U)),J=FMath::Min(127,int(V));
    U-=I;V-=J;
    const double A=H[J][I],B=H[J][I+1],C=H[J+1][I+1],D=H[J+1][I];
    return V<U?A+(B-A)*U+(C-B)*V:A+(D-A)*V+(C-D)*U;
}
double Bed(double X,double Y,FVector* Normal) {
    if(Normal)*Normal=FVector(Level(X-1.,Y)-Level(X+1.,Y),Level(X,Y-1.)-Level(X,Y+1.),2.).GetSafeNormal();
    return Level(X,Y)-.6;
}
void Build(FCity& City) {
    const auto& S=Grid();
    if(!S.Streets.Num())return;
    TGuardValue<int32> Save(City.Detail,0);
    const auto Road=RGB(0x555258),Kerb=RGB(0xBFB7A9),Leaf=RGB(0x678551);
    // Identical diagonal in rendering, suspension queries and the traffic graph.
    for(int I=-1;I<=130;++I)for(int J=-1;J<=128;++J) {
        const double X=9600.+I*20.,Y=1960.+J*20.;
        auto At=[](double A,double B){return Point(FMath::Clamp(A,9591.,12209.),FMath::Clamp(B,1951.,4529.));};
        const FVector A=At(X,Y),B=At(X+20,Y),C=At(X+20,Y+20),D=At(X,Y+20);
        City.D.Floor(A,B,C,D);City.Quad(A,B,C,D,Road,EMat::Road);
        if(I==-1||J==-1||I==130||J==128) {
            auto Face=[&](FVector P,FVector Q){City.Quad(P,Q,Q-Up(10.),P-Up(10.),RGB(0x685D52));};
            if(I==-1)Face(D,A);
            if(J==-1)Face(A,B);
            if(I==130)Face(B,C);
            if(J==128)Face(C,D);
        }
    }
    for(const auto& Block:S.Blocks) {
        const FVector A=Point(Block.Vert[0])+Up(.125),B=Point(Block.Vert[1])+Up(.125),C=Point(Block.Vert[2])+Up(.125);
        City.D.Face(A,B,C,Block.Park?ESurface::Grass:ESurface::Asphalt);
        City.Tri(A,B,C,Block.Park?Leaf:Kerb);
    }
    auto Register=[&](const TArray<FVector>& Path,double Width){
        City.Map.Roads.Add(Path);City.Map.RoadWidths.Add(Width);
    };
    for(double X:{10200.,11600.}) {
        TArray<FVector> Path;
        for(int Y=1800;Y<=1960;Y+=5)Path.Add({X,double(Y),6.});
        Register(Path,18.);
        const FVector P(X,1810.,6.),Q(X,1951.,6.),Across(9.,0.,0.);
        City.D.Floor(P-Across,P+Across,Q+Across,Q-Across);
        City.Quad(P-Across,P+Across,Q+Across,Q-Across,Road,EMat::Road);
        City.Box((P+Q)*.5-Up(.72),FVector(18.,141.,1.38),Kerb);
        for(double Side:{-1.,1.}) {
            City.Solid((P+Q)*.5+Across*Side+Up(.37),FVector(.38,141.,.8),RGB(0x929DA3));
            City.RoadLine(P+Across*(.019*Side)+Up(.031),Q+Across*(.019*Side)+Up(.031),.13,RGB(0xFFBD26));
        }
        if(City.Owner)City.Board(P+Up(6.5),FVector(0,-1,0),12.,2.,TEXT("MISSION"),RGB(0x07533D),RGB(0xFFFFFF));
        for(double Side:{-1.,1.})City.Pole(P+Across*Side,P+Across*Side+Up(6.4),.13,.12,Kerb,6);
        City.Pole(P-Across+Up(6.4),P+Across+Up(6.4),.15,.15,Kerb,6);
    }
    const TCHAR* Main[]={TEXT("Market St"),TEXT("Valencia St"),TEXT("Mission St"),TEXT("18th St"),TEXT("Castro St"),TEXT("16th St")};
    TArray<int> Order;
    for(auto Name:Main) {
        int Best=-1;
        for(int I=0;I<S.Streets.Num();++I)if(S.Streets[I].Name==Name&&(Best<0||S.Streets[I].Nodes.Num()>S.Streets[Best].Nodes.Num()))Best=I;
        if(Best>=0)Order.Add(Best);
    }
    for(int I=0;I<S.Streets.Num();++I)Order.AddUnique(I);
    for(int K=0;K<Order.Num();++K) {
        const auto& Street=S.Streets[Order[K]];
        TArray<FVector> Line;
        for(auto P:Street.Nodes)Line.Add(Point(P));
        Register(Line,15.2);
        if(!City.Owner)continue;
        City.Detail=1;
        for(int I=1;I<Line.Num();++I) {
            const auto A=Line[I-1],B=Line[I];
            const auto Heading=(B-A).GetSafeNormal2D();
            if((B-A).Size2D()<.2)continue;
            const auto R=Right(Heading);
            if(K<6) {
                for(double Side:{1.,-1.}) {
                    const auto D=R*(Side*.18)+Up(.055);
                    City.RoadLine(A+D,B+D,.13,RGB(0xE6AE28));
                }
            } else if(I%2)City.RoadLine(A+Up(.055),FMath::Lerp(A,B,.55)+Up(.055),.14,RGB(0xF0DFAB));
            const uint8 Edges=Street.Kerbs[I-1];
            if(K<6&&(Edges&2)) {
                const FVector Start=A+Heading*1.95;
                for(int Stripe=-6;Stripe<=6;++Stripe) {
                    const auto P=Start+R*(Stripe*1.03);
                    const auto End=P+Heading*2.9;
                    City.RoadLine(Point(P.X,P.Y)+Up(.078),Point(End.X,End.Y)+Up(.078),.52,RGB(0xE1DFD5));
                }
            }
            if(I%14==7&&(Edges&1)) {
                const auto Post=A+R*9.35;
                const auto Base=Point(Post.X,Post.Y);
                City.Pole(Base,Base+Up(6.4),.096,.064,RGB(0x37414B),6);
                City.Pole(Base+Up(6.4),Base+Up(6.9)-R*2.,.07,.043,RGB(0x37414B),5);
                City.Box(Base+Up(6.83)-R*2.,FVector(.48,1.,.13),RGB(0xFFE6C0),EMat::Lamp,Heading);
                if(K<6&&I%28==7)City.Board(Base+Up(3.75),-Heading,3.1,.48,*Street.Name.ToUpper(),RGB(0x12623F),RGB(0xFFFFFF));
            }
        }
    }
}
}
