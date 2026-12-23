#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace Finalists {
static void Vesper(FDesign& D)
{
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:White;
    const FFinish Cloth(24,31,43,EMat::Matte);
    FMesh& M=D.Add(),&Pilot=D.Add(Occupant);
    // The flyer rests prone on a carbon skid between the two intake tunnels.
    M.Loft(Carbon,{{-.741,.146,.081,.034},{-.119,.129,.173,.089},
        {.423,.094,.203,.073},{.797,.076,.091,.067}},.641);
    Pilot.Loft(Cloth,{{-.169,.234,.083,.064},{-.059,.247,.186,.117},
        {.206,.271,.167,.139},{.443,.267,.224,.146},{.637,.263,.141,.121}},.713);
    Pilot.Sphere(Paint,P(.784,0,.317),P(.184,.152,.171),16);
    Pilot.Sphere(White,P(.831,0,.276),P(.149,.153,.097),14);
    Pilot.Sphere(Glass,P(.884,0,.327),P(.113,.157,.107),16);
    Pilot.Bar(Bright,P(.969,-.081,.383),P(.969,.081,.383),.011,.009);
    Pilot.Rod(Black,P(.746,-.149,.311),P(.746,.149,.311),.057,14);
    Pilot.Rod(Carbon,P(.739,-.156,.313),P(.739,.156,.313),.043,12);
    M.Loft(Paint,{{-.591,.389,.061,.049},{-.164,.443,.204,.137},
        {.281,.471,.234,.124},{.473,.439,.191,.114},{.643,.377,.077,.043}},.63);
    M.Press(Carbon,P(.099,0,.537),P(.416,.337,.131),.043);
    M.Bar(Band,P(-.249,0,.582),P(.311,0,.609),.067,.017);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Hip=V(-.039,.094,.243),Knee=V(-.477,.161,.216),Ankle=V(-.894,.226,.171);
        const P Shoulder=V(.469,.196,.296),Elbow=V(.201,.423,.289),Fist=V(.013,.633,.289);
        Pilot.Tube(Cloth,Hip,Knee,.114,.079,12);
        Pilot.Tube(Paint,Knee,Ankle,.084,.051,12);
        Pilot.Tube(White,Knee,Knee-X*.089,.089,.081,12);
        Pilot.Sphere(Black,Ankle-X*.073,P(.146,.069,.074),12);
        Pilot.Bar(Gun,Ankle+V(-.177,.004,.039),Ankle+V(.033,.004,.069),.117,.027);
        Pilot.Tube(Paint,Shoulder,Elbow,.099,.063,12);
        Pilot.Tube(White,Shoulder,Shoulder+V(-.096,.104,0),.101,.094,12);
        Pilot.Tube(Cloth,Elbow,Fist,.076,.053,12);
        Pilot.Sphere(Paint,Fist,P(.107,.057,.059),12);
        Pilot.Rod(Black,Fist-Z*.071,Fist+Z*.044,.023);
        M.Rod(Gun,V(-.053,.139,.147),Fist-Z*.051,.027);
        M.Bar(Black,V(.411,.226,.233),V(.317,.137,.536),.051,.034);
        M.Bar(White,V(-.13,.174,.437),V(.343,.211,.527),.023,.017);
        auto Rib=[&](double T,double W){
            return V(.513-1.377*W-.686*T+.869*T*W,.119+T*1.323,.439+.07*T-.057*W+.086*FMath::Sin(W*Half));};
        M.Surface(Paint,16,10,Rib,[](double,double){return Z;});
        M.Surface(Charcoal,16,8,[&](double U,double W){return Rib(U,W)-Z*.026;},[](double,double){return -Z;});
        for (double W:{0.,1.})
            M.Bar(Carbon,Rib(0,W)-Z*.014,Rib(1,W)-Z*.014,.061,.044);
        for (double Offset:{.269,.694})
            M.Surface(Band,3,11,[&](double U,double W){return Rib(Offset+.071*U+.137*W,W)+Z*.009;},
                [](double,double){return Z;});
        M.Foil(Band,Rib(1,1.),Rib(1,0.),Rib(1,.281)+Z*.123,Rib(1,.914)+Z*.131,.027,Y);
        if (M.Entry) RaceMark::Roundel(M,Z,Carbon,M.Entry,[&](double U,double W,double Lift){
            return Rib(.549+.134*S*U,.536-.193*W)+Z*(.014+Lift);});
        M.Sphere(S>0?Ice:Scarlet,Rib(1,.517)+Z*.023,P(.044,.023,.027),10);
        M.Bar(Grey,Rib(.619,.761),V(-.239,.911,.263),.054,.061);
        const P Intake=V(.179,.914,.294),Exhaust=Intake-X*.661;
        M.Tube(Carbon,Exhaust,Intake,.106,.137,18);
        M.Tube(Paint,Exhaust+X*.126,Intake-X*.039,.134,.146,18);
        M.Ring(Alloy,Intake,X,.129,.019,18);
        M.Rod(Shadow,Intake,Intake+X*.009,.107,16);
        M.Rod(Grey,Intake,Intake+X*.031,.046,12);
        for (int K=0;K<8;K++)
        {
            const P Tip=FQuat(X,K*Tau/8.).RotateVector(Z*.11);
            M.Bar(Gun,Intake+X*.023,Intake+Tip+X*.021,.017,.016);
        }
        M.Ring(Grey,Exhaust+X*.077,X,.116,.021,18);
        M.Ring(Orange,Exhaust,X,.093,.016,16);
        M.Rod(Gun,Exhaust,Exhaust-X*.031,.069,16);
        FMesh& FlameMesh=D.Add(SuitJet,Exhaust-X*.017);
        FlameMesh.Tube(Ice,O,-X*.306,.096,.057,14);
        FlameMesh.Tube(Plasma,-X*.296,-X*.756,.057,.007,14);
    }
    D.Eye=P(.943,0,.366);
    D.Console(D.Eye+P(.461,0,-.137),.399);
    FMesh& Mask=D.Add(Interior);
    for (double S:{-1.,1.})
    {
        auto Edge=[&](double U,double V)
        {
            return D.Eye+P(.489-.347*U,S*(.084+.296*U),-.153+.081*U-.056*V);
        };
        Mask.Foil(Black,Edge(0.,0.),Edge(1.,0.),Edge(1.,1.),Edge(0.,1.),.037,X);
        Mask.Bar(Gun,Edge(0.,0.),Edge(1.,0.),.016,.017);
        Mask.Bar(Paint,Edge(.19,.173),Edge(.95,.139),.011,.009);
        Mask.Bar(Band,Edge(.293,.051),Edge(.439,.051),.009,.007);
    }
}

static void Wavecrest(FDesign& D)
{
    const auto Paint=D.Paint,Goldline=D.Livery?D.Accent:FFinish(255,167,51);
    FMesh& M=D.Add(),&Window=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    M.Loft(Carbon,{{-2.494,.377,.746,.146},{-2.27,.344,.861,.211},
        {-.374,.309,.919,.184},{.731,.319,.847,.191},{1.9,.391,.71,.137},
        {2.291,.487,.469,.081},{2.474,.534,.106,.024}},.667,24);
    M.Loft(Paint,{{-2.459,.619,.793,.317},{-2.213,.653,.894,.357},
        {-1.411,.696,.807,.317},{-.936,.531,.893,.209},
        {.266,.439,.887,.216},{1.014,.447,.794,.197},
        {1.749,.504,.687,.176},{2.317,.564,.413,.086},{2.491,.557,.113,.039}},.647,26);
    Window.Loft(Glass,{{-1.603,.909,.603,.103},{-1.019,.934,.703,.319},
        {-.534,.984,.754,.361},{.013,.967,.759,.397},
        {.643,.921,.759,.327},{1.343,.761,.671,.194},
        {1.616,.659,.531,.059}},.657,26);
    Window.Loft(Paint,{{-1.751,1.006,.251,.077},{-1.11,1.163,.531,.063},
        {-.61,1.291,.606,.064},{-.127,1.349,.641,.047},
        {.211,1.329,.571,.039},{.403,1.293,.504,.041}},.691,20);
    Window.Loft(Goldline,{{-1.951,.961,.041,.041},{-1.427,1.146,.041,.039},
        {-.561,1.351,.044,.037},{-.146,1.379,.043,.024},{.443,1.319,.036,.019}},.627);
    D.Cabin(.721,.693,1.119,.176,1.137);
    D.GlazedCabin(.714,.643,-.763);
    M.Press(Shadow,P(-2.476,0,.591),P(.127,1.741,.514),.061,.511);
    M.Bar(Scarlet,P(-2.544,-.73,.817),P(-2.544,.73,.817),.029,.041);
    Stop.Bar(RedHot,P(-2.56,-.721,.819),P(-2.56,.731,.819),.033,.049);
    M.Bar(Goldline,P(-2.534,-.471,.353),P(-2.534,.471,.353),.041,.029);
    M.Press(Alloy,P(-2.557,0,.576),P(.033,.317,.136),.016);
    M.Press(Carbon,P(-2.574,0,.576),P(.019,.294,.117),.007);
    M.Bar(Ice,P(2.49,-.101,.578),P(2.49,.101,.578),.026,.031);
    M.Press(Carbon,P(2.421,0,.524),P(.187,.879,.157),.071,.587);
    M.Bar(Goldline,P(2.519,-.399,.539),P(2.519,.399,.539),.023,.021);
    M.Bar(Ice,P(2.517,-.173,.581),P(2.517,.173,.581),.024,.033);
    for (double U:{-1.716,1.29})
    {
        const P Origin(U,0,.282);
        FMesh& Strut=D.Add(CarFoilPost,Origin),&Foil=D.Add(CarFoilWing,Origin);
        for (double S:{-1.,1.})
        {
            auto V=[&](double L,double Out,double Up){return P(L,S*Out,Up);};
            Strut.Foil(Gun,V(-.169,.614,0),V(.137,.614,0),
                V(.027,.761,-1.),V(-.197,.761,-1.),.047,Y);
            Strut.Bar(Goldline,V(.131,.621,-.01),V(.029,.776,-.981),.049,.063);
            Foil.Foil(Carbon,P(-.217,0,0),P(.111,0,0),V(-.026,1.306,.113),
                V(-.307,1.306,.071),.053);
            Foil.Bar(Goldline,V(-.027,1.306,.113),V(-.309,1.306,.071),.053,.077);
            Foil.Rod(Grey,V(-.189,.766,.07),V(.041,.766,.064),.061,10);
            if (U<0.)
            {
                Foil.Tube(Paint,V(-.407,.761,.039),V(.283,.761,.046),.103,.121,14);
                Foil.Ring(Plasma,V(-.416,.761,.039),X,.094,.016,16);
                Foil.Rod(Gun,V(-.414,.761,.039),V(-.461,.761,.039),.054);
            }
        }
    }
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const double Row=.917*S;
        // A crescent profile wraps from the nose through the wheel pods.
        M.Loft(Paint,{{-2.414,.743,.194,.183,.841*S},
            {-2.159,.691,.241,.344,Row},{-1.871,.791,.251,.206,Row},
            {-1.447,.864,.253,.137,Row},{-1.034,.811,.239,.196,Row},
            {-.89,.594,.181,.353,Row},{-.47,.449,.123,.261,.973*S},
            {.516,.434,.173,.263,.916*S},{.973,.583,.216,.329,Row},
            {1.273,.794,.239,.144,Row},{1.533,.807,.246,.119,Row},
            {1.927,.671,.247,.184,Row},{2.153,.547,.234,.229,.84*S},
            {2.393,.537,.153,.131,.569*S},{2.487,.539,.113,.064,.316*S}},.663,20);
        M.Bar(Carbon,V(-1.707,.713,.974),V(-.941,.606,1.116),.124,.096);
        M.Bar(Goldline,V(-1.637,.739,1.031),V(-.746,.609,1.221),.047,.051);
        M.Bar(Carbon,V(-.799,.687,.731),V(-.626,.641,1.149),.081,.089);
        M.Bar(Carbon,V(-.634,.641,1.137),V(-.404,.441,1.321),.069,.069);
        M.Bar(Grey,V(.436,.569,1.267),V(1.319,.629,.779),.054,.046);
        M.Bar(Carbon,V(.436,.569,1.267),V(.171,.917,1.213),.061,.057);
        D.Add(Interior).Bar(Black,V(.421,.594,1.31),V(.387,0,1.407),.121,.083);
        M.Bar(Carbon,V(-.716,.757,.736),V(.753,.739,.677),.074,.073);
        M.Bar(Goldline,V(-.619,.839,.673),V(.873,.844,.669),.033,.036);
        M.Bar(Gun,V(.624,.717,.811),V(.547,1.064,.939),.043,.059);
        M.Press(Paint,V(.511,1.081,.954),P(.191,.209,.109),.046);
        M.Press(Glass,V(.427,1.087,.949),P(.031,.166,.079),.014);
        M.Bar(Carbon,V(2.117,1.014,.711),V(2.459,.447,.669),.121,.096);
        M.Bar(Ice,V(2.174,1.021,.736),V(2.506,.453,.688),.054,.046);
        M.Bar(Ice,V(2.137,1.033,.691),V(2.481,.437,.631),.037,.024);
        M.Bar(Orange,V(2.17,1.031,.749),V(2.016,1.099,.747),.054,.033);
        M.Bar(Goldline,V(2.351,.656,.409),V(2.111,.996,.337),.049,.054);
        M.Bar(Carbon,V(2.077,.941,.483),V(2.357,.676,.514),.213,.161);
        M.Bar(Shadow,V(2.163,.977,.493),V(2.417,.729,.511),.121,.11);
        M.Bar(Grey,V(2.237,.973,.521),V(2.459,.761,.519),.029,.023);
        M.Foil(Shadow,V(-.891,1.081,.794),V(-.749,1.119,.236),
            V(.799,1.041,.251),V(.217,1.114,.427),.061,Y);
        if (M.Entry) HistoricGrid::Number(M,V(-.322,1.156,.431),Y*S,Z,.173,M.Entry,Carbon);
        M.Bar(Goldline,V(-.807,1.119,.764),V(.821,1.103,.281),.039,.053);
        M.Bar(Gun,V(-.931,1.109,.233),V(.883,1.073,.221),.101,.143);
        for (int J=0;J<4;J++)
        {
            const double L=-2.201+.149*J;
            M.Bar(Carbon,V(L,.221,1.021),V(L+.057,.661,1.009),.077,.059);
        }
        const P Nozzle=V(-2.531,.503,.567);
        M.Tube(Alloy,Nozzle,Nozzle+X*.187,.174,.221,20);
        M.Rod(Shadow,Nozzle-X*.066,Nozzle,.147,18);
        M.Ring(Goldline,Nozzle-X*.043,X,.16,.017,20);
        M.Ring(Orange,Nozzle-X*.071,X,.113,.014,20);
        M.Rod(Grey,Nozzle-X*.109,Nozzle,.059,14);
        M.Bar(Scarlet,V(-2.529,.749,.804),V(-2.439,1.01,.716),.051,.047);
        Stop.Bar(RedHot,V(-2.551,.749,.804),V(-2.461,1.01,.716),.057,.049);
        M.Bar(Scarlet,V(-2.399,1.071,.663),V(-2.277,1.139,.717),.043,.051);
        const P Rail=V(.033,.843,.493);
        FMesh& Float=D.Add(S<0.?CarFoilFloatL:CarFoilFloatR,Rail);
        Float.Loft(Paint,{{-2.031,.111,.091,.061},{-1.769,.029,.219,.166},
            {-1.041,-.019,.224,.213},{.719,-.041,.267,.196},
            {1.614,.079,.221,.167},{2.177,.223,.046,.054}},.763);
        Float.Bar(Goldline,V(-1.673,.189,.096),V(.833,.247,.041),.031,.041);
        Float.Bar(Ice,V(.816,.249,.049),V(1.696,.148,.179),.031,.034);
        for (double U:{-.763,.613})
            Float.Bar(Grey,V(U,-.511,.223),V(U,.079,.071),.141,.087);
        if (D.Kit) M.Foil(Goldline,V(-2.351,.847,.934),V(-1.731,.941,.91),
            V(-2.197,.957,1.231),V(-2.427,.878,1.261),.054,Y);
    }
}
}

void FDesign::Finale()
{
    if (Is(TEXT("suitjet"))) Finalists::Vesper(*this);
    else Finalists::Wavecrest(*this);
}
}
