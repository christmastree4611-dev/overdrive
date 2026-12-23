#include "VehicleDesign.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork {
namespace Grid {
// Open suspension uses the same visual pivots and axle spacing as the wheels.
static void Corners(FDesign& D,bool Kart,bool Desert)
{
    FMesh& M=D.Add();
    for (int I=0;I<4;I++)
    {
        const double S=I%2?1.:-1.,Span=Kart?.131:Desert?.294:.349;
        const P Tire=D.Hub(I);
        const P Hinge(Tire.X,S*(Kart?.089:Desert?.326:.144),D.R*(Kart?.943:Desert?1.214:1.039));
        const P Top(Hinge.X-(I<2?1.:-1.)*Span*.49,S*(Desert?.288:.146),D.R*(Desert?2.31:1.716));
        FMesh& Arms=D.Add(static_cast<EChannel>(LinkFL+I),Hinge);
        M.Rod(Gun,Hinge-X*(Span+.044),Hinge+X*(Span+.044),Kart?.021:.051);
        Arms.Rod(Grey,Tire,Hinge,Kart?.019:.04,10);
        if (Kart)
        {
            if (I<2) Arms.Rod(Alloy,Tire-X*.056,Hinge-X*.127,.011);
            Arms.Rod(Carbon,Tire-Z*.067,Tire+Z*.059,.037,10);
            continue;
        }
        M.Rod(Gun,Hinge,Top,.043);
        if (Desert)
        {
            M.Rod(Alloy,Top,P(Hinge.X*.444,S*.421,.787),.027);
            M.Rod(Grey,Top,Hinge+X*(I<2?.191:-.196),.039);
        }
        for (double K:{-1.,1.})
        {
            Arms.Bar(Desert?Grey:Carbon,Tire-Z*.096,Hinge+P(K*Span,0,-.133),Desert?.066:.043,Desert?.054:.029);
            Arms.Bar(Desert?Gun:Carbon,Tire+Z*.089,Hinge+P(K*Span*.759,0,.126),Desert?.059:.038,Desert?.049:.027);
        }
        Arms.Rod(Grey,Tire-Z*.143,Tire+Z*.141,.093,10);
        FMesh& Shock=D.Add(static_cast<EChannel>(LinkFL+I),Top);
        Shock.Rod(Desert?Bright:Grey,Top,Tire,Desert?.029:.017);
        if (Desert)
        {
            Shock.Rod(Red,Top,FMath::Lerp(Top,Tire,.464),.047);
            for (int K=0;K<8;K++)
                Shock.Rod(K%2?Amber:Gold,FMath::Lerp(Top,Tire,.197+.067*K),FMath::Lerp(Top,Tire,.233+.067*K),.061,9);
        }
    }
}

static void Arrow(FDesign& D)
{
    const FFinish Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp),&Shield=D.Add(Outside);
    const P Hip(-.274,0,.239),Head(-.529,0,.837),Wheel(-.074,.157,.619),Foot(.677,.129,.237);
    Corners(D,false,false);
    M.Loft(Carbon,{{-2.487,.156,.439,.049},{-1.751,.131,.406,.061},{-1.261,.104,.771,.044},
        {.749,.091,.819,.041},{1.293,.112,.574,.053},{1.694,.166,.139,.046}},.377);
    M.Loft(Paint,{{-2.327,.349,.11,.139},{-1.73,.391,.217,.168},{-1.323,.407,.239,.236},
        {-.836,.431,.367,.311},{-.677,.397,.373,.29},{-.421,.362,.347,.174},
        {-.091,.383,.341,.219},{.164,.424,.333,.257},{.671,.446,.273,.211},
        {1.322,.427,.177,.159},{1.917,.329,.141,.122},{2.372,.223,.136,.09},
        {2.591,.189,.087,.049}},.541,22);
    M.Loft(Leather,{{-.691,.612,.263,.066},{-.459,.514,.282,.103},
        {-.091,.533,.271,.063},{.123,.598,.247,.043}},.597);
    M.Loft(Paint,{{-1.937,.494,.076,.093},{-1.317,.643,.179,.199},
        {-.941,.773,.193,.244},{-.747,.816,.176,.233}},.738);
    M.Loft(Carbon,{{-1.179,.836,.079,.073},{-.791,.911,.164,.117},{-.726,.921,.149,.093}},.641);
    M.Press(Black,P(-.724,0,.917),P(.031,.241,.139),.019,.8);
    M.Foil(Ink,P(-1.783,0,.521),P(-.939,0,.746),P(-.774,0,1.031),P(-1.596,0,.987),.037,Y);
    M.Foil(Paint,P(-1.834,0,.477),P(-.883,0,.647),P(-.928,0,.931),P(-1.591,0,.933),.049,Y);
    M.Bar(Ink,P(.311,0,.674),P(.749,0,.656),.104,.019);
    M.Bar(Ink,P(.749,0,.656),P(1.329,0,.587),.104,.019);
    M.Bar(Ink,P(1.329,0,.587),P(1.917,0,.454),.097,.021);
    M.Bar(Ink,P(1.917,0,.454),P(2.372,0,.314),.087,.021);
    HistoricGrid::Number(M,P(1.058,0,.646),P(.127,0,.992),P(-.992,0,.127),.139,27,Carbon);
    Shield.Rod(Carbon,P(.071,0,.617),P(.011,0,.877),.032,12);
    M.Rod(Grey,P(-2.142,0,.397),P(-2.431,0,.443),.079,18);
    M.Rod(Shadow,P(-2.421,0,.443),P(-2.441,0,.445),.061,14);
    M.Press(Carbon,P(-2.392,0,.267),P(.193,.213,.213),.031);
    M.Press(Scarlet,P(-2.498,0,.269),P(.041,.099,.147),.019);
    Stops.Press(RedHot,P(-2.526,0,.269),P(.037,.089,.132),.017);
    for (int K=-3;K<=3;K++)
        M.Foil(Carbon,P(-2.491,K*.133,.077),P(-1.947,K*.133,.077),P(-1.946,K*.133,.141),P(-2.493,K*.133,.224),.019,Y);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        M.Loft(Paint,{{-1.586,.351,.087,.094,.309*S},{-1.139,.347,.201,.133,.398*S},
            {-.651,.361,.273,.181,.479*S},{-.21,.411,.304,.218,.514*S},
            {.134,.439,.289,.199,.518*S},{.314,.469,.236,.147,.561*S}},.489);
        M.Loft(Black,{{.173,.482,.243,.102,.557*S},{.319,.481,.221,.099,.562*S},{.364,.487,.197,.066,.557*S}},.468);
        M.Foil(Ink,V(-1.364,.478,.389),V(-.516,.794,.373),V(-.324,.821,.519),V(-1.147,.591,.437),.019,Y);
        M.Bar(Carbon,V(-1.119,.686,.144),V(.514,.819,.151),.136,.093);
        M.Foil(Paint,V(-1.121,.732,.151),V(.623,.898,.156),V(.191,.873,.207),V(-.241,.861,.206),.031,Y);
        M.Foil(Ink,V(-.619,.788,.254),V(.216,.819,.294),V(.137,.817,.439),V(-.484,.793,.353),.026,Y);
        HistoricGrid::Number(M,V(-.229,.834,.423),S*Y,Z,.149,27,Carbon);
        for (int K=0;K<7;K++)
        {
            const double U=.067*K;
            M.Bar(Gun,V(-.712+U,.337,.559+U*.164),V(-.754+U,.547,.54+U*.159),.031,.019);
        }
        Shield.Rod(Carbon,P(.011,0,.877),V(-.141,.253,.843),.031,10);
        Shield.Rod(Carbon,V(-.141,.253,.843),V(-.643,.277,.801),.033,10);
        Shield.Rod(Carbon,V(-.643,.277,.801),V(-.69,.249,.639),.031,10);
        WingMirror::Race(D,M,V(.131,.27,.477),V(.197,.534,.734),Head+P(.119,0,.039),P(.127,.207,.094),Paint);
        M.Foil(Carbon,V(2.097,0,.151),V(2.557,0,.094),V(2.473,.973,.079),V(2.027,.973,.133),.031);
        for (int K=0;K<3;K++)
        {
            const double Long=2.441-.121*K,Up=.129+K*.059;
            M.Foil(K==1?Ink:Paint,V(Long-.116,.119,Up+.019),V(Long+.023,.119,Up),
                V(Long+.007,.959,Up-.011),V(Long-.147,.959,Up+.039),.026);
        }
        M.Foil(Paint,V(2.013,.961,.067),V(2.459,.961,.053),V(2.486,.961,.289),V(2.061,.961,.349),.031,Y);
        M.Bar(Carbon,V(2.448,.957,.126),V(2.476,.957,.267),.049,.041);
        M.Bar(Ice,V(2.479,.956,.143),V(2.5,.956,.249),.023,.021);
        M.Bar(Ink,V(2.049,.981,.186),V(2.423,.981,.109),.019,.039);
        const int Grade=D.Options.Wing;
        const double Height=Grade==1?-.19:Grade==2?-.081:Grade==3?.019:Grade==4?.109:0.;
        const double Width=Grade==1?.619:Grade==2?.731:Grade==3?.839:Grade==4?.944:.688;
        auto FoilPoint=[&](double U,double Out,double Elevation){return V(U,Width*Out,Elevation+Height);};
        M.Bar(Black,V(-1.948,.136,.341),FoilPoint(-2.341,.183,.788),.067,.091);
        M.Foil(Carbon,FoilPoint(-2.423,0,.806),FoilPoint(-1.996,0,.716),
            FoilPoint(-2.014,1.,.709),FoilPoint(-2.447,1.,.793),.074);
        if (Grade!=1)
        {
            M.Foil(Paint,FoilPoint(-2.584,0,.96),FoilPoint(-2.291,0,.844),
                FoilPoint(-2.283,1.,.839),FoilPoint(-2.581,1.,.957),.051);
            M.Foil(Ink,FoilPoint(-2.594,0,.988),FoilPoint(-2.503,0,.963),
                FoilPoint(-2.502,1.,.961),FoilPoint(-2.591,1.,.986),.017);
        }
        M.Foil(Paint,FoilPoint(-2.541,1.,.589),FoilPoint(-2.034,1.,.693),
            FoilPoint(-2.123,1.,.923),FoilPoint(-2.589,1.,.999),.039,Y);
        HistoricGrid::Number(M,V(-2.32,Width+.024,.814+Height),S*Y,Z,.129,27,Carbon);
        if (D.Kit)
        {
            M.Foil(Carbon,V(-2.129,.187,.511),V(-1.937,.166,.438),V(-1.833,.609,.507),V(-2.143,.626,.544),.044);
            M.Bar(Ink,V(-.417,.797,.144),V(.481,.889,.201),.033,.036);
        }
    }
    HistoricGrid::Seat(D,M,Hip,Head,Wheel,Foot,.942,Paint);
}

static void Spark(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(39,52,117);
    const P Hip(-.211,0,.189),Head(-.297,0,.734),Wheel(.167,.143,.478),Step(.476,.146,.187);
    Corners(D,true,false);
    M.Loft(Carbon,{{-.811,.103,.337,.031},{-.53,.093,.426,.03},
        {-.129,.079,.637,.026},{.274,.084,.623,.029},
        {.583,.101,.429,.036},{.911,.109,.611,.047}},.351,16);
    M.Loft(Paint,{{.657,.159,.427,.061},{.801,.171,.649,.098},
        {.877,.181,.604,.087},{.931,.177,.534,.066},{.956,.176,.197,.047}},.431);
    M.Loft(Black,{{.806,.119,.657,.041},{.929,.117,.574,.036},{.969,.11,.237,.028}},.446);
    M.Loft(Paint,{{.229,.407,.144,.066},{.301,.379,.17,.089},{.566,.286,.127,.088},
        {.713,.221,.141,.077},{.891,.196,.159,.053}},.488);
    M.Foil(Ink,P(.232,-.101,.466),P(.805,-.067,.263),P(.805,.067,.263),P(.232,.101,.466),.023);
    HistoricGrid::Number(M,P(.414,0,.425),P(.337,0,.941),P(-.941,0,.337),.106,8,Ink);
    M.Bar(Leather,P(-.364,0,.157),P(-.471,0,.548),.427,.081);
    M.Rod(Gun,P(-D.W,-.543,.143),P(-D.W,.543,.143),.043,12);
    M.Rod(Charcoal,P(-.898,-.554,.133),P(-.898,.554,.133),.041,10);
    M.Press(Paint,P(-.917,0,.134),P(.081,.467,.086),.019);
    M.Press(Scarlet,P(-.943,0,.14),P(.034,.327,.056),.016);
    Stops.Press(RedHot,P(-.959,0,.141),P(.017,.287,.046),.013);
    const P Motor(-.447,.317,.294);
    M.Rod(Grey,Motor-Y*.131,Motor+Y*.124,.094,16);
    M.Bar(Gun,Motor,Motor+P(-.111,0,.173),.179,.181);
    for (int K=0;K<5;K++)
    {
        const P HeadFin=Motor+P(-.041-.018*K,0,.091+K*.026);
        M.Press(Alloy,HeadFin,P(.178,.211,.017),.005,.48);
    }
    M.Press(Ink,Motor+P(-.124,0,.227),P(.159,.193,.053),.013);
    M.Rod(Carbon,Motor+P(-.127,0,.239),Motor+P(-.094,0,.289),.021);
    M.Rod(Gun,P(-.579,.293,.436),P(-.841,.263,.324),.033,10);
    M.Tube(Grey,P(-.839,.263,.327),P(-.777,-.22,.317),.073,.058,14);
    M.Rod(Bright,P(-.791,-.192,.314),P(-.946,-.234,.307),.034,12);
    M.Rod(Shadow,P(-.941,-.231,.308),P(-.959,-.24,.307),.026,10);
    M.Press(White,P(-.537,-.319,.306),P(.227,.184,.207),.053,.599);
    M.Rod(Carbon,P(-.531,-.326,.391),P(-.531,-.326,.434),.049,10);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        M.Rod(Gun,V(-.871,.441,.143),V(-.516,.347,.16),.026);
        M.Rod(Black,V(-.891,.529,.139),V(-.761,.611,.137),.039);
        M.Press(Ink,V(-.794,.599,.147),P(.144,.097,.139),.041,.67);
        M.Loft(Paint,{{-.367,.187,.106,.069,S*.362},{-.199,.19,.167,.11,S*.479},
            {.159,.166,.173,.106,S*.479},{.309,.149,.161,.071,S*.473},{.359,.148,.091,.061,S*.456}},.419);
        M.Bar(Carbon,V(-.323,.519,.102),V(.31,.619,.084),.11,.036);
        M.Bar(Ink,V(-.189,.647,.219),V(.217,.654,.183),.021,.091);
        M.Bar(White,V(-.19,.659,.169),V(.217,.666,.133),.014,.026);
        HistoricGrid::Number(M,V(-.067,.673,.203),Y*S,Z,.09,8,Ink);
        M.Foil(Ink,V(.771,.609,.234),V(.922,.47,.211),V(.914,.239,.234),V(.833,.413,.267),.024);
        M.Bar(Carbon,V(.951,.231,.197),V(.927,.453,.172),.049,.058);
        M.Bar(Ice,V(.978,.249,.194),V(.954,.431,.174),.014,.024);
        M.Bar(White,V(.93,.216,.177),V(.906,.532,.184),.043,.041);
        M.Rod(Grey,V(-.567,.331,.167),V(-.314,.201,.381),.023);
        M.Rod(Carbon,V(.169,.211,.117),V(.599,.23,.163),.023);
        M.Press(Grey,V(.433,.206,.149),P(.074,.09,.116),.021,.413);
        if (D.Kit)
        {
            M.Bar(Ink,V(.778,.581,.311),V(.813,.546,.136),.054,.063);
            M.Foil(Carbon,V(.614,.426,.119),V(.811,.451,.091),V(.856,.694,.09),V(.703,.681,.136),.026);
        }
    }
    HistoricGrid::Seat(D,M,Hip,Head,Wheel,Step,.874,Paint);
}

static void Nomad(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(33,59,77);
    const P Hip(-.217,0,.592),Head(-.226,0,1.238),Wheel(.183,.193,.986),Foot(.529,.141,.504);
    Corners(D,false,true);
    M.Loft(Carbon,{{-1.866,.479,.331,.079},{-1.317,.413,.473,.119},
        {-.718,.389,.561,.079},{.617,.407,.559,.093},{1.236,.457,.479,.117},
        {1.753,.571,.401,.066}},.491);
    M.Loft(Paint,{{-.971,.653,.449,.171},{-.681,.641,.539,.219},
        {-.398,.536,.501,.081},{.254,.571,.532,.106},{.484,.719,.533,.215},
        {.883,.756,.529,.167},{1.329,.736,.483,.136},{1.754,.689,.367,.099},{1.879,.653,.274,.05}},.629);
    M.Loft(Ink,{{.811,.887,.176,.052},{1.159,.873,.181,.043},
        {1.553,.791,.144,.051},{1.866,.677,.129,.024}},.536);
    M.Press(Black,P(1.833,0,.637),P(.129,.599,.189),.067,.617);
    for (int K=-3;K<=3;K++)
        M.Bar(Grey,P(1.906,K*.071,.576),P(1.907,K*.071,.683),.029,.029);
    M.Rod(Grey,P(1.871,-.641,.483),P(1.871,.641,.483),.043,12);
    M.Press(Gun,P(-1.287,0,.674),P(.816,.817,.426),.099,.393);
    M.Bar(Carbon,P(-1.809,-.566,.449),P(-1.809,.566,.449),.091,.061);
    M.Press(Scarlet,P(-1.862,0,.451),P(.043,.279,.073),.027);
    Stops.Press(RedHot,P(-1.881,0,.451),P(.029,.241,.061),.021);
    M.Rod(Gun,P(-.599,-.376,1.526),P(-.599,.376,1.526),.046,10);
    M.Rod(Gun,P(.239,-.419,1.521),P(.239,.419,1.521),.043,10);
    M.Foil(Paint,P(-.711,-.469,1.586),P(.317,-.447,1.568),
        P(.317,.447,1.568),P(-.711,.469,1.586),.061);
    M.Foil(Ink,P(-.651,-.173,1.627),P(.321,-.177,1.609),
        P(.321,.177,1.609),P(-.651,.173,1.627),.023);
    M.Press(Black,P(-.703,0,1.547),P(.091,.426,.111),.039);
    M.Bar(Scarlet,P(-.751,-.161,1.561),P(-.751,.161,1.561),.011,.026);
    // Spare, strapped to a canted engine cradle.
    const P Spindle(-1.396,0,.943);
    const FQuat Camber(Y,.409);
    const P Axis=Camber.RotateVector(Z);
    M.Rod(Grey,Spindle-Axis*.25,Spindle+Axis*.063,.236,20);
    M.Ring(Rubber,Spindle,Axis,.307,.121,30,8);
    M.Ring(Alloy,Spindle+Axis*.067,Axis,.201,.021,24,6);
    M.Rod(Black,Spindle+Axis*.044,Spindle+Axis*.079,.147,20);
    M.Rod(Bright,Spindle+Axis*.069,Spindle+Axis*.101,.072,12);
    for (int K=0;K<24;K++)
    {
        const FQuat Block=Camber*FQuat(Z,K*Tau/24.);
        M.Block(Charcoal,Spindle+Block.RotateVector(X*.406),P(.074,.08,.173),Block.Rotator());
    }
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        const P Roll=V(-.601,.411,1.531),Front=V(.241,.42,1.522),Cowl=V(.796,.512,.743);
        M.Rod(Gun,Roll,Front,.039,12);
        M.Rod(Gun,Roll,V(-1.604,.49,.537),.046,12);
        M.Rod(Gun,Roll,V(-.669,.526,.413),.043,12);
        M.Rod(Gun,Front,Cowl,.041,12);
        M.Rod(Grey,V(-.591,.408,1.523),V(-.609,-.49,.721),.024);
        M.Rod(Alloy,V(-.616,.516,.971),V(.558,.476,1.083),.027);
        M.Rod(Carbon,V(.551,.476,1.087),V(-.571,.537,.484),.031);
        M.Rod(Carbon,V(-.631,.481,1.263),V(.487,.536,.504),.031);
        M.Loft(Paint,{{-.811,.59,.083,.116,S*.491},{-.614,.671,.096,.216,S*.517},
            {-.211,.641,.104,.186,S*.53},{.374,.697,.105,.179,S*.511},
            {.744,.759,.109,.146,S*.483}},.384,16);
        M.Bar(Ink,V(-.619,.612,.653),V(-.23,.638,.667),.031,.153);
        M.Bar(Ink,V(-.218,.638,.667),V(.529,.621,.731),.031,.153);
        M.Bar(White,V(-.324,.643,.741),V(.489,.616,.807),.023,.029);
        HistoricGrid::Number(M,V(-.224,.667,.68),Y*S,Z,.149,52,Ink);
        M.Bar(Grey,V(-.811,.674,.417),V(.777,.677,.429),.116,.081);
        M.Bar(Gun,V(-.683,.497,.411),V(-.789,.681,.42),.091,.077);
        M.Bar(Gun,V(.606,.501,.419),V(.727,.677,.428),.091,.077);
        const P Lamp=V(.26,.371,1.543);
        M.Rod(Carbon,Lamp-X*.061,Lamp+X*.091,.114,18);
        M.Rod(Alloy,Lamp+X*.076,Lamp+X*.101,.096,18);
        M.Rod(Ice,Lamp+X*.1,Lamp+X*.112,.083,18);
        WingMirror::Race(D,M,V(.551,.487,1.06),V(.518,.719,1.121),Head+P(.127,0,.041),P(.161,.204,.117),Paint,false,.916);
        M.Rod(Grey,V(1.422,.303,.593),V(1.889,.631,.491),.043);
        M.Press(Carbon,V(1.726,.411,.683),P(.274,.291,.164),.071,.539);
        M.Bar(Ice,V(1.884,.283,.679),V(1.858,.504,.72),.029,.053);
        M.Rod(Orange,V(1.836,.504,.647),V(1.862,.508,.647),.031,10);
        M.Rod(Grey,V(-1.619,.367,.543),V(-1.819,.579,.461),.047);
        M.Tube(Alloy,V(-1.224,.439,.639),V(-1.828,.438,.757),.074,.089,14);
        M.Rod(Shadow,V(-1.836,.437,.759),V(-1.849,.438,.763),.071,12);
        const P StrapA=Spindle+Camber.RotateVector(V(-.313,.083,.133));
        const P StrapB=Spindle+Camber.RotateVector(V(.313,.083,.133));
        M.Bar(Black,StrapA,StrapB,.047,.024);
        M.Bar(Black,StrapA,V(-1.796,.313,.649),.047,.024);
        M.Bar(Black,StrapB,V(-.933,.374,.697),.047,.024);
        M.Bar(Paint,V(-1.833,.426,.569),V(-1.607,.453,.584),.161,.106);
        M.Press(Scarlet,V(-1.841,.424,.561),P(.048,.143,.079),.021);
        Stops.Press(RedHot,V(-1.862,.421,.557),P(.039,.124,.066),.014);
        if (D.Kit)
        {
            M.Rod(Ink,V(.191,.453,1.696),V(-.581,.461,1.703),.026);
            M.Rod(Grey,V(.186,.417,1.531),V(.191,.453,1.696),.029);
            M.Rod(Grey,V(-.574,.423,1.527),V(-.581,.461,1.703),.029);
            M.Press(Paint,V(-1.121,.494,.867),P(.277,.124,.434),.047,.411);
        }
    }
    HistoricGrid::Seat(D,M,Hip,Head,Wheel,Foot,1.,Paint);
}
}

void FDesign::OpenWheel()
{
    if (Is(TEXT("formula"))) Grid::Arrow(*this);
    else if (Is(TEXT("kart"))) Grid::Spark(*this);
    else Grid::Nomad(*this);
}
}
