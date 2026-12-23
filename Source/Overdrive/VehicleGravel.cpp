#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace Gravel {
struct FTruck
{
    FDesign& D;
    FMesh& M;
    FMesh& G;
    FMesh& Stops;
    const bool Small;
    const double A,B,H,W,R;
    const FFinish Paint,Ink,Cage,AccentLamp;
    FTruck(FDesign& In):D(In),M(In.Add()),G(In.Add(Outside)),Stops(In.Add(BrakeLamp)),
        Small(In.Is(TEXT("minitruck"))),A(In.A),B(In.B),H(In.H),W(In.W),R(In.R),
        Paint(In.Paint),Ink(In.Livery?In.Accent:Small?FFinish(255,241,218):White),
        Cage(In.Kit>1?Ink:Carbon),AccentLamp(255,212,82,EMat::Lamp) {}

    void Underbody()
    {
        const double Beam=Small?.319:.394;
        const double Z0=Small?.373:.491;
        M.Press(Gun,P(.117,0,Z0),P(W*1.721,Beam*1.989,.11),.036);
        for (double S:{-1.,1.})
        {
            M.Bar(Cage,P(-A+.143,S*Beam,Z0),P(A-.147,S*Beam,Z0),.116,.107);
            M.Rod(Gun,P(-W,S*Beam,Z0),P(W,-S*Beam,Z0),.041);
            if (Small)
            {
                M.Press(Grey,P(0,S*.426,.343),P(.81,.314,.186),.049);
                for (double T:{-1.,1.})
                    M.Press(Carbon,P(T*.242,S*.426,.35),P(.063,.326,.199),.033);
            }
            else
            {
                M.Press(Carbon,P(.039,S*.656,Z0+.031),P(1.079,.412,.22),.051);
                M.Rod(Black,P(.129,S*.699,.513),P(-.357,S*.936,.487),.071,16);
                M.Rod(Alloy,P(-.357,S*.936,.487),P(-.487,S*1.119,.476),.089,16);
                M.Rod(Shadow,P(-.487,S*1.119,.476),P(-.498,S*1.127,.476),.076,14);
            }
        }
        for (double Axle:{-W,W})
        {
            M.Press(Gun,P(Axle,0,Z0),P(.331,Beam*2.,.293),.057);
            M.Sphere(Carbon,P(Axle,0,R),P(.161,.131,.163),14);
        }
        for (int Index=0;Index<4;Index++)
        {
            const P Hub=D.Hub(Index);
            const double Sign=Index%2?1.:-1.;
            const P Dimensions=TruckLink(B);
            const double Span=Dimensions.Y,Rise=Dimensions.Z;
            const P Root=Hub-Y*(Sign*Span);
            FMesh& Links=D.Add(static_cast<EChannel>(ArmFL+Index),Root);
            const P Line=Y*(Span*Sign);
            Links.Rod(Grey,O,Line,.041,10);
            for (double T:{-1.,1.})
            {
                const P Pin=Line*.853-Z*.083;
                const P Pivot(T*Span*.779,0,-.076);
                Links.Rod(Gun,Pivot,Pin,.031);
                Links.Rod(Gun,Pivot+Z*.196,Pin+Z*.189,.021);
                M.Rod(Carbon,Pivot+Root+Z*.16,Pivot+Root-Z*.078,.041);
            }
            const P Axis=Root+Line*.613;
            FMesh& Shock=D.Add(static_cast<EChannel>(ShockFL+Index),Axis+Z*Rise);
            Shock.Rod(Alloy,O,-Z*Rise,.029,10);
            Shock.Rod(Gun,-Z*Rise*.809,-Z*Rise,.041,10);
            if (!Small)
            {
                const FFinish Coil=D.Livery?D.Accent:Amber;
                M.Rod(Gun,Root+P(.089,0,.113),Axis+Z*Rise,.039);
                M.Rod(Carbon,Axis+Z*Rise,Axis+Z*(Rise-.311),.077,14);
                M.Rod(Grey,Axis+Z*(Rise-.312),Axis+Z*(Rise-.398),.049,12);
                for (int I=0;I<6;I++) M.Ring(Coil,Axis+Z*(Rise-.054-I*.044),Z,.081,.012,11,4);
            }
            else
            {
                M.Rod(Gun,Axis+Z*Rise,Axis+Z*(Rise-.168),.058);
                M.Rod(Grey,Axis+Z*Rise,Root+Z*.208,.039);
            }
        }
    }
    void Plate(P At,int Face,int Number)
    {
        const P Out=Face>0?X:-X;
        const P Right=Y*double(Face);
        M.Press(Black,At,P(.041,.347,.138),.014);
        M.Press(White,At+Out*.023,P(.011,.316,.111),.014);
        for (int I=0;I<5;I++)
        {
            const int Code=(Number*(I+2)+I*I)%8;
            const P Letter=At+Out*.033+Right*((I-2)*.051);
            M.Bar(Gun,Letter-Right*.014-Z*.029,Letter-Right*.014+Z*.029,.009,.009);
            M.Bar(Gun,Letter+Right*.014-Z*.029,Letter+Right*.014+Z*.029,.009,.009);
            for (int J=0;J<3;J++) if (Code&(1<<J))
                M.Bar(Gun,Letter-Right*.016+Z*((J-1)*.028),Letter+Right*.016+Z*((J-1)*.028),.009,.009);
        }
    }
    void Mini()
    {
        M.Press(Gun,P(-.731,0,.661),P(1.864,1.439,.127),.029);
        for (int I=-7;I<=7;I++)
            M.Bar(Grey,P(-1.611,I*.09,.724),P(.186,I*.09,.724),.031,.022);
        M.Press(Paint,P(-1.631,0,.833),P(.083,1.489,.371),.031);
        M.Press(Grey,P(-1.674,0,.833),P(.016,1.354,.208),.019);
        M.Press(Paint,P(-1.684,0,.833),P(.017,1.306,.166),.016);
        M.Press(Carbon,P(-1.635,0,.521),P(.146,1.447,.224),.041);
        Plate(P(-1.707,0,.524),-1,39);
        M.Press(Shadow,P(.913,0,.49),P(1.441,.946,.324),.044);
        M.Loft(Paint,{{.167,.783,.616,.291},{.251,.813,.719,.331},
            {.556,.876,.737,.316},{1.477,.843,.739,.282},{1.611,.801,.708,.306},
            {A,.791,.619,.304}},.303,24);
        M.Press(Paint,P(.376,0,.628),P(.377,1.436,.521),.046);
        M.Press(Paint,P(.198,0,1.384),P(.099,1.371,.814),.043);
        M.Press(Glass,P(.138,0,1.491),P(.023,1.151,.386),.032);
        M.Press(Ink,P(.79,0,H-.066),P(1.312,1.443,.151),.051,.443);
        M.Press(Paint,P(1.584,0,.471),P(.203,1.377,.301),.033);
        M.Press(Carbon,P(1.661,0,.421),P(.157,1.488,.164),.03);
        M.Press(Gun,P(1.721,0,.416),P(.051,1.291,.083),.021);
        M.Press(Black,P(1.659,0,.741),P(.087,.797,.254),.032,.406);
        for (int I=-2;I<=2;I++) M.Bar(Grey,P(1.701,-.39,.744+I*.041),P(1.701,.39,.744+I*.041),.017,.016);
        M.Press(Alloy,P(1.719,0,.764),P(.031,.219,.054),.013);
        Plate(P(1.704,-.274,.542),1,39);
        G.Surface(Glass,20,6,[](double U,double V){
            const double Side=2.*U-1.;
            return P(1.676-.334*V-.087*Side*Side,.683*Side,1.057+.717*V);},
            [](double,double){return X+Z;});
        for (double S:{-1.,1.})
        {
            M.Press(Paint,P(-.731,S*.694,.849),P(1.867,.087,.348),.031);
            M.Press(Ink,P(-.736,S*.698,1.016),P(1.89,.1,.031),.009);
            M.Bar(Gun,P(-1.567,S*.737,.913),P(.067,S*.737,.913),.019,.033);
            for (int I=0;I<4;I++)
            {
                P Catch(-1.567+I*.536,S*.746,.704);
                M.Block(Carbon,Catch,P(.086,.049,.128));
                M.Rod(Alloy,Catch-X*.061,Catch+X*.061,.024);
            }
            M.Block(Gun,P(-1.689,S*.518,.524),P(.061,.339,.173));
            M.Press(Scarlet,P(-1.731,S*.536,.527),P(.044,.277,.117),.017);
            M.Press(Orange,P(-1.751,S*.625,.528),P(.023,.073,.112),.013);
            Stops.Press(RedHot,P(-1.751,S*.487,.528),P(.023,.162,.099),.014);
            for (double Axle:{-W,W})
            {
                auto Rim=[&](double U,double V){
                    const double T=U*Half;
                    return P(Axle+.392*FMath::Cos(T),S*(B+.033-.399*V),.274+.374*FMath::Sin(T));};
                M.Surface(Paint,18,3,Rim,[](double U,double){return P(FMath::Cos(U*Half),0,FMath::Sin(U*Half));});
                M.Surface(Grey,18,1,[&](double U,double V){
                    return Rim(U,0.)-P(.043*FMath::Cos(U*Half),0,.051*FMath::Sin(U*Half))*V;},[&](double,double){return Y*S;});
                M.Block(Charcoal,P(Axle-.391,S*.621,.269),P(.048,.273,.289));
            }
            M.Press(Carbon,P(1.631,S*.521,.774),P(.094,.317,.249),.027);
            M.Rod(Alloy,P(1.659,S*.484,.778),P(1.694,S*.484,.778),.113,18);
            M.Rod(Ice,P(1.693,S*.484,.778),P(1.712,S*.484,.778),.097,18);
            M.Press(Orange,P(1.679,S*.634,.778),P(.037,.07,.147),.018);
            G.Quad(Glass,P(.277,S*.702,1.097),P(1.571,S*.677,1.076),
                P(1.281,S*.671,1.771),P(.263,S*.671,1.741),Y*S);
            M.Bar(Ink,P(1.588,S*.694,1.064),P(1.259,S*.671,1.756),.079,.073);
            M.Bar(Paint,P(.282,S*.698,1.068),P(.261,S*.681,1.76),.087,.104);
            M.Bar(Carbon,P(.253,S*.719,1.106),P(1.565,S*.687,1.083),.044,.033);
            M.Bar(Gun,P(.382,S*.726,1.007),P(.537,S*.729,1.007),.031,.039);
            if (M.Entry) HistoricGrid::Number(M,P(.739,S*.749,.839),Y*S,Z,.172,M.Entry,Carbon);
            M.Bar(Carbon,P(1.429,S*.686,1.091),P(1.294,S*.848,1.312),.039,.029);
            M.Press(Carbon,P(1.289,S*.851,1.341),P(.099,.146,.221),.024);
            M.Press(Glass,P(1.241,S*.851,1.341),P(.021,.119,.198),.019);
            M.Rod(Gun,P(.06,S*.589,.731),P(.069,S*.589,1.827),.027);
            M.Bar(Gun,P(1.631,S*.542,1.111),P(1.657,S*.076,1.146),.016,.014);
        }
        for (int I=0;I<4;I++)
            M.Bar(Gun,P(.073,-.583,1.046+I*.246),P(.073,.583,1.046+I*.246),.041,.041);
        M.Press(Gun,P(-.224,0,.881),P(.479,1.069,.311),.059);
        M.Press(Alloy,P(-.224,0,1.037),P(.486,1.094,.074),.026);
        M.Press(Carbon,P(-.463,0,.947),P(.041,.121,.114),.014);
        if (D.Kit>0)
        {
            M.Rod(Cage,P(.914,-.618,H+.111),P(.914,.618,H+.111),.041);
            for (double S:{-1.,1.})
            {
                M.Rod(Cage,P(.914,S*.618,H-.049),P(.914,S*.618,H+.114),.032);
                M.Rod(Carbon,P(.913,S*.437,H+.11),P(.989,S*.437,H+.11),.096,12);
                M.Rod(AccentLamp,P(.988,S*.437,H+.11),P(1.017,S*.437,H+.11),.071,12);
            }
        }
        D.Cabin(.664,1.111,1.543,.928,1.592);
        D.GlazedCabin(.646,1.137,.286);
        D.WindshieldTrim(G,[](double U,double V){
            const double Side=V*2.-1.;
            return P(1.676-.334*U-.087*Side*Side,.683*Side,1.057+.717*U);});
    }
    void Stadium()
    {
        M.Loft(Paint,{{-.788,.886,.711,.218},{-.569,.883,.904,.287},
            {.251,.856,.927,.297},{.742,.901,.887,.288},
            {1.572,.883,.686,.219},{A-.109,.809,.811,.134}},.437,28);
        M.Loft(Paint,{{.913,1.144,.299,.041},{1.291,1.117,.293,.064},
            {1.907,.949,.378,.047}},.643,16);
        G.Loft(Glass,{{-.779,1.361,.449,.18},{-.537,1.376,.724,.301},
            {.184,1.373,.747,.292},{.681,1.2,.717,.11}},.419,24);
        G.Loft(Paint,{{-.719,1.588,.639,.049},{-.497,1.636,.766,.087},
            {.177,1.641,.741,.079},{.336,1.556,.703,.066}},.479,18);
        M.Press(Black,P(1.949,0,.824),P(.149,1.311,.271),.033);
        M.Press(Carbon,P(2.023,0,.834),P(.023,1.043,.174),.014);
        for (int I=-7;I<=7;I++)
            M.Bar(Grey,P(2.037,I*.069,.757),P(2.037,I*.069,.91),.017,.013);
        M.Press(Ink,P(2.043,0,.842),P(.021,.266,.039),.009);
        M.Rod(Carbon,P(2.091,-.981,.612),P(2.091,.981,.612),.059,10);
        M.Rod(Cage,P(-2.023,-.947,.721),P(-2.023,.947,.721),.051,10);
        M.Rod(Cage,P(-1.811,-.791,1.184),P(-1.811,.791,1.184),.048,10);
        M.Press(Gun,P(-1.279,0,.722),P(.866,1.381,.364),.071,.451);
        M.Press(D.Kit>1?D.Accent:Grey,P(-1.279,0,.867),P(.919,1.37,.111),.032);
        for (double S:{-1.,1.})
        {
            const P Rear(-.779,S*.637,1.062);
            const P Top(-.527,S*.617,1.683);
            const P Rack(-1.819,S*.717,1.179);
            const P Hinge(-1.984,S*.813,.731);
            M.Rod(Cage,Rear,Top,.049);
            M.Rod(Cage,Hinge,Rack,.049);
            M.Rod(Cage,Top,Rack,.049);
            M.Rod(Cage,Hinge,Rear,.044);
            M.Rod(Cage,Rack,P(-2.021,-S*.641,.709),.034);
            M.Rod(Alloy,Hinge,P(-1.811,S*.431,.479),.033);
            M.Rod(Carbon,Rear+Z*.046,P(-1.93,S*.438,.487),.057);
            M.Rod(Carbon,P(-1.93,S*.438,.487),Hinge,.037);
            const P Spare(-1.314,S*.319,1.139);
            const P Axis=P(-.469,0,.887).GetSafeNormal();
            M.Ring(Rubber,Spare,Axis,.334,.124,22,7);
            M.Rod(Grey,Spare-Axis*.144,Spare+Axis*.141,.236,18);
            M.Rod(Gun,Spare+Axis*.14,Spare+Axis*.157,.177,16);
            M.Rod(Alloy,Spare+Axis*.153,Spare+Axis*.186,.071,14);
            const P Strap=Spare+Axis*.183;
            M.Bar(Amber,Strap,Rack,.056,.027);
            M.Bar(Amber,Strap,Rear,.056,.027);
            M.Bar(Amber,Strap,Strap*P(1,0,1),.056,.027);
            M.Press(Black,P(-1.972,S*.851,.936),P(.239,.386,.207),.043);
            M.Press(Scarlet,P(-2.099,S*.851,.936),P(.058,.302,.132),.021);
            Stops.Press(RedHot,P(-2.129,S*.851,.936),P(.031,.281,.094),.019);
            M.Bar(Paint,Top,P(-.717,S*.736,1.109),.111,.119);
            M.Bar(Paint,P(.224,S*.714,1.618),P(.786,S*.799,1.097),.093,.083);
            M.Bar(Carbon,P(-.669,S*.723,1.138),P(.781,S*.781,1.124),.041,.049);
            for (int I=0;I<6;I++)
            {
                const double T=I/5.;
                M.Bar(Gun,P(-.611+.757*T,S*.732,1.121),P(-.557+.791*T,S*.727,1.634),.017,.021);
                if (I<5)
                    M.Bar(Gun,P(-.575,S*.769,1.163+.093*I),P(.217,S*.786,1.163+.093*I),.027,.019);
            }
            M.Press(Paint,P(.011,S*.892,.873),P(1.28,.131,.514),.059,.377);
            M.Press(Ink,P(-.111,S*.964,.887),P(.539,.026,.384),.016,.367);
            const P Mark(-.111,S*.978,.881);
            RaceMark::Paint(M,Y*S,Ink.Color.G>79?Carbon:White,90,[&](double U,double V,double Lift){
                return Mark+P(S*U*.313,S*Lift,V*.292);});
            for (int I=0;I<3;I++)
            {
                const P Base(.261+I*.093,S*.963,.886);
                M.Bar(I==1?Ink:Black,Base-P(.063,0,.177),Base+P(.011,0,.177),.031,.061);
            }
            M.Rod(Cage,P(.726,S*.699,.551),P(-.723,S*.699,.551),.041);
            M.Rod(Cage,P(.733,S*.917,.519),P(-.738,S*.917,.519),.047);
            M.Bar(Alloy,P(.088,S*.627,1.118),P(.141,S*.959,1.267),.029,.037);
            M.Press(Carbon,P(.144,S*.947,1.268),P(.194,.178,.121),.039,.631);
            M.Press(Glass,P(.051,S*.947,1.276),P(.029,.149,.103),.017,.623);
            for (double Axle:{-W,W})
            {
                auto Arch=[&](double U,double V){
                    const double T=Lerp(.081,.944,U)*Half;
                    const double Radius=R+.213+.044*FMath::Sin(V*Half);
                    const double Bend=.076*FMath::Cos(T);
                    return P(Axle+Radius*FMath::Cos(T),
                        S*(B+.063-.517*V-Bend*Bend),R+Radius*FMath::Sin(T)+.06*V);};
                auto N=[](double U,double){return P(FMath::Cos(U*Half),0,FMath::Sin(U*Half));};
                M.Surface(Paint,22,6,Arch,N);
                M.Surface(Paint,22,3,[&](double U,double V){
                    return Arch(U,0.)-P(.139*FMath::Cos(U*Half),S*.021,.096*FMath::Sin(U*Half))*V;},
                    [&](double,double){return Y*S;});
                M.Surface(Ink,22,2,[&](double U,double V){
                    return Arch(U,.087+.166*V)+N(U,V)*.009;},N);
                M.Surface(Charcoal,22,2,[&](double U,double V){
                    return Arch(U,V*.867)-N(U,V)*.089;},
                    [&](double U,double V){return -N(U,V);});
                M.Block(Carbon,P(Axle-.672,S*.927,.481),P(.074,.451,.491));
                M.Block(Ink,P(Axle-.715,S*.927,.319),P(.017,.419,.056));
            }
            M.Rod(Carbon,P(1.844,S*.717,.816),P(2.099,S*.919,.607),.041);
            M.Press(Shadow,P(1.944,S*.711,.889),P(.236,.424,.223),.039);
            M.Press(Ice,P(2.067,S*.714,.891),P(.021,.373,.123),.016);
            M.Press(Orange,P(2.081,S*.857,.871),P(.018,.084,.097),.013);
            M.Rod(Ink,P(2.096,S*.579,.62),P(2.116,S*.527,.797),.029);
        }
        M.Rod(Ink,P(2.116,-.53,.798),P(2.116,.53,.798),.031);
        M.Press(Carbon,P(-.067,0,1.786),P(.153,1.179,.111),.034);
        for (int I=-5;I<=5;I++)
            M.Press(I%2?Ink:AccentLamp,P(.014,.101*I,1.786),P(.021,.087,.074),.011);
        D.Cabin(.741,1.112,1.451,.076,.731);
        D.GlazedCabin(.694,1.16,-.591);
    }
};
}
void FDesign::GravelTruck()
{
    Gravel::FTruck Rig(*this);
    Rig.Underbody();
    if (Rig.Small) Rig.Mini();
    else Rig.Stadium();
}
}
