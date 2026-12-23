#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
// A compact articulated rider in a one-piece racing suit. Endpoints are the
// centreline coordinates; mirrored hand and foot points use the actual controls.
static void SuitParts(FMesh& M,FFinish Suit,P Hip,P Head,P Grip,P Pedal,double Scale,bool WithLegs,bool WithArms,FDesign* Animated)
{
    if (M.Pilot.Suit.A) Suit=FFinish(M.Pilot.Suit,EMat::Matte);
    FMesh& Gloves=Animated?Animated->Add(static_cast<EChannel>(BikerStart+int(FBikeRig::Hands))):M;
    FMesh& Helm=Animated?Animated->Add(static_cast<EChannel>(BikerStart+int(FBikeRig::Helmet))):M;
    FMesh& Shoes=Animated&&WithLegs?Animated->Add(Occupant):M;
    auto Section=[&](int Id,P Root,P End)->FMesh&{
        if (!Animated) return M;
        if (Animated->BikeRig.WheelRatio>0.&&Id>=FBikeRig::ThighL) return Shoes;
        Animated->BikeRig.Rest[Id]={Root,End};
        return Animated->Add(static_cast<EChannel>(BikerStart+Id),Root);
    };
    auto Fabric=[&](FFinish F){if (Animated) F.Mat=EMat::Rubber;return F;};
    P Collar=Head-P(.043,0,.124)*Scale;
    P Upper=FMath::Lerp(Hip,Collar,.844);
    // The same suit panels and helmet chevrons appear on the walking rig.
    // A local torso frame follows the rider from a racing crouch to upright.
    const P Up=(Collar-Hip).GetSafeNormal();
    const P Ahead=(Y^Up).GetSafeNormal();
    const P Side=(Up^Ahead).GetSafeNormal();
    auto Jacket=[&](double Front,double Lateral,double Level){
        return Hip+(Collar-Hip)*Level+(Ahead*Front+Side*Lateral)*Scale;};
    M.Sphere(Fabric(Leather),Hip,P(.145,.169,.11)*Scale,12);
    struct FBand { double Level,Depth,Width; };
    static constexpr FBand Bands[]={{0.,.125,.162},{.187,.124,.149},{.476,.131,.161},
        {.711,.144,.197},{.844,.136,.206},{.927,.106,.149},{1.,.084,.084}};
    M.Surface(Suit,6,18,[&](double U,double V){
        const auto& Band=Bands[FMath::RoundToInt(U*6.)];
        return Jacket(Band.Depth*FMath::Cos(Tau*V),Band.Width*FMath::Sin(Tau*V),Band.Level);
    },[&](double,double V){return Ahead*FMath::Cos(Tau*V)+Side*FMath::Sin(Tau*V);},true);
    M.Tube(Rubber,Upper,Head,.092*Scale,.083*Scale,12);
    M.Rod(Fabric(White),Jacket(0,0,.924),Jacket(0,0,.961),.104*Scale,12);
    M.Bar(Fabric(Charcoal),Jacket(.129,0,.159),Jacket(.148,0,.815),.016*Scale,.021*Scale);
    const bool Bib=M.Entry&&(!Animated||Animated->BikeRig.WheelRatio==0.);
    if (Bib)
    {
        // Stretch the sewn panel over the spine in the torso's local frame
        // so the number follows bicycle hops, wheelies and lean.
        auto Patch=[&](double U,double V,double Lift){
            return Jacket(-.147-.007*V+.038*U*U-Lift,U*.126,.538+.242*V);};
        auto Facing=[&](double,double){return -Ahead;};
        M.Surface(Fabric(Leather),7,5,[&](double U,double V){return Patch(2.*U-1.,2.*V-1.,.003);},Facing);
        M.Surface(Fabric(White),7,5,[&](double U,double V){return Patch((U-.5)*1.86,(V-.5)*1.78,.009);},Facing);
        RaceMark::Paint(M,-Ahead,Fabric(Black),M.Entry,[&](double U,double V,double Height){
            return Patch(U*1.241,V*1.322,.011+Height);});
    }
    else M.Bar(Fabric(Leather),Jacket(-.129,0,.463),Jacket(-.135,0,.854),.211*Scale,.051*Scale);
    FFinish Stitch=Suit.Color.R>147&&Suit.Color.G>147&&Suit.Color.B>147?Carbon:White;
    for (double D:{-1.,1.})
    {
        const int SideIndex=D>0.?1:0;
        P Palm=Grip*P(1,D,1)+Y*Hip.Y;
        P Boot=Pedal*P(1,D,1)+Y*Hip.Y;
        P Shoulder=Upper+Y*(D*.168*Scale);
        P Elbow=FMath::Lerp(Shoulder,Palm,.48)+P(-.089,D*.046,-.103)*Scale;
        P Thigh=Hip+Y*(D*.099*Scale);
        P Knee=FMath::Lerp(Thigh,Boot,.512)+P(.194,D*.052,.082)*Scale;
        M.Bar(Fabric(Stitch),Jacket(.098,.145*D,.814),Jacket(.148,.005*D,.644),.029*Scale,.023*Scale);
        if (!Bib)
        {
            M.Bar(Fabric(White),Jacket(-.161,.091*D,.791),Jacket(-.161,0,.679),.022*Scale,.021*Scale);
            M.Bar(Fabric(Suit),Jacket(-.16,.091*D,.682),Jacket(-.158,0,.579),.021*Scale,.019*Scale);
        }
        M.Bar(Fabric(Stitch),Jacket(-.111,.148*D,.827),Jacket(.061,.174*D,.873),.024*Scale,.02*Scale);
        M.Bar(Fabric(Leather),Jacket(0,.129*D,.073),Jacket(0,.152*D,.589),.031*Scale,.104*Scale);
        if (WithArms)
        {
            FMesh& Sleeve=Section(FBikeRig::SleeveL+SideIndex,Shoulder,Elbow);
            FMesh& Cuff=Section(FBikeRig::CuffL+SideIndex,Elbow,Palm);
            Sleeve.Sphere(Fabric(Suit),Shoulder,P(.086,.087,.089)*Scale,10);
            Sleeve.Tube(Fabric(Suit),Shoulder,Elbow,.081*Scale,.053*Scale);
            Sleeve.Tube(Fabric(Stitch),FMath::Lerp(Shoulder,Elbow,.361),FMath::Lerp(Shoulder,Elbow,.466),.076*Scale,.073*Scale);
            Sleeve.Sphere(Fabric(Leather),Elbow,P(.064,.06,.07)*Scale,10);
            Cuff.Tube(Fabric(Carbon),Elbow,Palm,.058*Scale,.039*Scale);
            Cuff.Rod(Fabric(White),FMath::Lerp(Elbow,Palm,.32),FMath::Lerp(Elbow,Palm,.4),.058*Scale);
            Gloves.Sphere(Rubber,Palm,P(.074,.053,.049)*Scale,10);
            if (Animated&&Animated->BikeRig.WheelRatio>0.)
            {
                for (int Finger=0;Finger<4;Finger++)
                {
                    const P Base=Palm+P(.024,-D*.018,(Finger-1.5)*.019)*Scale;
                    Gloves.Rod(Rubber,Base+Y*(D*.043*Scale),Base,.012*Scale,6);
                    Gloves.Rod(Fabric(Stitch),Base,Base-X*(.039*Scale),.009*Scale,6);
                }
                Gloves.Rod(Rubber,Palm+P(-.042,-D*.019,.026)*Scale,Palm+P(.006,-D*.044,.049)*Scale,.017*Scale,7);
            }
            Cuff.Rod(Fabric(Suit),FMath::Lerp(Elbow,Palm,.746),FMath::Lerp(Elbow,Palm,.866),.048*Scale);
            Gloves.Sphere(Fabric(Suit),Palm+Z*.027*Scale,P(.047,.048,.027)*Scale,8);
        }
        if (!WithLegs) continue;
        FMesh& Leg=Section(FBikeRig::ThighL+SideIndex,Thigh,Knee);
        FMesh& Shin=Section(FBikeRig::CalfL+SideIndex,Knee,Boot);
        Leg.Tube(Fabric(Leather),Thigh,Knee,.099*Scale,.076*Scale,10);
        Leg.Bar(Fabric(Suit),Thigh+Y*(.097*Scale*D),Knee+Y*(.074*Scale*D),.031*Scale,.019*Scale);
        Leg.Sphere(Fabric(Suit),Knee,P(.079,.079,.078)*Scale,10);
        Shin.Tube(Rubber,Knee,Boot,.075*Scale,.052*Scale);
        Shin.Rod(Fabric(White),FMath::Lerp(Knee,Boot,.535),FMath::Lerp(Knee,Boot,.588),.069*Scale);
        Shin.Rod(Fabric(Suit),FMath::Lerp(Knee,Boot,.617),FMath::Lerp(Knee,Boot,.699),.067*Scale);
        Shoes.Sphere(Fabric(Leather),Boot+X*.042*Scale,P(.123,.062,.062)*Scale,10);
        Shoes.Press(Rubber,Boot+P(.044,0,-.041)*Scale,P(.236,.114,.031)*Scale,.009,.497);
    }
    if (Animated&&Animated->BikeRig.Trail&&!Animated->BikeRig.Pedal)
    {
        auto Peak=[&](double U,double V){
            const double Width=2.*V-1.;
            return Head+P(-.017+(.239-.037*Width*Width)*U,Width*(.143-.017*U),
                .117+.019*U-.043*Width*Width)*Scale;
        };
        Helm.Surface(Suit,4,8,Peak,[](double,double){return Z;});
        Helm.Surface(Carbon,4,8,[&](double U,double V){return Peak(U,V)-Z*.011*Scale;},
            [](double,double){return -Z;});
        Helm.Surface(White,1,8,[&](double U,double V){return Peak(1.,V)-Z*.011*Scale*U;},
            [](double,double){return X;});
        for (double D:{-1.,1.})
        {
            Helm.Bar(Suit,Head+P(-.023,.115*D,.041)*Scale,Peak(.311,D>0.?1.:0.),.037*Scale,.031*Scale);
            Helm.Bar(Suit,Head+P(.117,.083*D,-.086)*Scale,Head+P(.184,.037*D,-.062)*Scale,.029*Scale,.029*Scale);
        }
    }
    RacingSuit::HelmetShell(Helm,Suit,M.Pilot.Visor,Head,Scale,Animated!=nullptr);
}

void Rider(FMesh& M,FFinish Suit,P Hip,P Head,P Grip,P Pedal,double Scale,bool WithLegs,bool WithArms)
{
    SuitParts(M,Suit,Hip,Head,Grip,Pedal,Scale,WithLegs,WithArms,nullptr);
}

FMesh& FDesign::OpenHelm(P Center,double Radius,FFinish Rim)
{
    FMesh& Wheel=Add(ExternalSteer,Center);
    Wheel.Ring(Rim,O,X,Radius,.018,24,6);
    Wheel.Rod(Gun,-X*.027,X*.038,.039,10);
    Wheel.Rod(Alloy,-Y*Radius,Y*Radius,.014,7);
    Wheel.Rod(Grey,O,-Z*Radius,.016,7);
    Wheel.Rod(Accent,-X*.029,-X*.035,.021,9);
    Wheel.Rod(Paint,Z*Radius-Y*.014,Z*Radius+Y*.014,.02,7);
    return Wheel;
}
FMesh& FDesign::WheelPilot(FFinish Suit,P Hip,P Helmet,P Wheel,P Grip,P Foot,double Scale,bool WithLegs)
{
    BikeRig.Hip=Hip;
    BikeRig.Head=Helmet;
    BikeRig.Pin=Wheel;
    BikeRig.Scale=Scale;
    const bool Race=Circuit()||Is(TEXT("formula"))||Is(TEXT("kart"))||Is(TEXT("blade"))||
        (Profile&&(Profile->Number||Profile->Has(TEXT("hyper"))||Profile->Has(TEXT("wedge"))));
    const double Lock=Spec.Sea()?1.244:Race&&!PeriodCabin()?1.193:1.573;
    BikeRig.WheelRatio=Lock/FMath::Max(8.,double(Spec.Steer));
    FMesh& Torso=Add(BikerTorso);
    SuitParts(Torso,Suit,Hip,Helmet,Grip,Foot,Scale,WithLegs,true,this);
    return Torso;
}

void FDesign::BikeRider(FFinish Suit,P Hip,P Helmet,P Grip,P Foot,double Scale,bool WithLegs)
{
    BikeRig.Hip=Hip;
    BikeRig.Head=Helmet;
    BikeRig.Scale=Scale;
    BikeRig.Trail=Knobby();
    BikeRig.Quad=QuadBike();
    BikeRig.Pedal=!WithLegs;
    BikeRig.Sport=Is(TEXT("sportbike"))||Is(TEXT("dragbike"))||Is(TEXT("cafe"));
    if (BikeRig.Pin.IsNearlyZero()) BikeRig.Pin=P(Grip.X,Hip.Y,Grip.Z);
    SuitParts(Add(BikerTorso),Suit,Hip,Helmet,Grip,Foot,Scale,WithLegs,true,this);
}

namespace MotorcycleWorks {
static void Chassis(FDesign& D,P Seat,P Foot,P Fork,P Grip,bool Dirt)
{
    FMesh& M=D.Add(),&Bars=D.Handlebar(Fork);
    const auto Paint=D.Paint,Color=D.Livery?D.Accent:Dirt?White:Amber;
    const P Front=D.Hub(0),Rear=D.Hub(2),Pivot(-.137,0,Dirt?.465:.401),Neck=Fork-Z*.134;
    FMesh& Upright=D.Add(LinkFL,Fork);
    FMesh& Swingarm=D.Add(LinkRL,Pivot);
    FMesh& Damper=D.Add(LinkRL,Seat);
    const double Track=Dirt?.078:.092;
    for (double S:{-1.,1.})
    {
        const P Low=Front+Y*Track*S,High=Fork+Y*Track*S;
        Upright.Rod(Bright,Low,High,.022,12);
        Upright.Rod(Gold,FMath::Lerp(Low,High,Dirt?.371:.449),High,.031,12);
        Upright.Rod(Gun,Low,FMath::Lerp(Low,High,.163),.03);
        Upright.Rod(Grey,Low,Low+Y*S*.037,.037,10);
        Upright.Rod(Bright,Low+Y*S*.036,Low+Y*S*.042,.019,6);
        Upright.Rod(Gun,FMath::Lerp(Low,High,.831),FMath::Lerp(Front,Fork,.831),.039);
        Upright.Rod(Grey,High,Fork,.039,10);
        for (double T:{.477,.527,.873}) Upright.Rod(Gun,FMath::Lerp(Low,High,T),FMath::Lerp(Low,High,T+.023),.036);
        if (Dirt)
        {
            Upright.Bar(White,Low+Y*.023*S,FMath::Lerp(Low,High,.317)+Y*.023*S,.034,.081);
            Upright.Bar(Paint,Low+Y*.041*S,FMath::Lerp(Low,High,.189)+Y*.041*S,.013,.041);
        }
        if (S>0.||!Dirt)
        {
            const P Brake=Low+P(-.116,-.008*S,.056);
            Upright.Rod(Grey,Low,Brake,.022);
            Upright.Press(Dirt?Orange:Gold,Brake,P(.059,.041,.117),.023,.561);
            Upright.Rod(Rubber,Brake,FMath::Lerp(Low,High,.534)+X*.039,.009,6);
        }
        const P Axle=Rear+Y*(Dirt?.089:.118)*S,Mount=Pivot+Y*.113*S;
        Swingarm.Bar(Grey,Axle,Mount,.061,.084);
        Swingarm.Bar(Gun,Axle+Z*.019,Mount+Z*.074,.047,.039);
        Swingarm.Rod(Alloy,Axle,Axle+Y*.053*S,.031,10);
        Swingarm.Rod(Gun,Axle+Y*.052*S,Axle+Y*.069*S,.021,6);
        Swingarm.Rod(Bright,Mount,Mount+Y*.074*S,.053,12);
        if (S<0.)
        {
            const P Gear=Axle+Y*.049*S,Chain=Mount+Y*.038*S;
            Swingarm.Rod(Dirt?Gold:Gun,Axle,Gear,.116,22);
            Swingarm.Rod(Grey,Gear,Gear+Y*.004*S,.091,18);
            for (double V:{-1.,1.})
            {
                Swingarm.Bar(Black,Gear+Z*V*.113,Chain+Z*V*.057,.021,.016);
                Swingarm.Bar(Alloy,Gear+Z*V*.118,Chain+Z*V*.062,.011,.011);
            }
        }
        const P Spring=FMath::Lerp(Axle,Mount,.579),Top=Seat+P(-.016,.089*S,-.057);
        Damper.Rod(Bright,Spring,Top,.019);
        Damper.Rod(Grey,Top,FMath::Lerp(Top,Spring,.587),.031);
        for (int K=0;K<6;K++)
            Damper.Rod(Color,FMath::Lerp(Top,Spring,.231+.084*K),FMath::Lerp(Top,Spring,.272+.084*K),.041,9);
        M.Rod(Grey,Pivot,Mount,.063,10);
        M.Bar(Dirt?Grey:Carbon,Mount,Neck+Y*.061*S,.054,.077);
        M.Rod(Gun,Mount,Top,.023);
        M.Rod(Gun,Top,Neck+Y*.067*S,.033);
        const P Peg=Foot*P(1,S,1);
        M.Bar(Grey,Mount,Peg,.047,.04);
        M.Rod(Gun,Peg-Y*.057*S,Peg+Y*.079*S,.021);
        M.Rod(Charcoal,Peg+Y*.003*S,Peg+Y*.073*S,.024);
        const P Palm=Grip*P(1,S,1),Bend=FMath::Lerp(Fork,Palm,.42)+P(.066,0,-.039);
        Bars.Rod(Dirt?Bright:Gun,Fork,Bend,.021);
        Bars.Rod(Grey,Bend,Palm,.02);
        Bars.Rod(Black,Palm-Y*.087*S,Palm+Y*.044*S,.026);
        Bars.Rod(Alloy,Palm+Y*.042*S,Palm+Y*.06*S,.023,8);
        Bars.Rod(Bright,Palm+P(.079,.009*S,-.021),Palm-Y*.099*S,.01,8);
        if (Dirt)
        {
            Bars.Bar(Paint,Palm+P(.039,.064*S,0),Palm+P(.093,.033*S,.016),.037,.051);
            Bars.Bar(Paint,Palm+P(.093,.033*S,.016),Palm+P(.091,-.121*S,.007),.027,.079);
            Bars.Bar(Color,Palm+P(.11,.013*S,.016),Palm+P(.106,-.093*S,.011),.011,.036);
        }
    }
    M.Rod(Grey,Neck,Fork,.041,12);
    FMesh& Guard=D.Add(SkiL,Front);
    auto Arch=[&](double U,double V){
        const double Angle=(Dirt?.617:.474)+U*(Dirt?1.54:1.886);
        const double Radius=D.R+(Dirt?.081:.043)-V*V*.021;
        return P(Radius*FMath::Cos(Angle),V*(Dirt?.083:.089),Radius*FMath::Sin(Angle));};
    Guard.Surface(Dirt?Carbon:Paint,22,8,[&](double U,double V){return Arch(U,V*2.-1.);},
        [&](double U,double){return Arch(U,0.);});
    for (double S:{-1.,1.})
    {
        Guard.Surface(Dirt?Grey:Carbon,22,1,[&](double U,double V){return Arch(U,S)-Z*.028*V;},
            [&](double,double){return Y*S;});
        Guard.Bar(Dirt?Gun:Paint,P(-.041,.083*S,.076),Arch(.747,S),.024,.061);
    }
    const P Case(.024,0,Dirt?.492:.414);
    M.Rod(Gun,Case-Y*.161,Case+Y*.161,.136,20);
    M.Rod(Alloy,Case-Y*.174,Case+Y*.174,.11,20);
    M.Rod(Grey,Case-Y*.179,Case+Y*.179,.096,20);
    M.Rod(Gold,Case-Y*.186,Case+Y*.186,.043,12);
    const P Head=Case+P(.147,0,.246);
    M.Tube(Gun,Case,Head,.126,.107,12);
    for (int K=0;K<5;K++)
    {
        const P Level=FMath::Lerp(Case,Head,.507+.102*K);
        M.Rod(Grey,Level,Level+P(.009,0,.013),.121,12);
    }
    M.Rod(Black,Head,Head+Z*.046,.123,14);
    M.Rod(Bright,Head+Z*.039,Head+Z*.054,.108,14);
    for (double S:{-1.,1.})
    {
        M.Rod(Gun,Case+Y*.071*S,Head+P(.094,.076*S,.091),.039);
        const P Lip=Case+P(.296,.057*S,-.061);
        M.Rod(Dirt?Gold:Grey,Head+Y*.073*S,Lip,.032);
        M.Rod(Bright,Lip,Case+P(-.173,.11*S,-.117),.033);
    }
}

static void Talon(FDesign& D)
{
    FMesh& M=D.Add(),&Screen=D.Add(Outside),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:White;
    const P Seat(-.214,0,.786),Foot(-.184,.191,.303),Fork(.454,0,.922),Grip(.346,.309,.909);
    const P Hip=Seat+P(-.017,0,.104),Helmet(.241,0,1.259);
    Chassis(D,Seat,Foot,Fork,Grip,false);
    M.Loft(Carbon,{{-.367,.304,.104,.079},{-.233,.231,.156,.084},{.126,.249,.177,.119},
        {.293,.346,.16,.163},{.39,.587,.126,.084}},.469,18);
    M.Loft(Paint,{{-.226,.686,.111,.102},{-.091,.758,.141,.114},{.099,.797,.176,.156},
        {.248,.824,.181,.159},{.371,.803,.134,.123},{.429,.791,.106,.081}},.722,20);
    M.Rod(Grey,P(.178,0,.961),P(.178,0,.978),.049,12);
    M.Rod(Bright,P(.178,0,.977),P(.178,0,.986),.033,10);
    M.Loft(Leather,{{-.694,.886,.099,.046},{-.489,.847,.143,.067},{-.379,.809,.146,.056},
        {-.194,.77,.122,.063},{-.041,.794,.103,.051}},.591);
    M.Loft(Paint,{{-.966,.967,.036,.023},{-.877,.937,.104,.044},{-.673,.884,.163,.061},
        {-.416,.793,.156,.076},{-.193,.677,.119,.076},{-.041,.651,.09,.044}},.501);
    M.Loft(Carbon,{{-.897,.919,.071,.034},{-.639,.809,.143,.069},{-.407,.743,.139,.097},
        {-.249,.65,.124,.094}},.463);
    M.Loft(Paint,{{.338,.786,.199,.131},{.486,.847,.238,.133},{.601,.867,.242,.14},
        {.727,.887,.191,.091},{.814,.889,.099,.041},{.861,.911,.046,.024}},.557);
    M.Loft(Carbon,{{.446,.767,.146,.079},{.639,.801,.199,.061},{.741,.831,.138,.057},
        {.831,.864,.054,.066}},.43);
    M.Press(Black,P(.828,0,.857),P(.083,.117,.111),.026,.481);
    Screen.Loft(Glass,{{.374,1.102,.104,.024},{.447,1.063,.164,.087},
        {.563,1.02,.183,.081},{.707,.96,.127,.056},{.776,.931,.084,.037}},.791,24);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        M.Loft(Paint,{{-.237,.34,.051,.064,.12*S},{.028,.371,.067,.168,.151*S},
            {.234,.496,.061,.241,.163*S},{.379,.673,.074,.192,.159*S},
            {.542,.814,.067,.076,.176*S}},.617,16);
        M.Foil(Paint,V(-.279,.142,.267),V(.244,.191,.259),V(.347,.201,.619),V(-.029,.166,.524),.027,Y);
        M.Foil(Carbon,V(-.161,.177,.327),V(.224,.229,.367),V(.476,.221,.792),V(.173,.206,.661),.034,Y);
        M.Foil(Stripe,V(-.214,.172,.291),V(.182,.237,.317),V(.221,.247,.393),V(-.046,.201,.349),.014,Y);
        M.Foil(Stripe,V(.184,.239,.326),V(.261,.242,.431),V(.46,.247,.743),V(.358,.243,.647),.023,Y);
        for (int K=0;K<3;K++)
            M.Bar(Gun,V(.098+.043*K,.233,.499+.04*K),V(.244+.036*K,.25,.509+.042*K),.021,.033);
        M.Bar(Paint,V(-.284,.146,.642),V(.309,.191,.774),.041,.053);
        M.Bar(Stripe,V(-.919,.073,.97),V(-.609,.161,.893),.019,.023);
        M.Bar(Stripe,V(-.609,.161,.893),V(-.404,.159,.813),.021,.029);
        M.Bar(Scarlet,V(-.931,.017,.926),V(-.874,.111,.962),.033,.028);
        Stops.Bar(RedHot,V(-.948,.017,.917),V(-.887,.111,.957),.017,.023);
        M.Foil(Paint,V(.826,.013,.866),V(.816,.049,.961),V(.655,.199,1.023),V(.612,.231,.879),.051,X);
        M.Foil(Black,V(.831,.058,.863),V(.844,.039,.928),V(.691,.211,.982),V(.712,.196,.927),.043,X);
        M.Bar(Ice,V(.867,.052,.912),V(.708,.211,.972),.021,.021);
        M.Bar(Ice,V(.857,.063,.871),V(.792,.137,.911),.022,.013);
        M.Rod(Orange,V(.693,.216,.923),V(.723,.221,.927),.017,8);
        Screen.Rod(Grey,V(.501,.149,.946),V(.577,.306,1.056),.014);
        Screen.Press(Paint,V(.578,.319,1.073),P(.076,.129,.069),.024,.638);
        Screen.Press(Glass,V(.543,.319,1.072),P(.014,.107,.048),.006,.639);
        M.Rod(Gun,V(-.116,.141,.274),V(-.533,.183,.394),.044,12);
        M.Tube(Carbon,V(-.477,.184,.379),V(-.806,.183,.517),.061,.071,16);
        M.Tube(Bright,V(-.756,.182,.496),V(-.813,.183,.521),.077,.067,16);
        M.Rod(Shadow,V(-.809,.183,.523),V(-.822,.183,.529),.053,14);
        M.Bar(Grey,V(-.58,.184,.43),V(-.489,.127,.767),.03,.027);
        M.Foil(D.Kit?Stripe:Carbon,V(.483,.212,.718),V(.691,.186,.754),
            V(.628,.323,.741),V(.487,.321,.713),.023);
        if (D.Kit)
        {
            M.Foil(Paint,V(.479,.203,.794),V(.727,.163,.836),
                V(.624,.339,.836),V(.477,.336,.804),.019);
            M.Bar(Carbon,V(.589,.339,.741),V(.559,.338,.816),.029,.046);
            M.Foil(Stripe,V(-.931,.076,.957),V(-.653,.14,.913),V(-.772,.244,.967),V(-.962,.224,1.004),.023);
        }
    }
    D.BikeRider(Paint,Hip,Helmet,Grip,Foot+Z*.061,.998);
    D.Eye=Helmet+P(.134,0,.049);
    D.SmallConsole(Grip);
}

static void Thorn(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(31,54,102);
    const P Seat(-.204,0,.918),Foot(-.11,.194,.409),Fork(.433,0,1.129),Grip(.369,.341,1.183);
    const P Head(.119,0,1.572);
    Chassis(D,Seat,Foot,Fork,Grip,true);
    M.Loft(Leather,{{-.761,.998,.096,.029},{-.513,.95,.134,.049},
        {-.161,.902,.122,.057},{.087,.929,.147,.061},{.307,.978,.129,.029}},.493);
    M.Loft(Paint,{{-1.056,1.069,.049,.019},{-.824,1.012,.141,.031},
        {-.554,.911,.144,.057},{-.34,.834,.15,.044},{-.089,.844,.121,.061},
        {.116,.884,.149,.093},{.342,.937,.163,.096},{.419,.946,.081,.037}},.541);
    M.Bar(Black,P(-1.017,0,1.042),P(-.681,0,.913),.181,.043);
    M.Press(Scarlet,P(-1.029,0,1.036),P(.073,.167,.046),.019);
    Stops.Press(RedHot,P(-1.059,0,1.038),P(.028,.141,.034),.009);
    M.Loft(Grey,{{-.364,.311,.071,.024},{-.189,.301,.147,.047},
        {.177,.327,.177,.041},{.293,.449,.129,.037},{.323,.567,.136,.023}},.456);
    M.Rod(Black,P(.237,0,.999),P(.237,0,1.054),.041,10);
    M.Rod(Grey,P(.237,0,1.043),P(.237,0,1.069),.029,10);
    M.Rod(Rubber,P(.238,0,1.069),P(.353,0,1.124),.01,7);
    M.Rod(Rubber,P(.353,0,1.124),Fork,.011,7);
    M.Loft(Paint,{{.369,.911,.046,.013},{.501,.919,.144,.037},
        {.614,.891,.148,.041},{.784,.863,.101,.034},{.946,.899,.112,.024},
        {1.087,.891,.076,.017}},.437);
    M.Press(Ink,P(.534,0,1.019),P(.143,.296,.281),.047,.666);
    M.Foil(White,P(.633,-.121,.934),P(.633,.121,.934),P(.571,.143,1.148),P(.571,-.143,1.148),.033,X);
    M.Press(Gun,P(.649,0,1.026),P(.089,.183,.107),.029,.598);
    M.Press(Ice,P(.693,0,1.039),P(.023,.147,.044),.01,.583);
    M.Press(Ice,P(.693,0,.997),P(.023,.073,.018),.009,.583);
    M.Bar(Paint,P(.593,-.142,1.143),P(.593,.142,1.143),.041,.039);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        M.Foil(Ink,V(-.417,.117,.646),V(-.106,.136,.594),
            V(.069,.177,.871),V(-.481,.142,.866),.034,Y);
        M.Foil(Paint,V(.04,.167,.603),V(.321,.163,.713),
            V(.464,.132,.961),V(.166,.163,.981),.044,Y);
        M.Foil(Ink,V(.083,.199,.676),V(.268,.191,.741),
            V(.449,.161,.941),V(.193,.192,.861),.014,Y);
        M.Foil(White,V(.129,.211,.767),V(.347,.193,.849),
            V(.417,.179,.917),V(.136,.207,.826),.013,Y);
        M.Foil(White,V(-.493,.149,.746),V(-.271,.161,.689),
            V(-.161,.177,.89),V(-.607,.144,.951),.029,Y);
        M.Bar(Ink,V(-.931,.119,1.049),V(-.546,.148,.931),.022,.024);
        M.Bar(Ink,V(.713,.101,.892),V(.818,.083,.891),.019,.026);
        M.Bar(Ink,V(.818,.083,.891),V(.975,.091,.918),.019,.026);
        M.Bar(Grey,V(.292,.118,.444),V(.366,.128,.791),.036,.049);
        M.Bar(Ink,V(.251,.147,.921),V(.411,.081,.917),.041,.066);
        for (int K=0;K<4;K++)
            M.Bar(Charcoal,V(.206,.119,.581+.031*K),V(.309,.111,.569+.031*K),.051,.017);
        HistoricGrid::Number(M,V(-.369,.174,.824),Y*S,Z,.096,45,Ink);
        const P Lower=V(-.132,.153,.439),Muff=V(-.486,.187,.74),End=V(-.91,.153,.91);
        M.Rod(Gun,Lower,Muff,.036,10);
        M.Bar(Alloy,V(-.635,.149,.819),V(-.557,.114,.941),.031,.041);
        M.Tube(Alloy,Muff,End,.058,.067,16);
        M.Rod(Ink,FMath::Lerp(Muff,End,.259),FMath::Lerp(Muff,End,.729),.067,14);
        M.Rod(Grey,End,End-X*.041,.068,14);
        M.Rod(Black,End-X*.041,End-X*.056,.044,14);
        if (D.Kit)
        {
            M.Bar(Grey,V(.314,.14,.61),V(.197,.201,.353),.036,.034);
            M.Bar(Paint,V(-.137,.18,.333),V(.206,.202,.341),.034,.061);
            M.Rod(Gun,V(.564,.159,.996),V(.667,.159,1.03),.053,10);
            M.Rod(Ice,V(.664,.159,1.029),V(.687,.159,1.037),.041,12);
        }
    }
    M.Bar(Carbon,P(.309,0,.509),P(.362,0,.792),.249,.071);
    for (int I=0;I<7;I++)
        M.Bar(Grey,P(.346+.008*I,-.117,.537+.037*I),P(.346+.008*I,.117,.537+.037*I),.011,.017);
    D.BikeRider(Paint,Seat+Z*.103,Head,Grip,Foot+Z*.061,.966);
    D.Eye=Head+P(.127,0,.043);
    D.SmallConsole(Grip);
}
}

void FDesign::Motorcycle()
{
    if (Is(TEXT("motocross"))) MotorcycleWorks::Thorn(*this);
    else MotorcycleWorks::Talon(*this);
}


}
