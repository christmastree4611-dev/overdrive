#include "Navigation.h"
#include "DriveTow.h"
#include "Algo/Reverse.h"
#include "Session.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Texture2D.h"

namespace OD {
namespace Navigator {
static constexpr double Sample=10.;
static FVector2D XY(const FVector& P){return FVector2D(P.X,P.Y);}
static FIntPoint Cell(const FVector& P){return FIntPoint(FMath::FloorToInt(P.X/16.),FMath::FloorToInt(P.Y/16.));}
struct FVisit {
    int Id;
    float Cost;
    bool operator<(const FVisit& Other) const {return Cost<Other.Cost;}
};
}
void FNavigation::Build(const FSession& Game) {
    using namespace Navigator;
    const auto& Map=Game.Island;
    auto Add=[&](const TCHAR* Label,FVector P,float Angle=0,bool Harbor=false){
        Landmarks.Add({Label,P,FRotator(0,Angle,0).Quaternion(),-1,Harbor});
    };
    Add(TEXT("Sunset Mile"),{-520,-596,4.1});
    auto Street=[&](int RoadId,const TCHAR* Name,double X,double Y,bool Reverse=false){
        if(!Map.Roads.IsValidIndex(RoadId)||Map.Roads[RoadId].Num()<2)return;
        auto& Lane=Map.Roads[RoadId];int Best=0;
        const FVector Target(X,Y,0);
        for(int I=1;I<Lane.Num();++I)if(FVector::DistSquared2D(Lane[I],Target)<FVector::DistSquared2D(Lane[Best],Target))Best=I;
        const FVector Way=Lane[FMath::Min(Best+1,Lane.Num()-1)]-Lane[FMath::Max(0,Best-1)];
        Landmarks.Add({Name,Lane[Best]+FVector::UpVector*.17,(Reverse?-Way:Way).ToOrientationQuat()});
    };
    Street(130,TEXT("San Francisco   /   Golden Gate"),9400,-2260);
    Street(131,TEXT("Lombard Street"),11310,-600);
    Street(132,TEXT("Fisherman's Wharf"),11200,-1000);
    Street(146,TEXT("Painted Ladies"),10410,400);
    Street(144,TEXT("Chinatown"),11550,0);
    Street(143,TEXT("Transamerica Pyramid"),12000,-200);
    Street(142,TEXT("Coit Tower"),11820,-400);
    Street(145,TEXT("Ferry Building"),12510,200);
    Street(134,TEXT("Bay Bridge"),12800,800);
    Street(135,TEXT("Marin Headlands"),9400,-3460);
    Street(137,TEXT("Twin Peaks"),9600,1300);
    Street(133,TEXT("Nob Hill"),11000,200);
    Street(336,TEXT("Market Street"),11442,2224);
    Street(337,TEXT("Valencia Street"),11180,2920);
    Street(338,TEXT("Mission Street"),11400,3200);
    Street(340,TEXT("Castro Street"),10008,3204);
    Street(179,TEXT("London   /   Westminster"),-9504,631,true);
    Street(180,TEXT("Tower Bridge"),-7272,176);
    Street(181,TEXT("Charing Cross"),-9993,104);
    Street(182,TEXT("Piccadilly"),-10371,-117);
    Street(183,TEXT("Albion Crossing"),-5750,-370);
    Street(128,TEXT("Sakura Gardens"),6420,2550);
    Add(TEXT("Motor Gallery"),FShowroom::Exit(),90);
    Add(TEXT("Pearl Pier"),FCarMeet::Exit(),-90);
    if(Map.Roads.IsValidIndex(97))Add(TEXT("Eastport spillway"),{2820,600,4.14},90);
    if(Map.Roads.IsValidIndex(94))Add(TEXT("Northstar ferry"),{3168,360,6.55},-90);
    Add(TEXT("Drag strip"),{1050,0,4.1});
    Add(TEXT("Vector jumps"),{1100,336,4.12});
    Add(TEXT("Sky loop"),{1108,-320,4.16});
    Add(TEXT("Skid pad"),{1460,220,4.1});
    Add(TEXT("Crawl park"),{976,187,4.1},90);
    Add(TEXT("Inspection bay"),{1018,-135,5.32},90);
    Add(TEXT("Runway"),{-2320,0,4.1});
    Add(TEXT("Freight hangars"),{-2284,-370,4.1});
    Add(TEXT("Marina"),{842,-1160,.3},-90,true);
    const auto Road=[&](int I,const TCHAR* Name){
        if(Map.Roads.IsValidIndex(I)&&Map.Roads[I].Num()>1) {
            auto& L=Map.Roads[I];
            Landmarks.Add({Name,L[0],(L[1]-L[0]).GetSafeNormal2D().ToOrientationQuat()});
        }
    };
    Road(29,TEXT("Mirador Pass")); Road(33,TEXT("Grand Prix")); Road(30,TEXT("Cedar Ridge"));
    Road(31,TEXT("Ochre Basin")); Road(32,TEXT("Eastport")); Road(16,TEXT("Beltway"));
    Road(46,TEXT("Marina ramp"));
    Road(47,TEXT("Windward")); Road(48,TEXT("Salt Flats")); Road(49,TEXT("Cedar Headwall"));
    Road(50,TEXT("Kestrel Crossing")); Road(51,TEXT("Gale Caldera")); Road(52,TEXT("Sunstone"));
    Road(53,TEXT("Baywater"));
    Add(TEXT("Neon Park"),{400,246,4.1f});
    Road(54,TEXT("Mistral Air Station"));
    Road(55,TEXT("Helios Farm"));Road(57,TEXT("Lake approach"));
    Road(58,TEXT("Embankment Speedway"));Road(59,TEXT("Mistral Trial"));
    Road(71,TEXT("Frostline Pass"));Road(72,TEXT("Bracken trail"));Road(73,TEXT("Ice oval"));
    Road(66,TEXT("North Sound Express"));Road(68,TEXT("Sound approach"));Road(70,TEXT("Sable turnaround"));
    Road(75,TEXT("Tidal Link"));Road(76,TEXT("Sable flyover"));Road(77,TEXT("Airside return"));
    Road(79,TEXT("Prism Link")); Road(80,TEXT("Lumen Heights"));Road(81,TEXT("Neon Harbor"));Road(82,TEXT("Cable descent"));
    Road(87,TEXT("Lumen Marina"));
    Add(TEXT("Freight yard"),FTowWorld::Approach());Add(TEXT("Recovery depot"),FTowWorld::Approach(true));
    Add(TEXT("Skybank"),{-906,-911.5,4.14},180);
    Add(TEXT("Cable lower station"),FGondola::Entrance(0)-FVector(0,4,-.07),180);
    Add(TEXT("Cable summit"),{4926.89,3190.64,164.14},180);
    Add(TEXT("Whitepine lift"),FChairlift::Entrance(0)+FVector(5,0,.08),180);
    Road(89,TEXT("Whitepine")); Road(91,TEXT("Mirror Lakes"));
    if(Map.Roads.IsValidIndex(89)&&Map.Roads[89].Num()>1) {
        const auto& Trail=Map.Roads[89];
        Add(TEXT("Whitepine summit"),Trail.Last(),(Trail.Last(1)-Trail.Last()).Rotation().Yaw);
    }
    Road(63,TEXT("Highline circuit"));Road(64,TEXT("Highline approach"));
    Road(60,TEXT("Embankment Link"));Road(61,TEXT("Mistral Causeway"));Road(62,TEXT("Cedar Lift"));
    for(int I=0;I<FTram::Count;++I)Add(*(FString(TEXT("Metro   /   "))+FTram::Name(I)),FTram::Entrance(I)+FVector(0,12,0));
    Add(TEXT("Cedar Lake"),{-1520,786,.3},90,true);
    Add(TEXT("Half-pipe"),{1042,-491,4.1});
    Add(TEXT("West Mill"),{-400,151,4.13},180);
    Add(TEXT("Orbit Hall"),{447.6,-1,4.14},-90);
    Add(TEXT("Basalt Yard"),FQuarry::Start());
    Add(TEXT("Golden Vale"),FHarvestField::Start());
    Add(TEXT("Skyseed Field"),FVector(-3940,786,12.03));
    Road(109,TEXT("Tandem Cay"));
    Add(TEXT("Inversion   /   Aileron"),FInversion::Start(0));
    Add(TEXT("Inversion   /   Skyfold"),FInversion::Start(1));
    Add(TEXT("Inversion   /   Airlock"),FInversion::Start(2));
    Road(112,TEXT("Inversion Ring"));
    Add(TEXT("Crosswind eastbound"),{-3240,3860,FSpeedSector::Deck(-3240)+.11});
    Add(TEXT("Crosswind westbound"),{1890,3860,FSpeedSector::Deck(1890)+.11},180);
    Road(114,TEXT("Gale exit"));
    Road(116,TEXT("Tern Point kart track"));
    Road(117,TEXT("Tern motocross"));
    Add(TEXT("Tern Bowl"),{-4680,1252,10.75});
    Road(119,TEXT("Starling GP"));
    Road(121,TEXT("Mirador approach"));
    Road(122,TEXT("Mirador descent"));
    Road(123,TEXT("Belvedere viaduct"));
    Road(124,TEXT("Belvedere Downs"));
    Road(125,TEXT("Belvedere paddock"));
    Road(126,TEXT("East Lawn"));
    Road(127,TEXT("Belvedere Estate"));
    if(Map.Roads.IsValidIndex(127))Add(TEXT("Record museum"),{6240.,-242.,79.13},90);
    if(Map.Roads.IsValidIndex(126))Add(TEXT("Heritage meeting"),{6380,1140,32.14});
    Add(TEXT("Starling pit lane"),{4159,-3964,22.14});
    Add(TEXT("Ice testing"),{1950,-536,4.1});
    Add(TEXT("Gravel testing"),{1950,-506,4.1});
    if(Map.Roads.IsValidIndex(50)) {
        const auto& P=Map.Roads[50];
        if(P.Num()>1) Landmarks.Add({TEXT("Kestrel Summit"),P.Last(),(P[P.Num()-2]-P.Last()).GetSafeNormal2D().ToOrientationQuat()});
    }
    // Resample the centre lines so cross streets can connect even when the
    // two road meshes have no vertex in common. Keep stacked flyovers separate.
    TMap<FIntPoint,TArray<int32>> Index;
    auto Edge=[&](int A,int B) {
        if(A<0||B<0||A==B)return;
        Nodes[A].Adjacent.AddUnique(B);Nodes[B].Adjacent.AddUnique(A);
    };
    for(int K=0;K<Map.Roads.Num();++K) {
        if(K==65)continue; // A jump line is unsuitable for public navigation.
        auto& L=Map.Roads[K];if(L.Num()<2)continue;
        int Prev=-1,First=Nodes.Num();
        auto Vertex=[&](const FVector& P){
            if(Prev!=-1 && FVector::DistSquared(Nodes[Prev].P,P)<1.)return;
            int Id=Nodes.AddDefaulted();
            Nodes[Id].P=P;Nodes[Id].Road=K;
            Edge(Prev,Id);
            Prev=Id;
            const FIntPoint Key=Cell(P);
            for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y) {
                auto* List=Index.Find(Key+FIntPoint(X,Y));
                if(!List)continue;
                for(int J:*List) {
                    const auto& Other=Nodes[J];
                    if(Other.Road!=K&&FMath::Abs(Other.P.Z-P.Z)<2.6&&FVector::DistSquared2D(Other.P,P)<9.3*9.3)Edge(J,Id);
                }
            }
            Index.FindOrAdd(Key).Add(Id);
        };
        Vertex(L[0]);
        for(int I=1;I<L.Num();++I) {
            const int Steps=FMath::CeilToInt(FVector::Dist(L[I-1],L[I])/Sample);
            for(int J=1;J<=Steps;++J) Vertex(FMath::Lerp(L[I-1],L[I],double(J)/Steps));
        }
        if(FVector::DistSquared(L[0],L.Last())<12*12)Edge(First,Prev);
    }
}
void FNavigation::Terrain(const FIsland& Island) {
    if(Contours.IsValid())return;
    // One texture serves all zoom levels. Encode depth, gradients and contour
    // intervals from the same terrain function as the driveable world.
    constexpr int W=int(WorldX/20),H=int(WorldY/20);
    TArray<FColor> Pixels;
    Pixels.SetNumUninitialized(W*H);
    TArray<double> Previous;Previous.SetNumZeroed(W);
    auto Blend=[](FColor A,FColor B,double V){
        V=FMath::Clamp(V,0.,1.);
        return FColor(FMath::Lerp(double(A.R),double(B.R),V),FMath::Lerp(double(A.G),double(B.G),V),FMath::Lerp(double(A.B),double(B.B),V));
    };
    for(int Y=0;Y<H;++Y) {
        double Left=0;
        for(int X=0;X<W;++X) {
            const double Wx=MidX+(X+.5)*WorldX/W-WorldX*.5, Wy=(Y+.5)*WorldY/H-WorldY*.5;
            const double Height=Island.Terrain(Wx,Wy);
            FColor Color=Blend({14,34,53},{16,87,106},1+Height/61.);
            if(Height>.1) {
                Color=Blend({45,73,77},{81,113,94},Height/100.);
                if(Height>100.)Color=Blend(Color,{159,150,117},(Height-100.)/200.);
                if(Wx>820&&Wx<2760&&Wy>650&&Wy<2000)Color=Blend(Color,{150,105,65},.41);
                if(Wy<650&&Wy> -850&&FMath::Abs(Wx)<880)Color={61,70,86};
                if(Height<3.6) Color=Blend(Color,{212,173,103},.55);
                if(Height>8.) {
                    double Slope=FMath::Clamp((Height-Left+Height-Previous[X])*.024,-.38,.27);
                    if(FMath::FloorToInt(Height/32.)!=FMath::FloorToInt(Previous[X]/32.))Slope-=.16;
                    Color=Blend(Color,Slope>0?FColor(208,214,194):FColor(2,20,29),FMath::Abs(Slope));
                }
            }
            Previous[X]=Height;Left=Height;
            Pixels[Y*W+X]=Color;
        }
    }
    Contours.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor))));
    if(Contours.IsValid()) {
        Contours->AddressX=TA_Clamp;Contours->AddressY=TA_Clamp;
        Contours->SRGB=true;Contours->NeverStream=true;Contours->Filter=TF_Bilinear;
        Contours->UpdateResource();
    }
}
int FNavigation::Closest(const FVector& P) const {
    int Pick=-1;double Cost=DBL_MAX;
    for(int I=0;I<Nodes.Num();++I) {
        const FVector Gap=Nodes[I].P-P;
        const double D=Gap.SizeSquared()+Gap.Z*Gap.Z*6.;
        if(D<Cost){Cost=D;Pick=I;}
    }
    return Pick;
}
bool FNavigation::Route(const FVector& Begin,const FVector& End,const TSet<int32>* Avoid) {
    using namespace Navigator;
    Line.Reset();
    int A=Closest(Begin),B=Closest(End);
    if(A<0||B<0||FVector::DistSquared2D(Begin,Nodes[A].P)>150*150||FVector::DistSquared2D(End,Nodes[B].P)>185*185)return false;
    TArray<float> Score;Score.Init(FLT_MAX,Nodes.Num());Score[A]=0;
    TArray<int32> Prior;Prior.Init(-1,Nodes.Num());
    TArray<FVisit> Heap;Heap.HeapPush(FVisit{A,0});
    while(Heap.Num()) {
        FVisit Top;Heap.HeapPop(Top,EAllowShrinking::No);
        int Prev=Top.Id;
        if(Prev==B)break;
        if(Top.Cost>Score[Prev])continue;
        for(int Next:Nodes[Prev].Adjacent) {
            const float Weight=Avoid&&Avoid->Contains(Next)?1.68f:1.f;
            float Cost=Top.Cost+Weight*FVector::Dist(Nodes[Prev].P,Nodes[Next].P)+(Nodes[Prev].Road==Nodes[Next].Road?0:9);
            if(Cost<Score[Next]) {
                Score[Next]=Cost;Prior[Next]=Prev;
                Heap.HeapPush(FVisit{Next,Cost});
            }
        }
    }
    if(A!=B&&Prior[B]<0)return false;
    Line.Add(End);
    for(int I=B;I>=0;I=Prior[I]) {
        FVector V=Nodes[I].P;
        if(Line.Num()>=2) {
            const FVector Before=Line[Line.Num()-2],Here=Line.Last();
            if(FMath::PointDistToSegmentSquared(Here,Before,V)<.36)Line.Pop(EAllowShrinking::No);
        }
        Line.Add(V);
    }
    Line.Add(Begin);
    Algo::Reverse(Line);
    return true;
}
void FNavigation::Fix(FSession& Game) {
    const auto& Player=Game.Me();
    Line.Reset();
    OnRoad=!Player.Foot.Active&&!Player.V.Air()&&!Player.V.Sea()&&Route(Player.S.Pos,Target);
    if(!OnRoad)Line={Game.PlayerPosition(),Target};
    Distance=0;
    for(int I=1;I<Line.Num();++I)Distance+=FVector::Dist(Line[I-1],Line[I]);
    NextFix=Game.Total+.7f;
}
void FNavigation::Select(FSession& Game,const FMapSpot& Spot) {
    Active=true;Target=Spot.P;TargetEvent=Spot.Event;Name=Spot.Name;
    Fix(Game);
    if(Game.Bench)UE_LOG(LogTemp,Display,TEXT("OD_NAV road=%d nodes=%d line=%d distance=%.0f destination=%s"),OnRoad,Nodes.Num(),Line.Num(),Distance,*Name);
}
void FNavigation::Places(const FSession& Game) {
    if(Category==0) {Spots=Landmarks;return;}
    Spots.Reset();
    for(int I=0;I<Game.Library.Events.Num();++I) {
        const auto& Event=Game.Library.Events[I];
        if(Event.Gates.IsEmpty()||int(Event.Group)!=Category-1)continue;
        const auto& G=Event.Gates[0];
        Spots.Add({Event.Title,G.P,G.Q,I});
    }
}
void FSession::MapRows() {
    if(!Nav)return;
    Nav->Places(*this);
    for(const auto& Spot:Nav->Spots) {
        Rows.Add(Spot.Name);
        const float Gap=FVector::Dist(PlayerPosition(),Spot.P);
        Values.Add(Gap<1000?FString::Printf(TEXT("%.0f m"),Gap):FString::Printf(TEXT("%.1f km"),Gap/1000.f));
    }
}
void FSession::StartEventSetup(int32 Choice) {
    if(!Library.Events.IsValidIndex(Choice))return;
    if(Online&&!Hosting){Notify(TEXT("The host chooses a race"));return;}
    if(Online&&Library.Events[Choice].SoloJob()){Notify(TEXT("This job is for one driver"));return;}
    if(Choice!=Event)StartChoice=0;
    Event=Choice;CombatRule=0;
    if(Race) FreeDrive();
    SetupVehicle=Id(Library.Events[Event].Vehicle);
    Lobby.Runner=Library.Events[Event].Tag==TEXT("escape")?0:1;
    if(!(Group==9&&Library.Events[Event].Minutes)&&!(Group==10&&Library.Events[Event].BayArea)&&!(Group==11&&Library.Events[Event].Tag==TEXT("london"))&&!(Group==12&&Library.Events[Event].Tag==TEXT("wallseries")))Group=int(Library.Events[Event].Group);
    Toast=0;Menu(EScreen::Setup);
}
void FSession::MapAction(int32 By,bool Accept) {
    if(!Nav)return;
    if(By) {
        for(int I=0;I<10;++I) {
            Nav->Category=(Nav->Category+By+10)%10;Cursor=0;Refresh();
            if(MenuSize)break;
        }
        return;
    }
    if(!Accept||!Nav->Spots.IsValidIndex(Cursor))return;
    const auto& Spot=Nav->Spots[Cursor];
    if(Spot.Event>=0){StartEventSetup(Spot.Event);return;}
    if(Spot.Harbor&&!Me().V.Sea()&&Me().V.Kind!=EKind::Amphibian)Choose(Id(TEXT("surge")));
    if(!Spot.Harbor&&Me().V.Sea())Choose(0);
    FVector P=Spot.P;
    if(!Spot.Harbor) {
        // At an interchange or under a roof, use the selected deck first.
        const auto Ground=Island.Probe(P+FVector::UpVector*1.4,FVector::DownVector,4.4f);
        P.Z=(Ground.Hit&&Ground.Normal.Z>.45&&Ground.Surface!=ESurface::Water?Ground.Point.Z:Island.HeightAt(P.X,P.Y))+.23;
    }
    Warp(P,Spot.Q);
    Nav->NextFix=0;Menu(EScreen::Drive);Notify(Spot.Name);
}
void FSession::NavTick() {
    if(!Nav)return;
    auto& N=*Nav;
    FVector P=PlayerPosition();
    if(N.Active) {
        if(FVector::Dist(P,N.Target)<19.) {
            Notify(TEXT("Arrived   /   ")+N.Name);
            N.Active=false;N.Line.Reset();Tone(880,.2f);
        } else if(Total>N.NextFix)N.Fix(*this);
    }
    N.Nearby=-1;
    if(Online&&!Hosting)return;
    double Best=50*50;
    for(int I=0;I<Library.Events.Num();++I) {
        const auto& C=Library.Events[I];
        const double Dist=FVector::DistSquared(P,C.Gates[0].P);
        if(Dist<Best){Best=Dist;N.Nearby=I;}
    }
}
}
