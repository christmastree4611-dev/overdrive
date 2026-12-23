#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Heritage {
const FFinish Cream(247,231,192), Walnut(118,55,29,EMat::Matte);
const FFinish Tungsten(255,224,157,EMat::Lamp);

struct FBuilder
{
    FDesign& D;
    FMesh& M;
    FMesh& OutsideMesh;
    FMesh& Stops;
    const double A,B,H,W,R;
    const FFinish Paint,Secondary,Hide;
    FBuilder(FDesign& In):D(In),M(In.Add()),OutsideMesh(In.Add(Outside)),Stops(In.Add(BrakeLamp)),
        A(In.A),B(In.B),H(In.H),W(In.W),R(In.R),Paint(In.Paint),
        Secondary(In.Livery?In.Accent:Cream),Hide(In.Kit>=3?Carbon:Walnut) {}

    void Light(P Pos,double Radius,bool Front)
    {
        const P Dir=Front?X:-X;
        M.Sphere(Front?Paint:Alloy,Pos-Dir*Radius*.677,P(1.559,1.,1.)*Radius,14);
        M.Rod(Alloy,Pos,Pos+Dir*Radius*.526,Radius,18);
        M.Rod(Black,Pos+Dir*Radius*.526,Pos+Dir*Radius*.597,Radius*.86,18);
        M.Rod(Front?Tungsten:Scarlet,Pos+Dir*Radius*.599,Pos+Dir*Radius*.689,Radius*.816,20);
        M.Ring(Bright,Pos+Dir*Radius*.618,X,Radius*.804,Radius*.068,22,5);
        if (Front)
        {
            for (int I=-1;I<=1;I++)
                M.Bar(White,Pos+P(Radius*.696,-Radius*.553,I*Radius*.317),
                    Pos+P(Radius*.696,Radius*.553,I*Radius*.317),.008,.006);
        }
        else Stops.Rod(RedHot,Pos+Dir*Radius*.69,Pos+Dir*Radius*.733,Radius*.79,16);
    }
    void Frame(double Floor,double Offset,double Level)
    {
        M.Press(Carbon,P(0,0,Floor),P(W*2.267,Offset*2.,.111),.044);
        for (double S:{-1.,1.})
        {
            M.Rod(Gun,P(-W,S*Offset,Floor),P(W,S*Offset,Floor),.054);
            for (double Axle:{-W,W})
            {
                const double HubZ=R*D.WheelScale(Axle>0.);
                const P Hub(Axle,S*(B-D.TireWidth(Axle>0.)*.74),HubZ);
                M.Rod(Grey,Hub,P(Axle,0,HubZ),.048,10);
                M.Rod(S>0.?Carbon:Gun,Hub,P(Axle,S*Offset,Level),.038);
                for (double T:{-1.,1.})
                {
                    M.Bar(Grey,Hub,P(Axle+T*.256,S*Offset,Floor),.038,.047);
                    for (int I=0;I<3;I++)
                        M.Bar(Gun,Hub+P(0,-S*.073,-.069+.018*I),
                            P(Axle+T*(.336-I*.067),S*.477,Floor+.036),.034,.024);
                }
            }
        }
    }
    void Wing(double S,double Axle,double Drop,FFinish Coat)
    {
        const bool Front=Axle>0.;
        const double Tire=R*D.WheelScale(Front);
        const double Outer=Tire+.148;
        auto Point=[&](double U,double V){
            const double Angle=U*Half;
            const double Bead=FMath::Sin(V*Half);
            const double T=Tire+.101+Bead*.054;
            const double Height=Tire+T*FMath::Sin(Angle)-.053*FMath::Cos(Angle);
            const double Swoop=FMath::Pow(U,4.)*Drop;
            return P(Axle+(Outer+Bead*.041)*FMath::Cos(Angle)-Swoop*.269,
                S*(B+.017-.377*V),Height-.073*Swoop);
        };
        M.Surface(Coat,26,7,Point,[](double U,double){return P(FMath::Cos(U*Half),0,FMath::Sin(U*Half));});
        for (double V:{0.,1.})
        {
            auto Side=[&](double U,double T){
                return Point(U,V)-P(.065*FMath::Cos(Half*U),0,.059+.044*FMath::Sin(Half*U))*T;};
            M.Surface(Coat,26,1,Side,[&](double,double){return Y*S*(V==0.?1.:-1.);});
            if (V==0.)
                M.Surface(Bright,26,1,[&](double U,double T){
                    return Side(U,.221+.142*T)+Y*S*.006;},[&](double,double){return Y*S;});
        }
        for (double U:{.272,.679})
            M.Rod(Gun,Point(U,.624),P(Axle,0,Tire),.027);
    }
    void Radiator(double Front,double Level,double Width,double Rise)
    {
        M.Press(Alloy,P(Front-.043,0,Level),P(.184,Width*2.03,Rise*2.016),.049,.522);
        M.Press(Black,P(Front+.049,0,Level),P(.039,Width*1.81,Rise*1.891),.016,.498);
        for (int I=-9;I<=9;I++)
        {
            const double Height=Rise*.902*FMath::Sqrt(1.-FMath::Pow(I*.092,4.));
            const P P0(Front+.071,Width*.094*I,Level);
            M.Bar(I==0?Bright:Grey,P0-Z*Height,P0+Z*Height,I==0?.023:.009,.017);
        }
        const P Emblem(Front-.071,0,Level+Rise);
        M.Rod(Bright,Emblem,Emblem+Z*.093,.019,10);
        M.Sphere(Gold,Emblem+Z*.108,P(.039,.026,.029),12);
        for (double S:{-1.,1.})
            M.Bar(Gold,Emblem+Z*.114,Emblem+P(-.046,S*.071,.137),.013,.018);
    }
    void Seat(double At,double Elevation,double Spacing)
    {
        const double Top=Elevation+.186;
        const P Hip(At,-Spacing,Top-.187);
        const P Head(At-.051,-Spacing,H-.141);
        OutsideMesh.Press(Hide,P(At,0,Top-.047),P(.969,Spacing*3.731,.169),.043,.57);
        for (double S:{-1.,1.})
        {
            const P Center(At-.183,S*Spacing,Top+.029);
            OutsideMesh.Press(Hide,Center,P(.184,.407,.368),.059,.563);
            OutsideMesh.Press(Walnut,Center+X*.083,P(.033,.319,.293),.017,.561);
            M.Rod(Alloy,Center+P(.31,S*.269,.069),Center+P(.523,S*.327,.196),.016);
            M.Sphere(Alloy,Center+P(.523,S*.327,.196),P(.047,.061,.056),12);
            const P Mirror=Center+P(.483,S*.327,.196);
            M.Rod(Glass,Mirror+X*.007,Mirror-X*.003,.043,14);
        }
        OutsideMesh.Sphere(Leather,P(At+.017,0,Top+.056),P(.523,.469,.038),20);
        const P Center(At+.379,-Spacing,Top+.106);
        D.OpenHelm(Center,.164,Walnut);
        D.WheelPilot(Secondary,Hip,Head,Center,P(At+.379,.162,Top+.078),P(At+.69,.117,.252),.911,false);
        D.Cabin(Spacing*2.31,Top-.017,H-.106,At,At+.787);
    }
    void Speedster(bool Long)
    {
        const double Deck=Long?1.091:.816;
        const double Nose=A-.296;
        const double Cowl=Long?.807:.203;
        const double Back=Long?-1.893:-.921;
        const FFinish Contrast=Long?Carbon:D.Kit>=2?Secondary:Paint;
        Frame(.278,.431,.712);
        for (double S:{-1.,1.})
        {
            Wing(S,W,Long?1.16:.91,Contrast);
            Wing(S,-W,.269,Contrast);
            M.Press(Carbon,P(-.163,S*(B-.169),.277),P(2.*W-1.041,.342,.081),.036,.427);
            for (int I=0;I<3;I++)
                M.Bar(I==0?Bright:Grey,P(-W+.439,S*(B-.024-I*.081),.314),P(W-.662,S*(B-.024-I*.081),.314),.014,.009);
            M.Rod(Bright,P(Nose+.049,S*.157,.328),P(Nose+.236,S*.719,.321),.031);
            M.Rod(Bright,P(-A+.239,S*.279,.413),P(-A+.078,S*.782,.389),.031);
            M.Rod(Alloy,P(Nose-.237,S*.207,Deck*.769),P(Nose-.121,S*.567,Deck*.804),.023);
            Light(P(Nose-.071,S*.512,Deck*.814),Long?.143:.117,true);
            Light(P(-A+.173,S*.481,.596),.068,false);
        }
        M.Rod(Bright,P(Nose+.239,-.747,.32),P(Nose+.239,.747,.32),.028);
        M.Rod(Bright,P(-A+.079,-.771,.391),P(-A+.079,.771,.391),.033);
        M.Loft(Paint,{{Back-.117,Deck*.696,.561,Deck*.309},{Back+.081,Deck*.696,.684,Deck*.356},
            {Cowl-.317,Deck*.697,.687,Deck*.36},{Cowl,Deck*.706,.633,Deck*.378},
            {Cowl+.28,Deck*.738,.487,Deck*.402},{Nose-.113,Deck*.704,.34,Deck*.376}},.492,24);
        Radiator(Nose,Deck*.703,.351,Deck*.382);
        M.Bar(Bright,P(Cowl+.109,0,Deck*1.142),P(Nose-.041,0,Deck*1.081),.023,.019);
        for (double S:{-1.,1.})
        {
            for (int I=0;I<11;I++)
            {
                const double U=(I+1)/14.;
                const P Louver(Lerp(Cowl+.263,Nose-.183,U),S*Lerp(.49,.356,U),Deck*.762);
                M.Bar(Gun,Louver-P(.049,0,.129),Louver+P(.021,0,.107),.027,.026);
            }
            M.Bar(Alloy,P(Back+.051,S*.67,Deck*.871),P(Cowl-.169,S*.676,Deck*.907),.024,.021);
            M.Bar(Hide,P(Cowl+.391,S*.443,Deck*.492),P(Cowl+.384,S*.399,Deck*1.063),.056,.019);
        }
        if (Long)
        {
            M.Loft(Paint,{{-A+.168,.563,.394,.231},{-A+.366,.666,.674,.347},
                {Back+.166,.692,.678,.387}},.467,18);
            M.Press(Carbon,P(-2.343,0,1.183),P(.481,.991,.367),.073,.464);
            for (double S:{-1.,1.})
            {
                M.Press(Hide,P(-2.343,S*.297,1.183),P(.492,.061,.374),.049,.613);
                M.Rod(Carbon,P(Back,S*.631,Deck-.081),P(Back+.211,S*.54,H-.093),.052);
                M.Rod(Paint,P(Cowl,S*.601,Deck-.043),P(Cowl-.13,S*.55,H-.091),.056);
                for (double At:{-.384,-1.117})
                    M.Bar(Contrast,P(At,S*.632,Deck-.047),P(At,S*.559,H-.061),.087,.066);
                OutsideMesh.Quad(Glass,P(Back,S*.628,Deck-.041),P(Back+.207,S*.556,H-.069),
                    P(Cowl-.122,S*.551,H-.052),P(Cowl,S*.611,Deck-.043),Y*S);
                for (int I=0;I<3;I++)
                    M.Bar(Alloy,P(Back+.266+I*.751,S*.697,Deck*.892),P(Back+.396+I*.751,S*.697,Deck*.892),.029,.021);
                M.Ring(Rubber,P(1.053,S*.786,.686),Y,.298,.104,24,7);
                M.Rod(Alloy,P(1.053,S*.717,.686),P(1.053,S*.867,.686),.221,18);
                M.Rod(Gun,P(1.053,S*.867,.686),P(1.053,S*.901,.686),.118,16);
            }
            M.Press(Carbon,P((Back+Cowl)*.5,0,H-.046),P(Cowl-Back+.043,1.311,.171),.056,.492);
            OutsideMesh.Quad(Glass,P(Cowl,-.61,Deck-.061),P(Cowl,.61,Deck-.061),P(Cowl-.126,.55,H-.091),P(Cowl-.126,-.55,H-.091),X);
            OutsideMesh.Quad(Glass,P(Back,-.628,Deck-.03),P(Back,.628,Deck-.03),P(Back+.211,.551,H-.079),P(Back+.211,-.551,H-.079),-X);
            D.Cabin(.653,Deck+.031,H-.323,.112,Cowl-.017);
            D.GlazedCabin(.611,Deck,Back);
            for (double S:{-1.,1.})
            {
                const P Cushion(-1.417,S*.274,Deck+.016);
                OutsideMesh.Press(Hide,Cushion,P(.439,.484,.171),.044);
                OutsideMesh.Press(Hide,Cushion+P(-.213,0,.164),P(.139,.469,.487),.039);
                OutsideMesh.Bar(Walnut,Cushion+P(.264,-.197,.139),Cushion+P(.264,.197,.139),.124,.051);
            }
            D.WindshieldTrim(OutsideMesh,[&](double U,double V){
                return P(Cowl-.126*U,(2.*V-1.)*(.61-.06*U),Lerp(Deck-.061,H-.091,U));});
        }
        else
        {
            M.Loft(Paint,{{-A,.59,.087,.099},{-A+.213,.583,.397,.166},
                {-1.449,.619,.612,.239},{Back+.086,.617,.641,.277}},.871,24);
            Seat(-.477,Deck-.221,.234);
            for (double S:{-1.,1.})
            {
                const P Outer(Cowl-.087,S*.587,Deck+.031);
                M.Rod(Alloy,Outer,Outer+P(-.087,0,.309),.019);
                OutsideMesh.Bar(Alloy,Outer+P(-.087,0,.309),P(Cowl-.041,0,Deck+.357),.031,.018);
                OutsideMesh.Quad(Glass,Outer,Outer+P(-.087,0,.309),P(Cowl-.041,0,Deck+.357),P(Cowl+.041,0,Deck+.019),X);
                for (int I=0;I<4;I++)
                {
                    const P Port(Cowl+.471+.151*I,S*.441,.701);
                    M.Rod(Bright,Port,Port+P(-.149,S*.163,-.096),.041);
                    M.Rod(Bright,Port+P(-.149,S*.163,-.096),P(-.219,S*.663,.463),.039);
                }
                M.Tube(Grey,P(-.151,S*.669,.455),P(-1.124,S*.639,.456),.069,.079,14);
            }
            M.Rod(Alloy,P(Cowl-.041,0,Deck+.357),P(Cowl+.041,0,Deck+.019),.012);
        }
    }
    void Chop()
    {
        Frame(.216,.341,.623);
        M.Loft(Paint,{{-A+.098,.479,.576,.239},{-1.273,.523,.609,.331},
            {-.885,.566,.649,.364},{-.107,.593,.653,.382},
            {.402,.516,.588,.303}},.426,24);
        OutsideMesh.Loft(Glass,{{-1.038,.973,.517,.216},{-.942,1.019,.553,.271},
            {-.147,1.031,.551,.263},{.201,1.011,.587,.193}},.367,20);
        OutsideMesh.Press(Paint,P(-.431,0,1.281),P(1.381,1.217,.147),.039,.431);
        M.Press(Gun,P(.802,0,.544),P(.827,.583,.583),.061,.389);
        M.Press(Alloy,P(.802,0,.917),P(.708,.467,.166),.033,.442);
        OutsideMesh.Loft(Carbon,{{.384,.931,.227,.088},{.739,1.089,.271,.123},{1.111,1.164,.347,.132}},.527,18);
        for (double S:{-1.,0.,1.})
        {
            const P Port(1.119,S*.206,1.159);
            OutsideMesh.Rod(Alloy,Port-X*.012,Port+X*.039,.089,14);
            OutsideMesh.Rod(Black,Port+X*.039,Port+X*.051,.079,16);
            OutsideMesh.Rod(Red,Port+X*.051,Port+X*.057,.061,14);
        }
        for (double S:{-1.,1.})
        {
            M.Bar(Paint,P(-1.046,S*.572,.839),P(-.974,S*.559,1.297),.107,.161);
            M.Bar(Paint,P(.231,S*.57,.834),P(.056,S*.546,1.29),.076,.062);
            M.Bar(Grey,P(-.659,S*.572,.879),P(-.659,S*.579,1.24),.041,.039);
            M.Bar(Bright,P(-.659,S*.654,.776),P(-.517,S*.654,.77),.019,.026);
            M.Bar(Secondary,P(-.93,S*.655,.673),P(-.107,S*.66,.662),.023,.063);
            M.Bar(Secondary,P(-.107,S*.66,.662),P(.203,S*.623,.664),.023,.063);
            M.Press(Alloy,P(.757,S*.347,.713),P(.691,.171,.223),.031);
            M.Bar(Paint,P(.502,S*.443,.714),P(1.009,S*.443,.714),.031,.119);
            for (int I=0;I<4;I++)
            {
                const P Port(.481+.174*I,S*.427,.686);
                M.Rod(Bright,Port,Port+P(-.013,S*.176,-.19),.049,10);
                M.Rod(Alloy,Port+P(-.013,S*.176,-.19),Port+P(-.313,S*.233,-.322),.047,10);
            }
            M.Tube(Grey,P(.747,S*.677,.349),P(-.442,S*.733,.317),.076,.091,14);
            M.Rod(Black,P(-.442,S*.733,.317),P(-.457,S*.734,.318),.074,14);
            D.Add(Flame,P(-.476,S*.734,.319)).Tube(Orange,-X*.771,O,.009,.067,10);
            M.Rod(Carbon,P(1.267,S*.081,.498),P(1.566,S*.539,.723),.036);
            Light(P(1.581,S*.518,.703),.093,true);
            Light(P(-A+.114,S*.458,.619),.071,false);
            const P Castor(-1.899,S*.423,.116);
            M.Rod(Gun,P(-1.311,S*.519,.251),Castor,.029);
            M.Rod(Grey,P(-1.377,S*.521,.422),Castor,.023);
            M.Rod(Rubber,Castor-Y*.041,Castor+Y*.041,.071,12);
            M.Rod(Alloy,Castor-Y*.048,Castor+Y*.048,.033,12);
        }
        Radiator(1.693,.541,.297,.338);
        D.Cabin(.609,.878,1.136,-.524,.162);
        D.GlazedCabin(.527,.906,-1.016);
        D.DragCanopy();
    }
    void Fins()
    {
        D.Sculpt();
        for (double S:{-1.,1.})
        {
            auto Tip=[&](double U,double V){
                return P(-A+.119+U*1.683+V*.137, S*B*(.821+.097*U+.048*V),
                    .676+.146*U+V*(.531-.478*U));};
            M.Surface(Paint,11,3,Tip,[&](double,double){return Y*S;});
            M.Surface(Secondary,11,2,[&](double U,double V){return Tip(U,V*.883)-Y*S*.071;},
                [&](double,double){return -Y*S;});
            M.Foil(Bright,Tip(0.,1.),Tip(1.,1.),Tip(1.,.884)-Y*S*.071,Tip(0.,.884)-Y*S*.071,.026);
            M.Bar(Alloy,Tip(0.,1.),Tip(1.,1.),.064,.037);
            M.Bar(Alloy,Tip(0.,.083),P(-.54,S*.986,.711),.054,.035);
            M.Bar(Alloy,P(-.54,S*.986,.711),P(1.332,S*.968,.733),.038,.021);
            for (int I=0;I<3;I++)
            {
                P Lamp=Tip(.011,.171+.266*I);
                M.Tube(Alloy,Lamp+X*.177,Lamp-X*.059,.086,.071,16);
                M.Tube(Scarlet,Lamp-X*.059,Lamp-X*.207,.052,.014,16);
                Stops.Ring(RedHot,Lamp-X*.053,X,.063,.013,14,5);
            }
            for (int I=0;I<4;I++)
            {
                const P Slash(.667-I*.074,S*.966,.576);
                M.Bar(Alloy,Slash-X*.039-Z*.046,Slash+X*.019+Z*.043,.031,.024);
            }
            M.Rod(Bright,P(A-.478,S*.661,.767),P(A-.919,S*.639,.817),.031);
            M.Tube(Bright,P(A-.464,S*.661,.767),P(A-.231,S*.652,.762),.041,.004,10);
            M.Rod(Bright,P(A-.09,S*.341,.339),P(A+.144,S*.344,.343),.069,14);
            M.Rod(Bright,P(A-.113,S*.713,.347),P(A+.066,S*.711,.339),.058,14);
        }
        M.Rod(Alloy,P(A+.113,-.749,.352),P(A+.113,.749,.352),.049,16);
    }
    void Bubble()
    {
        M.Loft(Paint,{{-A,.534,.229,.172},{-1.155,.56,.492,.319},
            {-.847,.636,.669,.369},{-.331,.684,.689,.429},{.384,.693,.692,.447},
            {.861,.669,.669,.411},{1.162,.591,.503,.377},{A,.681,.229,.191}},.664,24);
        M.Press(Charcoal,P(0,0,.223),P(2.217,1.096,.144),.051);
        OutsideMesh.Loft(Glass,{{-.977,.893,.397,.087},{-.746,1.046,.549,.247},
            {-.371,1.163,.602,.327},{.247,1.19,.636,.351},{.681,1.143,.571,.323},
            {1.011,1.01,.429,.157},{1.106,.928,.251,.059}},.787,24);
        OutsideMesh.Loft(Secondary,{{-.754,1.294,.287,.064},{-.42,1.448,.369,.116},
            {.268,1.473,.426,.113},{.663,1.41,.364,.101},{.809,1.304,.311,.086}},.728,22);
        for (double S:{-1.,1.})
        {
            M.Rod(Bright,P(-.943,S*.417,.927),P(-.734,S*.458,1.269),.031);
            M.Rod(Secondary,P(-.267,S*.632,.913),P(-.267,S*.639,1.251),.04);
            M.Rod(Secondary,P(-.267,S*.639,1.251),P(-.267,S*.44,1.47),.041);
            M.Bar(Paint,P(.881,S*.521,.88),P(.696,S*.52,1.381),.068,.047);
            M.Bar(Alloy,P(.697,S*.473,1.399),P(.219,S*.527,1.457),.039,.034);
            M.Bar(Secondary,P(.221,S*.527,1.457),P(-.433,S*.477,1.433),.047,.046);
            M.Bar(Secondary,P(-.706,S*.656,.83),P(.681,S*.696,.859),.049,.03);
            M.Bar(Alloy,P(-.119,S*.701,.773),P(.048,S*.706,.775),.021,.026);
            M.Rod(Alloy,P(.901,S*.501,1.018),P(.881,S*.741,1.091),.019);
            M.Sphere(Alloy,P(.881,S*.741,1.096),P(.038,.051,.067),12);
            M.Sphere(Secondary,P(.871,S*.52,.691),P(.296,.161,.174),18);
            Light(P(1.153,S*.483,.679),.106,true);
            Light(P(-1.176,S*.433,.634),.079,false);
            for (double Axle:{-W,W})
            {
                auto Hem=[&](double U,double V){
                    const double T=.087+U*2.974;
                    const double Reach=R+.059+V*.051;
                    return P(Axle+Reach*FMath::Cos(T),S*(B+.024-.018*V),R+Reach*FMath::Sin(T));};
                M.Surface(Paint,18,3,Hem,[&](double,double){return Y*S;});
                M.Surface(Paint,18,4,[&](double U,double V){
                    return Hem(U,1.)+P(0,-S*.38*V,.044*FMath::Sin(V*Half));},
                    [](double U,double){return P(FMath::Cos(U*Half),0,FMath::Sin(U*Half));});
            }
        }
        for (double End:{-1.,1.})
        {
            M.Press(Alloy,P(End*1.176,0,.347),P(.146,1.146,.082),.029);
            M.Press(Carbon,P(End*1.254,0,.347),P(.041,.737,.053),.013);
        }
        for (int I=0;I<5;I++) M.Press(Gun,P(-1.283,0,.532+I*.044),P(.029,.424,.016),.006);
        M.Press(Grey,P(1.268,0,.701),P(.063,.123,.071),.019);
        D.Cabin(.491,.936,1.338,-.189,.641);
        D.GlazedCabin(.497,1.053,-.741);
    }
    void Barchetta()
    {
        Frame(.163,.419,.428);
        M.Loft(Paint,{{-A,.426,.221,.083},{-1.676,.466,.467,.157},{-1.106,.511,.633,.221},
            {-.511,.414,.727,.196},{.071,.429,.682,.223},{.623,.486,.629,.211},
            {1.171,.444,.589,.213},{1.736,.421,.524,.154},{A,.388,.347,.103}},.698,26);
        M.Sphere(Shadow,P(A,0,.387),P(.05,.333,.088),16);
        M.Bar(Bright,P(A+.041,-.271,.386),P(A+.041,.271,.386),.017,.019);
        for (double S:{-1.,1.})
        {
            M.Loft(Paint,{{-1.867,.456,.116,.068,S*.603},
                {-1.587,.583,.208,.129,S*.617},{-1.189,.691,.226,.117,S*.647},
                {-.762,.591,.19,.129,S*.626},{-.529,.434,.166,.109,S*.611},
                {.566,.454,.149,.133,S*.607},{.871,.594,.197,.134,S*.618},
                {1.229,.673,.239,.136,S*.639},{1.599,.536,.201,.173,S*.619},
                {1.747,.517,.137,.114,S*.613}},.846,20);
            for (double Axle:{-W,W})
            {
                auto Hem=[&](double U,double V){
                    const double Angle=Half*U;
                    const double Reach=R+.049+V*.084;
                    return P(Axle+Reach*FMath::Cos(Angle),S*(B+.047-.019*V),
                        R+Reach*FMath::Sin(Angle)+V*.047);};
                M.Surface(Paint,22,5,Hem,[&](double,double){return Y*S;});
                M.Surface(Paint,22,6,[&](double U,double V){
                    return Hem(U,1.)+P(0,-S*.281*V,.028*FMath::Sin(V*Half)-.072*V*V);},
                    [](double U,double){return P(FMath::Cos(U*Half),0,FMath::Sin(U*Half));});
            }
            Light(P(1.721,S*.614,.556),.109,true);
            Light(P(-1.821,S*.567,.471),.069,false);
            M.Tube(Grey,P(.626,S*.769,.206),P(-.713,S*.766,.211),.047,.059,14);
            M.Rod(Shadow,P(-.713,S*.766,.211),P(-.733,S*.763,.211),.043,12);
            M.Rod(Secondary,P(.021,S*.662,.393),P(.021,S*.772,.393),.16,24);
            M.Bar(Carbon,P(.116,S*.773,.493),P(-.071,S*.773,.493),.019,.033);
            M.Bar(Carbon,P(-.071,S*.773,.493),P(.007,S*.773,.289),.019,.039);
            M.Bar(Bright,P(.303,S*.453,.632),P(.147,S*.489,.849),.019,.017);
        }
        M.Loft(Paint,{{-1.649,.614,.053,.03,-.243},{-1.048,.749,.197,.169,-.243},
            {-.679,.774,.177,.243,-.243}},.76,18);
        OutsideMesh.Surface(Glass,10,5,[&](double U,double V){
            double Span=U*2.-1.;
            return P(.376-.156*V-.087*Span*Span,.464*Span,.613+V*.234-.025*Span*Span);
        },[](double,double){return X+Z;});
        OutsideMesh.Bar(Bright,P(.144,-.461,.837),P(.144,.461,.837),.021,.017);
        M.Sphere(Secondary,P(.971,0,.661),P(.424,.134,.031),18,FRotator(-6,0,0));
        Seat(-.39,.437,.232);
    }
    void Build()
    {
        if (D.Is(TEXT("chop"))) Chop();
        else if (D.Is(TEXT("microbubble"))) Bubble();
        else if (D.Is(TEXT("barchetta"))) Barchetta();
        else if (D.Is(TEXT("fins"))) Fins();
        else Speedster(D.Is(TEXT("regent")));
    }
};
}
void FDesign::HeritageCar()
{
    Heritage::FBuilder(*this).Build();
}
}
