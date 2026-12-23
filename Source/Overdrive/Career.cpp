#include "Career.h"
#include "Arena.h"
#include "Session.h"
#include "OverdriveGame.h"

namespace OD {
int FChampionship::Rank(int Seat) const {
    int N=1;
    for(int J=0;J<8;++J)if(Points[J]>Points[Seat]||(Points[J]==Points[Seat]&&Wins[J]>Wins[Seat]))++N;
    return N;
}
void FChampionship::Reset() {
    Round=0;++Starts;
    for(int I=0;I<8;++I){Points[I]=0;Wins[I]=0;}
}
void FDriverBook::Build(const FSession& G) {
    Cups.Reset();
    auto Tour=[&](const TCHAR* ID,const TCHAR* Title0,const TCHAR* Pitch,std::initializer_list<int> Rounds) {
        FChampionship C;C.Id=ID;C.Title=Title0;C.Description=Pitch;
        for(int I:Rounds) {
            if(!G.Library.Events.IsValidIndex(I))return;
            C.Races.Add(I);
        }
        Cups.Add(MoveTemp(C));
    };
    Tour(TEXT("ignition"),TEXT("First Light"),TEXT("A drag launch, a city sprint and a fast lap across the skyline."),{8,0,10});
    Tour(TEXT("club"),TEXT("Club Championship"),TEXT("Street machinery through downtown, the port and the airfield."),{1,5,2,134});
    Tour(TEXT("speedway"),TEXT("Grand Prix"),TEXT("Draft the high banks, cross the channel and take the airport circuit."),{133,140,4});
    Tour(TEXT("airtime"),TEXT("High Society"),TEXT("Magnetic loops, shifting banks and an exposed container skyway."),{12,54,132,66});
    Tour(TEXT("Tide"),TEXT("Deep Current"),TEXT("A mixed fleet on the waves and beneath them."),{40,41,139,73});
    Tour(TEXT("Loose"),TEXT("Gravel Trophy"),TEXT("One roadbook for volcanic rock, pines and desert sand."),{125,127,128,126});
    Tour(TEXT("cross"),TEXT("Change of Pace"),TEXT("Ground, sea and air transitions. Get ready to change machines."),{22,88,86,131});
    Tour(TEXT("wings"),TEXT("Altitude Club"),TEXT("Sweep past the mountain ridges and skim the rooftops."),{35,122,124,37});
    Tour(TEXT("rings"),TEXT("Last Standing"),TEXT("Take the beacon, defend the edge and finish in the demolition bowl."),{136,135,138});
    Tour(TEXT("hazard"),TEXT("Wrong Side"),TEXT("Three rounds of oncoming traffic and a final vehicle lottery."),{29,30,93,95});
    Tour(TEXT("coast"),TEXT("Island Marathon"),TEXT("Five long stages across the highway, coast and rally districts."),{3,126,129,140,81});
    Tour(TEXT("tidelands"),TEXT("Sea to Street"),TEXT("Buoys, shoals, slipways and one deep dive at sunset."),{220,203,238,219});
    Tour(TEXT("aerial"),TEXT("Sky Festival"),TEXT("Ribbons of smoke, a jet suit descent and a supersonic finish."),{236,237,240,226});
    Tour(TEXT("inversion"),TEXT("Vertigo"),TEXT("A suction racer, two spirals and the longest plunge in the sky."),{239,242,172,246});
    Tour(TEXT("lights"),TEXT("Lights of Lumen"),TEXT("Start by the pier. Tour Lumen and return via six different vehicles."),{233,207,208,209,249});
    Tour(TEXT("master"),TEXT("Port Aurora Masters"),TEXT("A five-round test ending in the eight-vehicle transformation run."),{134,132,43,71,130});
    Tour(TEXT("belvedere"),TEXT("Heritage Festival"),TEXT("Climb to the record hall, take the County Trophy to the Downs and drive seven eras of racing history."),{322,320,318,323});
    Tour(TEXT("grandtour"),TEXT("Endurance Tour"),TEXT("Two Grand Prix circuits and the five-lap final at Belvedere. Plan your tyres and pit stops."),{306,316,317});
    Tour(TEXT("bay"),TEXT("San Francisco Cup"),TEXT("Over the bridge to Marin, through the city hills and out to Yerba Buena."),{339,344,342,341,343});
}
int FDriverBook::Threshold(int N) const {
    int I=FMath::Clamp(N-1,0,99);
    return 250*I+45*I*I;
}
int FDriverBook::Level() const {
    int N=1;while(N<100&&XP>=Threshold(N+1))++N;
    return N;
}
float FDriverBook::Progress() const {
    int N=Level();
    return N>=100?1.f:float(XP-Threshold(N))/(Threshold(N+1)-Threshold(N));
}
FString FDriverBook::Title() const {
    int N=Level();
    return N>=36?TEXT("AURORA LEGEND"):N>=25?TEXT("CHAMPION"):N>=17?TEXT("PRO DRIVER"):N>=10?TEXT("SPECIALIST"):N>=5?TEXT("CHALLENGER"):N>=2?TEXT("CLUB DRIVER"):TEXT("ROOKIE");
}
int FDriverBook::Crowns() const {
    int N=0;for(auto& Cup:Cups)if(Cup.Best==1)++N;
    return N;
}
int FDriverBook::Awards() const {
    int N=0;for(auto& H:History)if(H.Value.Medal==3)++N;
    return N;
}
FString FDriverBook::MedalLabel(int I) const {
    return I>=3?TEXT("GOLD"):I==2?TEXT("SILVER"):I==1?TEXT("BRONZE"):TEXT("");
}
FString FDriverBook::CardKey(const FCourse& C,int Laps,int Gates,int Recovery) const {
    return FString::Printf(TEXT("%08X_%02d_%d%d"),FCrc::StrCrc32(*C.Title),Laps,Gates,Recovery)+(DriftMode(C.Mode)?TEXT("_links"):TEXT(""));
}
void FDriverBook::Leave(FSession& G) {
    if(Active()) {
        G.VehicleRule=OldField;G.GateRule=OldGates;G.RecoveryRule=OldPenalty;
        G.CombatRule=OldCombat;G.Stock=OldStock;
        G.Selected=PreviousChoice;
    }
    Running=-1;InRace=false;
}
void FDriverBook::Start(FSession& G,int Choice) {
    if(!Cups.IsValidIndex(Choice)||G.Online)return;
    if(Active()&&Running!=Choice)Leave(G);
    auto& Cup=Cups[Choice];
    if(!Active()) {
        PreviousChoice=G.Selected;
        OldField=G.VehicleRule;OldGates=G.GateRule;OldPenalty=G.RecoveryRule;
        OldCombat=G.CombatRule;OldStock=G.Stock;
    }
    if(Cup.Complete()||!Cup.Round)Cup.Reset();
    Running=Choice;
    InRace=true;
    G.VehicleRule=1;G.Stock=true;G.GateRule=G.RecoveryRule=G.CombatRule=0;
    G.Event=Cup.Races[Cup.Round];
    if(Cup.Id==TEXT("belvedere")&&G.Event!=323)G.VehicleRule=0;
    G.Selected=G.Id(G.Library.Events[G.Event].Vehicle);
    G.BeginRace(G.Event);
}
void FDriverBook::ResultAction(FSession& G,int Choice) {
    if(!Active())return;
    const int Pick=Running;
    if(Choice==3&&G.Tape){G.Review();return;}
    if(Choice==0) {Start(G,Pick);return;}
    G.FreeDrive();
    if(Choice!=2)G.Menu(EScreen::Championship,Pick);
}
void FDriverBook::ProcessRows(FSession& G) {
    for(auto& C:Cups) {
        G.Rows.Add(C.Title);
        if(G.Online)G.Values.Add(FString::Printf(TEXT("%d rounds"),C.Races.Num()));
        else if(C.Complete())G.Values.Add(FString::Printf(TEXT("P%d   /   Again"),C.Rank(0)));
        else if(C.Round)G.Values.Add(FString::Printf(TEXT("Resume   %d/%d"),C.Round+1,C.Races.Num()));
        else G.Values.Add(FString::Printf(TEXT("%d rounds"),C.Races.Num()));
    }
}
}
