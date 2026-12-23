#include "DashShared.h"
#include "IslandBelvedere.h"
namespace OD::Dash {
void Strategy(FPage& D,FSession& G,const FRacer& R) {
    const auto& P=R.Stint;
    const auto& T=R.S.Tyres;
    const int Target=G.StopsNeeded(),Missing=FMath::Max(0,Target-int(P.Stops));
    const bool Last=Missing>0&&Missing>=G.TotalLaps-R.Lap+1;
    const bool Due=Missing>0&&Missing>=G.TotalLaps-R.Lap;
    const float Entry=G.Route.Length*R.Lap-R.Distance-900;
    const int Requested=P.Phase==FStint::Entering||P.Phase==FStint::Working?P.Set:P.Choice;
    FLinearColor Color[]={FLinearColor(1,.73,.05),FLinearColor(1,.053,.07),White,FLinearColor(.11,.54,1),Mint};
    const float X=45,Y=G.Opt.Telemetry?426.f:138.f,W=337.f;
    const bool Expanded=P.Called()||G.Count>0||Due||G.Elapsed<10||T.Life()<.33;
    D.Box(X,Y,W,Expanded?133:96,Panel);
    D.Box(X,Y,5,Expanded?133:96,Color[T.Compound]);
    D.Box(X+16,Y+12,29,27,Color[T.Compound]);
    D.Text(FString(FStint::Name(T.Compound)).Left(1),X+30,Y+12,25,Ink,.5);
    D.Text(FString::Printf(TEXT("%.0f%%    %.0f C"),100*T.Life(),T.Average()),X+56,Y+14,20,T.Life()<.18f?Hot:T.Life()<.35f?Lemon:White,0,123);
    D.Text(Target?FString::Printf(TEXT("STOPS  %d / %d"),P.Stops,Target):FString::Printf(TEXT("STOPS  %d"),P.Stops),X+W-14,Y+15,18,Last?Hot:Due?Lemon:Ash,1,124);
    for(int I=0;I<4;++I){
        const float F=T.Heat[I]-T.Ideal();
        const float L=X+16+I*78;
        const FLinearColor Tint=F< -18?Color[3]:F<18?Mint:F<35?Color[0]:Hot;
        D.Bar(L,Y+49,69,6,1-T.Wear[I],Tint);
    }
    D.Text(P.Phase==FStint::Leaving?TEXT("PIT EXIT"):P.Phase==FStint::Working?TEXT("FITTING"):P.Called()?(P.Request>R.Lap?TEXT("NEXT LAP"):TEXT("BOX THIS LAP")):Last?TEXT("FINAL CALL"):Due?TEXT("STOP DUE"):TEXT("NEXT SET"),X+16,Y+66,17,Last?Hot:P.Called()?Mint:Ash,0,124);
    const int Show=Requested==FStint::Auto?G.SelectSet(R,G.TotalLaps-R.Lap):Requested;
    FString Set=P.Phase==FStint::Leaving?FString(TEXT("ASSIST ACTIVE")):FString(FStint::Name(Show)).ToUpper();
    if(Requested==FStint::Auto&&!P.InLane())Set=TEXT("AUTO   /   ")+Set;
    D.Text(Set,X+W-14,Y+65,18,P.Phase==FStint::Leaving?Mint:Color[Show],1,168);
    if(Expanded){
        const bool Pad=G.OnPad;
        const FString Prompt=P.InLane()?(G.Opt.Units?TEXT("Pit limiter    /    50 mph"):TEXT("Pit limiter    /    80 km/h")):Pad?(P.Request?TEXT("Hold View    Up  Cancel    Right  Tyres"):TEXT("Hold View    Up  Pit    Right  Tyres")):P.Request?TEXT("I   Cancel     [  ]   Choose tyres"):TEXT("I   Call pit crew     [  ]   Choose tyres");
        D.Box(X+16,Y+94,W-32,1,Dim(White,.21));D.Text(Prompt,X+16,Y+103,16,White,0,W-28);
    }
    if(P.InLane()){
        const float C=D.W*.5f;
        D.Box(C-197,49,394,88,Panel);
        D.Box(C-197,49,6,88,P.Phase==FStint::Working?Lemon:Mint);
        D.Text(FString::Printf(TEXT("BOX  %02d"),P.Slot+1),C-176,60,24,White);
        const bool Leaving=P.Phase==FStint::Leaving;
        const float Dist=(Leaving?FStarling::ExitX+14:FStarling::Box(P.Slot).X)+(G.Route.Downs()?FBelvedere::Shift().X:0.)-R.S.Pos.X;
        const FString State=P.Phase==FStint::Working?TEXT("CHANGING TYRES"):FString::Printf(TEXT("%s   %d m"),Leaving?TEXT("REJOIN"):TEXT("ASSIST"),FMath::Max(0,FMath::RoundToInt(Dist)));
        D.Text(State,C+176,59,24,P.Phase==FStint::Working?Lemon:Mint,1,235);
        if(P.Phase==FStint::Working)D.Bar(C-175,103,350,9,P.Service,Lemon);
        else D.Text(TEXT("Automatic control through pit exit"),C,98,17,Ash,.5);
    } else if(!R.Done&&Entry>=0&&Entry<510&&(Last||P.Request==R.Lap)){
        const float C=D.W*.5f,B=D.Ht-113;
        D.Box(C-198,B,396,46,Panel);
        D.Text(FString::Printf(TEXT("%s  %d m"),P.Request?TEXT("PIT ASSIST IN"):G.OnPad?TEXT("LAST CALL    /    VIEW + UP"):TEXT("LAST CHANCE    /    PRESS I"),int(Entry)),C,B+10,22,P.Request?Mint:Lemon,.5,369);
    }
}
}
