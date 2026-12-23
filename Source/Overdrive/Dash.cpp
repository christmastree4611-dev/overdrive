#include "DashShared.h"
#include "BayMenu.h"
#include "RaceDisplay.h"
#include "RaceRadar.h"
#include "DriveTow.h"
#include "IslandEditor.h"
#include "AbilityGuide.h"
#include "Airshow.h"
#include "Navigation.h"
#include "Arena.h"
#include "DriveLaunch.h"
#include "LapBook.h"
namespace OD {
void FSession::Draw(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    float W=D.W, B=D.Ht, Mid=W*.5f;
    auto& R=Exhibiting()?Exhibit:Racers[ViewSeat()]; auto& S=R.S;auto& V=R.V;
    Buttons.Reset();
    if(Screen==EScreen::Creator&&Survey){SurveyHUD(H,Canvas);return;}
    if(Screen==EScreen::Creator&&Draft.OnMap&&!NamingTrack){Chart().Draw(*this,H,Canvas);return;}
    if(Flash>0)D.Box(0,0,W,B,FLinearColor(.43,.76,1,.38*Flash));
    if(Screen==EScreen::FinishCamera){FinishHUD(H,Canvas);return;}
    if(Screen==EScreen::Spectate) {
        auto& Focus=Racers[ViewSeat()];
        D.Box(Mid-285,40,570,104,Panel);
        D.Text(TEXT("SPECTATE    /    ")+Focus.Name+TEXT("    /    ")+Focus.V.Name,Mid,54,25,Mint,.5,520);
        D.Text(Focus.Done?Time(Focus.Time):FString::Printf(TEXT("Gate %d / %d       %.0f km/h"),Focus.Next,CourseFor(Focus).Gates.Num()-1,Focus.S.Speed*3.6f),Mid,93,21,White,.5);
        D.Text(TEXT("A / D   Change driver      C   Camera      ESC   Standings"),Mid,B-64,20,White,.5);
    } else if(Screen==EScreen::Replay) {
        if(CleanReplay)return;
        D.Box(45,38,336,92,Panel);
        D.Box(W-355,38,310,92,Panel);
        D.Text(ReplayLens(),W-63,53,23,Mint,1,279);
        FString Stat=FString::Printf(TEXT("%.0f km/h     /     %s"),S.Speed*3.6f,*Route.Title);
        if(Arena&&Arena->Mode==EMode::Football)Stat=FString::Printf(TEXT("LAGOON    %d   -   %d    EMBER"),Arena->Goals[0],Arena->Goals[1]);
        D.Text(Stat,W-63,90,18,White,1,280);
        D.Text(TEXT("REPLAY   /   ")+Racers[Watch].Name,61,53,24,Mint);
        D.Text(Racers[Watch].V.Name,61,90,21,White);
        if(PlaybackControls) {
            const FControls& C=R.Input;
            D.Box(45,135,336,67,Panel);
            D.Text(V.Pedals()?TEXT("PEDAL"):TEXT("GAS"),61,144,15,Ash);
            D.Bar(119,150,98,7,C.Gas,Mint);
            D.Text(C.Handbrake?TEXT("LOCK"):TEXT("BRAKE"),61,172,15,C.Handbrake?Lemon:Ash);
            D.Bar(119,178,98,7,C.Handbrake?1.f:C.Brake,Hot);
            D.Text(V.Air()?TEXT("BANK"):TEXT("STEER"),300,144,15,Ash,.5f);
            const float Axis=FMath::Clamp(V.Air()?C.Roll:C.Turn,-1.f,1.f);
            D.Box(241,178,118,7,Dim(White,.18));
            D.Box(299,175,2,13,Ash);
            D.Box(296+Axis*56,174,8,15,Lemon);
        }
        D.Box(Mid-397,B-108,794,74,Panel);
        D.Text(Time(FilmHead)+TEXT("   /   ")+Time(FilmLength),Mid-376,B-97,19,White);
        D.Text(FilmPause?TEXT("PAUSED"):FString::Printf(TEXT("%.2fx"),FilmSpeed),Mid+370,B-97,19,Lemon,1);
        D.Bar(Mid-373,B-72,746,4,FilmHead/FMath::Max(.01f,FilmLength),Mint);
        D.Text(TEXT("Space  Pause    A / D  Seek    W / S  Speed    Tab  Driver    C  Camera    Q / E  Shots    [ ]  Highlights    F1  Hide    Esc  Back"),Mid,B-59,15,White,.5,762);
    } else if(Screen==EScreen::Drive) {
        if(R.Foot.Active) {if(TramLine<0)R.Foot.Draw(*this,H,Canvas);TramHUD(H,Canvas);}
        else {
        const bool Full=Opt.Telemetry||Arena.IsValid();
        const float X=W-321, Y=Race&&!Arena?(Full?B-358:B-202):Full?B-187:B-81;
        const bool Staging=Race&&!Rolling()&&Count>0&&GridLaunch::Eligible(V,S);
        if(Full) {
        D.Box(X,Y,276,146,Dim(Ink,.82));
        D.Box(X,Y,5,146,S.Boosting?Mint:Lemon);
        D.Text(FString::Printf(TEXT("%03d"),FMath::RoundToInt(S.Speed*(Opt.Units?2.23694f:3.6f))),X+17,Y+1,85,White,0,149);
        D.Text(Opt.Units?TEXT("MPH"):TEXT("KM/H"),X+201,Y+51,16,Ash,1,38);
        D.Box(X+211,Y+18,46,49,S.ShiftDenied>0?Hot:S.Manual?Mint:Lemon);
        D.Text(V.Air()?TEXT("A"):V.Sea()?TEXT("S"):S.Gear<0?TEXT("R"):Num(S.Gear),X+234,Y+21,39,Ink,.5);
        const float Rev=Staging?S.LaunchCharge:S.Rpm/V.Redline;
        for(int J=0;J<34;++J) {
            const bool Ideal=Staging&&FMath::Abs((J+.5f)/34.f-GridLaunch::Sweet(V))<GridLaunch::Band;
            const bool Lit=J/34.f<Rev;
            D.Box(X+20+J*7,Y+86,5,12,Ideal?(Lit?Mint:Dim(Mint,.57f)):Lit?(J>28?Hot:White):Dim(White,.2));
        }
        } else if(!Race||S.Manual) {
            const float Low=Race?B-240:B-70;
            const float Offset=Race?302.f:0.f;
            D.Box(W-160-Offset,Low,136,47,Dim(Ink,.48f));
            D.Text(Num(FMath::RoundToInt(S.Speed*(Opt.Units?2.23694f:3.6f))),W-94-Offset,Low+3,38,White,1,62);
            D.Text(Opt.Units?TEXT("MPH"):TEXT("KM/H"),W-86-Offset,Low+21,14,White,0,35);
            D.Text(V.Air()?TEXT("A"):V.Sea()?TEXT("S"):S.Gear<0?TEXT("R"):Num(S.Gear),W-33-Offset,Low+12,22,Mint,1);
        }
        if(Staging||S.LaunchTime>0) {
            const bool Target=GridLaunch::Ready(S,V);
            const float Left=Mid-166,Top=B-177;
            D.Box(Left,Top,332,74,Panel);
            D.Text(Staging?(Target?TEXT("HOLD HERE"):TEXT("AIM FOR GREEN")):Target?TEXT("PERFECT START"):TEXT("LAUNCHED"),Left+16,Top+10,19,Target?Mint:White,0,178);
            const float Reading=S.LaunchCharge;
            const auto Label=GridLaunch::Electric(V)?FString::Printf(TEXT("%.0f%%   EV"),Reading*100):FString::Printf(TEXT("%.0f RPM"),Reading*V.Redline);
            D.Text(Label,Left+315,Top+10,18,Ash,1,125);
            D.Box(Left+16,Top+45,300,10,Dim(Ash,.27));
            D.Box(Left+16+(GridLaunch::Sweet(V)-GridLaunch::Band)*300,Top+45,600*GridLaunch::Band,10,Mint);
            D.Box(Left+13+Reading*300,Top+39,6,22,Target?White:Lemon);
        }
        if(Full){
        D.Text(V.Pedals()?TEXT("SPRINT"):TEXT("BOOST"),X+19,Y+111,17,Mint);
        D.Bar(X+89,Y+116,169,7,V.Pedals()?S.Sprint:S.Boost,Mint);
        if(Opt.Damage&&S.Damage>.008f&&(V.Kind==EKind::Car||V.Kind==EKind::Amphibian||V.Kind==EKind::Bike)) {
            const float Centre=X-132,Top=Y+1;
            const bool Two=V.Kind==EKind::Bike&&V.Ability!=TEXT("sidecar");
            const auto Power=S.DriveHealth(V);
            const FLinearColor Alert(1,.12,.035);
            D.Box(X-179,Y,171,146,Dim(Ink,.91f));
            D.Box(X-179,Y,171,3,Power<.72f?Alert:Lemon);
            D.Text(TEXT("CONDITION"),X-164,Top+11,16,Ash);
            D.Box(Centre-(Two?3:15),Top+47,Two?6:30,65,Dim(Ash,.42));
            if(!Two) {
                D.Box(Centre-12,Top+42,24,74,Dim(Ash,.36));
                D.Box(Centre-12,Top+62,24,35,Panel);
                D.Box(Centre-10,Top+65,20,9,Dim(Ash,.42));
                D.Box(Centre-10,Top+89,20,6,Dim(Ash,.42));
            }
            bool Blowout=false;
            for(int Axle=0;Axle<2;++Axle) {
                const float Hub=Top+55+Axle*49;
                for(int Side=0;Side<(Two?1:2);++Side) {
                    const int Corner=Axle*2+Side;
                    const float Wear=S.Bend(Corner);
                    const bool Flat=V.Kind!=EKind::Bike&&V.HasTyres()&&S.Puncture(Corner)>.5f;
                    Blowout|=Flat;
                    const float TX=Centre+(Two?0.f:Side?23.f:-23.f);
                    D.Box(TX-5,Hub-10,10,20,Flat?Alert:Wear>.48f?Hot:Wear>.05f?Lemon:Mint);
                    if(Flat) {
                        for(int Sign:{-1,1})D.Line(TX-4,Hub-Sign*7,TX+4,Hub+Sign*7,White,2);
                    } else if(Wear>0)D.Box(TX-3,Hub-8,6,16*Wear,Ink);
                }
            }
            for(int I=0;I<2;++I) {
                const float Val=I?Power:1-S.Damage;
                const float TextY=Top+34+I*45;
                D.Text(I?TEXT("POWER"):TEXT("BODY"),X-91,TextY,14,Ash);
                D.Text(FString::Printf(TEXT("%.0f%%"),Val*100),X-92,TextY+14,23,Val<.72f?Alert:White);
            }
            D.Text(Blowout?TEXT("FLAT TYRE"):Power<.72f?TEXT("POWER LOSS"):FString(),X-164,Top+123,16,Alert);
        }
        } else if(Opt.Damage&&S.Damage>.008f&&V.HasTyres()) {
            bool Flat=false;
            for(int I=0;I<4;++I)Flat|=S.Puncture(I)>.5f;
            if(Flat||S.DriveHealth(V)<.72f) {
                D.Box(264,B-53,144,30,Dim(Ink,.64f));
                D.Text(Flat?TEXT("FLAT TYRE"):TEXT("POWER LOSS"),276,B-47,17,Hot);
            }
        }
        if(Race&&Full&&(SkyCycle()||Forecast())&&!Arena&&!Hunt.Active&&!FinalTiming()&&!R.Foot.Active) {
            const float T=HasGhost&&Opt.Ghost&&Count<=0?175.f:133.f;
            D.Box(W-310,T,265,43,Panel);
            D.Text(Climate.Time(),W-296,T+9,20,White);
            D.Text(Climate.Outlook(Forecast(),NightShift()?0:Opt.Weather),W-59,T+10,16,Climate.Rain>.04f?Mint:Ash,1,166);
            if(Rules.Wet>0)D.Bar(W-310,T+39,265,4,Rules.Wet,FLinearColor(.18,.67,1));
        }
        if(S.Manual&&!V.Air()&&!V.Sea()) {
            D.Box(X,Y-38,276,35,Panel);
            FString Help=S.ShiftDenied>0?TEXT("DOWN-SHIFT BLOCKED"):S.Rpm>V.Redline*.93f&&S.Gear<V.Gears?TEXT("SHIFT UP"):TEXT("MANUAL");
            D.Text(Help,X+16,Y-30,18,S.ShiftDenied>0?Hot:Mint,0,172);
            D.Bar(X+192,Y-23,64,5,S.Clutch,Mint);
        }
        if(S.Wake>.075f&&!Hunt.Active&&(Full||S.Wake>.64f)){
            float TopY=Y-37.f-(S.Manual?38.f:0.f)-(AbilityLabel(V,S).IsEmpty()?0.f:41.f);
            D.Box(X,TopY,276,32,Dim(Ink,.90));
            D.Text(TEXT("SLIPSTREAM"),X+14,TopY+6,17,Mint,0,108);
            D.Bar(X+125,TopY+13,130,6,S.Wake,S.Wake>.64f?Lemon:Mint);
        }
        FlightPanel(D,R,X,Y);
        if(!Arena&&!Hunt.Active)SpecialPanel(D,*this,R,X,Y);
        }
        if(Arena)ArenaHud(D,*this);
        else {
        RaceRadar(D,*this,R);
        RoadMeters(D,*this,R);
        const auto& ViewGates=CourseFor(R).Gates;
        if(Race) {
            if(BowlRace())BowlCard(H,Canvas);
            else RaceDisplay(D,*this,R);
            auto Metric=[&](float X0){return (Route.Mode==EMode::Drift||StyleRace())?Num(int(X0))+TEXT(" PTS"):Route.Mode==EMode::Speed?Num(int(X0))+TEXT(" KM/H"):Time(X0);};
            if(!BowlRace()&&!QuarryRace()&&!FieldTask()&&(Opt.Telemetry||HotLap()||Qualifying||Hunt.Active)) {
                const auto Progress=!Route.StageStarts.IsEmpty()?FString::Printf(TEXT("STAGE  %d / %d"),Route.Stage(R.Next)+1,Route.StageStarts.Num()):
                    Route.Returns?FString::Printf(TEXT("LEG  %d / %d"),Route.Leg(R.Next),Route.Legs()):
                    FString::Printf(TEXT("LAP  %d / %d"),R.Lap,TotalLaps);
                D.Box(45,39,337,76,Panel);
                D.Text(HotLap()?FString(TEXT("HOT LAP")):Qualifying?FString(TEXT("QUALIFYING")):Hunt.Active?(Hunt.Target?FString(TEXT("PATROL")):FString(TEXT("RUNNER"))):Progress,61,49,23,White);
                D.Text(FString::Printf(TEXT("GATE  %d / %d"),FMath::Min(R.Next,ViewGates.Num()-1),ViewGates.Num()-1),363,51,17,Ash,1);
                D.Text(PB?TEXT("BEST   ")+Metric(PB):TEXT("SPLIT   ")+Time(Split),61,81,17,Ash);
                D.Bar(45,115,337,4,R.Distance/FMath::Max(1.f,Route.Length*TotalLaps),Mint);
            }
            if(Route.Mode==EMode::Metro) {
                const float Left=ArrivalTime()-Elapsed-R.Penalty;
                const int Line=ExpressLine();
                auto Point=TransitPosition(FMath::Min(ArrivalTime(),Elapsed));
                const double Dist=FMath::Abs(Point.X-(CableRace()?FGondola::Stop(0).X:Route.Gates.Last().P.X));
                const auto Tint=Line?Hot:Mint;
                D.Box(45,141,337,80,Panel);D.Box(45,141,6,80,Tint);
                D.Text(CableRace()?TEXT("LUMEN   /   GONDOLA"):Line?TEXT("CORAL   /   CIVIC"):TEXT("JADE   /   NEON PARK"),63,151,19,Tint);
                D.Text(Left>0?Time(Left):TEXT("ARRIVED"),367,150,20,Left>10?White:Hot,1);
                D.Text(FString::Printf(TEXT("%s     %.0f m"),CableRace()?TEXT("Gondola to base"):TEXT("Train to finish"),Dist),63,181,19,White);
                D.Bar(45,218,337,3,1.f-float(Dist)/(CableRace()?970.f:Line?1000.f:1200.f),Tint);
            }
            if(Route.Rival)ShowdownHUD(H,Canvas);
            if(GapRace())GapHUD(H,Canvas);
            if(FuseRace())FuseHUD(H,Canvas);
            if(Relay.Active)Relay.HUD(*this,H,Canvas);
            if(Hunt.Active)Hunt.HUD(*this,H,Canvas);
            if(Route.Mode==EMode::Teams)D.Text(FString::Printf(TEXT("LAGOON   %d      /      %d   EMBER"),CrewPoints(0),CrewPoints(1)),45,147,23,Mint);
            if(DriftRace())DriftHUD(H,Canvas);else if(StyleRace()&&!BowlRace())StyleHUD(H,Canvas);
            if(League.Active()&&League.Table.Seconds&&!Finished){
                D.Box(Mid-142,9,284,37,Panel);
                D.Text(FString::Printf(TEXT("FINISH WINDOW    %d s"),League.Table.Seconds),Mid,16,19,Lemon,.5f);
            }
            if(FinalTiming()) {
                D.Box(W-351,39,306,136,Panel);D.Box(W-351,39,5,136,Lemon);
                D.Text(Time(Me().Time),W-61,47,37,White,1);
                D.Text(FString::Printf(TEXT("WITH PENALTIES    +%.1f s"),Me().Penalty),W-61,96,18,Lemon,1,274);
                D.Text(R.Name+FString::Printf(TEXT("    /    %.1f s to beat you"),FMath::Max(0.f,Me().Time-Elapsed-R.Penalty)),W-61,131,19,Mint,1,274);
            }
            if(ViewGates.IsValidIndex(R.Next)&&ViewGates[R.Next].HasBank()) {
                const auto& Mark=ViewGates[R.Next];
                const float Bank=Airshow::Bank(S,Mark);
                const bool Matched=FMath::Abs(Airshow::Error(S,Mark))<=Airshow::Tolerance;
                const auto Tint=Matched?Mint:Lemon;
                D.Box(45,141,337,100,Panel);D.Box(45,141,6,100,Tint);
                D.Text(Airshow::Task(Mark),64,150,23,Tint,0,180);
                D.Text(FString::Printf(TEXT("%+.0f deg"),Bank),367,150,22,White,1,112);
                D.Text(FString::Printf(TEXT("%d PERFECT     /     +%.0f s"),int(R.Award),R.Penalty),64,182,18,Ash);
                D.Text(AircraftGuide?TEXT("Hold roll to match    /    Release to level"):TEXT("Manual roll    /    Centre your wings"),64,210,16,White,0,302);
            }
            if(Route.Mode==EMode::Speed&&!SectorRace())D.Text(TEXT("PEAK   ")+Metric(Score(R)),Mid,163,24,White,.5);
            if(Splits&&(Opt.Telemetry||HotLap()||Qualifying))LapHUD(H,Canvas);
            if((Opt.Telemetry||HotLap()||Qualifying)&&HasGhost && Opt.Ghost && Count<=0&&!FinalTiming()) {
                D.Box(W-310,132,265,38,Panel);
                D.Text(HotLap()?FString::Printf(TEXT("GHOST     %+.1f m"),GhostDelta):FString::Printf(TEXT("PB    %+.2f s     /    %+.0f m"),GhostTime,GhostDelta),W-61,141,18,GhostDelta>=0?Mint:Hot,1,235);
            }
            if(Count>0||Go>0) {
                FString T=Count>3?TEXT("READY"):Count>0?Num(FMath::CeilToInt(Count)):TEXT("GO");
                D.Text(T,Mid+2,B*.27+3,116,Dim(Ink,.72),.5);
                D.Text(T,Mid,B*.27,116,Count>0?Lemon:Mint,.5);
                const FString Label=Rolling()?(FString(Qualifying?TEXT("QUALIFYING   /   "):HotLap()?TEXT("HOT LAP   /   "):TEXT("ROLLING START   /   "))+Route.Title.ToUpper()):Route.Title.ToUpper();
                if(Count>0) {
                    D.Box(Mid-260,42,520,44,Panel);
                    D.Text(Label,Mid,51,22,White,.5,498);
                }
                if(League.Active())D.Text(League.Title(*this).ToUpper(),Mid,B*.27f+124,24,Mint,.5);
                if(Career.Active()){auto& Cup=Career.Cups[Career.Running];D.Text(Cup.Title.ToUpper()+FString::Printf(TEXT("    /    ROUND  %d OF %d"),Cup.Round+1,Cup.Races.Num()),Mid,B*.27f+124,24,Mint,.5);}
            } else if(!BowlRace()&&!QuarryRace()&&!FieldTask()&&!R.Stint.InLane()&&(Opt.Telemetry||Hunt.Active||R.V.Air()||R.V.Sea()||!NextGate(R).Change.IsEmpty()||!NextGate(R).Launch.IsNearlyZero()||FMath::Abs(CamRot.UnrotateVector(NextGate(R).P-S.Pos).Y)>FVector::Dist(NextGate(R).P,S.Pos)*.56)) {
                auto& G=NextGate(R);
                FVector Aim=CamRot.UnrotateVector((Hunt.Active?Hunt.Aim(*this):G.P)-S.Pos);
                double Ang=FMath::Atan2(Aim.Y,Aim.X);
                float XX=Mid+FMath::Clamp(float(Ang*175),-300.f,300.f);
                D.Box(XX-66,54,132,41,Panel);
                D.Text(Num(int(Aim.Size()))+TEXT(" m"),XX,63,23,G.Change.IsEmpty()?Mint:Lemon,.5);
                FVector2D P(XX,113),Dir(FMath::Sin(Ang),-FMath::Cos(Ang)),Side(-Dir.Y,Dir.X);
                auto Tip=P+Dir*11;for(int I:{-1,1}){auto Tail=P-Dir*7+Side*(11*I);D.Line(Tip.X,Tip.Y,Tail.X,Tail.Y,Lemon,5);}
                if((!G.Change.IsEmpty()&&G.Change!=TEXT("baton"))||!G.Launch.IsNearlyZero()) {
                    FString Hint=G.Change==TEXT("?")?TEXT("ROULETTE"):G.Change.IsEmpty()?FString():Fleet[Id(G.Change)].Name.ToUpper();
                    if(!G.Launch.IsNearlyZero())Hint=Hint.IsEmpty()?FString(TEXT("LAUNCH")):TEXT("LAUNCH    /    ")+Hint;
                    D.Box(XX-143,140,286,34,Panel);D.Text(Hint,XX,146,19,FLinearColor(.95,.42,1),.5,270);
                }

            }
        } else if(!R.Foot.Active&&Opt.Telemetry) {
            D.Box(45,39,316,67,Panel);D.Box(45,39,5,67,Lemon);
            D.Text(V.Name.ToUpper(),63,46,25,White,0,278);D.Text(TEXT("FREE DRIVE    /    ")+V.Class.ToUpper(),64,79,16,Ash,0,286);
            D.Box(Mid-265,B-79,530,38,Dim(Ink,.8));
            D.Text(TEXT("TAB  Race     V  Vehicles     J  Exit     M  Map     R  Reset     ESC  Menu"),Mid,B-70,18,White,.5);
        }
        if(QuarryRace()||(!Race&&!Online&&!R.Foot.Active&&Island.QuarryActive()&&FVector::DistSquared(S.Pos,FQuarry::Center())<80.*80.))QuarryHUD(H,Canvas);
        else if(FieldTask()||(!Race&&FieldLive&&!R.Foot.Active))FieldHUD(H,Canvas);
        else if(Race&&!BowlRace()&&!R.Stint.InLane())RaceGuide(D,*this);
        if(InStint()&&!R.Done)Strategy(D,*this,R);
        if((!Race||LandingRace())&&!R.Foot.Active)JumpHUD(H,Canvas,R);
        if((!Race||SectorRace())&&!R.Foot.Active)SectorHUD(H,Canvas,R);
        if(PadRace()&&!R.Done)PadHUD(H,Canvas,R);
        if(Screen==EScreen::Drive&&!R.Foot.Active&&S.PullUp>.18f) {
            const float Y=Race?196.f:113.f;
            D.Box(Mid-88,Y,176,42,Dim(Ink,.93f));
            D.Text(TEXT("PULL UP"),Mid,Y+6,26,S.PullUp>.58f?Hot:Lemon,.5f);
            for(int I:{-1,1}) {
                D.Line(Mid+I*76,Y+27,Mid+I*64,Y+15,Hot,4);
                D.Line(Mid+I*52,Y+27,Mid+I*64,Y+15,Hot,4);
            }
        }
        Guidance(D,*this);
        if(!Race&&(Gallery||Meet))GalleryHUD(H,Canvas);
        }
        if(Opt.Telemetry) {
            const float TeleY=InStint()?294.f:Race?188.f:158.f;
            const bool Shaft=V.Engine!=EEngineProfile::Standard;
            D.Box(45,TeleY,397,Shaft?330:278,Panel);
            auto T=[&](int I,FString V0){D.Text(V0,60,TeleY+11+I*25,17,White,0,369);};
            T(0,FString::Printf(TEXT("LIVE    %.1f FPS     %d RPM"),1000.f/FMath::Max(.01f,FrameMs),int(S.Rpm)));
            T(1,FString::Printf(TEXT("%.0f Nm   %.2f G   %.2f LAT"),S.Torque,S.Accel/9.81,S.Lateral/9.81));
            T(2,FString::Printf(TEXT("Grip  %.2f    Angle  %.1f"),S.Grip,S.Slip));
            T(3,TEXT("TYRE   TRAVEL      SLIP      LOAD      RUT"));
            for(int I=0;I<4;++I) {auto& Q=S.Wheels[I];T(4+I,FString::Printf(TEXT("%s     %4.0f mm      %+.2f      %4.0f N    %+.0f mm"),I==0?TEXT("FL"):I==1?TEXT("FR"):I==2?TEXT("RL"):TEXT("RR"),1000*Q.Travel,Q.Slip,Q.Load,1000*Q.Rut));}
            T(8,FString::Printf(TEXT("X %.0f    Y %.0f    Z %.1f    BUMPS %.0f%%"),S.Pos.X,S.Pos.Y,S.Pos.Z,100*S.Roughness));
            if(Shaft) {
                static const TCHAR* Engines[]={TEXT("STD"),TEXT("CLASSIC"),TEXT("TURBO"),TEXT("RACE"),TEXT("DIESEL"),TEXT("MUSCLE"),TEXT("ROTARY")};
                const bool Turbo=V.Engine==EEngineProfile::Turbo;
                const float Demand=Turbo?S.Pressure:S.MotorLoad;
                T(9,FString::Printf(TEXT("%s    %.0f kW    %s  %.0f%%"),Engines[int(V.Engine)],S.Torque*S.Rpm*.00010472f,Turbo?TEXT("SPOOL"):TEXT("LOAD"),Demand*100.f));
                D.Bar(60,TeleY+271,365,6,Demand,Turbo?Lemon:Mint);
            }
            const float LampsY=TeleY+(Shaft?289:240);
            D.Text(FString::Printf(TEXT("ABS %2d%%"),FMath::RoundToInt(S.BrakeRelease*100)),60,LampsY,16,S.BrakeRelease>.035f?Lemon:Ash);
            D.Text(FString::Printf(TEXT("TC %2d%%"),FMath::RoundToInt(S.TorqueCut*100)),148,LampsY,16,S.TorqueCut>.035f?Lemon:Ash);
            D.Text(FString::Printf(TEXT("DISCS   %.0f / %.0f C"),(S.Disc[0]+S.Disc[1])*.5f,(S.Disc[2]+S.Disc[3])*.5f),425,LampsY,16,White,1,198);
        }
    } else {
        const bool Home=Screen==EScreen::Home;
        float L=FMath::Max(62.f,Mid-710.f), Top=(B-900)*.5+62;
        const float PanelW=Home?436:498;
        const float MenuTop=Top-21;
        float Y=BayMenuHeader(D,*this,L,MenuTop,PanelW);
        if(Screen==EScreen::Results) {
            if(Qualifying)D.Text(TEXT("GRID   P")+Num(Me().Place),L,Y,37,Lemon,0,430);
            else if(HotLap())D.Text(Me().BestLap>0?TEXT("BEST    ")+Time(Me().BestLap):FString(TEXT("NO CLEAN LAP")),L,Y,37,Lemon,0,455);
            else if(Route.Mode==EMode::Metro) {
                D.Text(FString(Me().Time<ArrivalTime()?(CableRace()?TEXT("BEAT THE LIFT  "):TEXT("BEAT THE TRAIN  ")):TEXT("LATE  "))+Time(Me().Time),L,Y,36,Lemon,0,445);
            } else if(Hunt.Active)D.Text(Hunt.Outcome(0)+TEXT("   ")+Time(Me().Time),L,Y,38,Lemon,0,450);
            else if(Arena&&Route.Mode==EMode::Football) {
                const int A=Arena->Goals[Me().Team],F=Arena->Goals[1-Me().Team];
                D.Text(FString(A==F?TEXT("DRAW"):A>F?TEXT("VICTORY"):TEXT("DEFEAT"))+FString::Printf(TEXT("   %d - %d"),A,F),L,Y,38,Lemon);
            } else if(Arena)D.Text(TEXT("P")+Num(Me().Place)+TEXT("     ")+ArenaMetric(*Arena,Me()),L,Y,38,Lemon);
            else if(FuseRace()&&Me().Out)D.Text(TEXT("FUSE OUT   ")+Time(Me().Time),L,Y,38,Hot,0,450);
            else if(GapWon())D.Text(Me().Out?TEXT("GAP LOST"):TEXT("BREAKAWAY WIN"),L,Y,38,Lemon,0,450);
            else D.Text(Me().Out?TEXT("ELIMINATED"):TEXT("P")+Num(Me().Place)+TEXT("    ")+Time(Me().Time),L,Y,38,Lemon);
            D.Text(NewBest?TEXT("NEW PERSONAL BEST"):Route.Title,L,Y+55,23,Mint);
            if(Qualifying)D.Text(Me().BestLap>0?TEXT("QUALIFYING   ")+Time(Me().BestLap):FString(TEXT("NO TIME   /   BACK OF GRID")),L,Y+88,21,White);
            else if(HotLap())D.Text(TEXT("SESSION TIME    ")+Time(Me().Time),L,Y+88,21,White);
            else if(DriftRace())D.Text(FString::Printf(TEXT("%d PTS    /    %d GATES    /    %d BEST CHAIN"),int(Score(Me())),Me().Drift.Clips,int(Me().Drift.Best)),L,Y+88,21,White,0,462);
            else if(StyleRace())D.Text(FString::Printf(TEXT("%d  PTS     /     %.1f penalty pts"),int(Score(Me())),50.f*Me().Penalty),L,Y+88,22,White);
            else if(GapWon())D.Text(TEXT("150 m   /   HELD FOR 2 s      ")+Time(Me().Time-Me().Penalty),L,Y+88,21,White,0,465);
            else if(FieldRace())D.Text(FString::Printf(TEXT("%d SECTIONS    /    +%.1f s"),int(Me().Award),Me().Penalty),L,Y+88,21,White);
            else if(QuarryRace())D.Text(FString::Printf(TEXT("%d DELIVERIES    /    +%.1f s"),int(Me().Award),Me().Penalty),L,Y+88,21,White);
            else if(LandingRace())D.Text(Me().Award==0?FString(TEXT("NO LANDING    /    +40 s")):
                FString::Printf(TEXT("%s    /    %.1f m OFF    /    +%.1f s"),Me().Award>0?TEXT("RING"):TEXT("NO RING"),FMath::Abs(Me().Award)-1,Me().Penalty),L,Y+88,21,White,0,482);
            else if(Route.Tag==TEXT("airshow"))D.Text(FString::Printf(TEXT("%d PERFECT GATES     /     +%.1f s"),int(Me().Award),Me().Penalty),L,Y+88,21,White);
            else if(PadRace())D.Text(FString::Printf(TEXT("%d CLEAN LANDINGS    /    +%.1f s"),int(Me().Award),Me().Penalty),L,Y+88,21,White);
            else if(SectorRace())D.Text(FString::Printf(TEXT("%.2f KM/H    /    3 KM AVERAGE"),Score(Me())),L,Y+88,22,White);
            else if(Route.Mode==EMode::Drift||Route.Mode==EMode::Speed)
                D.Text(Num(int(Score(Me())))+(Route.Mode==EMode::Drift?TEXT("   DRIFT POINTS"):TEXT("   KM/H   PEAK")),L,Y+88,22,White);
            else if(Route.Mode==EMode::Metro)D.Text(FString::Printf(TEXT("%s   %s       %+.3f s"),CableRace()?TEXT("LIFT"):TEXT("TRAIN"),*Time(ArrivalTime()),Me().Time-ArrivalTime()),L,Y+88,21,White);
            else if(Hunt.Active) D.Text(FString::Printf(TEXT("Capture    %d%%      /      Peak    %d%%"),FMath::RoundToInt(Hunt.Heat*100),FMath::RoundToInt(Hunt.Peak*100)),L,Y+88,22,White);
            else if(Relay.Active)D.Text(FString::Printf(TEXT("%s      /      %d perfect passes"),Me().Team?TEXT("EMBER"):TEXT("LAGOON"),Relay.Perfect[Me().Team]),L,Y+88,22,White);
            else if(Route.Mode==EMode::Teams) D.Text(FString::Printf(TEXT("LAGOON   %d      /      %d   EMBER"),CrewPoints(0),CrewPoints(1)),L,Y+88,23,White);
            else if(Me().Tricks.Score>0)D.Text(Num(Me().Tricks.Score)+TEXT("  STUNT POINTS     /     ")+Num(Me().Tricks.Completed)+TEXT("  ROTATIONS"),L,Y+88,21,White);
            else if(InStint())D.Text(FString::Printf(TEXT("BEST   %s       STOPS   %d / %d"),*Time(Me().BestLap),Me().Stint.Stops,StopsNeeded()),L,Y+88,21,White,0,456);
            else if(Me().BestLap>0 && TotalLaps>1)D.Text(TEXT("FASTEST LAP     ")+Time(Me().BestLap),L,Y+88,22,Ash);
            Y+=148;
            TArray<int> Order;for(int I=0;I<Racers.Num();++I)if(Relay.Racing(I))Order.Add(I);
            Order.StableSort([&](int A,int T){
                auto& X0=Racers[A];auto& X1=Racers[T];
                if(Hunt.Active)return Hunt.Won(A)&&!Hunt.Won(T);
                if(Arena)return X0.Place<X1.Place;
                if(X0.Out!=X1.Out)return X1.Out;
                if(StyleRace()&&Score(X0)!=Score(X1))return Score(X0)>Score(X1);
                if(X0.Done!=X1.Done)return X0.Done;
                return X0.Done?X0.Time<X1.Time:X0.Distance>X1.Distance;
            });
            float LX=W-L-478;
            if(Splits&&Splits->Report)LapResults(H,Canvas,LX-147,Top);
            else if(Qualifying)OrderHUD(H,Canvas,LX-112,Top);
            else if(League.Active()&&League.Table.Awarded&&League.ShowTable) {
                League.Draw(D,*this,LX,Top);TourResults(D,*this,L,Top,LX);
            } else {
            D.Box(LX,Top,478,83+Order.Num()*32,Panel);
            if(Splits&&Splits->History.Num())D.Text(OnPad?TEXT("X   Lap times"):TEXT("Tab   Lap times"),LX+457,Top+49,16,Mint,1,178);
            D.Text(Route.Title.ToUpper(),LX+19,Top+14,25,White,0,440);
            TourResults(D,*this,L,Top,LX);
            D.Text(League.Active()?(League.Table.Seconds?FString::Printf(TEXT("FINISH WINDOW     %d s"),League.Table.Seconds):League.Title(*this)):FString(TEXT("STANDINGS")),LX+20,Top+49,15,Mint);
            for(int I=0;I<Order.Num();++I) {
                auto& Pilot0=Racers[Order[I]];
                FLinearColor Tone0=(Relay.Active?Pilot0.Team==Me().Team:Order[I]==0)?Lemon:Ash;
                float RowY=Top+72+I*32;
                D.Text(Num(I+1),LX+18,RowY,17,Tone0);
                D.Text(Relay.Active?FString(Pilot0.Team?TEXT("Ember"):TEXT("Lagoon")):Pilot0.Name,LX+53,RowY,18,Tone0,0,105);
                D.Text(Pilot0.V.Name,LX+167,RowY,17,Tone0,0,160);
                D.Text(Hunt.Active?(Order[I]==Hunt.Target?TEXT("Runner"):TEXT("Patrol")):Arena?ArenaMetric(*Arena,Pilot0):Pilot0.Out?TEXT("OUT"):StyleRace()?Num(int(Score(Pilot0)))+TEXT(" PTS"):Pilot0.Done?Time(Pilot0.Time):Num(int(100*Pilot0.Distance/(Route.Length*TotalLaps)))+TEXT("%"),LX+456,RowY,17,Tone0,1);
            }
            }
        }
        BayMenuRows(D,*this,L,Y,PanelW);
        float RX=Mid+20;
        if(Screen==EScreen::Championship)TourPage(D,*this,RX,Top+36);
        else if(Screen==EScreen::Map) Atlas(D,*this,L+PanelW+41,Top+103,W-L*2-PanelW-41);
        else if(Screen==EScreen::Creator) {
            float X=W-L-451;
            const auto& Layout=WorkshopPage==1?Generated:Study;
            D.Box(X,Top-10,451,222,Panel);
            D.Text(WorkshopPage==3?FString(TEXT("Curve handles")):WorkshopPage==2?FString::Printf(TEXT("Objects    /    Section %d"),Edit+1):WorkshopPage?FString(TEXT("Track generator")):Draft.Title,X+19,Top+2,25,White,0,405);
            D.Text(FString::Printf(TEXT("%.2f km   /   %d gates   /   %s"),Layout.Length/1000,Layout.Gates.Num()-1,WorkshopPage==1?(Layout.Closed?TEXT("Circuit"):TEXT("Sprint")):*FString::Printf(TEXT("%d sections"),Draft.Parts.Num())),X+19,Top+39,18,Ash);
            D.Sketch(Layout,X+36,Top+76,380,103);
            D.Box(X-95,Top+646,546,126,Panel);
            D.Text(Toast>0&&!NamingTrack?Message:WorkshopPage==1?FString(TEXT("Live route preview     /     Build to start editing")):Warning.IsEmpty()?(WorkshopPage==3?FString(TEXT("Drag a handle     /     Shift + drag for elevation")):WorkshopPage==2?FString(TEXT("Insert  Add     /     [ ]  Object     /     O  Return")):FString(TEXT("F5  Test    B  Curve    O  Objects    U  Surface    M  Map"))):Warning,X-73,Top+658,20,Toast>0||Warning.IsEmpty()?Mint:Hot,0,505);
            D.Text(WorkshopPage==2?TEXT("Drag to move     Ctrl + drag to copy     Q / E  Orbit"):TEXT("Q / E  Orbit    + / -  Zoom    F  Fly    Ctrl + S  Save"),X-73,Top+703,18,White);
            D.Text(TEXT("Shift + F5  Test selection    Ctrl + Z / Y  Undo & redo"),X-73,Top+735,17,Ash);
            if(DragObject)PlacementHUD(H,Canvas);
            if(WorkshopPage==3)CurveHUD(H,Canvas);
            if(NamingTrack) {
                const float TitleY=Top+300;
                D.Box(0,0,W,B,FLinearColor(0,0,0,.68f));
                D.Box(Mid-332,TitleY,664,192,Panel);
                D.Text(NamingCopy?FString::Printf(TEXT("New track   /   Slot %02d"),NameSlot+1):FString(TEXT("Name track")),Mid-301,TitleY+18,22,Mint);
                D.Box(Mid-304,TitleY+57,608,59,ReplaceTrackName?Mint:FLinearColor(.015,.024,.04,1));
                D.Text(TrackName+(!ReplaceTrackName&&FMath::Fmod(Total,1.f)<.55f?TEXT("_"):TEXT("")),Mid-285,TitleY+68,29,ReplaceTrackName?FLinearColor::Black:White,0,567);
                D.Text(Toast>0?Message:OnPad?FString(TEXT("D-pad   Letters      X   Delete      A   Apply      B   Cancel")):FString(TEXT("Type a name      Enter   Apply      Esc   Cancel")),Mid-301,TitleY+137,19,Toast>0?Hot:Ash,0,590);
            }
        } else if(Screen==EScreen::Events&&Choices.IsValidIndex(Cursor)) {
            auto& C=Library.Events[Choices[Cursor]];
            D.Box(RX,Top+112,631,540,Panel);
            D.Box(RX,Top+656,631,65,Panel);
            D.Text(C.Tag==TEXT("london")?TEXT("CENTRAL LONDON"):C.Tag==TEXT("wallseries")?TEXT("EXTREME STUNTS"):C.BayArea?TEXT("SAN FRANCISCO   /   BAY AREA"):C.Minutes?TEXT("LONG RACES"):TEXT("EVENT DETAILS"),RX+26,Top+667,18,Mint);
            const FString EditHint=!C.StageStarts.IsEmpty()?TEXT("One race   /   Drive through the portals"):C.Returns?TEXT("Two grids   /   Choose race length in setup"):C.Rival?TEXT("Remix the main route      Shift + E   Challenger route"):
                IsArena(C.Mode)?TEXT("Arena layouts use a fixed playfield"):
                C.Tiles.Num()?TEXT("Edit a copy in the modular creator"):TEXT("Edit a checkpoint copy on the island");
            D.Text((IsArena(C.Mode)||C.Returns||!C.StageStarts.IsEmpty()?FString():FString(OnPad?TEXT("X     "):TEXT("E     ")))+EditHint,RX+26,Top+691,17,Ash,0,576);
            D.Text(C.Title,RX+32,Top+145,38,White,0,555);
            D.Text(FString(GroupName(C.Group)).ToUpper()+TEXT("   /   ")+ModeName(C.Mode),RX+34,Top+203,20,Mint);
            if(IsArena(C.Mode))ArenaSketch(D,C.Mode,RX+315,Top+383);
            else if(C.Returns) {
                const auto& Spec=*C.Returns;
                const bool Mystery=Spec.Cars[0]==TEXT("?");
                D.Text(C.BayArea?TEXT("GOLDEN GATE"):Spec.Sky?TEXT("SKY BRIDGE"):C.Gates[0].P.Y==0?TEXT("AIRFIELD"):TEXT("SABLE SOUND"),RX+33,Top+270,17,Ash);
                D.Text(FString::Printf(TEXT("%.2f km each way"),C.Length*.001f/C.Legs()),RX+593,Top+270,17,White,1);
                D.Sketch(C,RX+55,Top+310,510,45);
                D.Text(TEXT("GRID A"),RX+32,Top+368,15,Mint);
                D.Text(TEXT("GRID B"),RX+595,Top+368,15,Lemon,1);
                D.Text(Mystery?TEXT("EVERY DRIVER DRAWS A DIFFERENT RIDE"):TEXT("OPENING VEHICLE CHANGES"),RX+33,Top+425,16,Ash);
                for(int I=0;I<3;++I) {
                    auto Label=I&&!Mystery?Fleet[Id(Spec.Cars[(I-1)%Spec.Cars.Num()])].Name:I?FString(TEXT("?")):Fleet[Id(C.Vehicle)].Name;
                    D.Text(Label,RX+33+195*I,Top+456,21,White,0,155);
                    if(I<2)D.Text(TEXT(">"),RX+201+195*I,Top+453,24,Mint);
                }
            } else D.Sketch(C,RX+68,Top+277,494,212);
            D.Text(!C.StageStarts.IsEmpty()?FString::Printf(TEXT("~%d MIN      %d STAGES      %.1f KM"),C.Minutes,C.StageNames.Num(),C.Length*.001):C.Returns?FString::Printf(TEXT("~%d MIN      %d LEGS      %.1f KM"),C.Minutes,C.Legs(),C.Length*.001):C.Rival?Fleet[Id(C.Vehicle)].Name.ToUpper()+TEXT("    VS    ")+Fleet[Id(C.Rival->Vehicle)].Name.ToUpper():IsArena(C.Mode)?FString(TEXT("CONTACT ARENA    /    "))+Fleet[Id(C.Vehicle)].Name.ToUpper():FString::Printf(TEXT("%.2f KM      %d GATES      %s"),C.Length*C.Laps*.001,(C.Gates.Num()-1)*C.Laps,*Fleet[Id(C.Vehicle)].Name.ToUpper()),RX+32,Top+545,22,Lemon,0,560);
            D.Text(C.Description,RX+32,Top+596,19,Ash,0,560);
            EventBoard(D,*this,C,RX,Top+649);
        } else if(Screen==EScreen::Staging&&Library.Events.IsValidIndex(Lobby.Course)) {
            const auto& RaceInfo=Library.Events[Lobby.Course];
            D.Box(RX,Top+69,615,157+NetSize()*31,Panel);
            D.Text(RaceInfo.Title,RX+23,Top+82,36,White,0,570);
            D.Text(FString(ModeName(RaceInfo.Mode))+(LANCustom?TEXT("   /   Tuned"):TEXT("   /   Stock"))+FString::Printf(TEXT("    /    %d AI    /    %d drivers"),SoloField(RaceInfo.Mode)?0:FMath::Min((RaceInfo.Tag==TEXT("haul")?HaulCapacity:16)-NetSize(),Opt.Bots),NetSize()),RX+24,Top+132,19,Mint);
            D.Text(TEXT("DRIVER"),RX+23,Top+174,15,Ash);D.Text(TEXT("VEHICLE"),RX+202,Top+174,15,Ash);
            D.Text(TEXT("STATUS"),RX+589,Top+174,15,Ash,1);
            for(int I=0;I<NetSize();++I) {
                const auto& Seat=Lobby.Seats[I];
                float Y0=Top+203+I*31;
                FLinearColor Col=I==Lobby.Local?Lemon:White;
                D.Text(SeatName(I),RX+23,Y0,20,Col,0,119);
                if(RaceInfo.Mode==EMode::Teams||RaceInfo.Mode==EMode::Football||RaceInfo.Mode==EMode::Relay) D.Box(RX+148,Y0+5,8,9,Seat.Side?Hot:Mint);
                D.Text(RaceInfo.Mode==EMode::Pursuit&&I>0?FString(TEXT("Interceptor")):Fleet[Seat.Vehicle].Name,RX+202,Y0,20,Col,0,242);
                if(RaceInfo.Mode==EMode::Intercept&&I==Lobby.Runner)D.Text(TEXT("RUN"),RX+154,Y0+3,15,Lemon,.5f);
                D.Text(I==0?TEXT("HOST"):Seat.Ready?TEXT("READY"):TEXT("CHOOSING"),RX+589,Y0,17,Seat.Ready?Mint:Ash,1);
            }
            if(League.Active()){
                FString Caption=League.Title(*this);
                const int Slot=Lobby.Local;
                if(League.Table.Round>1)Caption+=FString::Printf(TEXT("    /    %d points"),League.Table.Points[Slot]);
                D.Text(Caption,RX+22,Top+242+NetSize()*31,19,Lemon,0,579);
            }else if(Hosting)D.Text(TEXT("Start when all drivers have marked ready."),RX+22,Top+242+NetSize()*31,18,White);
        } else if(Screen==EScreen::Network) {
            RoomPanel(D,*this,RX,Top+91);
        } else if(Screen==EScreen::Bindings) {
            D.Box(RX,Top+130,570,196,Panel);
            D.Text(PadPage?TEXT("Controller"):TEXT("Keyboard & mouse"),RX+25,Top+153,32,White);
            D.Text(Capturing.IsValid()?TEXT("Press the new button now"):TEXT("Select a driving action to change its binding."),RX+25,Top+204,21,Mint);
            D.Text(TEXT("A button already in use swaps the two actions."),RX+25,Top+242,19,Ash);
            D.Text(TEXT("Esc or Menu cancels. Menus use the default controls."),RX+25,Top+272,19,Ash);
        } else if(Screen==EScreen::Help) {
            D.Box(RX-185,Top+80,810,650,Panel);
            TArray<FString> Text={TEXT("W / S         Throttle and brake or reverse"),TEXT("A / D         Steer or yaw"),TEXT("SPACE       Handbrake or air brake"),TEXT("SHIFT        Boost       F   Special       L   Landing gear"),TEXT("UP / DOWN       Pitch down / up"),TEXT("LEFT / RIGHT    Air roll      Q / E   Lower / raise"),TEXT("R     Recover            T     Restart race"),TEXT("V     Vehicles            M    Travel        B    Creator"),TEXT("G     Garage              TAB    Races"),TEXT("C     Camera             X    Look back"),TEXT("F1   Telemetry       F2   Light       F3   Weather"),TEXT("In air    SPACE + arrows   Flip or roll    + A/D   Spin"),TEXT("ALT   Arsenal   /   LMB   Fire   /   RMB   Aim"),TEXT("4   Sniper     5   RPG     6   Mine     K   Cycle"),TEXT("ESC    Pause or return")};
            for(int I=0;I<Text.Num();++I) D.Text(Text[I],RX-143,Top+111+I*43,23,White);
        } else if(Home || Screen==EScreen::Garage || Screen==EScreen::Setup||Screen==EScreen::Fleet) {
            float X=W-L-419;
            if(Screen==EScreen::Garage)ChassisHUD(H,Canvas,Top,X);
            if(Screen==EScreen::Setup&&Library.Events.IsValidIndex(Event)&&Cursor==4&&Rows.IsValidIndex(4)&&
               (Library.Events[Event].Returns||(Rows[4]==TEXT("Laps")&&Values.IsValidIndex(4)&&Values[4].Contains(TEXT("~"))))) {
                D.Box(X,Top+347,419,40,Panel);
                D.Text(OnPad?TEXT("Y    Cycle race length presets"):TEXT("L    Cycle race length presets"),X+20,Top+357,18,Mint);
            }
            if(Screen==EScreen::Setup&&Library.Events.IsValidIndex(Event)&&Library.Events[Event].Returns) {
                const auto& Course=Library.Events[Event];
                D.Box(X,Top+396,419,195,Panel);D.Box(X,Top+396,419,4,Lemon);
                D.Text(TEXT("FACE TO FACE"),X+20,Top+411,19,Mint);
                D.Text(Course.Title,X+20,Top+435,33,White,0,382);
                D.Text(TEXT("Purple gate   /   Turn around and swap"),X+20,Top+482,18,White);
                D.Text(Course.Returns->Intercept?TEXT("Watch for rivals cutting across your lane"):TEXT("Two grids share the same road"),X+20,Top+509,18,Ash,0,381);
                if(Course.Returns->Sky) {
                    D.Text(TEXT("Lime pad    Refill"),X+20,Top+550,18,Lemon);
                    D.Text(TEXT("Pink pad    Repair"),X+216,Top+550,18,FLinearColor(1,.22,.45));
                } else D.Text(TEXT("Length estimates vary with pace"),X+20,Top+549,18,Lemon);
            }
            if(Screen==EScreen::Fleet&&!Picking&&!Race&&!Online&&Choices.IsValidIndex(Cursor)){
                D.Box(X,Top+562,419,36,Panel);
                D.Text(OnPad?TEXT("Y    Transform at current position"):TEXT("Shift + Enter    Transform at current position"),X+19,Top+570,19,Mint,0,385);
            }
            const FString Hint=AbilityLabel(V,S,true);
            if(!Hint.IsEmpty()&&!Home) {
                D.Box(X,Top+603,419,37,Panel);
                D.Text(SpecialKey(*this)+TEXT("     /     ")+Hint,X+20,Top+611,20,Lemon,0,368);
            }
            D.Box(X,Top+644,419,124,Panel);D.Box(X,Top+644,419,4,Mint);
            D.Text(V.Name,X+20,Top+657,32,White);D.Text(V.Class.ToUpper(),X+21,Top+702,17,Mint);
            D.Text(FString::Printf(TEXT("%d kW    /    %.0f kg    /    %.0f km/h"),int(V.Power),V.Mass,V.TopSpeed*3.6),X+21,Top+730,19,Ash);
        }
    }
    if(Screen==EScreen::Drive&&!Arena&&!Me().Foot.Active)DrawTricks(*this,H,Canvas);
    if(Screen==EScreen::Drive&&IslandTool&&IslandTool->Recording)IslandTool->DriveHUD(*this,H,Canvas);
    if(Screen==EScreen::Drive&&Tow)Tow->Draw(*this,H,Canvas);
    if(Screen==EScreen::Drive && Combat && Armed())Combat->Draw(*this,H,Canvas);
    if(Online&&Screen==EScreen::Drive) {
        const int LinkMs=Latency(Me().NetSlot);
        D.Text((Hosting?FString(TEXT("HOST")):FString(TEXT("ONLINE")))+TEXT("    /    ")+Num(NetSize())+TEXT(" drivers")+
            (LinkMs?FString::Printf(TEXT("    /    %d ms"),LinkMs):FString()),Mid,14,18,Mint,.5);
    }
    if(Toast>0&&Screen!=EScreen::Map&&Screen!=EScreen::Creator) {D.Box(Mid-228,B-152,456,46,Panel);D.Text(Message,Mid,B-141,22,Mint,.5,425);}
}
}
