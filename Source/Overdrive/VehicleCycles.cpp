#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
void FDesign::Cycle()
{
    const bool Road=Is(TEXT("roadcycle")),Electric=Is(TEXT("ebike")),Mountain=Is(TEXT("mtb"));
    const bool Trail=Mountain||Electric;
    const double Scale=Road?.863:Trail?.935:.898;
    FMesh& M=Add();
    P Front=Hub(0),Rear=Hub(2);
    P Crank(-W*.177,0,FMath::Max(.273,R-.019));
    P Seat(-W*.396,0,R+(Road?.633:Trail?.559:.436));
    P Headstock(W*(Road?.712:.594),0,R+(Road?.559:Trail?.617:.508));
    P Handle=Headstock+P(Road?.127:.047,0,Road?-.054:.131);
    P Grip(Handle.X,B*.91,Handle.Z);
    FMesh& Bars=Handlebar(Handle);
    if (M.Entry)
    {
        const P Badge=Handle+P(.039,0,-.097);
        Bars.Press(Carbon,Badge,P(.023,.218,.138),.011,.671);
        Bars.Press(White,Badge+X*.013,P(.013,.193,.115),.006,.63);
        for (double S:{-1.,1.})
            Bars.Rod(Gun,Badge+Y*(S*.067),Handle+Y*(S*.067),.006,6);
        RaceMark::Paint(Bars,X,Carbon,M.Entry,[&](double U,double V,double Layer){
            return Badge+P(.022+Layer,-U*.119,V*.081);});
    }
    P Head=Seat+P(Road?.476:Trail?.332:.278,0,Road?.471:Trail?.578:.603);
    SeatPivot=Seat+P(.04,0,.091);
    PedalCenter=Crank;

    P SeatJoint=Seat+P(.046,0,-.115);
    P DownTube=Headstock-P(-.034,0,.124);
    const P ShockMount=Trail?FMath::Lerp(Crank,SeatJoint,.489):SeatJoint;
    FMesh& Legs=Add(LinkFL,DownTube);
    FMesh& Swingarm=Add(LinkRL,Crank);
    FMesh& Stays=Add(LinkRL,ShockMount);
    M.Rod(Alloy,SeatJoint,Seat,.017);
    M.Rod(Paint,Crank,SeatJoint,Trail?.024:.019);
    M.Rod(Rubber,Seat-Z*.009,Seat+X*.085,.021);
    M.Sphere(Carbon,Seat+X*.016,P(.126,.068,.032),12);
    M.Rod(Gun,Headstock,Handle,.014);
    M.Rod(Paint,Headstock,DownTube,.024);
    M.Rod(Paint,SeatJoint,Headstock,Trail?.025:.017);
    M.Rod(Paint,DownTube,Crank,Electric?.064:Trail?.036:.024);
    if (Road)
    {
        M.Rod(White,FMath::Lerp(Crank,DownTube,.406),FMath::Lerp(Crank,DownTube,.724),.026);
        M.Rod(Amber,FMath::Lerp(Crank,DownTube,.238),FMath::Lerp(Crank,DownTube,.326),.026);
    }
    if (Electric)
    {
        M.Bar(Carbon,FMath::Lerp(Crank,DownTube,.09),FMath::Lerp(Crank,DownTube,.769),.106,.138);
        M.Rod(Grey,Crank-Y*.09,Crank+Y*.09,.103,16);
    }
    // Clip-on lamp turns with the bars. A red brake strip sits below the seat.
    const P Lens=Handle+P(.089,.071,.047);
    const double Diameter=Electric?.041:.028;
    Bars.Rod(Grey,Handle+Y*.071,Lens-X*.057,.014);
    Bars.Rod(Rubber,Lens-X*.097,Lens,Diameter+.007,12);
    Bars.Ring(Gun,Lens,X,Diameter,.006,12,5);
    Add(SteeredBulbs).Rod(Ice,Lens,Lens+X*.009,Diameter*.861,12);
    const P Beacon=Seat+P(-.104,0,-.041);
    M.Rod(Grey,Seat-Z*.047,Beacon,.012);
    M.Press(Rubber,Beacon,P(.039,.087,.041),.013);
    M.Block(Scarlet,Beacon-X*.021,P(.013,.067,.026));
    Add(BrakeLamp).Block(RedHot,Beacon-X*.029,P(.011,.079,.033));
    if (Trail)
    {
        Stays.Rod(Grey,Rear+Z*.027,ShockMount,.022);
        P Low=FMath::Lerp(Crank,SeatJoint,.489),High=FMath::Lerp(SeatJoint,Headstock,.581);
        M.Rod(Carbon,Low,High,.028);
        M.Rod(Gold,FMath::Lerp(Low,High,.432),FMath::Lerp(Low,High,.832),.031);
        Add(SkiL,Front).Surface(Carbon,12,1,[&](double U,double V)
        {
            return P(-FMath::Cos(.794+U*1.703)*(R+.041),(V-.5)*.108,FMath::Sin(.794+U*1.703)*(R+.041));
        },[](double,double){return Z;});
    }
    for (double D:{-1.,1.})
    {
        P HubOff=Y*(D*(Trail?.076:.048));
        Swingarm.Rod(Paint,Rear+HubOff,Crank+HubOff,Trail?.023:.013);
        Stays.Rod(Paint,Rear+HubOff,ShockMount,.014);
        P Fork=Front+HubOff;
        Legs.Rod(Trail?Carbon:Paint,Fork,DownTube+HubOff,Trail?.026:.014);
        M.Rod(Grey,DownTube+HubOff,DownTube,.021);
        if (Trail) Legs.Rod(Alloy,FMath::Lerp(Fork,DownTube+HubOff,.571),DownTube+HubOff,.027);
        P Palm=Grip*P(1,D,1);
        Bars.Rod(Carbon,Handle,Palm,.014);
        if (Road)
        {
            Bars.Rod(Rubber,Palm,Palm-P(.043,0,.083),.021);
            Bars.Rod(Rubber,Palm-P(.043,0,.083),Palm-P(.151,0,.111),.019);
        }
        else
        {
            Bars.Rod(Rubber,Palm,Palm-Y*D*.107,.022);
            Bars.Rod(Alloy,Palm+X*.053,Palm-Y*D*.15,.008);
        }
    }
    M.Rod(Grey,Crank-Y*.106,Crank+Y*.106,.036);
    M.Ring(Gun,Crank+Y*.08,Y,.084,.008,20,5);
    Swingarm.Rod(Grey,Rear+Y*.054,Rear+Y*.088,.053,14);
    for (double D:{-1.,1.}) Swingarm.Rod(Carbon,Crank+P(0,.081,D*.083),Rear+P(0,.075,D*.052),.007,5);
    PedalRig();
    BikeRider(Paint,SeatPivot,Head,Grip,Crank,Scale,false);
    Eye=Head+P(.104,0,.048);
    SmallConsole(Grip);
}

void FDesign::PedalRig()
{
    FMesh& Rotating=Add(Pedals,PedalCenter);
    const auto Suit=Appearance.Suit.A?FFinish(Appearance.Suit,EMat::Matte):Paint;
    const auto Light=FFinish(229,238,249,EMat::Rubber);
    const auto Seam=FFinish(33,40,47,EMat::Rubber);
    const auto Flash=FFinish(255,159,31,EMat::Rubber);
    for (double D:{-1.,1.})
    {
        P Pivot=Y*(D*.093),End=Pivot+Z*(D*.149);
        Rotating.Rod(Gun,Pivot,End,.016);
        Rotating.Rod(Black,End,End+Y*(D*.114),.014);
        Rotating.Rod(Alloy,End+Y*(D*.113),End+Y*(D*.119),.011,8);
        FMesh& Upper=Add(D<0?ThighL:ThighR);
        Upper.Tube(Leather,O,X*.409,.082,.063,12);
        Upper.Rod(Suit,X*.19,X*.218,.077,10);
        Upper.Rod(Suit,X*.227,X*.239,.075,10);
        Upper.Sphere(Charcoal,X*.405,P(.068,.067,.073),12);
        FMesh& Lower=Add(D<0?ShinL:ShinR);
        Lower.Tube(Carbon,O,X*.409,.054,.038,10);
        Lower.Rod(White,X*.273,X*.391,.051,10);
        FMesh& Shoe=Add(D<0?BootL:BootR);
        Shoe.Sphere(Seam,X*.028,P(.126,.053,.051),12);
        Shoe.Block(Seam,P(.029,0,-.041),P(.209,.097,.016));
        Shoe.Block(Seam,P(0,0,-.064),P(.083,.112,.019));
        Shoe.Bar(Flash,P(-.028,.057*D,-.064),P(.031,.057*D,-.064),.008,.009);
        Shoe.Bar(Light,P(-.066,.038*D,-.018),P(.084,.051*D,-.018),.006,.01);
        for (int I=0;I<3;I++)
        {
            const double U=.017+I*.029;
            Shoe.Bar(Light,P(U-.017,.051*D,-.017),P(U,.033*D,.036),.011,.009);
        }
    }
}

void FDesign::Quad()
{
    bool Sport=Is(TEXT("sportquad"));
    FMesh& M=Add();
    P Seat(-.211,0,Sport?.724:.849);
    P Head=Seat+P(Sport?.273:.144,0,.652);
    P Grip(.394,B*.698,Seat.Z+.243);
    FMesh& Bars=Handlebar(P(.263,0,R+.527));
    FMesh& Stops=Add(BrakeLamp);
    M.Block(Rubber,P(0,0,R+.031),P(2.*W+.061,B*1.073,.172));
    M.Block(Gun,P(.027,0,R+.286),P(.578,.443,.425));
    M.Sphere(Leather,Seat,P(.452,.215,.107),16);
    M.Loft(Paint,{{-A+.046,R+.366,.273,.056},{-.493,R+.364,.427,.096},
        {-.131,R+.319,.271,.088},{.226,R+.43,.283,.156},{.685,R+.411,.463,.116},
        {A-.04,R+.342,.289,.097}},.62,18);
    for (double D:{-1.,1.})
    {
        P Palm=Grip*P(1,D,1);
        Bars.Rod(Grey,P(.263,0,R+.527),Palm,.029);
        Bars.Rod(Rubber,Palm-Y*D*.117,Palm,.034);
        M.Block(Carbon,P(-.096,D*B*.668,.262),P(.571,.267,.063));
        M.Bar(Gun,P(-.312,D*.426,.266),P(-.507,D*.416,.699),.057,.048);
        M.Rod(Grey,P(-.16,D*.254,.429),P(-A+.031,D*.362,.471),.057,12);
        M.Rod(Black,P(-A+.033,D*.362,.471),P(-A+.018,D*.362,.471),.046,12);
        for (double Axle:{-W,W})
        {
            P K(Axle,D*B*.819,R);
            M.Rod(Grey,K,P(Axle,0,R),.029);
            for (double Offset:{-.238,.238}) M.Rod(Carbon,K,P(Axle+Offset,0,R-.103),.024);
            M.Rod(Red,K,P(Axle,D*B*.408,R+.284),.03);
            auto Arch=[&](double U,double V)
            {
                double T=Lerp(.429,Half-.429,U);
                return P(Axle+FMath::Cos(T)*(R+.092),D*B*(.466+.536*V),R+FMath::Sin(T)*(R+.066)+.073*(1.-V));
            };
            M.Surface(Sport?Paint:Carbon,14,3,Arch,[](double,double){return Z;});
            M.Surface(Sport?Trim:Paint,14,1,[&](double U,double V){return Arch(U,1.)-Z*.046*V;},[&](double,double){return Y*D;});
        }
        M.Rod(Ice,P(A-.059,D*.211,R+.363),P(A+.021,D*.211,R+.363),.067,12);
        M.Rod(Scarlet,P(-A+.052,D*.183,R+.391),P(-A+.023,D*.183,R+.391),.035,10);
        Stops.Rod(RedHot,P(-A+.021,D*.183,R+.391),P(-A+.014,D*.183,R+.391),.047,10);
    }
    M.Bar(Carbon,P(A,-.323,.424),P(A,.323,.424),.071,.094);
    if (!Sport)
    {
        for (double D:{-1.,1.})
        {
            M.Rod(Gun,P(-A,D*.421,.83),P(-.484,D*.421,.83),.024);
            M.Rod(Gun,P(-.719,D*.332,.642),P(-.719,D*.421,.83),.028);
        }
        for (int I=0;I<5;I++) M.Rod(Carbon,P(-A+.123*I,-.421,.83),P(-A+.123*I,.421,.83),.021);
    }
    BikeRider(Sport?White:Paint,Seat+Z*.111,Head,Grip,P(-.039,.394,.342));
    Eye=Head+P(.127,0,.052);
    SmallConsole(Grip);
}

void FDesign::StreetBike()
{
    const bool Scooter=Is(TEXT("scooter"))||Is(TEXT("cityev"));
    const bool Chopper=Is(TEXT("chopper"));
    const bool Tour=Is(TEXT("tourer"));
    const bool Cruiser=Is(TEXT("cruiser"))||Chopper||Tour;
    const bool Trail=Is(TEXT("trial"));
    const bool Drag=Is(TEXT("dragbike"));
    const bool Cafe=Is(TEXT("cafe"));
    const bool Street=Is(TEXT("naked"));
    const bool Mini=Is(TEXT("minimoto"));
    const double Scale=Mini?.799:1.;
    const double SeatZ=Chopper?.618:Cruiser?.687:Trail?.878:Mini?.549:Drag?.615:Scooter?.731:.786;
    const double HandleZ=Chopper?1.336:Tour?1.129:Trail?1.163:Mini?.721:Drag?.813:Cafe?.859:Scooter?1.071:1.021;
    const double HelmetZ=SeatZ+Scale*(Drag?.311:Cafe?.447:Street?.482:Tour?.729:Scooter?.699:.619);
    P Front=Hub(0),Rear=Hub(2);
    P Seat(-W*(Drag?.037:Cruiser?.349:.261),0,SeatZ);
    P Head(Seat.X+(Drag?.632:Cafe?.452:Street?.377:Scooter?.115:Mini?.18:.183),0,HelmetZ);
    P Neck(W*(Chopper?.459:Drag?.588:.667),0,HandleZ-(Chopper?.355:.134));
    P Grip(Neck.X-(Chopper?.17:Tour?.211:Cruiser?.146:.054),B*.882,HandleZ);
    P Foot(Cruiser?.139:Scooter?.133:Drag?-.494:Mini?-.091:-.126,.204*Scale,R*(Trail?1.171:.929));
    FMesh& M=Add();
    FMesh& Shield=Add(Outside);
    FMesh& Bars=Handlebar(P(Grip.X,0,Grip.Z-.081));
    FMesh& Stops=Add(BrakeLamp);
    Laminate=Tour||Drag||Street||Cafe;
    FFinish Metal=Cruiser||Cafe?Bright:Grey;
    FFinish Panels=Scooter&&Is(TEXT("cityev"))?White:Paint;
    auto Cover=[&](FMesh& Guard,double Span,double Radius,FFinish F)
    {
        auto Arch=[&](double U,double V)
        {
            double Angle=(U-.5)*Span+Half*.501;
            return P(FMath::Cos(Angle)*(Radius-.017*V*V),V*R*.349,FMath::Sin(Angle)*(Radius-.017*V*V));
        };
        Guard.Surface(F,16,6,[&](double U,double V){return Arch(U,V*2.-1.);},
            [=](double U,double){return P(FMath::Cos((U-.5)*Span+Half*.501),0,FMath::Sin((U-.5)*Span+Half*.501));});
        for (double D:{-1.,1.})
            Guard.Surface(F,16,1,[&](double U,double V){return Arch(U,D)-Z*.034*V;},[&](double,double){return Y*D;});
    };
    Cover(Add(SkiL,Front),Chopper?.707:Tour?2.367:1.477,R+.056,Panels);
    FMesh& TailCover=Add(RearGuard,Rear);
    Cover(TailCover,Drag?.904:Trail?1.12:2.391,R+.071,Cafe?Carbon:Panels);
    FMesh& Upright=Add(LinkFL,Neck);
    FMesh& Swingarm=Add(LinkRL,P(Foot.X+.139,0,Foot.Z+.037));
    FMesh& Springs=Add(LinkRL,Seat);
    M.Sphere(Leather,Seat,P((Scooter?.411:.296)*Scale,.149*Scale,.071*Scale),14,FRotator(4,0,0));
    M.Rod(Carbon,Seat,Seat-Z*(.256*Scale),.069*Scale);
    Shield.Rod(Metal,Neck,P(Grip.X,0,Grip.Z-.081),.029*Scale);
    for (double D:{-1.,1.})
    {
        P F0=Front+Y*D*R*.269,F1=Neck+Y*D*R*.218;
        P R0=Rear+Y*D*R*.321;
        P Palm=Grip*P(1,D,1);
        P Peg=Foot*P(1,D,1);
        P Crank=Peg+P(.139,0,.037);
        Upright.Rod(Metal,F0,F1,.023*Scale,10);
        Upright.Rod(Gun,F0,FMath::Lerp(F0,F1,.491),.031*Scale);
        Swingarm.Rod(Trail?Gold:Metal,R0,Crank,.036*Scale);
        Springs.Rod(Carbon,R0,Seat+Y*D*.081,.027*Scale);
        Shield.Rod(Metal,F1,P(Grip.X,0,Grip.Z-.081),.024*Scale);
        Bars.Rod(Metal,P(Grip.X,0,Grip.Z-.081),Palm,.016*Scale);
        Bars.Rod(Rubber,Palm,Palm-Y*D*.108,.026*Scale);
        M.Rod(Metal,Peg-Y*D*.151,Peg+Y*D*.041,.018);
        if (!Drag && !Mini && !Trail)
        {
            P Stick=Palm+P(.091,D*.036,.137);
            Bars.Rod(Metal,Palm-Y*D*.103,Stick,.008);
            Bars.Sphere(Carbon,Stick,P(.027,.074,.051),10);
            Bars.Sphere(Alloy,Stick-X*.012,P(.021,.069,.047),10);
        }
        if (!Scooter)
        {
            M.Rod(Carbon,Crank,F1,.027*Scale);
            M.Rod(Gun,Seat+Y*D*.095,F1,.023);
            M.Rod(Metal,Seat+Y*D*.083,Crank,.026);
        }
        if (Tour)
        {
            M.Loft(Paint,{{-A+.063,.456,.089,.152,D*.301},{-.516,.461,.109,.187,D*.311},
                {-.347,.514,.072,.133,D*.301}},.41,14);
            M.Block(Grey,P(-.661,D*.411,.506),P(.427,.024,.047));
            M.Block(Scarlet,P(-A+.046,D*.313,.501),P(.045,.149,.073));
            Stops.Block(RedHot,P(-A+.023,D*.313,.501),P(.023,.161,.084));
        }
    }
    if (Scooter)
    {
        M.Loft(Panels,{{-A+.079,.483,.141,.139},{-.646,.47,.259,.176},{-.161,.497,.222,.218},
            {.023,.411,.162,.19}},.62,16);
        M.Block(Rubber,P(.194,0,.237),P(.726,.417,.069));
        M.Sphere(Panels,P(.421,0,.594),P(.121,.241,.451),16,FRotator(14,0,0));
        M.Bar(Panels,P(.482,0,.287),P(.403,0,.567),.382,.127);
        M.Rod(Alloy,P(.519,0,.363),P(.433,0,.87),.011);
        for (double D:{-1.,1.})
            M.Sphere(Orange,P(.509,D*.133,.721),P(.021,.041,.044),10);
        M.Sphere(Paint,Neck+P(-.021,0,.118),P(.163,.238,.12),14);
        M.Rod(Ice,Neck+P(.131,0,.129),Neck+P(.161,0,.129),.076,14);
        M.Sphere(Scarlet,P(-A+.071,0,.509),P(.047,.122,.043),10);
        Stops.Sphere(RedHot,P(-A+.057,0,.509),P(.048,.129,.049),10);
        if (Is(TEXT("cityev")))
        {
            M.Block(Carbon,P(-.666,0,.927),P(.411,.428,.368));
            M.Block(White,P(-.666,0,1.099),P(.422,.439,.041));
            M.Block(Plasma,P(-.877,0,.898),P(.026,.32,.042));
        }
    }
    else
    {
        P Motor(.021*Scale,0,R+.092*Scale);
        M.Rod(Metal,Motor-Y*.149*Scale,Motor+Y*.149*Scale,.132*Scale,14);
        for (double D:{-1.,1.})
        {
            P Cylinder=Motor+P(D*.182,0,.242)*Scale;
            M.Tube(Gun,Motor,Cylinder,.097*Scale,.121*Scale,12);
            for (int I=0;I<4;I++)
            {
                P Q=FMath::Lerp(Motor,Cylinder,.591+.099*I);
                M.Rod(Metal,Q,Q+Z*.013,.127*Scale,12);
            }
            P Outlet=Motor+P(D*.177,.147,.201)*Scale;
            P Low=Motor+P(D*.099,.178,-.089+.048*D)*Scale;
            M.Rod(Metal,Outlet,Low,.027*Scale);
            P Tip=Rear+P(.039,.191,.108+.057*D)*Scale;
            M.Rod(Metal,Low,Tip,.043*Scale,12);
            M.Rod(Shadow,Tip,Tip-X*.015,.036*Scale);
        }
        M.Sphere(Paint,FMath::Lerp(Seat,Neck,.628)+Z*.031,P((Cruiser?.304:.246)*Scale,.184*Scale,.147*Scale),18,FRotator(11,0,0));
        M.Sphere(Livery?Accent:Carbon,FMath::Lerp(Seat,Neck,.633)+Z*.151,P(.163,.054,.033)*Scale,14,FRotator(11,0,0));
        M.Rod(Metal,Neck,Neck+X*.169,.097*Scale,16);
        M.Rod(Ice,Neck+X*.167,Neck+X*.18,.083*Scale,16);
        M.Ring(Black,Neck+X*.181,X,.089*Scale,.012,16,5);
        P Tail(-.142,0,R+.08);
        TailCover.Press(Carbon,Tail+X*.041,P(.109,.216,.074),.021);
        TailCover.Sphere(Scarlet,Tail,P(.061,.097,.031),12);
        Add(AxleBrakes,Rear).Sphere(RedHot,Tail-X*.019,P(.059,.099,.037),12);
        TailCover.Bar(Gun,Tail,Tail-P(.089,0,.113),.174,.016);
        if (Chopper||Tour)
        {
            for (double D:{-1.,1.})
            {
                M.Rod(Alloy,Rear+Y*.124*D,Rear+P(-.129,.101*D,.814),.018);
                Bars.Rod(Gun,P(Grip.X,0,Grip.Z-.08),Grip*P(1,D,1),.022);
            }
            M.Block(Leather,Rear+P(-.113,0,.694),P(.068,.232,.266),FRotator(10,0,0));
        }
        if (Tour||Drag||Street)
        {
            if (Tour)
            {
                auto Screen=[&](double U,double V){
                    double T=V*2.-1.;
                    return Neck+P(.154-.24*U-.075*T*T,T*(.314-.073*U),.058+.374*U-.054*T*T);
                };
                Shield.Surface(Glass,6,10,Screen,[](double,double){return X+Z;});
                for (double D:{0.,1.}) M.Rod(Metal,Screen(0,D),Screen(1,D),.017);
                for (double D:{-1.,1.})
                {
                    M.Rod(Metal,Neck+P(.127,D*.218,-.041),Neck+P(.166,D*.218,-.041),.078,10);
                    M.Rod(Ice,Neck+P(.166,D*.218,-.041),Neck+P(.18,D*.218,-.041),.061,12);
                }
            }
            else Shield.Sphere(Glass,Neck+P(.09,0,.137),P(.174,.176,.103),16,FRotator(-29,0,0));
            M.Sphere(Paint,Neck+P(.062,0,-.041),P(.107,Tour?.379:.201,.159),14);
        }
        if (Cafe)
        {
            M.Sphere(Paint,Seat-X*.246,P(.183,.151,.131),14);
            M.Sphere(White,Neck+X*.063,P(.122,.167,.171),16);
            Shield.Sphere(Glass,Neck+P(.021,0,.147),P(.122,.151,.097),14,FRotator(-19,0,0));
            M.Rod(Carbon,Neck+X*.151,Neck+X*.193,.098,16);
            M.Rod(Ice,Neck+X*.192,Neck+X*.208,.081,16);
        }
        if (Trail)
        {
            M.Block(White,Neck+X*.083,P(.119,.281,.223),FRotator(-19,0,0));
            M.Bar(Paint,Neck+X*.051-Z*.121,P(A,0,R+.551),.171,.038);
            M.Bar(Paint,Seat-P(.013,0,.044),P(-A+.047,0,Seat.Z+.063),.212,.065);
        }
        if (Drag)
        {
            P Tip=P(-A-.464,0,.073)-Rear;
            TailCover.Rod(Gun,O,Tip,.027);
            TailCover.Rod(Gun,Tail,Tip,.018);
            TailCover.Rod(Rubber,Tip-Y*.062,Tip+Y*.062,.062,12);
        }
    }
    BikeRider(Cruiser?Carbon:Paint,Seat+Z*.102*Scale,Head,Grip,Foot+Z*.063*Scale,Scale);
    Eye=Head+P(.137,0,.046)*Scale;
    SmallConsole(Grip);
}
}
