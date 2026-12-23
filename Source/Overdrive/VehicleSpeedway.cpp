#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork {
namespace Speedway {
struct FBuilder
{
    FDesign& D;
    FMesh& M;
    FMesh& G;
    FMesh& Stops;
    const double A,B,H,W,R;
    const FFinish Paint,Ink,Frame;
    FBuilder(FDesign& In):D(In),M(In.Add()),G(In.Add(Outside)),Stops(In.Add(BrakeLamp)),
        A(In.A),B(In.B),H(In.H),W(In.W),R(In.R),Paint(In.Paint),
        Ink(In.Livery?In.Accent:In.Profile?In.Accent:In.Is(TEXT("clubman"))?Amber:White),Frame(In.Kit>1?Ink:Carbon) {}

    void Exhaust(P Exit,double Radius,double Length,bool Jet=false)
    {
        M.Tube(Jet?Gun:Grey,Exit+X*Length,Exit,Radius*1.156,Radius,18);
        M.Rod(Black,Exit,Exit-X*.017,Radius*.871,18);
        if (Jet)
        {
            for (int I=0;I<14;I++)
            {
                const double Phase=Tau*I/14.;
                const P Line=P(0,FMath::Cos(Phase),FMath::Sin(Phase))*Radius;
                M.Bar(Alloy,Exit+Line*.988,Exit+X*.438+Line*1.146,.049,.056);
            }
            M.Ring(Orange,Exit-X*.017,X,Radius*.667,Radius*.119,22,5);
            M.Tube(Gun,Exit-X*.022,Exit-X*.169,Radius*.447,Radius*.143,14);
        }
        FMesh& Blaze=D.Add(Flame,Exit-X*.024);
        Blaze.Tube(Orange,-X*(Radius*8.7),O,.003,Radius*.781,14);
        if (Jet) Blaze.Tube(Plasma,-X*(Radius*4.89),O,.003,Radius*.878,16);
    }
    void Stop(P At,double Radius)
    {
        M.Rod(Carbon,At+X*.089,At,Radius*1.264,18);
        M.Rod(Scarlet,At,At-X*.017,Radius,18);
        M.Rod(Shadow,At-X*.018,At-X*.021,Radius*.548,14);
        Stops.Rod(RedHot,At-X*.022,At-X*.037,Radius*.891,16);
    }
    void Driver(P Hip,P Head,P Grip)
    {
        G.Press(Leather,Hip-X*.069,P(.584,.487,.196),.059,.644);
        G.Press(Carbon,Hip+P(-.207,0,.216),P(.164,.447,.528),.061,.533);
        const P Center(Grip.X,Hip.Y,Grip.Z);
        FMesh& Pilot=D.WheelPilot(Paint,Hip,Head,Center,Grip,Hip+P(.714,.113,-.106),.884,false);
        D.OpenHelm(Center,Grip.Y,Charcoal);
        for (double S:{-1.,1.})
        {
            const P Shoulder=FMath::Lerp(Hip,Head,.737)+P(.081,S*.127,-.033);
            Pilot.Bar(Ink,Shoulder,Shoulder+P(-.29,S*.079,-.057),.053,.041);
            Pilot.Bar(Ink,Shoulder,Hip+P(.157,S*.041,.061),.048,.039);
        }
        D.Eye=Head+P(.071,0,.017);
        D.SmallConsole(Grip);
    }
    // Airfoils have a convex upper pressure surface, an undercut at the
    // trailing edge and a serviceable endplate on each side.
    void Wing(double At,double Altitude,double Chord,double Span,double MountZ,bool Double)
    {
        for (int I=0;I<(Double?2:1);I++)
        {
            const double Scale=I?.534:1.;
            const P Origin(At-I*Chord*.468,0,Altitude+I*.103);
            auto Surface=[&](double U,double V){
                const double Side=V*2.-1.;
                return Origin+P((U-.5)*Chord*Scale-.061*Side*Side,Span*Side,
                    (.071*U*U-.181*U+.094)*Scale+.011*Side*Side);};
            M.Surface(I?Ink:Frame,7,18,Surface,[](double,double){return Z;});
            M.Surface(I?Carbon:Paint,7,18,[&](double U,double V){
                return Surface(U,V)-Z*(.015+.021*FMath::Sin(U*Half));},[](double,double){return -Z;});
            for (double Edge:{0.,1.})
            {
                M.Surface(I?Paint:Ink,18,1,[&](double U,double V){
                    return Surface(Edge,U)-Z*(V*.018);},[&](double,double){return X*(Edge*2.-1.);});
            }
        }
        for (double S:{-1.,1.})
        {
            const P End(At-.049,S*Span,Altitude);
            const double Rear=-Chord*(Double?.829:.594);
            M.Foil(Paint,End+P(Rear,0,-.079),End+P(Chord*.483,0,-.093),
                End+P(Chord*.333,0,.098),End+P(Rear,0,Double?.187:.117),.031,Y);
            M.Bar(Ink,End+P(Rear,S*.018,-.029),End+P(Chord*.42,S*.018,.041),.016,.032);
            const double Offset=S*Span*.513;
            const P Foot(At+.153,Offset,MountZ);
            const P Tip(At,Offset,Altitude+.023);
            M.Foil(Carbon,Foot-X*.177,Foot+X*.061,Tip+X*.051,Tip-X*.071,.042,Y);
            M.Bar(Grey,Foot+X*.259,Tip+X*.074,.039,.043);
        }
    }
    void Club()
    {
        M.Press(Black,P(-.109,0,.183),P(2.721,1.063,.126),.041);
        M.Loft(Paint,{{-A,.467,.483,.249},{-A+.196,.448,.581,.27},
            {-.748,.446,.603,.271},{-.048,.381,.584,.206},
            {.166,.456,.539,.282},{.924,.451,.429,.267},{1.373,.439,.357,.239},
            {A-.073,.389,.324,.218}},.413,24);
        M.Loft(Ink,{{A-.367,.414,.377,.268},{A-.077,.413,.363,.246},
            {A,.417,.281,.216}},.637,24);
        M.Press(Black,P(A,0,.414),P(.051,.517,.377),.019,.514);
        for (int I=-6;I<=6;I++)
        {
            const double Rise=.168-.00143*I*I;
            M.Bar(Gun,P(A+.026,I*.036,.412-Rise),P(A+.026,I*.036,.412+Rise),.012,.017);
        }
        M.Loft(Ink,{{.167,.695,.087,.046},{.931,.677,.091,.047},
            {1.378,.634,.089,.052},{1.489,.631,.103,.041}},.297,14);
        M.Press(Shadow,P(1.379,0,.676),P(.043,.147,.024),.011);
        for (double S:{-1.,1.})
        {
            const P Base(-1.007,S*.459,.619);
            M.Rod(Frame,Base,Base+P(.123,0,.504),.037,10);
            M.Rod(Frame,P(-1.657,S*.469,.703),Base+P(.117,0,.475),.03);
            M.Rod(Frame,Base+P(.114,0,.489),P(-.881,S*.279,1.146),.039,10);
            M.Bar(Leather,P(-.829,S*.594,.513),P(-.043,S*.578,.436),.042,.041);
            M.Bar(Leather,P(-.043,S*.578,.436),P(.176,S*.536,.579),.042,.041);
            HistoricGrid::Number(M,P(-.522,S*.619,.401),Y*S,Z,.114,23,Carbon);
            M.Bar(Grey,P(.193,S*.514,.614),P(-.043,S*.517,.946),.026,.031);
            WingMirror::Race(D,M,P(.049,S*.512,.814),P(.061,S*.673,.914),P(-.525,-.225,1.027),P(.118,.17,.109),Paint,true);
            M.Rod(Frame,P(1.031,S*.297,.561),P(1.147,S*.523,.734),.037);
            const P Head(1.217,S*.528,.733);
            M.Sphere(Carbon,Head-X*.107,P(.171,.118,.118),16);
            M.Rod(Alloy,Head-X*.027,Head+X*.022,.117,18);
            M.Rod(Ice,Head+X*.022,Head+X*.028,.097,18);
            M.Ring(Gun,Head+X*.03,X,.059,.007,18,5);
            Stop(P(-A-.019,S*.401,.513),.066);
            for (int I=0;I<5;I++)
            {
                const P V(.413+I*.119,S*(.506-I*.016),.498);
                M.Bar(Shadow,V-P(.054,0,.113),V+P(.017,0,.106),.023,.026);
            }
            for (double Axle:{-W,W})
            {
                const bool Front=Axle>0.;
                const double Width=D.TireWidth(Front)+.063;
                const P Hub(Axle,S*(B-.5*D.TireWidth(Front)-.017),R);
                for (double End:{-1.,1.})
                {
                    M.Rod(Gun,Hub,P(Axle+.287*End,0,.23),.032);
                    M.Rod(Carbon,Hub+Z*.083,P(Axle+.319*End,0,.518),.019);
                }
                M.Rod(Alloy,Hub,P(Axle,0,.343),.041);
                auto Point=[&](double U,double V){
                    const double T=(Front?.236:.043)+U*(Front?.699:.923);
                    const double Radius=R+.096+.026*FMath::Sin(Half*V);
                    return Hub+P(Radius*FMath::Cos(T*Half),S*Width*(V-.5),Radius*FMath::Sin(T*Half));};
                M.Surface(Front?Frame:Paint,18,5,Point,[](double U,double){return P(.5-U,0,1);});
                M.Surface(Front?Paint:Ink,18,2,[&](double U,double V){
                    return Point(U,1.)-P(.041*FMath::Cos(U*Half),0,.037)*V;},[&](double,double){return Y*S;});
                for (double At:{.244,.749}) M.Rod(Grey,Point(At,.127),Hub-Y*(S*.137),.017);
            }
        }
        for (int I=0;I<4;I++)
        {
            const P Port(.257+.166*I,-.439,.439);
            const P Bend=Port+P(-.066,-.223-.046*I,-.143+.026*I);
            M.Rod(Alloy,Port,Bend,.034);
            M.Rod(Alloy,Bend,P(-.119,-.731,.237),.032);
        }
        Exhaust(P(-.727,-.731,.24),.074,.637);
        M.Rod(Frame,P(-.883,-.287,1.146),P(-.883,.287,1.146),.039,10);
        M.Rod(Frame,P(-1.113,.466,.612),P(-.883,-.393,1.119),.027);
        G.Bar(Alloy,P(-.043,-.519,.946),P(-.043,.519,.946),.023,.023);
        G.Quad(Glass,P(.193,-.511,.631),P(.193,.511,.631),P(-.043,.514,.946),P(-.043,-.514,.946),X);
        Driver(P(-.546,-.225,.394),P(-.596,-.225,1.01),P(-.208,.153,.658));
        M.Ring(Rubber,P(-A-.077,0,.506),X,.26,.079,24,6);
        M.Rod(Gun,P(-A-.136,0,.506),P(-A,0,.506),.209,16);
        M.Rod(Alloy,P(-A-.144,0,.506),P(-A-.121,0,.506),.093,14);
    }
    // A low, full-width sports-racing tub. The wheel cuts follow the same
    // surface parameters as the fender peaks, even on the arched round nose.
    void Sports(bool Spider)
    {
        const double Limit=R+.057;
        auto Deck=[&](double U,double V){
            const double Axial=U*A,Offset=FMath::Abs(Axial)-W;
            const double Out=FMath::Abs(V);
            const double Bump=Bell(Offset/(Spider?.514:.674));
            const double Flare=Ease((FMath::Abs(U)-.72)/.28);
            const double Chord=Spider?1.-.021*Flare:1.-.089*(1.-Bump)-.041*Flare;
            const double Center=Spider?
                Lerp(.669,.481,Ease((U+.5)/1.44))-.191*Ease((U-.781)/.219):
                Lerp(.539,.466,Ease((U+.3)/.96))-.167*Ease((U-.718)/.282);
            const double Ridge=Bell((Out-.791)/(Spider?.434:.271));
            const double Outside=Spider?.041*FMath::Pow(Out,8.):.089*FMath::Pow(Out,7.);
            const double Fender=Spider?.871:.807;
            const double Rise=(Fender-Center)*Bump*Ridge;
            const double Lip=R+Limit+.034-FMath::Square(Offset)*.967;
            const double Height=Center+FMath::Max(Rise,(Lip-Center+Outside)*Ease((Out-.419)/.559))-Outside;
            return P(Axial-(U>0.?1.:-1.)*Flare*V*V*(Spider?.073:.31),B*V*Chord,Height);};
        auto Side=[&](double U,double V,double S){
            P Out=Deck(U,S);
            const double Offset=FMath::Abs(U*A)-W;
            const double Floor=FMath::Abs(Offset)>Limit?.133:R+FMath::Sqrt(FMath::Max(0.,Limit*Limit-Offset*Offset));
            const double Dip=Spider?.017:.073;
            Out.Z=Lerp(Floor,Out.Z,V);
            Out.Y+=S*(.023-Dip*FMath::Square(1.-V)-.021*FMath::Pow(V,6.));
            return Out;};
        auto Up=[](double,double){return Z;};
        M.Surface(Paint,76,34,[&](double U,double V){return Deck(U*2.-1.,V*2.-1.);},Up);
        M.Press(Carbon,P(0,0,.143),P(A*1.814,B*1.154,.087),.029);
        for (double S:{-1.,1.})
        {
            auto Out=[&](double,double){return Y*S;};
            const double P0=(W-Limit)/A,P1=(W+Limit)/A;
            const double Splits[]={-1.,-P1,-P0,P0,P1,1.};
            for (int I=0;I<5;I++)
                M.Surface(Paint,I==2?26:I%2?24:13,7,[&](double U,double V){
                    return Side(Lerp(Splits[I],Splits[I+1],U),V,S);},Out);
            M.Surface(Carbon,31,1,[&](double U,double V){
                return Side(Lerp(-P0,P0,U),.061*V,S)+P(0,S*.017,-.029);},Out);
            M.Surface(Paint,28,6,[&](double U,double V){
                P Top=Deck(S,U*2.-1.);
                Top.Z=Lerp(.134,Top.Z,V);
                Top.X+=S*(.017*FMath::Sin(Half*V)-.037*FMath::Pow(1.-V,4.));
                return Top;},[&](double,double){return X*S;});
            const double Start=Spider?.347:.493;
            M.Surface(Ink,33,3,[&](double U,double V){
                const double Q=Start+(1.-Start)*U;
                return Deck(Q,S*Lerp(Spider?.573:.031,Spider?.713:.149,V))+Z*.006;},Up);
            M.Surface(Ink,21,3,[&](double U,double V){
                return Side(Lerp(-P0,P0,U),.197+.11*V+.106*U,S)+Y*(S*.009);},Out);
            const P Intake=Side(-P0+.066,.493,S);
            M.Press(Shadow,Intake+Y*S*.013,P(.204,.049,.156),.029,.437);
            for (int I=0;I<3;I++) M.Bar(Gun,Intake+P(-.064+.053*I,S*.043,-.063),Intake+P(-.01+.053*I,S*.041,.067),.017,.022);
            const P Mirror=Deck(Spider?.239:.129,S*(Spider?.67:.839))+Z*.209;
            const P DriverEye=Spider?P(.01,-.162,.955):P(-.153,-.186,.878);
            WingMirror::Race(D,M,Deck(.131,S*.567),Mirror,DriverEye,P(.163,.187,.126),Paint,true,Spider?1.043:.951);
            RaceMark::Roundel(M,Y*S,Carbon,Spider?11:4,[&](double U,double V,double Lift){
                const double Radius=Spider?.137:.096;
                const double T=.023+S*U*Radius/A;
                const double Depth=Side(T,1.,S).Z-.133;
                return Side(T,.545+V*Radius/Depth,S)+Y*(S*(.016+Lift));});
            const P Rear=Deck(-1.,S*.703)-Z*(Spider?.177:.157);
            Stop(Rear-X*.036,.061);
            Stop(Rear-X*.068+Y*S*.139,.053);
            const P Pipe(-A-.027,S*(Spider?.301:.247),.257);
            Exhaust(Pipe,.076,.373);
            M.Rod(Grey,Pipe+P(.169,0,.016),Rear+X*.047,.041);
            if (Spider)
            {
                const P Lamp=Deck(1.,S*.719);
                M.Press(Gun,Lamp+P(.003,0,-.063),P(.086,.43,.123),.021,.377);
                M.Press(Ice,Lamp+P(.052,0,-.058),P(.016,.35,.066),.013,.484);
                for (int I=0;I<3;I++)
                {
                    const P Guide=Deck(.451+.054*I,S*.79);
                    M.Bar(Frame,Guide-Y*.094-Z*.017,Guide+Y*.094-Z*.017,.043,.053);
                }
            }
            else
            {
                const P Lamp=Deck(.818,S*.751)+P(.049,0,.016);
                M.Sphere(Paint,Lamp-Z*.062,P(.319,.19,.129),20,FRotator(-32,0,0));
                M.Sphere(Glass,Lamp-Z*.014,P(.319,.184,.096),20,FRotator(-32,0,0));
                for (double Offset:{-1.,1.})
                {
                    const P Lens=Lamp+P(.226,S*Offset*.072,-.073);
                    const P Tilt(.054,0,.039);
                    M.Rod(Alloy,Lens-Tilt*1.827,Lens-Tilt*.433,.077,18);
                    M.Rod(Ice,Lens-Tilt*.436,Lens,.063,16);
                    for (double Tape:{-1.,1.})
                    {
                        M.Bar(Gun,Lens+P(.021,Tape*.041,-.034)+X*.005,
                            Lens+P(-.021,-Tape*.041,.034)+X*.005,.013,.016);
                    }
                }
            }
            for (int I=0;I<4;I++)
            {
                const double T=(.074+.136*I)*S;
                M.Bar(Frame,P(-A,T,.161),P(-A+.603,T,.153),.021,.147);
            }
        }
        M.Press(Shadow,P(A+.017,0,.213),P(.058,.749,.117),.02,.507);
        M.Press(Rubber,P(-A-.019,0,.438),P(.053,.881,.162),.018,.472);
        for (int I=-5;I<=5;I++) M.Bar(Grey,P(-A-.043,I*.067,.381),P(-A-.043,I*.067,.493),.017,.017);
        M.Press(Frame,P(A-.086,0,.112),P(.297,B*(Spider?1.978:1.398),.034),.014);
        if (Spider)
        {
            G.Press(Leather,P(.066,0,.543),P(1.079,.979,.186),.067,.693);
            M.Rod(Frame,P(-.497,-.364,1.011),P(-.497,.251,1.011),.037,10);
            for (double S:{-1.,1.})
            {
                M.Rod(Frame,P(-.496,S*.441,.523),P(-.497,S*.318,1.009),.033,10);
                M.Rod(Frame,P(-1.24,S*.484,.627),P(-.497,S*.308,1.013),.028);
                for (int I=0;I<4;I++)
                {
                    const P Trumpet(-.747-I*.193,S*.174,.611);
                    M.Rod(Shadow,Trumpet,Trumpet+Z*.061,.094,14);
                    M.Tube(Alloy,Trumpet+Z*.061,Trumpet+Z*.232,.043,.091,14);
                    M.Rod(Shadow,Trumpet+Z*.231,Trumpet+Z*.236,.076,14);
                    M.Ring(Bright,Trumpet+Z*.234,Z,.082,.008,16,5);
                }
                M.Foil(Frame,P(-1.981,S*.994,.628),P(-1.388,S*1.049,.751),
                    P(-1.643,S*1.051,.821),P(-2.077,S*.993,.837),.037,Y);
            }
            G.Surface(Glass,18,4,[](double U,double V){
                const double Span=2.*U-1.;
                return P(.723-.151*V-.357*Span*Span,.513*Span,.557+.23*V-.083*Span*Span);},[](double,double){return Z+X;});
            Driver(P(.024,-.162,.331),P(-.061,-.162,.938),P(.369,.148,.579));
            if (D.Options.Addons!=3&&!D.Options.Wing) Wing(-1.86,1.123,.448,1.062,.564,D.Kit>=3);
        }
        else
        {
            G.Loft(Glass,{{-1.451,.534,.31,.091},{-.91,.619,.483,.236},{-.431,.678,.544,.349},
                {-.097,.721,.543,.314},{.314,.681,.544,.279},{.703,.618,.427,.157},{1.177,.489,.287,.051}},.796,28);
            G.Loft(Paint,{{-1.739,.574,.396,.069},{-1.164,.677,.481,.141},{-.553,.832,.48,.199},
                {-.014,.931,.38,.118},{.257,.957,.274,.061}},.734,22);
            D.Add(Interior).Bar(Carbon,P(.149,-.359,.974),P(.149,.359,.974),.048,.029);
            for (double S:{-1.,1.})
            {
                M.Bar(Paint,P(.149,S*.357,.974),P(.37,S*.502,.824),.056,.053);
                M.Bar(Paint,P(.37,S*.502,.824),P(.718,S*.432,.643),.056,.053);
                M.Bar(Paint,P(-.571,S*.548,.532),P(-.428,S*.562,.821),.081,.084);
                M.Bar(Paint,P(-.428,S*.562,.821),P(-.311,S*.411,.969),.081,.088);
                M.Bar(Grey,P(-.572,S*.538,.561),P(.314,S*.546,.555),.023,.026);
                M.Bar(Grey,P(.314,S*.546,.555),P(.691,S*.451,.544),.023,.026);
                M.Loft(Paint,{{-A,.536,.079,.091,S*.584},{-1.666,.669,.117,.137,S*.516},
                    {-.849,.696,.093,.144,S*.498},{-.481,.783,.079,.119,S*.449}},.729,14);
            }
            for (int I=0;I<7;I++)
            {
                const P Slot(-1.471+.116*I,0,.694+.04*I);
                M.Bar(Shadow,Slot-Y*.223,Slot+Y*.223,.071,.096);
            }
            M.Bar(Frame,P(-A,-.617,.59),P(-A,.617,.59),.163,.029);
            D.Cabin(.464,.521,.878,-.153,.531);
            D.GlazedCabin(.461,.538,-.637);
        }
    }
    void Record()
    {
        M.Loft(Paint,{{-A,.641,.393,.386},{-3.913,.653,.528,.49},
            {-3.537,.647,.573,.533},{-1.719,.637,.541,.521},
            {-.715,.609,.497,.413},{.477,.565,.456,.37},{1.577,.523,.421,.324},
            {2.776,.489,.378,.293},{3.149,.492,.343,.271},{3.719,.423,.27,.201},
            {4.163,.391,.134,.117},{A,.343,.011,.016}},.867,30);
        M.Loft(Gun,{{-4.384,.643,.449,.434},{-3.632,.653,.519,.498},
            {-3.209,.649,.531,.51}},.974,26);
        M.Foil(Paint,P(-4.334,0,.951),P(-1.728,0,1.021),
            P(-3.641,0,H),P(-4.377,0,H-.017),.113,Y);
        M.Bar(Frame,P(-4.359,0,H-.011),P(-3.686,0,H),.129,.057);
        M.Foil(Ink,P(-4.193,0,.889),P(-3.403,0,.953),P(-3.771,0,1.868),
            P(-4.327,0,1.868),.119,Y);
        for (double S:{-1.,1.})
        {
            const P Base(-.326,S*.471,.718);
            HistoricGrid::Number(M,P(-3.812,S*.067,1.554),Y*S,Z,.233,88,Carbon);
            M.Loft(Paint,{{-3.241,.586,.21,.216,S*.431},{-1.471,.713,.294,.279,S*.488},
                {-.787,.761,.287,.281,S*.487},{-.338,.739,.241,.239,S*.471}},.74,22);
            M.Rod(Frame,Base-X*.089,Base+X*.047,.213,22);
            M.Rod(Shadow,Base+X*.041,Base+X*.054,.172,22);
            M.Rod(Grey,Base+X*.051,Base+X*.094,.051,12);
            M.Bar(Ink,Base+P(-2.637,S*.13,-.022),Base+P(-.157,S*.269,.016),.061,.076);
            M.Bar(Ink,P(.149,S*.461,.516),P(2.799,S*.397,.507),.044,.097);
            M.Bar(Ink,P(2.799,S*.397,.507),P(4.211,S*.081,.387),.044,.097);
            for (double Front:{-1.,1.})
            {
                const double SignWidth=Front>0.?.374:.963;
                const P Center(Front*W,S*SignWidth,R);
                const double Offset=Center.Y;
                M.Loft(Front>0.?Frame:Paint,{{Center.X-1.103,.419,.041,.047,Offset},
                    {Center.X-.542,.506,.174,.196,Offset},{Center.X,.573,.219,.264,Offset},
                    {Center.X+.374,.517,.201,.212,Offset},{Center.X+.77,.43,.113,.119,Offset},
                    {Center.X+.996,.389,.037,.032,Offset}},.731,18);
                M.Foil(Frame,Center-X*.566-Y*Offset,Center+X*.907-Y*Offset,
                    Center+P(.42,0,.117),Center+P(-.347,0,.117),.139);
                M.Rod(Grey,Center-Y*Offset,Center,.074,10);
                if (Front<0.) Stop(Center+P(-1.116,0,.048),.059);
                else M.Rod(Ice,Center+P(.873,0,.028),Center+P(.971,0,.016),.064,14);
            }
            M.Foil(Paint,P(-4.227,S*.139,.83),P(-2.529,S*.287,.67),
                P(-3.122,S*1.059,.749),P(-4.026,S*1.047,.976),.053);
            M.Bar(Frame,P(-4.034,S*1.051,.968),P(-3.127,S*1.048,.748),.059,.141);
            for (int I=0;I<4;I++)
                M.Rod(Grey,P(-2.727-.089*I,S*.39,1.037),P(-2.593-.089*I,S*.237,1.123),.026);
        }
        G.Loft(Glass,{{-.119,.864,.269,.161},{.414,.957,.323,.266},{.776,.973,.349,.302},
            {1.159,.936,.304,.243},{1.584,.853,.269,.139},{2.032,.727,.147,.069}},.905,24);
        M.Loft(Paint,{{-.861,.903,.229,.118},{-.179,.947,.304,.223},
            {.388,.963,.311,.282}},.921,20);
        for (double S:{-1.,1.})
        {
            M.Bar(Frame,P(.357,S*.299,1.033),P(.823,S*.339,.947),.039,.049);
            M.Bar(Frame,P(.823,S*.339,.947),P(1.579,S*.243,.863),.046,.049);
        }
        Exhaust(P(-A-.089,0,.641),.412,.747,true);
        D.Cabin(.316,.903,1.136,.714,1.409,true);
        D.GlazedCabin(.303,.901,.319,true);
    }
    void TimeAttack(bool Hill)
    {
        D.Sculpt();
        if (!D.Kit&&D.Options.Addons!=3&&!D.Options.Wing)
        {
            if (Hill) Wing(-A-.056,H-.096,.511,B*1.081,H*.574,true);
            else Wing(-A+.194,H-.386,.489,B*.941,H*.438,false);
        }
        if (Hill)
        {
            M.Loft(Frame,{{-1.337,H-.118,.186,.033},{-.844,H-.029,.353,.067},
                {-.393,H+.021,.301,.114},{-.117,H+.043,.27,.111}},.389,16);
            M.Press(Shadow,P(-.116,0,H+.068),P(.041,.467,.129),.018,.36);
            for (int I=-2;I<=2;I++)
            {
                const double T=I*.211;
                M.Foil(Carbon,P(-1.774,T,1.497),P(-1.277,T,1.589),
                    P(-1.463,T,1.672),P(-1.751,T,1.583),.013,Y);
            }
        }
        else
        {
            for (int I=0;I<6;I++)
            {
                const double U=I*.149;
                const P Center(-1.317-U,0,1.305-.727*U);
                M.Bar(Frame,Center-Y*(.678+.103*U)-Z*.057,Center+Y*(.678+.103*U)-Z*.057,.127,.133);
            }
        }
        M.Press(Frame,P(A+.111,0,.102),P(Hill?.61:.27,.337,.041),.013);
        M.Bar(Ink,P(A+(Hill?.419:.249),-.158,.093),P(A+(Hill?.419:.249),.158,.093),.041,.028);
        for (double S:{-1.,1.})
        {
            const double Depth=Hill?.419:.249;
            M.Foil(Frame,P(A-.467,S*.139,.092),P(A+Depth,S*.149,.104),
                P(A+Depth-.057,S*(B+.137),.101),P(A-.51,S*(B+.039),.097),.041);
            M.Bar(Ink,P(A+Depth,S*.147,.093),P(A+Depth-.049,S*(B+.147),.097),.041,.028);
            M.Rod(Grey,P(A+.014,S*.634,.38),P(A+.177,S*.876,.097),.014);
            M.Foil(Frame,P(A-.633,S*(B+.051),.093),P(A+.297,S*(B+.137),.111),
                P(A+.151,S*(B+.137),Hill?.477:.287),P(A-.496,S*(B+.036),Hill?.574:.402),.033,Y);
            for (int I=0;I<(Hill?3:1);I++)
            {
                const P Edge(A-.149,S*B,.264+I*.116);
                M.Foil(I==1?Ink:Carbon,Edge+P(-.177,-S*.186,.041),Edge+P(.139,-S*.243,-.067),
                    Edge+P(.211,S*.174,-.066),Edge+P(-.118,S*.203,.031),.026);
            }
            for (double Axle:{-W,W})
            {
                const double Extent=Hill?.46:.514;
                M.Loft(Paint,{{Axle-Extent,.669,.113,.099,S*.879},
                    {Axle-.316,.739,.143,.081,S*.934},{Axle+.307,.728,.131,.092,S*.936},
                    {Axle+Extent,.581,.122,.131,S*.881}},.387,16);
                const double Ledge=Hill?(Axle<0.?1.072:.941):.827;
                M.Press(Paint,P(Axle,S*.894,Ledge-.062),P(.423,.337,.147),.037,.453);
                for (int I=0;I<5;I++)
                {
                    const P Louver(Axle-.158+.078*I,S*.915,Ledge+.009);
                    M.Bar(Frame,Louver-Y*.12,Louver+Y*.12,.047,.053);
                }
            }
            const P Front(W-.514,S*.972,.359);
            const P Back(-W+.498,S*1.011,.357);
            M.Foil(Carbon,Back-P(.117,0,.217),Front+P(.126,0,-.217),
                Front-P(.031,0,.149),Back+P(.073,0,-.087),.193,Y);
            M.Foil(Paint,Back-P(.094,0,.231),Back+P(.432,0,-.21),
                Back+P(.241,0,.219),Back+P(-.137,0,.325),.134,Y);
            M.Foil(Shadow,Back+P(.111,S*.074,-.117),Back+P(.363,S*.074,-.137),
                Back+P(.177,S*.074,.203),Back+P(.011,S*.074,.181),.027,Y);
            M.Bar(Ink,Back+P(.234,S*.116,-.217),Front+P(.046,S*.112,-.217),.073,.019);
            if (Hill)
            {
                M.Bar(Carbon,P(-A+.339,S*.553,H*.58),P(-A-.174,S*.553,H-.217),.043,.06);
                M.Bar(Carbon,P(-A+.148,S*.511,.406),P(-A-.197,S*.571,H-.223),.048,.071);
                M.Foil(Frame,P(-A-.233,S*.317,.159),P(-A+.423,S*.317,.094),
                    P(-A+.314,S*.317,.278),P(-A-.223,S*.317,.401),.043,Y);
            }
            else
            {
                M.Foil(Paint,P(-A+.043,S*1.019,.341),P(-A+.713,S*1.027,.181),
                    P(-A+.607,S*.993,.734),P(-A+.027,S*.943,1.027),.089,Y);
                M.Bar(Ink,P(-A+.013,S*.984,.873),P(-A+.58,S*1.032,.621),.054,.067);
                if (S<0.)
                {
                    M.Rod(Grey,P(-.322,-.867,.277),P(-.539,-1.127,.201),.099,14);
                    M.Rod(Shadow,P(-.54,-1.127,.201),P(-.562,-1.138,.199),.084,14);
                }
            }
        }
    }
    void Build()
    {
        if (D.Is(TEXT("clubman"))) Club();
        else if (D.Is(TEXT("lsr"))) Record();
        else if (D.Profile) TimeAttack(D.Is(TEXT("hillclimb")));
        else Sports(D.Is(TEXT("canam")));
    }
};
}
void FDesign::Specialist()
{
    Speedway::FBuilder(*this).Build();
}
}
