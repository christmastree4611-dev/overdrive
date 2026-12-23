#include "PilotLook.h"
#include "VehicleGeometry.h"

namespace OD::RacingSuit {
using namespace Coachwork;
void HelmetShell(FMesh& Mesh,FFinish Paint,FColor Visor,P Hub,double Size,bool Detailed)
{
    // Contour the eye port, brow and chin bar from one set of shell stations.
    // The visor wraps around each hinge with a separate rubber sealing flange.
    Paint.Mat=EMat::Gloss;
    const FFinish Lens(Visor.A?Visor:FColor(32,54,77),EMat::Glass);
    const FFinish Stripe=Paint.Color.R>151&&Paint.Color.G>151&&Paint.Color.B>151?Carbon:White;
    struct FStation {double Z0,Offset,Depth,Beam;};
    static constexpr FStation Rings[]={
        {-.132,.021,.091,.079},{-.114,.029,.117,.098},{-.081,.022,.138,.117},
        {-.051,.013,.142,.129},{-.016,.005,.14,.137},{.024,-.004,.141,.137},
        {.063,-.009,.136,.129},{.102,-.013,.117,.108},{.132,-.014,.083,.078},
        {.151,-.016,.034,.033},{.154,-.016,.0004,.0004}};
    auto P0=[&](P Local){return Hub+Local*Size;};
    auto Shell=[&](double Layer,double V)
    {
        const int I=FMath::Clamp(FMath::RoundToInt(Layer*10.),0,10);
        const auto& R=Rings[I];
        const double C=FMath::Cos(V*Tau),S=FMath::Sin(V*Tau);
        const double Flare=I<=3?.021*FMath::Max(0.,C)*C*C:0.;
        return P0(P(R.Offset+R.Depth*C+Flare,R.Beam*S,R.Z0));
    };
    const int Steps=Detailed?32:20;
    Mesh.Surface(Stripe,10,Steps,Shell,[](double U,double V)
    {
        return P(FMath::Cos(V*Tau),FMath::Sin(V*Tau),2.*U-1.);
    },true);
    auto Crown=[&](double U,double V)
    {
        const double T=FMath::Clamp(U*10.,0.,9.99999);
        const int I=FMath::FloorToInt(T);
        const P At=FMath::Lerp(Shell(I*.1,V),Shell((I+1)*.1,V),T-I);
        return At+P(FMath::Cos(V*Tau),FMath::Sin(V*Tau),2.*U-1.).GetSafeNormal()*(.003*Size);
    };
    auto Out=[](double U,double V){return P(FMath::Cos(V*Tau),FMath::Sin(V*Tau),U);};
    Mesh.Surface(Paint,6,Steps,[&](double U,double V){return Crown(.4+.6*U,V);},Out,true);
    Mesh.Tube(Rubber,P0(-Z*.139),P0(-Z*.108),.081*Size,.094*Size,16);
    Mesh.Ring(Black,P0(P(.011,0,-.122)),Z,.099*Size,.011*Size,18,5);
    auto Window=[&](double T,double V,double Spread)
    {
        const double A=(2.*V-1.)*(1.372+.044*(1.-T));
        const double Edge=FMath::Square(2.*V-1.);
        const double Bottom=-.043+.037*Edge;
        const double Top=.079-.034*Edge;
        const double Offset=.005-.013*T;
        const double Bulge=.01*FMath::Sin(T*Half);
        return P0(P(Offset+(.153+Spread+Bulge)*FMath::Cos(A),
            (.139+Spread+Bulge*.56)*FMath::Sin(A),Lerp(Bottom,Top,T)));
    };
    const int Segments=Detailed?24:14;
    Mesh.Surface(Rubber,4,Segments,[&](double T,double V){return Window(1.123*T-.063,V,.001);},
        [](double,double V){return P(1,2.*V-1.,0);});
    Mesh.Surface(Lens,6,Segments,[&](double T,double V){return Window(T,.019+.962*V,.0047);},
        [](double,double V){return P(1,2.*V-1.,0);});
    for (double S:{-1.,1.})
    {
        const P Pivot=P0(P(.018,S*.134,.026));
        Mesh.Rod(Black,Pivot,Pivot+Y*S*.014*Size,.033*Size,14);
        Mesh.Rod(Alloy,Pivot+Y*S*.014*Size,Pivot+Y*S*.019*Size,.019*Size,12);
        Mesh.Rod(Gun,Pivot+Y*S*.017*Size,Pivot+Y*S*.021*Size,.009*Size,6);
        Mesh.Bar(Carbon,P0(P(.17,S*.031,-.067)),P0(P(.101,S*.114,-.069)),.012*Size,.013*Size);
        Mesh.Bar(Paint,P0(P(.083,S*.126,-.069)),P0(P(-.051,S*.127,-.057)),.019*Size,.027*Size);
        Mesh.Bar(Black,P0(P(-.093,S*.111,-.058)),P0(P(-.134,S*.069,-.042)),.019*Size,.013*Size);
        if (!Detailed) continue;
        Mesh.Surface(Stripe,7,2,[&](double U,double V)
        {
            const double Phi=.5+S*(.038+.029*U+.027*V);
            return Crown(.431+.539*U,Phi)+P(-.002,S*.001,.002)*Size;
        },[](double,double){return -X+Z;});
        Mesh.Bar(Stripe,P0(P(.026,S*.132,.081)),P0(P(-.097,S*.103,.049)),.012*Size,.021*Size);
        Mesh.Bar(Carbon,P0(P(-.006,S*.14,.053)),P0(P(-.114,S*.093,.021)),.011*Size,.017*Size);
        Mesh.Bar(Black,P0(P(.018,S*.069,.145)),P0(P(.089,S*.064,.109)),.019*Size,.013*Size);
        Mesh.Bar(Grey,P0(P(.022,S*.067,.147)),P0(P(.05,S*.065,.137)),.014*Size,.009*Size);
        Mesh.Bar(Stripe,Pivot+P(-.012,S*.021,-.005)*Size,Pivot+P(.011,S*.021,.006)*Size,.003*Size,.004*Size);
    }
    Mesh.Press(Rubber,P0(P(.176,0,-.072)),P(.023,.097,.034)*Size,.009*Size,.409);
    for(int I=-2;I<=2;I++) Mesh.Block(Gun,P0(P(.188,I*.014,-.072)),P(.006,.007,.022)*Size);
    Mesh.Press(Black,P0(P(-.144,0,.027)),P(.019,.116,.032)*Size,.007*Size,.487);
    Mesh.Bar(Stripe,P0(P(-.158,-.04,.027)),P0(P(-.158,.04,.027)),.006*Size,.007*Size);
    if (Detailed)
    {
        Mesh.Press(Paint,P0(P(-.154,0,.059)),P(.046,.154,.018)*Size,.007*Size,.507);
        Mesh.Bar(Stripe,P0(P(-.177,-.058,.058)),P0(P(-.177,.058,.058)),.008*Size,.006*Size);
        Mesh.Ring(Carbon,P0(P(.005,0,-.119)),Z,.098*Size,.006*Size,24,5);
        Mesh.Press(Gun,P0(P(-.144,0,.005)),P(.018,.062,.017)*Size,.006*Size);
    }
}
}
