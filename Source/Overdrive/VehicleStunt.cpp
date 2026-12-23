#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Stunts {
static void Willet(FDesign& D)
{
    FMesh& M=D.Add(),&Glazing=D.Add(Outside),&Stops=D.Add(BrakeLamp),&Liner=D.Add(Interior);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(24,54,92);
    M.Loft(Carbon,{{-2.196,.447,.277,.083},{-1.797,.374,.477,.184},
        {-1.267,.339,.568,.211},{.697,.339,.623,.184},
        {1.716,.362,.543,.163},{2.241,.401,.366,.091}},.577);
    Glazing.Loft(Paint,{{-2.223,.654,.197,.146},{-1.911,.693,.421,.241},
        {-1.584,.686,.497,.338},{-.843,.669,.62,.424},
        {.118,.651,.684,.337},{.866,.631,.641,.291}},.738,22);
    M.Loft(Paint,{{.865,.631,.641,.291},
        {1.534,.557,.526,.267},{2.023,.496,.451,.193},
        {2.264,.467,.329,.129},{2.337,.464,.213,.073}},.738,22);
    M.Loft(Paint,{{-1.957,.814,.163,.091},{-1.489,.924,.289,.219},
        {-.963,1.026,.409,.296},{-.636,1.097,.524,.347}},.673);
    Glazing.Loft(Glass,{{-.71,1.047,.508,.318},{-.471,1.094,.571,.333},
        {-.117,1.093,.589,.354},{.209,1.058,.58,.349},{.814,.941,.469,.219},
        {1.114,.867,.274,.087}},.651,22);
    Glazing.Loft(Stripe,{{-.841,1.324,.209,.069},{-.456,1.394,.389,.062},
        {-.123,1.422,.354,.047},{.214,1.386,.248,.029}},.642);
    M.Press(Black,P(2.291,0,.436),P(.099,.554,.144),.049);
    for (int K=-3;K<=3;K++)
        M.Rod(Grey,P(2.349,.061*K,.379),P(2.349,.061*K,.489),.009,6);
    M.Rod(Gun,P(-1.983,0,.771),P(-2.253,0,.778),.124,16);
    M.Ring(Bright,P(-2.22,0,.777),X,.176,.027,20);
    FMesh& Screw=D.Add(AeroProp,AeroPropHub());
    Screw.Rod(Gun,O,X*.379,.076,16);
    Screw.Tube(Stripe,-X*.193,X*.09,.031,.111,18);
    for (int K=0;K<3;K++)
    {
        const double T=K*Tau/3.;
        const P R(0,FMath::Sin(T),FMath::Cos(T)),Tip=R*.891;
        const P Cross=X^R;
        Screw.Foil(Carbon,R*.056-Cross*.061,R*.061+Cross*.061,Tip+Cross*.129,Tip-Cross*.041,.039,X);
        Screw.Foil(White,R*.774-Cross*.048,R*.774+Cross*.127,Tip+Cross*.129,Tip-Cross*.041,.044,X);
    }
    FMesh& Tail=D.Add(AeroTail,P(-1.917,0,1.061));
    M.Tube(Gun,P(-1.921,0,.811),P(-1.921,0,1.127),.127,.103,14);
    Tail.Rod(Grey,P(.049,0,-.472),P(.049,0,.087),.079,12);
    Tail.Foil(Stripe,P(-.219,-1.464,.088),P(.231,-1.457,.084),
        P(.231,1.457,.084),P(-.219,1.464,.088),.067);
    for (double S:{-1.,1.})
    {
        M.Loft(Stripe,{{-2.134,.589,.141,.111,.677*S},{-1.79,.596,.204,.21,.702*S},
            {-1.459,.671,.191,.119,.663*S},{-.914,.568,.291,.197,.663*S},
            {-.517,.534,.263,.319,.681*S},{.843,.479,.259,.281,.718*S},{1.412,.699,.191,.117,.717*S},
            {1.834,.544,.201,.181,.724*S},{2.112,.473,.117,.117,.614*S}},.592);
        M.Bar(Paint,P(-1.863,.787*S,.719),P(-.64,.894*S,.728),.131,.069);
        M.Bar(Paint,P(-.654,.893*S,.732),P(.771,.916*S,.684),.126,.066);
        M.Bar(Carbon,P(-.879,.816*S,.176),P(.901,.831*S,.171),.263,.067);
        for (double Axle:{-D.W,D.W})
        {
            auto Arch=[&](double U,double V){
                const double T=.226+2.697*U;
                return P(Axle+.425*FMath::Cos(T),S*(.594+.369*V),
                    .327+.486*FMath::Sin(T)+.041*(1.-V));};
            M.Surface(Paint,18,6,Arch,[](double U,double){
                return P(FMath::Cos(.226+2.697*U),0,FMath::Sin(.226+2.697*U));});
            M.Surface(Stripe,18,1,[&](double U,double V){return Arch(U,1.)-Z*.061*V;},
                [&](double,double){return S*Y;});
        }
        M.Foil(Paint,P(-2.212,.693*S,.636),P(-1.549,.713*S,.643),
            P(-1.881,.737*S,1.149),P(-2.116,.751*S,1.176),.067,Y);
        if (M.Entry) HistoricGrid::Number(M,P(-1.939,S*.771,.884),Y*S,Z,.161,M.Entry,Carbon);
        M.Press(Scarlet,P(-2.137,.667*S,.581),P(.069,.261,.081),.027);
        Stops.Press(RedHot,P(-2.164,.667*S,.587),P(.041,.207,.061),.011);
        Glazing.Bar(Alloy,P(.027,.553*S,.817),P(.107,.752*S,1.129),.067,.061);
        M.Bar(Paint,P(-.797,.511*S,.696),P(-.666,.569*S,1.127),.127,.097);
        M.Bar(Carbon,P(.193,.419*S,1.361),P(.969,.417*S,.894),.036,.041);
        Liner.Bar(Carbon,P(.194,.421*S,1.361),P(.109,0,1.438),.041,.037);
        Liner.Bar(Leather,P(.194,.421*S,1.361),P(.381,.453*S,.814),.063,.061);
        Liner.Bar(Carbon,P(.157,.523*S,.841),P(.786,.498*S,.874),.087,.083);
        Liner.Press(Gun,P(.351,.468*S,1.013),P(.121,.107,.256),.026,.663);
        M.Press(Black,P(2.044,.544*S,.519),P(.216,.421,.176),.046,.656);
        M.Bar(Ice,P(2.16,.41*S,.537),P(2.152,.709*S,.56),.033,.041);
        M.Bar(Ice,P(2.16,.41*S,.477),P(2.156,.621*S,.501),.029,.026);
        M.Rod(Orange,P(2.112,.686*S,.486),P(2.149,.686*S,.486),.033,10);
        M.Bar(White,P(1.064,.117*S,.897),P(1.554,.101*S,.817),.11,.019);
        M.Bar(White,P(1.551,.101*S,.817),P(2.029,.081*S,.689),.091,.021);
        M.Bar(White,P(2.029,.081*S,.689),P(2.289,.067*S,.571),.089,.021);
        for (int K=0;K<4;K++)
            M.Bar(Shadow,P(-1.351+.116*K,.379*S,1.014),P(-1.363+.116*K,.187*S,1.17+.032*K),.047,.047);
        Glazing.Rod(Grey,P(.283,S*.441,.913),P(.321,S*.713,1.211),.057);
        Glazing.Rod(Paint,P(.323,.533*S,1.172),P(.323,.847*S,1.223),.069,14);
        Liner.Rod(Carbon,P(.268,.446*S,1.179),P(.333,.861*S,1.221),.067,12);
        Tail.Foil(Paint,P(-.281,1.42*S,.009),P(.313,1.42*S,.04),
            P(.037,1.429*S,.579),P(-.224,1.429*S,.591),.061,Y);
        Tail.Bar(White,P(-.224,1.427*S,.522),P(.049,1.427*S,.511),.074,.084);
        if (D.Kit)
            M.Foil(White,P(1.894,.491*S,.269),P(2.191,.396*S,.277),
                P(2.079,.959*S,.209),P(1.876,.979*S,.221),.026);
        FMesh& Inner=D.Add(S<0.?AeroInnerL:AeroInnerR,AeroRoot(S));
        FMesh& Outer=D.Add(S<0.?AeroOuterL:AeroOuterR,AeroRoot(S));
        const P Joint=AeroHinge(S);
        const P End(-.358,1.429*S,.092);
        Inner.Foil(Paint,P(-.536,0,0),P(.581,0,.041),Joint+P(.439,0,.03),Joint-X*.448,.081);
        Inner.Foil(Stripe,P(-.641,0,0),P(-.511,0,0),Joint-X*.419,Joint-X*.574,.093);
        Inner.Rod(Gun,Joint-X*.441,Joint+X*.441,.046,10);
        Inner.Rod(White,P(.567,0,.043),Joint+P(.427,0,.033),.051,10);
        Outer.Foil(Paint,-X*.456,X*.427+Z*.037,End+X*.329,End-X*.173,.077);
        Outer.Foil(Stripe,-X*.567,-X*.417,End-X*.117,End-X*.231,.087);
        Outer.Foil(White,FMath::Lerp(-X*.377,End-X*.116,.763),
            FMath::Lerp(X*.424+Z*.031,End+X*.33,.761),End+X*.339,End-X*.119,.087);
        Outer.Rod(Stripe,X*.417+Z*.037,End+X*.316,.044,10);
        Outer.Foil(Stripe,End-X*.214,End+X*.311,End+P(.021,S*.124,.211),End+P(-.207,S*.151,.206),.043,Y);
        Outer.Rod(S<0.?Scarlet:Ice,End+X*.311,End+X*.371,.039,10);
    }
    D.Cabin(.523,.897,1.214,-.114,.917,true);
    D.GlazedCabin(.489,.991,-.641,true);
}

static void Swerve(FDesign& D)
{
    FMesh& M=D.Add(),&Flux=D.Add(Magnetic),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Glow=D.Livery?D.Accent:FFinish(117,255,128);
    const FFinish Live(31,233,216,EMat::Neon);
    const P Hip(-.167,0,.203),Helmet(-.289,0,.796),Steer(.176,.134,.497),Foot(.487,.137,.183);
    M.Loft(Carbon,{{-1.114,.187,.479,.076},{-.721,.179,.467,.106},
        {-.371,.151,.69,.097},{.281,.146,.674,.091},{.612,.156,.443,.084},
        {1.007,.144,.429,.091},{1.163,.103,.241,.039}},.363);
    M.Loft(Paint,{{-1.116,.343,.419,.124},{-.843,.331,.464,.21},
        {-.586,.276,.423,.183},{-.331,.211,.363,.076},
        {.273,.233,.349,.152},{.446,.284,.318,.191},{.88,.216,.341,.103},
        {1.073,.206,.559,.09},{1.159,.169,.493,.044}},.457);
    M.Press(Leather,P(-.389,0,.424),P(.147,.464,.446),.047,.552);
    M.Loft(Black,{{-.937,.489,.147,.039},{-.637,.634,.231,.139},
        {-.486,.663,.231,.137},{-.439,.654,.201,.114}},.648);
    M.Press(Paint,P(-.61,0,.786),P(.171,.441,.167),.034,.61);
    M.Press(Charcoal,P(-1.089,0,.314),P(.13,.826,.209),.044);
    for (int I=-3;I<=3;I++)
    {
        const P Rib(-1.149,I*.089,.283);
        M.Bar(Grey,Rib-Z*.021,Rib+Z*.069,.021,.031);
        Flux.Rod(Live,Rib-X*.016-Z*.019,Rib-X*.016+Z*.066,.012,6);
    }
    M.Press(Scarlet,P(-1.149,0,.419),P(.061,.779,.047),.017);
    Stops.Press(RedHot,P(-1.183,0,.418),P(.017,.731,.041),.009);
    M.Bar(Glow,P(.449,0,.483),P(.892,0,.324),.143,.029);
    M.Bar(Charcoal,P(.459,0,.496),P(.869,0,.349),.062,.019);
    HistoricGrid::Number(M,P(.663,0,.447),P(.337,0,.942),P(-.942,0,.337),.138,56,Carbon);
    M.Bar(Glow,P(.878,0,.329),P(1.072,0,.303),.147,.019);
    M.Rod(Carbon,P(-D.W,-.641,.193),P(-D.W,.641,.193),.083,12);
    for (double S:{-1.,1.})
    {
        M.Loft(Paint,{{-.544,.221,.141,.107,.489*S},{-.317,.277,.196,.197,.56*S},
            {-.146,.246,.211,.187,.549*S},{.237,.249,.199,.153,.569*S},
            {.513,.174,.139,.101,.529*S}},.456);
        M.Bar(Glow,P(-.314,.596*S,.47),P(.216,.621*S,.409),.107,.039);
        M.Bar(Glow,P(.216,.621*S,.409),P(.493,.589*S,.287),.091,.039);
        M.Bar(Black,P(-.286,.686*S,.143),P(.324,.697*S,.143),.144,.131);
        M.Bar(Grey,P(.376,.411*S,.212),P(.773,.644*S,.181),.048,.064);
        M.Rod(Gun,P(.241,.134*S,.309),P(.641,.604*S,.197),.023);
        M.Bar(Carbon,P(1.069,.313*S,.114),P(1.043,.724*S,.119),.17,.097);
        M.Press(Glow,P(1.073,.692*S,.172),P(.194,.169,.168),.047,.424);
        M.Bar(Ice,P(1.177,.227*S,.167),P(1.157,.624*S,.172),.034,.041);
        M.Bar(Glow,P(-.537,.311*S,.319),P(-.657,.237*S,.774),.051,.047);
        const P Coil(.019,.777*S,.226);
        M.Rod(Gun,Coil-Y*.079*S,Coil+Y*.017*S,.173,20);
        M.Ring(Glow,Coil+Y*.033*S,Y,.159,.017,22,6);
        M.Rod(Black,Coil+Y*.012*S,Coil+Y*.041*S,.123,18);
        for (int K=0;K<6;K++)
        {
            const P Axis=FQuat(Y,K*Tau/6.).RotateVector(Z);
            M.Bar(Grey,Coil+Y*.039*S+Axis*.039,Coil+Y*.039*S+Axis*.115,.024,.024);
            Flux.Rod(Live,Coil+Y*.059*S+Axis*.059,Coil+Y*.059*S+Axis*.109,.011,6);
        }
        Flux.Ring(Live,Coil+Y*.052*S,Y,.139,.017,24,6);
        const P Pad(.017,.456*S,.093);
        M.Press(Carbon,Pad,P(.724,.312,.133),.047);
        for (int J=0;J<5;J++)
        {
            const P Point=Pad+P(-.292+J*.144,0,-.054);
            M.Press(Gold,Point,P(.064,.331,.039),.009);
            Flux.Press(Live,Point-Z*.017,P(.047,.361,.023),.009);
        }
        Flux.Bar(Live,P(-1.083,.391*S,.114),P(-.479,.419*S,.086),.063,.044);
        Flux.Bar(Live,P(.696,.327*S,.093),P(1.11,.719*S,.091),.067,.037);
        if (D.Kit)
        {
            M.Bar(Carbon,P(-.891,.339*S,.276),P(-.963,.363*S,.639),.067,.061);
            M.Foil(Glow,P(-1.167,0,.677),P(-.871,0,.611),P(-.911,.707*S,.609),P(-1.186,.706*S,.661),.039);
            M.Press(Black,P(-1.034,.703*S,.639),P(.301,.051,.246),.021,.473);
        }
    }
    HistoricGrid::Seat(D,M,Hip,Helmet,Steer,Foot,.826,Glow);
}
static void Firefly(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(45,213,221);
    const P Hip(-.173,0,.634),Helmet(-.341,0,1.331),Wheel(.233,.191,1.033),Foot(.804,.161,.547);
    M.Loft(Carbon,{{-2.119,.641,.331,.109},{-1.61,.541,.531,.163},{-.811,.481,.657,.139},
        {.772,.479,.671,.121},{1.116,.557,.511,.153},{1.787,.621,.324,.091},{1.997,.734,.361,.071}},.431);
    M.Loft(Paint,{{-1.274,.766,.327,.156},{-.984,.816,.498,.223},{-.859,.831,.592,.293},
        {-.681,.849,.601,.38},{-.423,.561,.641,.082},{.338,.576,.649,.073},
        {.557,.857,.613,.26},{1.079,.84,.491,.211},{1.639,.824,.424,.167},{2.033,.841,.344,.081}},.489);
    M.Loft(Band,{{.511,1.096,.196,.034},{.913,1.079,.176,.031},
        {1.573,.996,.169,.024},{2.047,.903,.137,.031}},.428);
    M.Press(Black,P(1.953,0,.777),P(.19,.813,.23),.041,.482);
    for (int K=0;K<8;K++) M.Bar(Alloy,P(2.059,.079*(K-3.5),.697),P(2.059,.079*(K-3.5),.849),.021,.037);
    M.Rod(Gun,P(2.084,-.714,.594),P(2.084,.714,.594),.044,12);
    M.Rod(Paint,P(2.083,-.371,.671),P(2.083,.371,.671),.029,10);
    M.Press(Black,P(-1.484,0,.827),P(.994,.593,.502),.114,.397);
    M.Loft(Paint,{{-2.093,.859,.219,.114},{-1.761,1.017,.331,.17},{-1.248,1.159,.296,.218},
        {-.823,1.206,.274,.164}},.632);
    for (int K=0;K<5;K++) M.Bar(Shadow,P(-1.881+.121*K,-.19,1.146+.048*K),
        P(-1.881+.121*K,.19,1.146+.048*K),.057,.047);
    M.Bar(Gun,P(-2.09,-.714,.524),P(-2.09,.714,.524),.082,.064);
    M.Press(Scarlet,P(-2.102,0,.719),P(.097,.374,.091),.031,.567);
    Stops.Press(RedHot,P(-2.149,0,.718),P(.057,.336,.063),.011);
    M.Rod(Grey,P(-.584,-.444,1.687),P(-.584,.444,1.687),.043,12);
    M.Rod(Grey,P(.294,-.449,1.683),P(.294,.449,1.683),.039,12);
    M.Foil(Paint,P(-.681,-.514,1.736),P(.364,-.519,1.722),
        P(.364,.519,1.722),P(-.681,.514,1.736),.046);
    M.Foil(Band,P(-.684,-.127,1.767),P(.367,-.127,1.754),
        P(.367,.127,1.754),P(-.684,.127,1.767),.023);
    M.Press(Carbon,P(.317,0,1.811),P(.173,.921,.12),.041);
    for (int K=0;K<9;K++)
        M.Press(K%2?Ice:White,P(.399,(K-4)*.099,1.807),P(.059,.078,.073),.019);
    for (double S:{-1.,1.})
    {
        const P Roll(-.577,.469*S,1.693),Nose(.296,.469*S,1.681),Footing(.896,.568*S,.719);
        M.Rod(Carbon,Roll,P(-1.537,.419*S,.621),.047,12);
        M.Rod(Grey,Roll,P(-.683,.583*S,.634),.044,12);
        M.Rod(Grey,Roll,Nose,.047,12);
        M.Rod(Grey,Nose,Footing,.041,12);
        M.Rod(Gun,P(-.694,.587*S,.643),P(.541,.509*S,1.284),.029,10);
        M.Rod(Gun,P(-.612,.506*S,1.348),Footing,.031,10);
        M.Sphere(Grey,P(-.612,.506*S,1.348),P(.054),10);
        M.Sphere(Grey,P(.541,.509*S,1.284),P(.052),10);
        M.Rod(Gun,P(-.613,.516*S,1.439),P(-.647,-.547*S,.767),.029,10);
        M.Rod(Band,P(-.679,.619*S,.748),P(.791,.617*S,.927),.043,12);
        M.Bar(Carbon,P(-.787,.674*S,.496),P(.839,.678*S,.485),.161,.117);
        M.Loft(Paint,{{-.781,.743,.137,.211,.596*S},{-.422,.836,.159,.27,.633*S},
            {.047,.767,.149,.194,.611*S},{.429,.692,.136,.131,.613*S},
            {.791,.661,.097,.089,.616*S}},.423);
        M.Bar(Band,P(-.712,.749*S,.724),P(-.363,.787*S,.714),.036,.083);
        M.Bar(Band,P(-.363,.787*S,.714),P(.031,.759*S,.689),.036,.081);
        M.Bar(Band,P(.031,.759*S,.689),P(.574,.746*S,.609),.038,.081);
        M.Press(Gun,P(-.683,.651*S,.914),P(.219,.204,.259),.037,.579);
        for (int K=0;K<4;K++) M.Press(Alloy,P(-.793,.66*S,.829+K*.051),P(.029,.146,.021),.009);
        HistoricGrid::Number(M,P(-.269,.799*S,.899),Y*S,Z,.142,20,Carbon);
        M.Rod(Gun,P(1.629,.411*S,.604),P(2.081,.699*S,.594),.051,10);
        M.Press(Carbon,P(1.919,.507*S,.843),P(.226,.477,.243),.083,.655);
        M.Bar(Ice,P(2.048,.331*S,.809),P(2.037,.674*S,.903),.051,.061);
        M.Bar(Orange,P(2.026,.582*S,.781),P(2.019,.671*S,.803),.037,.043);
        M.Rod(Gun,P(-1.683,.394*S,.563),P(-2.097,.666*S,.534),.053,10);
        M.Rod(Alloy,P(-.733,.372*S,.991),P(-1.437,.554*S,1.394),.041,10);
        M.Bar(Carbon,P(-1.374,.594*S,1.037),P(-1.357,.593*S,1.497),.114,.106);
        const P Jet(-2.124,.477*S,1.279);
        M.Tube(Gun,Jet+X*.037,Jet+X*.594,.223,.233,24);
        M.Tube(Paint,Jet+X*.533,Jet+X*1.114,.269,.169,24);
        M.Tube(Alloy,Jet+X*1.107,Jet+X*1.164,.181,.151,22);
        M.Rod(Black,Jet+X*1.152,Jet+X*1.181,.143,18);
        M.Tube(Grey,Jet+X*.317,Jet+X*.027,.197,.251,22,false);
        M.Ring(Bright,Jet+X*.034,X,.241,.024,22,6);
        M.Rod(Shadow,Jet+X*.084,Jet+X*.097,.217,20);
        M.Ring(Orange,Jet+X*.051,X,.141,.019,20,6);
        M.Ring(Scarlet,Jet+X*.051,X,.184,.018,22,6);
        for (int K=0;K<3;K++) M.Ring(K==1?Band:Carbon,Jet+X*(.391+.194*K),X,.242,.029,22,6);
        for (int K=0;K<10;K++)
        {
            const P Axis=FQuat(X,K*Tau/10.).RotateVector(Z);
            M.Bar(Gun,Jet+Axis*.256+X*.046,Jet+Axis*.229+X*.224,.041,.039);
        }
        FMesh& Torch=D.Add(Flame,Jet);
        Torch.Tube(Ice,X*.086,-X*.447,.221,.166,16);
        Torch.Tube(Plasma,-X*.447,-X*1.763,.166,.011,16);
        for (int K=0;K<4;K++)
        {
            const P Axis=FQuat(X,K*Tau/4.).RotateVector(Z);
            Torch.Tube(Plasma,Axis*.177,Axis*.227-X*.781,.054,.003,8);
        }
        M.Press(Scarlet,P(-2.107,.637*S,.669),P(.081,.167,.081),.014);
        Stops.Press(RedHot,P(-2.147,.637*S,.669),P(.027,.137,.069),.011);
        if (D.Kit)
        {
            M.Bar(Paint,P(-1.687,.513*S,1.31),P(-1.883,.521*S,1.742),.06,.074);
            M.Foil(Carbon,P(-2.136,0,1.837),P(-1.794,0,1.729),P(-1.772,.994*S,1.733),P(-2.117,.994*S,1.819),.053);
            M.Press(Band,P(-1.966,.966*S,1.781),P(.411,.057,.189),.024,.446);
        }
    }
    for (int I=0;I<4;I++)
    {
        const double S=I%2?1.:-1.;
        const P Tire=D.Hub(I),Base(Tire.X,.274*S,.547);
        FMesh& Wish=D.Add(static_cast<EChannel>(LinkFL+I),Base);
        for (double Side:{-1.,1.})
        {
            Wish.Rod(Gun,Base+P(Side*.331,0,-.123),Tire-Z*.111,.047,10);
            Wish.Rod(Grey,Base+P(Side*.291,0,.14),Tire+Z*.141,.039,10);
        }
        Wish.Rod(Bright,Base,Tire,.042,10);
        Wish.Rod(Carbon,Tire-Z*.148,Tire+Z*.153,.11,10);
        const P Crown=Base+P(I<2?-.192:.253,.097*S,I<2?.483:.556);
        M.Rod(Gun,Base-X*.239,Crown,.044,10);
        M.Rod(Gun,Base+X*.239,Crown,.044,10);
        FMesh& Coil=D.Add(static_cast<EChannel>(LinkFL+I),Crown);
        const P Eyelet=FMath::Lerp(Crown,Tire,.744);
        const P Axis=(Eyelet-Crown).GetSafeNormal(),U=(Axis^X).GetSafeNormal(),V=Axis^U;
        Coil.Rod(Alloy,Crown,Tire,.039,10);
        Coil.Rod(Gold,Crown,FMath::Lerp(Crown,Eyelet,.451),.061,10);
        Coil.Ring(Carbon,Eyelet,Axis,.074,.023,14,5);
        auto Spring=[&](double T){return FMath::Lerp(Crown,Eyelet,T)+
            (U*FMath::Cos(T*Tau*6.)+V*FMath::Sin(T*Tau*6.))*.076;};
        for (int K=0;K<42;K++) Coil.Rod(Band,Spring(K/42.),Spring((K+1)/42.),.014,6);
    }
    HistoricGrid::Seat(D,M,Hip,Helmet,Wheel,Foot,1.029,Band);
}
}

void FDesign::StuntMachine()
{
    if (Is(TEXT("magkart"))) Stunts::Swerve(*this);
    else if (Is(TEXT("flyingcar"))) Stunts::Willet(*this);
    else Stunts::Firefly(*this);
}
}
