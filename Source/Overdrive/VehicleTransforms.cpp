#include "VehicleDesign.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork {
void FDesign::WinchBuggy()
{
    // Recovery chassis built around the fairlead. The spool, towing head,
    // line and link markers all share the simulation's cable origin.
    FMesh& M=Add();
    FMesh& Outer=Add(Outside);
    FMesh& RedLamp=Add(BrakeLamp);
    const FFinish Safety=Livery?Accent:FFinish(252,219,64);
    const FFinish Frame=Kit>=2?Accent:Carbon;
    const P Fairlead=TowMount();
    M.Press(Gun,P(0,0,.354),P(3.28,1.21,.131),.056);
    M.Loft(Paint,{{-A,.662,.564,.177},{-W,.708,.738,.254},
        {-.711,.651,.756,.338},{.284,.627,.762,.349},
        {.774,.728,.741,.326},{1.203,.723,.714,.207},
        {1.612,.682,.611,.152}},.432,20);
    M.Press(Carbon,P(-1.133,0,.999),P(.764,1.312,.193),.043);
    M.Press(Carbon,P(-1.298,0,1.183),P(.476,.837,.256),.059);
    for (int I=-3;I<=3;I++)
    {
        M.Bar(Grey,P(-1.548,I*.103,1.081),P(-1.541,I*.103,1.266),.031,.046);
        M.Bar(Safety,P(-1.617,I*.119,.603),P(-1.514,I*.119,.763),.051,.047);
    }
    M.Rod(Gun,P(-1.836,-.746,.458),P(-1.836,.746,.458),.073,12);
    M.Rod(Carbon,P(-1.711,-.721,.508),P(-1.711,.721,.508),.068);
    M.Press(Black,P(-1.828,0,.745),P(.174,1.375,.219),.053);
    for (double Sign:{-1.,1.})
    {
        // Double wishbones, coil-overs, inner arch linings and rolled fender lips.
        for (double End:{-1.,1.})
        {
            const P Hub0(End*W,Sign*.885,R);
            const P Pivot(End*W,Sign*.514,.458);
            const P Tower(End*.917,Sign*.706,1.069);
            M.Rod(Grey,Hub0,Pivot,.048);
            for (double T:{-1.,1.})
                M.Rod(Carbon,Hub0-Z*.043,Pivot+P(T*.327,0,-.097),.039);
            M.Rod(Bright,Hub0,Tower,.028);
            M.Rod(Amber,FMath::Lerp(Hub0,Tower,.268),Tower,.057);
            for (int I=0;I<7;I++)
                M.Ring(Rubber,FMath::Lerp(Hub0,Tower,.309+.093*I),(Tower-Hub0).GetSafeNormal(),.064,.011,10,5);
            M.Bar(Frame,Tower,Pivot,.113,.093);
            auto Fender=[&](double U,double V){
                double Angle=.193+U*2.792;
                const double Arch=R+.156+.021*FMath::Sin(Half*V);
                return P(End*W+Arch*FMath::Cos(Angle),Sign*(.652+V*.516),R+Arch*FMath::Sin(Angle));};
            M.Surface(Paint,20,4,Fender,[](double U,double){return P(FMath::Cos(Half*U),0,FMath::Sin(Half*U));});
            M.Surface(Frame,20,1,[&](double U,double V){
                P Point=Fender(U,1.);
                return Point-P(FMath::Cos(Half*U),0,FMath::Sin(Half*U))*(V*.054);},
                [&](double,double){return Y*Sign;});
            M.Bar(Gun,Fender(.5,.19),Tower,.069,.079);
            M.Block(Rubber,P(End*W-.581,Sign*.932,.433),P(.046,.343,.374),FRotator(-9,0,0));
            M.Block(Safety,P(End*W-.626,Sign*.932,.321),P(.037,.317,.041),FRotator(-9,0,0));
        }
        const P TopBack(-.636,Sign*.618,1.733),TopFront(.206,Sign*.619,1.747);
        const P BaseRear(-.798,Sign*.689,.938),BaseFront(.697,Sign*.708,.954);
        const P LowerFront(.539,Sign*.746,.426),LowerRear(-.633,Sign*.751,.428);
        M.Rod(Frame,BaseRear,TopBack,.061);
        M.Rod(Frame,TopBack,TopFront,.053);
        M.Rod(Frame,TopFront,BaseFront,.059);
        M.Rod(Frame,BaseRear,BaseFront,.039);
        M.Rod(Frame,TopBack,P(-1.614,Sign*.636,.819),.046);
        M.Rod(Grey,BaseRear,P(-1.403,Sign*.659,1.079),.039);
        M.Rod(Frame,LowerFront,BaseRear,.047);
        M.Rod(Frame,LowerRear,BaseFront,.044);
        M.Rod(Carbon,LowerRear,LowerFront,.071);
        M.Foil(Paint,BaseRear,LowerRear,LowerFront,BaseFront,.081,Y);
        for (int I=0;I<3;I++)
        {
            P Mark=P(.215-I*.138,Sign*.784,.711);
            M.Foil(I==1?Carbon:Safety,Mark-P(.143,0,.151),Mark-P(.051,0,.151),
                Mark+P(.154,0,.117),Mark+P(.06,0,.117),.017,Y);
        }
        Outer.Quad(Glass,BaseRear,TopBack,TopFront,BaseFront,Y*Sign);
        M.Bar(Gun,TopBack+P(.183,0,-.039),BaseRear+P(.241,0,.042),.081,.057);
        const P Mirror(.423,Sign*.917,1.204);
        M.Rod(Gun,BaseFront,Mirror,.024);
        WingMirror::Fit(*this,M,Mirror,P(.147,.196,.131),Carbon);
        const P Light(1.519,Sign*.657,.948);
        M.Press(Carbon,Light,P(.262,.337,.217),.053);
        for (double Offset:{-.076,.076})
        {
            const P Front=Light+P(.114,Offset,.013);
            M.Rod(Alloy,Front,Front+X*.039,.068,14);
            M.Rod(Ice,Front+X*.038,Front+X*.051,.053,14);
        }
        M.Rod(Frame,P(1.776,Sign*.424,.416),Light,.043);
        M.Rod(Gun,P(1.761,Sign*.439,.391),P(1.264,Sign*.417,.326),.051);
        M.Ring(Safety,P(1.821,Sign*.395,.354),X,.068,.017,14);
        for (int I=0;I<3;I++)
        {
            const P Lens(-1.922,Sign*(.411+I*.096),.779);
            M.Press(Scarlet,Lens,P(.047,.069,.086),.016);
            RedLamp.Block(RedHot,Lens-X*.019,P(.028,.079,.098));
        }
        M.Rod(Frame,P(-1.112,Sign*.629,1.023),P(-1.113,Sign*.629,1.497),.082);
        M.Ring(Grey,P(-1.113,Sign*.629,1.483),Z,.077,.014,16);
        M.Rod(Black,P(-1.113,Sign*.629,1.485),P(-1.113,Sign*.629,1.502),.056,12);
        const P Bracket=Fairlead+Y*(Sign*.278);
        M.Press(Gun,Bracket-X*.204,P(.509,.084,.387),.029);
        M.Rod(Alloy,Bracket-Z*.159,Bracket+Z*.159,.041);
        M.Rod(Alloy,Bracket+P(-.201,0,.076),Bracket+P(-.201,Sign*.127,.076),.093,12);
    }
    Outer.Quad(Glass,P(.697,-.708,.954),P(.206,-.619,1.747),P(.206,.619,1.747),P(.697,.708,.954),X);
    Outer.Quad(Glass,P(-.798,-.689,.938),P(-.636,-.618,1.733),P(-.636,.618,1.733),P(-.798,.689,.938),-X);
    Cabin(.661,1.013,1.461,-.197,.604);
    GlazedCabin(.654,.971,-.779);
    WindshieldTrim(Outer,[](double U,double V){
        return P(Lerp(.697,.206,U),Lerp(.708,.619,U)*(2.*V-1.),Lerp(.954,1.747,U));});
    M.Press(Paint,P(-.216,0,1.755),P(.987,1.387,.098),.026);
    M.Press(Carbon,P(.196,0,1.824),P(.147,1.092,.098),.024);
    for (int I=-5;I<=5;I++)
        M.Press(Ice,P(.275,I*.092,1.831),P(.026,.068,.048),.011);
    M.Press(Shadow,P(-1.921,0,.767),P(.019,.546,.093),.013);
    for (double Sign:{-1.,1.})
    {
        M.Rod(Bright,P(1.848,-.278,.62+Sign*.111),P(1.848,.278,.62+Sign*.111),.039,12);
        M.Rod(White,Fairlead+P(-.18,Sign*.234,.099),Fairlead+P(-.226,Sign*.239,.251),.018);
    }
    WinchAssembly(Fairlead,Safety);
}

void FDesign::WinchAssembly(P Fairlead,FFinish Safety)
{
    const bool Rear=Fairlead.X<0.;
    FMesh& Reel=Add(TowDrum,Fairlead+X*(Rear?.226:-.226));
    Reel.Rod(Grey,-Y*.311,Y*.311,.089,16);
    for (double Sign:{-1.,1.})
    {
        Reel.Rod(Safety,Y*(Sign*.208),Y*(Sign*.245),.228,20);
        for (int I=0;I<8;I++)
        {
            const P Hole=FQuat(Y,Tau*I/8.).RotateVector(Z*.148);
            Reel.Rod(Gun,Hole+Y*(Sign*.241),Hole+Y*(Sign*.251),.027,8);
        }
    }
    for (int I=-9;I<=9;I++)
        Reel.Ring(I%3?Gun:Grey,Y*I*.021,Y,.152,.017,18,5);
    FMesh& Hook=Add(TowHead,Fairlead,Rear?FQuat(Z,Half):FQuat::Identity);
    Hook.Tube(Safety,O,X*.143,.043,.067,12);
    Hook.Ring(Grey,X*.141,X,.069,.012,12);
    Hook.Rod(Ice,X*.151,X*.212,.034,10);
    for (int I=0;I<3;I++)
    {
        const P Prong=FQuat(X,Tau*I/3.).RotateVector(Z);
        Hook.Tube(Gun,X*.189,X*.109+Prong*.123,.033,.028,8);
        Hook.Tube(Bright,X*.109+Prong*.123,X*.018+Prong*.109,.028,.004,8);
    }
    FMesh& Line=Add(TowLine,Fairlead);
    Line.Surface(Safety,TowSteps,TowSides,[](double U,double V){
        return P(U,.016*FMath::Cos(Tau*V),.016*FMath::Sin(Tau*V));},
        [](double,double V){return P(0,FMath::Cos(Tau*V),FMath::Sin(Tau*V));},true);
}

// A flying hydroplane. The wheel pods are high enough for the road tyres to
// retract, and the floats follow the airframe out of the water independently.
void FDesign::Trident()
{
    FMesh& M=Add();
    FMesh& Glazing=Add(Outside);
    FMesh& Stop=Add(BrakeLamp);
    const FFinish Panel=Livery?Accent:White;
    const FFinish Cyan(38,211,246,EMat::Lamp);
    M.Loft(Carbon,{{-A+.077,.349,.501,.171},{-W,.317,.798,.192},
        {-.244,.344,.829,.222},{.969,.376,.787,.223},
        {1.814,.391,.596,.201},{A-.172,.428,.173,.083}},.632,24);
    M.Loft(Paint,{{-A,.557,.386,.149},{-2.223,.636,.628,.306},
        {-W,.687,.696,.389},{-.873,.692,.719,.453},{.051,.693,.768,.412},
        {.916,.687,.708,.327},{1.638,.591,.672,.253},
        {2.299,.503,.473,.181},{A-.061,.491,.213,.097},{A,.491,.058,.031}},.751,30);
    M.Loft(Carbon,{{-1.733,.926,.247,.073},{-1.145,1.039,.416,.249},
        {-.37,.994,.526,.129},{.579,.932,.609,.087},{1.276,.824,.33,.058}},.75,24);
    Glazing.Loft(Glass,{{-1.536,.979,.198,.096},{-1.163,1.082,.401,.201},
        {-.743,1.194,.509,.277},{-.172,1.211,.561,.311},{.171,1.189,.544,.283},
        {.614,1.094,.509,.197},{1.084,.931,.408,.129},{1.331,.847,.226,.043}},.867,24);
    Glazing.Loft(Paint,{{-1.249,1.246,.091,.049},{-.747,1.441,.151,.059},
        {-.181,1.503,.126,.049},{.193,1.453,.112,.03},{.463,1.321,.044,.025}},.89,14);
    M.Press(Gun,P(-A+.046,0,.541),P(.159,.889,.361),.036);
    M.Rod(Carbon,P(-A+.164,0,.548),P(-A-.116,0,.548),.181,22);
    M.Ring(Alloy,P(-A-.115,0,.548),X,.174,.017,24,6);
    M.Rod(Plasma,P(-A-.116,0,.548),P(-A-.124,0,.548),.137,20);
    FMesh& Jet=Add(Flame,P(-A-.131,0,.548));
    Jet.Tube(Plasma,-X*1.253,O,.015,.121,14);
    Jet.Tube(Ice,-X*.483,O,.007,.151,14);
    M.Foil(Carbon,P(-A+.131,-.966,.882),P(-A+.433,-.827,.854),
        P(-A+.433,.827,.854),P(-A+.131,.966,.882),.047);
    M.Press(Scarlet,P(-A+.107,0,.879),P(.043,1.713,.027),.009);
    Stop.Press(RedHot,P(-A+.089,0,.879),P(.039,1.781,.046),.011);
    for (int SideI=0;SideI<2;SideI++)
    {
        const double Sign=SideI?1.:-1.;
        const double Offset=Sign*.911;
        M.Loft(Paint,{{-2.478,.569,.197,.155,Offset},
            {-2.074,.648,.275,.233,Offset},{-W,.763,.292,.167,Offset},
            {-1.095,.683,.281,.213,Offset},{-.629,.557,.251,.126,Offset},
            {.617,.556,.247,.127,Offset},{1.011,.689,.282,.197,Offset},
            {W,.749,.294,.158,Offset},{1.965,.589,.297,.232,Offset},
            {2.362,.484,.172,.147,Offset},{2.454,.442,.089,.072,Offset}},.547,20);
        M.Press(Carbon,P(-2.447,Offset,.599),P(.199,.376,.191),.059,.67);
        M.Press(Scarlet,P(-2.553,Offset,.625),P(.033,.309,.039),.012);
        Stop.Press(RedHot,P(-2.568,Offset,.628),P(.027,.324,.058),.012);
        for (double End:{-1.,1.})
        {
            auto Arch=[&](double U,double V){
                const double Angle=.126+U*(Half-.252);
                const double Radius=R+.112+V*.039;
                return P(End*W+Radius*FMath::Cos(Angle),Sign*(B-.021+V*.027),R+Radius*FMath::Sin(Angle));};
            M.Surface(Trim,22,2,Arch,[&](double,double){return Y*Sign;});
            M.Surface(Carbon,22,1,[&](double U,double V){
                return Arch(U,0.)-Y*(Sign*V*.391);},[](double U,double){return P(-FMath::Cos(Half*U),0,-FMath::Sin(Half*U));});
            M.Surface(Panel,22,1,[&](double U,double V){
                return Arch(U,.717+.276*V)+Y*Sign*.006;},[&](double,double){return Y*Sign;});
        }
        M.Bar(Carbon,P(-1.022,Sign*.917,.446),P(1.013,Sign*.914,.436),.513,.251);
        M.Bar(Panel,P(-1.029,Sign*1.184,.426),P(1.019,Sign*1.182,.429),.031,.139);
        M.Bar(Cyan,P(-1.021,Sign*1.202,.449),P(1.011,Sign*1.201,.449),.014,.027);
        const P Tail(-2.139,Sign*.873,.803);
        M.Foil(Paint,Tail-X*.296,Tail+X*.625,Tail+P(.112,Sign*.192,.604),Tail+P(-.292,Sign*.198,.641),.073,Y);
        M.Foil(Panel,Tail+P(-.314,Sign*.177,.511),Tail+P(.201,Sign*.169,.491),
            Tail+P(.101,Sign*.203,.595),Tail+P(-.29,Sign*.209,.635),.081,Y);
        M.Bar(Scarlet,Tail-X*.31,Tail+P(-.321,Sign*.201,.634),.043,.031);
        M.Bar(Carbon,P(-1.239,Sign*.355,1.026),P(-.633,Sign*.504,1.204),.076,.061);
        M.Bar(Carbon,P(-.633,Sign*.504,1.204),P(.09,Sign*.568,1.189),.061,.059);
        M.Bar(Carbon,P(.09,Sign*.568,1.189),P(1.117,Sign*.418,.948),.062,.059);
        M.Bar(Panel,P(.486,Sign*.483,1.143),P(1.638,Sign*.565,.737),.047,.058);
        M.Press(Carbon,P(2.324,Offset,.532),P(.192,.312,.163),.039,.603);
        for (int I=0;I<3;I++)
        {
            P Lamp(2.411,Offset+I*.076*Sign-.071*Sign,.537);
            M.Rod(Ice,Lamp,Lamp+X*.029,.028,12);
        }
        M.Bar(Cyan,P(2.493,Sign*.146,.538),P(2.326,Sign*.813,.571),.029,.027);
        M.Bar(Carbon,P(2.472,Sign*.186,.426),P(2.393,Sign*.893,.392),.159,.053);
        M.Bar(Panel,P(1.454,Sign*.343,.794),P(A-.183,Sign*.076,.591),.042,.026);

        // The wing begins swept against the sill. Its flight transform and
        // telescoping fan support are shared by the runtime and art previews.
        const P Root=TridentRoot(Sign);
        FMesh& Wing=Add(SideI?TriWingR:TriWingL,Root);
        auto WingSkin=[&](double U,double V,double Face){
            const double Swing=.806*V-.1*FMath::Sin(Half*V);
            const double Chord=1.421-.889*V;
            const double Thickness=(.034+FMath::Sin(Half*U)*.073)*(1.-V*.54);
            return P(Chord*(U-.534)-Swing,Sign*V*3.517,.098*V+.149*V*V+Face*Thickness);};
        for (double Face:{-1.,1.})
        {
            auto Normal=[&](double,double){return Z*Face;};
            Wing.Surface(Paint,12,15,[&](double U,double V){return WingSkin(U,V,Face);},Normal);
            Wing.Surface(Panel,9,2,[&](double U,double V){return WingSkin(U,.664+.179*V+.072*U,Face)+Z*Face*.008;},Normal);
            Wing.Surface(Carbon,9,2,[&](double U,double V){return WingSkin(U,.181+.14*V,Face)+Z*Face*.009;},Normal);
        }
        for (double U:{0.,1.})
            Wing.Surface(U==0.?Carbon:Panel,15,1,[&](double V,double Q){return WingSkin(U,V,Q*2.-1.);},
                [&](double,double){return X*(U==0.?-1.:1.);});
        Wing.Surface(Panel,10,1,[&](double U,double Q){return WingSkin(U,1.,Q*2.-1.);},
            [&](double,double){return Y*Sign;});
        const P Tip=WingSkin(.44,1.,1.);
        Wing.Foil(Carbon,Tip-X*.318,Tip+X*.23,Tip+P(.079,Sign*.099,.299),
            Tip+P(-.316,Sign*.132,.332),.036,Y);
        Wing.Rod(Sign>0.?Ice:Scarlet,Tip+P(-.316,Sign*.132,.339),Tip+P(.079,Sign*.099,.306),.027,10);

        const P Disc=TridentHub(Sign);
        FMesh& Duct=Add(SideI?TriDuctR:TriDuctL,Disc);
        Duct.Ring(Carbon,O,Z,.438,.086,28,8);
        Duct.Ring(Panel,Z*.061,Z,.441,.046,28,7);
        Duct.Ring(Cyan,Z*.102,Z,.442,.012,28,5);
        for (double End:{-1.,1.})
        {
            Duct.Bar(Carbon,P(End*.307,Sign*.198,.055),P(End*.212,Sign*.17,.167),.069,.044);
            Duct.Bar(Gun,P(End*.328,-Sign*.193,.06),P(End*.183,-Sign*.113,.141),.056,.031);
        }
        Duct.Rod(Gun,-Z*.081,Z*.053,.113,16);
        Duct.Rod(Plasma,Z*.051,Z*.089,.081,16);
        for (int I=0;I<4;I++)
        {
            const P Dir=FQuat(Z,Tau*I*.25).RotateVector(X);
            Duct.Bar(Grey,Dir*.067-Z*.051,Dir*.393-Z*.051,.031,.022);
        }
        FMesh& Blades=Add(SideI?TriFanR:TriFanL,Disc);
        for (int I=0;I<8;I++)
        {
            const P Dir=FQuat(Z,Tau*I/8.).RotateVector(X);
            const P Spur=Dir^Z;
            Blades.Foil(Trim,Dir*.079-Spur*.034,Dir*.116+Spur*.043,Dir*.338+Spur*.014+Z*.021,
                Dir*.343-Spur*.077-Z*.014,.019,Z);
        }
        FMesh& Strut=Add(SideI?TriStrutR:TriStrutL,P(0,Sign*.721,.417));
        for (double End:{-1.,1.})
        {
            const P Base(End*.793,0,0);
            Strut.Rod(Gun,Base,Base-Z,.076,12);
            Strut.Rod(Grey,Base,Base-Z*.476,.102,12);
            Strut.Rod(Panel,Base-Z*.379,Base-Z*.457,.108,12);
            Strut.Rod(Carbon,Base-X*End*.227,Base-Z,.043,8);
        }
        FMesh& Pod=Add(SideI?TriFloatR:TriFloatL,P(0,Offset,.368));
        Pod.Loft(Carbon,{{-2.187,.082,.094,.071},{-1.941,.046,.173,.121},
            {-.967,.017,.241,.146},{.097,0,.211,.169},{1.547,.043,.171,.136},
            {2.063,.136,.186,.082},{2.357,.194,.031,.028}},.574,16);
        Pod.Bar(Panel,P(-1.688,Sign*.211,.023),P(1.682,Sign*.207,.077),.033,.059);
        Pod.Rod(Gun,P(-2.039,0,.047),P(-2.258,0,.046),.134,12);
        Pod.Rod(Plasma,P(-2.261,0,.047),P(-2.279,0,.047),.091,12);
    }
    Cabin(.512,1.011,1.342,-.249,.481,true);
    GlazedCabin(.506,1.031,-.861,true);
}
}
