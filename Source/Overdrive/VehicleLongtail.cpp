#include "VehicleDesign.h"

namespace OD::Coachwork {
void FDesign::Longtail()
{
    const FFinish Dark(11,46,74),Teal=Livery?Accent:FFinish(0,178,157);
    const FFinish FlameBand(247,73,34);
    const FFinish Stripe=Kit==4?Accent:FlameBand;
    FMesh& M=Add(),&Windows=Add(Outside),&Stop=Add(BrakeLamp);
    constexpr double Base=.091;
    const double Clearance=R+.057;
    auto Crown=[&](double X0,double V){
        const double U=X0/A;
        const double Rear=Bell((X0+W)/.596),Front=Bell((X0-W)/.684);
        const double Deck=.689-.466*Ease((U+.17)/1.19)+.035*Bell((X0+.931)/.761);
        const double Span=B*(.953+.045*Rear+.047*Front-.089*Ease((U-.731)/.269));
        const double Lip=Ease((FMath::Abs(V)-.314)/.544);
        const double Tip=Ease((U-.819)/.181);
        const double Rise=(.161*Rear+.464*Front)*Lip;
        return P(X0-.294*V*V*Tip,Span*V,Deck+Rise-.044*FMath::Pow(V,8.)+.047*Bell((FMath::Abs(V)-.791)/.181));};
    auto Ztop=[](double,double){return Z;};
    M.Loft(Charcoal,{{-A,.133,.951,.041},{-1.783,.106,.821,.031},{-W,.118,.596,.036},
        {-.833,.11,.984,.036},{.87,.101,.995,.027},{W,.109,.661,.033},
        {1.991,.119,.919,.039},{2.475,.1,.934,.031},{A,.102,.616,.019}},.249,20);
    M.Surface(Paint,72,28,[&](double U,double V){return Crown((U*2.-1.)*A,V*2.-1.);},Ztop);
    M.Loft(Dark,{{-A,.531,.944,.151},{-2.316,.561,.911,.131},
        {-1.744,.578,.803,.101}},.477);
    Windows.Loft(Paint,{{-1.906,.633,.257,.076},{-1.429,.714,.486,.201},
        {-1.063,.746,.611,.289},{-.644,.741,.676,.334},
        {-.417,.711,.634,.321}},.697,24);
    Windows.Loft(Glass,{{-.996,.748,.527,.201},{-.649,.767,.68,.267},
        {-.369,.734,.694,.326},{-.039,.733,.682,.317},
        {.314,.721,.689,.247},{.677,.617,.624,.201},
        {1.014,.539,.544,.134},{1.226,.416,.317,.106}},.571,26);
    M.Loft(Paint,{{-1.236,.976,.341,.036},{-.781,1.014,.508,.069},
        {-.382,1.031,.496,.051},{.064,1.026,.446,.029}},.67,20);
    M.Loft(Carbon,{{-1.447,.847,.08,.044},{-1.147,.953,.181,.079},
        {-.613,1.044,.169,.084},{-.429,1.052,.177,.081}},.633,18);
    M.Press(Shadow,P(-.418,0,1.074),P(.029,.261,.069),.011);
    // The sides are built in separate sections around the wheel openings,
    // with real inner returns and paired cooling ducts between the axles.
    for (double S:{-1.,1.})
    {
        auto Lower=[&](double X0){
            const double Dist=FMath::Abs(X0)-W;
            return FMath::Abs(Dist)<Clearance?
                R+FMath::Sqrt(FMath::Max(0.,Clearance*Clearance-Dist*Dist)):Base;};
        auto Flank=[&](double X0,double V){
            P Start=Crown(X0,S);
            const double Bottom=Lower(X0);
            Start.Z=FMath::Max(Start.Z,Bottom+.023);
            return P(Start.X,Start.Y-S*(.031+.017*Bell(X0/.914))*(1.-V),Lerp(Bottom,Start.Z,V));};
        auto Side=[&](double,double){return Y*S;};
        const double Bounds[]={-A,-W-Clearance,-W+Clearance,W-Clearance,W+Clearance,A};
        for (int J=0;J<5;J++)
        {
            const bool Arch=J%2!=0;
            auto Along=[&](double U){
                if (!Arch) return Lerp(Bounds[J]+(J?.0001:0.),Bounds[J+1]-(J<4?.0001:0.),U);
                return (J==1?-W:W)-FMath::Cos(U*Half)*(Clearance-.0001);};
            M.Surface(Paint,Arch?27:24,6,[&](double U,double V){return Flank(Along(U),V);},Side);
            if (!Arch)
            {
                M.Surface(Teal,24,4,[&](double U,double V){
                    return Flank(Along(U),.217*V)+Y*.006*S;},Side);
                M.Surface(Stripe,24,2,[&](double U,double V){
                    return Flank(Along(U),.243+.071*V)+Y*.007*S;},Side);
            }
            else
            {
                M.Surface(Carbon,27,2,[&](double U,double V){
                    return Flank(Along(U),0.)-Y*(V*.162*S);},
                    [&](double U,double){return P(FMath::Cos(Half*U),0,-FMath::Sin(Half*U));});
            }
        }
        M.Surface(Teal,52,6,[&](double U,double V){
            const double X0=Lerp(-A,A,U);
            return Crown(X0,S*(.736+.136*V+.071*FMath::Sin(U*Tau)))+Z*.005;},Ztop);
        M.Surface(Stripe,54,4,[&](double U,double V){
            const double X0=Lerp(-A,A,U);
            return Crown(X0,S*(.666+.047*V+.071*FMath::Sin(U*Tau)))+Z*.006;},Ztop);
        M.Bar(Paint,P(-1.213,S*.414,.989),P(-.491,.58*S,1.034),.091,.046);
        M.Bar(Paint,P(-.507,.568*S,1.034),P(.039,.511*S,1.049),.067,.056);
        M.Bar(White,P(-.496,.596*S,.911),P(-.378,.694*S,.656),.061,.042);
        M.Bar(Dark,P(.039,S*.544,1.032),P(.947,S*.571,.649),.037,.034);
        M.Bar(Carbon,P(.197,.636*S,.781),P(.323,.87*S,.888),.039,.029);
        M.Press(Teal,P(.339,.874*S,.903),P(.157,.184,.084),.027,.591);
        M.Press(Glass,P(.26,.874*S,.903),P(.017,.144,.056),.009);
        M.Rod(Alloy,P(-.411,.713*S,.576),P(-.269,.711*S,.58),.014);
        M.Press(Dark,P(-.644,.982*S,.398),P(.499,.071,.307),.027,.55);
        M.Press(Shadow,P(-.656,1.013*S,.405),P(.451,.021,.233),.009,.539);
        for (int K=0;K<6;K++)
            M.Bar(Gun,P(-.833+.061*K,1.029*S,.319),P(-.793+.061*K,1.029*S,.481),.017,.021);
        HistoricGrid::Number(M,P(.014,1.005*S,.344),Y*S,Z,.187,14,Dark);
        for (int J=0;J<5;J++)
        {
            const double X0=-1.164-.139*J;
            M.Surface(Dark,2,7,[&](double U,double V){
                return Crown(X0-.068*U,S*(.193+.363*V))+Z*.022;},Ztop);
        }
        M.Foil(Paint,P(-2.61,.921*S,.601),P(-1.412,.831*S,.711),
            P(-2.077,.936*S,1.008),P(-2.584,.957*S,1.031),.047,Y);
        M.Bar(Teal,P(-2.542,.979*S,.864),P(-1.913,.921*S,.864),.027,.053);
        M.Bar(Stripe,P(-2.54,.976*S,.941),P(-2.056,.969*S,.941),.033,.026);
        M.Foil(Carbon,P(-2.674,0,1.033),P(-2.294,0,.963),
            P(-2.286,.968*S,.961),P(-2.668,.969*S,1.031),.034);
        M.Bar(Stripe,P(-2.67,0,1.057),P(-2.67,.981*S,1.057),.034,.023);
        M.Press(Carbon,P(-A+.036,.716*S,.549),P(.111,.463,.162),.027);
        for (int K=0;K<3;K++)
        {
            const P Light(-A-.023,S*(.546+.141*K),.56);
            M.Rod(Grey,Light+X*.026,Light-X*.009,.068,16);
            M.Rod(K==2?Orange:Scarlet,Light-X*.004,Light-X*.024,.057,16);
            if (K!=2) Stop.Rod(RedHot,Light-X*.021,Light-X*.029,.046,14);
        }
        const P Tail(-A,.387*S,.303);
        M.Rod(Gun,Tail+X*.393,Tail,.096,16);
        M.Rod(Bright,Tail,Tail-X*.023,.087,18);
        M.Rod(Black,Tail-X*.019,Tail-X*.029,.073,16);
        M.Press(Shadow,P(2.407,S*.686,.334),P(.234,.411,.137),.03,.59);
        M.Press(Carbon,P(2.501,S*.693,.341),P(.096,.381,.136),.023,.516);
        M.Press(Ice,P(2.556,S*.623,.343),P(.029,.181,.087),.011,.421);
        M.Press(Ice,P(2.556,S*.799,.342),P(.026,.117,.084),.011,.489);
        M.Press(Orange,P(2.484,.899*S,.277),P(.117,.046,.064),.016);
        M.Foil(Carbon,P(2.117,.577*S,.131),P(2.641,.504*S,.134),
            P(2.501,1.019*S,.127),P(2.216,1.019*S,.137),.021);
    }
    M.Surface(Paint,30,5,[&](double U,double V){
        const P Top=Crown(A,U*2.-1.);
        return P(Top.X-.021*(1.-V),Top.Y,Lerp(.112,Top.Z,V));},
        [](double,double){return X;});
    M.Press(Black,P(2.668,0,.193),P(.163,.913,.147),.029,.364);
    M.Bar(Teal,P(A,-.401,.109),P(A,.401,.109),.041,.039);
    for (int K=-5;K<=5;K++)
    {
        M.Block(Grey,P(A+.052,K*.074,.194),P(.027,.017,.096));
        M.Foil(Carbon,P(-2.719,.158*K,.062),P(-1.793,.158*K,.061),
            P(-1.822,.158*K,.116),P(-2.719,.158*K,.344),.029,Y);
    }
    M.Block(Gun,P(-A+.06,0,.303),P(.054,1.891,.254));
    M.Press(Dark,P(-A-.017,0,.563),P(.069,.879,.119),.014);
    M.Bar(Teal,P(-A-.053,-.406,.557),P(-A-.053,.406,.557),.017,.023);
    if (Kit)
    {
        M.Press(Paint,P(-2.434,0,1.037),P(.231,2.027,.042),.02);
        for (double S:{-1.,1.})
            M.Foil(Stripe,P(2.176,.917*S,.194),P(2.398,.937*S,.154),
                P(2.341,1.092*S,.194),P(2.193,1.066*S,.246),.019);
    }
    Cabin(.586,.594,.889,-.047,.811);
    GlazedCabin(.593,.631,-.419);
}
}
