#include "VehicleDesign.h"

namespace OD::Coachwork {
// Some racing shells and tall cabs use lofted glazing with no separate
// rectangular pane. These two stations describe the portion swept in front
// of the driver. The end points stay inside the curved glass and its pillars.
static void MouldedWindscreen(FDesign& D)
{
    struct FPane
    {
        const TCHAR* Body;
        double FootX,Sill,CrownX,Brow,Span,Wrap;
    };
    static constexpr FPane Panes[]={
        {TEXT("chop"),        .201,.874,.091,1.217,.484,.011},
        {TEXT("microbubble"), .984,1.039,.391,1.499,.514,.123},
        {TEXT("prototype"),   .733,.619,.127,1.027,.323,.067},
        {TEXT("trident"),     1.074,.977,.147,1.464,.486,.093},
        {TEXT("r969"),        .861,.589,.197,.979,.441,.082},
        {TEXT("outlaw"),      1.084,.557,.196,1.029,.578,.073},
        {TEXT("sandrig"),     .683,1.178,.293,1.571,.677,.026},
        {TEXT("armoured6x6"), 2.378,1.889,1.447,2.541,1.074,.014},
        {TEXT("swimtruck"),   1.611,1.691,.893,2.381,.891,.022},
        {TEXT("flyingcar"),   .979,.966,.206,1.393,.474,.083},
        {TEXT("monsterbus"),  2.477,2.517,2.056,3.188,.764,.047},
        {TEXT("crashtender"), 4.497,1.903,3.619,3.017,1.189,.089},
        {TEXT("openbus"),     4.788,1.581,4.788,2.589,1.097,0.},
        {TEXT("divecoupe"),   1.443,.771,.504,1.183,.531,.109},
        {TEXT("miniloader"),  .754,1.187,.413,2.027,.456,.029},
        {TEXT("sprayer"),     2.927,2.774,2.526,3.997,.853,.031},
        {TEXT("fanracer"),    1.091,.647,.351,.969,.431,.064},
        {TEXT("hydrocar"),    1.339,.781,.561,1.239,.661,.113}
    };
    for (const auto& Pane:Panes)
    {
        if (!D.Is(Pane.Body)) continue;
        D.Windshield.Capture([&](double U,double V)
        {
            const double Side=V*2.-1.;
            return P(Lerp(Pane.FootX,Pane.CrownX,U)-Side*Side*Pane.Wrap,
                Side*Pane.Span*(1.-.039*U),Lerp(Pane.Sill,Pane.Brow,U)-.23*Side*Side*Pane.Wrap);
        });
        return;
    }
}

void FDesign::GlazedCabin(double Width,double Sill,double Rear,bool Single)
{
    Laminate=true;
    if (!Windshield.Valid()&&!Spec.Air()&&!Spec.Sea()) MouldedWindscreen(*this);
    const bool Vintage=OldTimer()||Is(TEXT("muscle"))||Is(TEXT("saloon64"))||
        (Profile&&(Profile->Has(TEXT("classic"))||Profile->Has(TEXT("retro"))));
    const bool Aviation=Spec.Air();
    const bool Race=Aviation||Is(TEXT("coupe"))||Is(TEXT("blade"))||Is(TEXT("maglev"))||Is(TEXT("rally"))||Is(TEXT("rotarygt"))||
        (Profile&&(Profile->Number||Profile->Has(TEXT("hyper"))||Profile->Has(TEXT("tuner"))));
    const bool Fine=Profile&&(Profile->Has(TEXT("luxury"))||Profile->Has(TEXT("limousine")));
    FFinish Upholstery=Fine?FFinish(121,67,48,EMat::Matte):Vintage?FFinish(93,56,42,EMat::Matte):Leather;
    FFinish Piping=Fine?FFinish(221,169,116):Race?Paint:Vintage?FFinish(186,153,111):Grey;
    FFinish Stitch=Race?Red:Vintage?Gold:Alloy;
    const FFinish Fabric(22,28,33,EMat::Matte);
    const double Headroom=FMath::Clamp((H-Eye.Z-.021)/.173,.704,.944);
    const double Scale=FMath::Min(Headroom,FMath::Clamp(Width*1.391,.677,.982));
    const double SeatHalf=FMath::Min(.207*Scale,Width*.331);
    const double Neck=FMath::Max(Rear+.184,Eye.X-.111*Scale);
    const P Helmet(Neck,Eye.Y,Eye.Z-.063*Scale);
    const P Hip=Helmet+P(.041,0,-.589)*Scale;
    const bool ConsoleClose=Is(TEXT("forklift"))||Is(TEXT("trackwork"))||Is(TEXT("minitruck"))||
        Is(TEXT("regent"))||Is(TEXT("monsterbus"));
    const P Column=Eye+P(ConsoleClose?.241:.371,0,-.274)*Scale;
    const P Wheel=Column+X*(ConsoleClose?.022:.056);
    const double Radius=.164*Scale;
    FMesh& TrimMesh=Add(Outside);
    // Seat backs and harnesses remain in the parked car when its driver exits.
    for (int I=0;I<(Single?1:2);I++)
    {
        const double SideY=I?-Eye.Y:Eye.Y;
        const P Top(Neck-.169*Scale,SideY,Helmet.Z+.011*Scale);
        const P Shoulder=Top-P(-.019,0,.167)*Scale;
        const P Foot=Top-P(-.141,0,.59)*Scale;
        TrimMesh.Block(Fabric,Foot+P(.054,0,-.087),P(.341,SeatHalf*1.794,.176));
        if (Foot.Z>Sill-.163)
        {
            const P Stand(Foot.X,SideY,Sill-.244);
            TrimMesh.Bar(Carbon,Stand,Foot,.319,.311);
            TrimMesh.Block(Grey,Stand,P(.389,SeatHalf*1.883,.073));
        }
        TrimMesh.Bar(Upholstery,Foot,Shoulder,SeatHalf*1.736,.122*Scale);
        TrimMesh.Press(Fabric,Shoulder,P(.147*Scale,SeatHalf*1.839,.163*Scale),.037*Scale,.437);
        TrimMesh.Press(Upholstery,Top,P(.139*Scale,SeatHalf*1.43,.173*Scale),.046*Scale,.479);
        for (double S:{-1.,1.})
        {
            const P Low=Foot+Y*(S*SeatHalf*.871);
            const P High=Shoulder+Y*(S*SeatHalf*.893);
            TrimMesh.Bar(Fabric,Low,High,.064*Scale,.163*Scale);
            TrimMesh.Bar(Piping,Low+X*.094*Scale,High+X*.067*Scale,.019,.024);
            TrimMesh.Rod(Race?Carbon:Alloy,Shoulder+Y*S*.067*Scale,Top+Y*S*.067*Scale,.012,6);
            const P Slot=Shoulder+P(.069,S*.077,.019)*Scale;
            TrimMesh.Block(Black,Slot,P(.047,.066,.039)*Scale);
            if (Race)
            {
                TrimMesh.Bar(Stitch,High,Top+Y*(S*.101)*Scale,.036,.049);
                TrimMesh.Rod(Carbon,High+P(.052,S*.059,.027),Top+P(.037,S*.094,.069),.029);
            }
        }
        if (I)
            TrimMesh.Bar(Charcoal,Shoulder+P(.094,-.133,.017)*Scale,Foot+P(.061,.126,.011)*Scale,.051,.021);
        TrimMesh.Bar(Piping,Top+P(.067,-.088,.019)*Scale,Top+P(.067,.088,.019)*Scale,.017,.011);
    }
    // Cut the top of the fascia below the eye line. Cockpit instruments and
    // the moving hand rig take its place in the first-person camera.
    const double BoardZ=FMath::Min(Eye.Z-.169,FMath::Max(Sill-.021,Eye.Z-.286));
    const P Panel(Column.X+(ConsoleClose?.076:.184),0.,BoardZ-.051);
    const double Reach=FMath::Max(.17,Panel.Z-Sill+.239);
    TrimMesh.Press(Carbon,Panel+P(.043,0,-.493*Reach),P(.264,Width*1.734,Reach),.049,.39);
    if (Eye.Z-Sill>.619)
    {
        for (double Sign:{-1.,1.})
        {
            const P Wall=Panel+P(-.319,Sign*Width*.836,-.381*Reach);
            TrimMesh.Block(Upholstery,Wall,P(.726,.099,Reach*.871));
            TrimMesh.Bar(Piping,Wall+P(-.137,0,.311*Reach),Wall+P(.241,0,.311*Reach),.111,.043);
        }
    }
    TrimMesh.Press(Upholstery,Panel,P(.219,Width*1.713,.166),.049,.372);
    TrimMesh.Bar(Piping,Panel+P(.094,-Width*.787,.039),Panel+P(.094,Width*.787,.039),.016,.027);
    const P Brow(Panel.X-.041,Eye.Y,BoardZ+.037);
    TrimMesh.Press(Fabric,Brow,P(.181,.397,.139)*Scale,.039*Scale,.523);
    // The exterior dash stays on the Outside channel. Switched front lamps
    // would otherwise expose this strip to the first-person camera.
    const FFinish Glow=Race?FFinish(247,97,26,EMat::Unlit):FFinish(91,207,247,EMat::Unlit);
    for (int I=-5;I<=5;I++)
        TrimMesh.Block(Glow,Brow+P(-.087,.029*I,.014)*Scale,P(.009,.024,.014)*Scale);
    TrimMesh.Rod(Charcoal,Wheel,Wheel+X*(ConsoleClose?.103:.173),.046,8);
    FMesh& Steering=Add(ExternalSteer,Wheel);
    if (Aviation)
    {
        for (double Sign:{-1.,1.})
        {
            const P Base=P(0,Sign*.954,-.317)*Radius;
            Steering.Bar(Gun,O,Base,.026,.019);
            Steering.Rod(Rubber,Base,Base+Z*Radius*.838,.024,10);
            Steering.Rod(Red,Base+Z*Radius*.833,Base+Z*Radius*.941,.017,8);
        }
    }
    else Steering.Ring(Vintage?Upholstery:Rubber,O,X,Radius,.018,18,5);
    Steering.Rod(Fabric,-X*.031,X*.031,.051,10);
    for (double S:{-1.,1.})
        Steering.Bar(Alloy,O,Y*S*Radius,.021,.024);
    Steering.Bar(Race?Orange:Alloy,O,-Z*Radius,.023,.031);
    FFinish Suit=Paint;
    Suit.Mat=EMat::Rubber;
    const bool Animated=(Spec.Kind==EKind::Car||Spec.Kind==EKind::Amphibian||Spec.Kind==EKind::Boat)&&
        !Industrial()&&!Commercial()&&!QuadBike()&&BikeRig.Scale<=0.;
    const P Grip(Wheel.X,Radius*.965,Wheel.Z+Radius*.246);
    FMesh& Driver=Animated?WheelPilot(Suit,Hip,Helmet,Wheel,Grip,O,Scale,false):Add(Occupant);
    if (!Animated) Rider(Driver,Suit,Hip,Helmet,Grip,O,Scale,false,true);
    for (double S:{-1.,1.})
    {
        const P Shoulder=Helmet+P(-.031,.131*S,-.174)*Scale;
        const P Buckle=Hip+P(.124,.061*S,.071)*Scale;
        if (Race)
        {
            Driver.Bar(Red,Shoulder+X*.077,Buckle,.044,.026);
            Driver.Bar(Red,Shoulder+X*.077,Shoulder-X*.113,.043,.021);
        }
        else if (S<0.)
            Driver.Bar(Charcoal,Shoulder+P(.133,-.044,.021),Buckle+P(.039,.149,.033),.068,.036);
    }
}
}
