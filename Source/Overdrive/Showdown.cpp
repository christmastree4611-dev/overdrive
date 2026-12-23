#include "DashShared.h"

namespace OD {
void FSession::ShowdownHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const float Y=Opt.Telemetry?420.f:141.f;
    D.Box(45,Y,337,86,Panel);
    for(int I=0;I<2;++I) {
        int Team=Me().Team^I;
        const FSpec& V=Fleet[Id(Team?Route.Rival->Vehicle:Route.Vehicle)];
        float Distance=0;
        bool Done=false;
        for(const auto& Rider:Racers)if(Rider.Team==Team&&!Rider.Out&&(!I?&Rider==&Me():true)) {
            Distance=FMath::Max(Distance,Rider.Distance);
            Done|=Rider.Done;
        }
        float Progress0=FMath::Clamp(Distance/(Route.Length*TotalLaps),0.f,1.f);
        const float T=Y+6+I*39;
        auto Tint=I?Hot:Mint;
        D.Text((I?TEXT(""):TEXT("YOU   "))+V.Name.ToUpper(),60,T,18,Tint,0,236);
        D.Text(Done?TEXT("FINISH"):FString::Printf(TEXT("%d%%"),int(Progress0*100)),368,T,18,White,1);
        D.Bar(60,T+26,306,4,Progress0,Tint);
    }
}
}
