#include "VehicleDesign.h"
#include "VehicleMirrors.h"
#include "VehicleRegistration.h"

namespace OD::Coachwork {
static void Hazard(FDesign& D,P Position)
{
    FMesh& Rotor=D.Add(RotaryBeacon,Position);
    Rotor.Rod(Black,O,Z*.038,.096,12);
    Rotor.Rod(Orange,Z*.038,Z*.162,.078,12);
    Rotor.Block(Amber,P(.071,0,.103),P(.031,.051,.117));
}
static void Hydraulics(FMesh& M,P From,P To,double Radius=.048)
{
    M.Rod(Alloy,From,To,Radius*.626,10);
    M.Rod(Gun,From,FMath::Lerp(From,To,.692),Radius,10);
    M.Rod(Grey,FMath::Lerp(From,To,.647),FMath::Lerp(From,To,.716),Radius*1.113,10);
    M.Rod(Carbon,From-Y*Radius*1.333,From+Y*Radius*1.333,Radius*1.161);
    M.Rod(Carbon,To-Y*Radius*1.127,To+Y*Radius*1.127,Radius*1.034);
}
static void CabinFrame(FDesign& D,FMesh& M,FMesh& Screen,double Rear,double Nose,double Width,double Sill,double Roof,double Rake)
{
    const double Center=(Rear+Nose)*.5;
    auto Corner=[&](double T,double Side,double V)
    {
        return P(Lerp(Rear+.087*V,Nose-Rake*V,T),Side*(Width-.061*V),Lerp(Sill,Roof,V));
    };
    for (double T:{0.,1.})
    {
        Screen.Quad(Glass,Corner(T,-1,0),Corner(T,1,0),Corner(T,1,1),Corner(T,-1,1),X*(T*2.-1.));
        M.Bar(Black,Corner(T,-1,0),Corner(T,1,0),.067,.054);
        Screen.Bar(Carbon,Corner(T,0,0),Corner(T,0,1),.042,.039);
        M.Bar(Carbon,Corner(T,-1,1),Corner(T,1,1),.068,.057);
        for (double D0:{-1.,1.}) M.Rod(D.Paint,Corner(T,D0,0),Corner(T,D0,1),Width<.56?.036:.059,8);
    }
    D.WindshieldTrim(Screen,[&](double U,double V){return Corner(1.,2.*V-1.,U);});
    for (double D0:{-1.,1.})
    {
        Screen.Quad(Glass,Corner(0,D0,0),Corner(1,D0,0),Corner(1,D0,1),Corner(0,D0,1),Y*D0);
        M.Bar(Carbon,Corner(0,D0,0),Corner(1,D0,0),.071,.057);
        M.Bar(Carbon,Corner(0,D0,1),Corner(1,D0,1),.068,.057);
        M.Bar(Carbon,Corner(.264,D0,0),Corner(.264,D0,1),.039,.036);
        M.Block(Gun,Corner(.399,D0,0)-Z*.161,P(.211,.042,.043));
        const P Size(.111,.184,.336);
        const P Mirror=WingMirror::Station(P(Nose+.076,D0*(Width+.217),D.Eye.Z-.029),
            D.Eye,Corner(1.,D0,0.),Corner(1.,D0,1.),Size,.064);
        for (double Edge:{-1.,1.})
        {
            const P Bolt=Mirror+P(.026,0,.117*Edge);
            const P Elbow=Mirror+P(.036,D0*-.037,.184*Edge);
            M.Rod(Gun,Corner(1.,D0,.578+.226*Edge),Elbow,.017);
            M.Rod(Carbon,Elbow,Bolt,.022);
        }
        WingMirror::Fit(D,M,Mirror,Size,Rubber);
    }
    M.Press(D.Paint,P(Center-.5*Rake,0,Roof+.071),P(Nose-Rear-Rake+.177,Width*2.11,.163),.041);
    for (int I=-2;I<=2;I++)
        M.Block(Orange,P(Nose-Rake+.081,Width*.329*I,Roof+.087),P(.072,.096,.046));
}

void FDesign::Tracked()
{
    const bool Tank=Is(TEXT("tank")),Plow=Is(TEXT("crawler")),Snow=Is(TEXT("snowcat"));
    FMesh& M=Add();
    FMesh& Screen=Add(Outside);
    const double Outer=FMath::Min(A*.892,A-R-.116);
    const double TrackR=R+.071;
    const double AxleZ=TrackR+.026;
    const double TrackW=B*(Tank?.359:.411);
    const double Deck=2.*TrackR+.311;
    FMesh& Stops=Add(BrakeLamp);

    M.Press(Carbon,P(0,0,AxleZ+.133),P(A*1.76,B*1.48,TrackR*1.422),.136);
    for (double D:{-1.,1.})
    {
        double Row=D*(B-TrackW*.5);
        TrackRun(M,D,Outer,Row,TrackW);
        M.Block(Carbon,P(0,Row,Deck-.167),P(A*1.946,TrackW*1.103,.137));
        for (int I=0;I<6;I++)
        {
            double U=Lerp(-A*.80,A*.80,I*.2);
            M.Press(Paint,P(U,Row,Deck-.019),P(A*.309,TrackW*1.074,.279),.044);
            for (double Edge:{-1.,1.}) M.Rod(Grey,P(U+Edge*.113,D*B,Deck+.037),P(U+Edge*.113,D*(B+.034),Deck+.037),.023,6);
        }
        M.Block(Scarlet,P(-A*.961,Row,Deck+.029),P(.064,TrackW*.431,.094));
        Stops.Block(RedHot,P(-A*.961-.042,Row,Deck+.029),P(.024,TrackW*.417,.107));
        M.Block(Ice,P(A*.965,Row,Deck+.053),P(.066,TrackW*.542,.116));
    }
    if (Tank)
    {
        M.Loft(Paint,{{-A,Deck-.183,B*.607,.191},{-A*.764,Deck-.059,B*.841,.408},
            {A*.473,Deck-.017,B*.829,.486},{A*.901,Deck-.082,B*.831,.297},{A,Deck-.131,B*.641,.079}},.361,16);
        M.Rod(Gun,P(-.271,0,Deck+.273),P(-.271,0,Deck+.521),1.111,22);
        P Pivot(-.283,0,Deck+.492);
        FMesh& Top=Add(Turret,Pivot);
        Top.Loft(Paint,{{-1.689,.343,.734,.249},{-1.212,.432,1.037,.409},{.729,.401,1.051,.373},
            {1.484,.352,.701,.264},{1.611,.366,.389,.167}},.349,12);
        Top.Rod(Grey,P(-.429,.376,.746),P(-.429,.376,.951),.376,16);
        Top.Rod(Gun,P(-.429,.376,.928),P(-.429,.376,1.017),.371,16);
        Top.Block(Glass,P(-.089,.376,.905),P(.131,.304,.107));
        // Commander, hatch and grips rotate with the same physical turret.
        const P Seat(.117,-.519,.841);
        Top.Rod(Carbon,Seat-Z*.164,Seat,.304,20);
        Top.Ring(Gun,Seat,Z,.301,.041,20,7);
        Top.Rod(Paint,Seat+P(-.291,0,.018),Seat+P(-.347,0,.057),.29,20);
        Top.Rod(Leather,Seat+P(-.278,0,.009),Seat+P(-.291,0,.018),.251,20);
        for (double Sign:{-1.,1.})
        {
            const P Rail=Seat+P(.237,Sign*.167,.083);
            Top.Rod(Grey,Rail-Z*.139,Rail,.022);
            Top.Rod(Rubber,Rail-X*.066,Rail+X*.057,.024);
            Top.Press(Gun,Seat+P(.207,Sign*.307,-.068),P(.171,.107,.184),.026);
            Top.Press(Glass,Seat+P(.296,Sign*.307,-.058),P(.017,.071,.067),.009);
        }
        const P Head=Seat+P(-.041,0,.274);
        Rider(Add(TurretCrew,Pivot),Paint,Head-Z*.553,Head,P(Seat.X+.237,.167,Seat.Z+.107),O,.927,false);
        Top.Block(Gun,P(.964,0,.419),P(.597,.793,.627));
        Top.Tube(Gun,P(1.193,0,.429),P(4.327,0,.537),.179,.087,16);
        Top.Tube(Grey,P(1.723,0,.448),P(2.526,0,.477),.203,.191,16);
        Top.Press(Paint,P(4.279,0,.527),P(.537,.344,.253),.041);
        Top.Rod(Shadow,P(4.516,0,.533),P(4.559,0,.536),.091,14);
        for (double D:{-1.,1.})
        {
            Top.Block(Carbon,P(-.374,D*1.029,.34),P(1.566,.132,.316));
            for (int I=0;I<4;I++)
            {
                P Origin(-.963+.361*I,D*1.086,.391);
                Top.Block(Paint,Origin,P(.321,.226,.413),FRotator(0,0,D*11));
                Top.Block(Trim,Origin+P(.051,D*.121,.047),P(.073,.021,.249),FRotator(14,0,0));
            }
            Top.Rod(Gun,P(-1.329,D*.584,.396),P(-1.501,D*.579,1.673),.011);
            for (int J=0;J<6;J++)
                M.Block(Carbon,P(-2.691+J*.113,D*.471,Deck+.329),P(.068,.62,.034),FRotator(7,0,0));
        }
        Eye=Pivot+P(.233,-.621,1.016);
    }
    else
    {
        M.Press(Paint,P(0,0,Deck+.239),P(A*1.791,B*1.213,.711),.11);
        double Rear=Snow?-A*.087:-A*.624;
        double Front=Snow?A*.743:Plow?A*.186:A*.211;
        double Waist=Deck+.621;
        double Roof=H-.18;
        double Span=B*(Snow?.746:.594);
        M.Press(Paint,P((Rear+Front)*.5,0,Waist-.114),P(Front-Rear,Span*2.,.246));
        Cabin(Span,Waist,Roof-.297,Front-(Snow?.914:.706),Front-.137);
        CabinFrame(*this,M,Screen,Rear,Front,Span,Waist,Roof,Snow?.374:.101);
        Hazard(*this,P(Rear+.161,.371,Roof+.149));
        GlazedCabin(Span,Waist,Rear);
        if (Plow||Snow)
        {
            for (double D:{-1.,1.})
            {
                P Joint(A+.339,D*B*.704,.468);
                M.Bar(Paint,P(.131,D*B,.456),Joint,.206,.161);
                Hydraulics(M,P(A*.589,D*B*.477,Deck+.481),Joint,.081);
                M.Block(Black,P(A*.673,D*B*.606,Deck+.124),P(.711,.031,.224));
            }
            M.Surface(Paint,16,6,[&](double U,double V)
            {
                double S=U*2.-1.;
                return P(A+.444+.276*S*S+.196*FMath::Square(2*V-1),S*B*1.227,.093+V*(Snow?.792:1.326));
            },[](double,double){return X;});
            for (int I=0;I<8;I++)
            {
                double S=(I-3.5)/4.;
                M.Block(Grey,P(A+.656+.269*S*S,S*B*1.227,.142),P(.134,B*.316,.132));
            }
        }
        else
        {
            M.Rod(Grey,P(-1.782,0,Deck+.338),P(-1.782,0,Deck+.867),.541,16);
            P Top(-.233,0,H+.329);
            M.Bar(Paint,P(-1.718,0,Deck+.767),Top,.273,.284);
            M.Bar(Gun,Top,P(A+.47,0,H+.083),.204,.173);
            M.Rod(Carbon,P(A+.47,0,H+.083),P(A+.47,0,Deck+.576),.025);
            M.Ring(Grey,P(A+.47,0,Deck+.454),Y,.122,.041,12,5);
        }
    }
}

void FDesign::Worksite()
{
    bool Tractor=Is(TEXT("farm")),Fork=Is(TEXT("forklift")),Harvester=Is(TEXT("harvester"));
    FMesh& M=Add();
    FMesh& Screen=Add(Outside);
    double Rack=R*1.38;
    double Seat=Tractor?-.66:Fork?-.174:Harvester?.834:-.384;
    double Span=Fork?.487:Tractor?.698:Harvester?1.075:.787;
    double Rear=Seat-Span*.92,Front=Seat+Span*.984;
    double Sill=FMath::Min(H-.867,Rack+.587);
    M.Press(Carbon,P(0,0,R),P(A*1.832,B*.922,R*.89));
    M.Press(Paint,P(0,0,Rack),P(A*1.756,B*.873,R*.767));
    M.Press(Paint,P(Seat,0,Sill-.211),P(Front-Rear,Span*2.084,.422));
    Cabin(Span,Sill,H-.461,Seat+(Fork?.024:-.103),Front-.038,true);
    CabinFrame(*this,M,Screen,Rear,Front,Span,Sill,H-.21,.112);
    GlazedCabin(Span,Sill,Rear,true);
    FMesh& Stops=Add(BrakeLamp);
    Hazard(*this,P(Rear+.193,-Span*.793,H-.061));
    for (double D:{-1.,1.})
    {
        for (double D0:{-1.,1.}) M.Rod(Gun,P(W*D0,0,R*.909),P(W*D0,B*D*.834,R*WheelScale(D0>0)),.103);
        M.Block(Ice,P(A*.897,D*B*.332,Rack),P(.094,.182,.117));
        M.Block(Scarlet,P(-A*.88,D*.321,Rack),P(.131,.127,.066));
        Stops.Block(RedHot,P(-A*.88-.076,D*.321,Rack),P(.034,.144,.076));
        M.Block(Gun,P(Seat,D*B*.556,R*.71),P(.492,.174,.088));
        M.Rod(Grey,P(Seat,D*B*.556,R*.73),P(Seat,D*B*.492,Sill-.353),.03);
    }
    if (Tractor)
    {
        M.Press(Paint,P(A*.422,0,Rack+.264),P(A*.952,.967,.597),.093);
        M.Press(Carbon,P(A*.901,0,Rack+.256),P(.047,.773,.483),.021);
        for (int I=0;I<6;I++) M.Block(Grey,P(A*.926,0,Rack+.076+.074*I),P(.034,.697,.027));
        M.Block(Gun,P(A+.108,0,.517),P(.437,.827,.386));
        M.Rod(Gun,P(.534,-.424,1.568),P(.534,-.424,H+.063),.072,10);
        M.Rod(Black,P(.534,-.424,H-.058),P(.676,-.424,H+.14),.067,10);
        for (double D:{-1.,1.})
        {
            M.Surface(Paint,16,2,[&](double U,double V)
            {
                double T=Lerp(.377,Half-.377,U);
                return P(-W+(R+.128)*FMath::Cos(T),D*(B-.674+.743*V),R+(R+.13)*FMath::Sin(T));
            },[](double,double){return Z;});
            M.Bar(Grey,P(-A*.831,D*.343,.758),P(-A-.126,D*.284,.469),.037,.052);
        }
        M.Rod(Grey,P(-A-.126,-.334,.469),P(-A-.126,.334,.469),.045);
    }
    else if (Fork)
    {
        for (double D:{-1.,1.})
        {
            M.Block(Gun,P(A*.914,D*.536,H*.549),P(.123,.092,H*1.037));
            M.Block(Grey,P(A*.961,D*.489,H*.549),P(.067,.049,H*1.029));
            M.Block(Gun,P(A+.444,D*.299,.149),P(1.341,.155,.067));
            M.Block(Gun,P(A-.091,D*.299,.627),P(.118,.155,1.011));
            Hydraulics(M,P(A*.819,D*.483,.361),P(A*.851,D*.483,H*.876),.028);
        }
        for (double V:{.231,.994}) M.Block(Carbon,P(A*.916,0,H*V),P(.187,1.128,.109));
        M.Press(Paint,P(-.822,0,.673),P(.683,1.121,.658),.118);
        M.Rod(Grey,P(-.842,-.438,1.086),P(-.842,.438,1.086),.151,14);
    }
    else if (Harvester)
    {
        M.Press(Paint,P(-1.468,0,1.931),P(3.389,2.518,1.886),.177);
        M.Press(Carbon,P(-1.468,0,2.872),P(3.062,2.252,.159));
        M.Rod(Gun,P(-.443,-.889,2.412),P(-3.33,-1.52,3.131),.161,14);
        M.Block(Paint,P(A+.511,0,.276),P(1.274,B*2.174,.184));
        M.Rod(Carbon,P(A+.527,-B,.74),P(A+.527,B,.74),.144,14);
        for (int I=0;I<12;I++)
        {
            double D=(I-5.5)*B/5.5;
            M.Ring(Red,P(A+.527,D,.74),Y,.448,.027,16,5);
            M.Rod(Gun,P(A+.104,D,.74),P(A+.946,D,.74),.026);
        }
        for (int I=0;I<5;I++)
        {
            P T=P(A+.527,0,.74)+FQuat(Y,I*Tau/5.).RotateVector(X*.439);
            M.Rod(Gun,T-Y*B,T+Y*B,.022);
        }
    }
    else
    {
        M.Press(Paint,P(-A*.649,0,Rack+.257),P(A*.61,1.598,.709));
        M.Block(Gun,P(-A*.95,0,Rack+.231),P(.071,1.204,.507));
        for (double D:{-1.,1.})
        {
            P Pivot(.537,D*.754,2.067);
            P Joint(A-.303,D*.754,1.278);
            P Tip(A+.093,D*.754,.347);
            M.Bar(Paint,Pivot,Joint,.18,.208);
            M.Bar(Paint,Joint,Tip,.18,.208);
            Hydraulics(M,P(W*.304,D*.707,.813),Joint,.058);
            M.Block(Paint,P(A+.213,D*B*.946,.572),P(1.172,.148,1.071),FRotator(-11,0,0));
        }
        M.Block(Carbon,P(A+.428,0,.173),P(1.104,B*2.08,.153));
        M.Block(Paint,P(A-.081,0,.699),P(.157,B*1.904,1.102),FRotator(-12,0,0));
        for (int I=-4;I<=4;I++) M.Block(Grey,P(A+1.,I*B*.216,.169),P(.397,.153,.104),FRotator(-7,0,0));
    }
}

// Amber destination matrices face the viewer at either end of the bus.
static void Destination(FMesh& Shell,P Center,bool Coach,double Sign,double Dot)
{
    // Seven rows stored as five-bit masks for each sign glyph.
    static constexpr uint8 City[][7]={
        {4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{0,0,0,0,0,0,0},
        {14,17,16,16,16,17,14},{14,4,4,4,4,4,14},
        {31,4,4,4,4,4,4},{17,17,10,4,4,4,4}};
    static constexpr uint8 Coast[][7]={
        {14,17,17,14,17,17,14},{6,8,16,30,17,17,14},{0,0,0,0,0,0,0},
        {14,17,16,16,16,17,14},{14,17,17,17,17,17,14},
        {14,17,17,31,17,17,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4}};
    const auto* Rows=Coach?Coast:City;
    const int Count=Coach?8:7;
    const P Side=-Y*(Sign*Dot*.426),Up=Z*(Dot*.41);
    const FFinish Light(255,168,39,EMat::Unlit);
    for (int I=0;I<Count;I++) for (int J=0;J<7;J++) for (int K=0;K<5;K++)
    {
        if (!(Rows[I][J]&(16>>K))) continue;
        const P Pixel=Center+P(0,-Sign*Dot*(6.*I+K-3.*Count+1.),(3.-J)*Dot);
        Shell.Quad(Light,Pixel-Side-Up,Pixel+Side-Up,Pixel+Side+Up,Pixel-Side+Up,X*Sign);
    }
}

static void TransitCabin(FDesign& D,FMesh& M,FMesh& Screen,double Span,double Belt,double Roof)
{
    const bool Coach=D.Is(TEXT("coach"));
    const int Windows=FMath::Clamp(int(D.A*(Coach?1.361:1.91)),6,12);
    const double A=D.A,B=D.B,H=D.H,R=D.R;
    const double Spacing=(2.*A-.482)/Windows;
    const double Sill=Belt+.018,Top=Roof-.094;
    const FFinish Seat=Coach?FFinish(52,77,87,EMat::Matte):FFinish(47,74,103,EMat::Matte);
    const FFinish Handle(254,177,21),Light(194,224,247,EMat::Unlit);
    M.Press(D.Paint,P(0,0,Roof+.023),P(2.*A-.123,B*1.919,.264));
    M.Press(White,P(-A*.133,0,H-.029),P(A*.717,B*1.481,.264));
    for (int I=-3;I<=3;I++)
        M.Block(Carbon,P(-A*.133+I*.213,0,H+.111),P(.101,B*1.19,.021));
    Screen.Block(Charcoal,P(0,0,Belt+.029),P(2.*A-.192,Span*1.962,.046));
    Screen.Block(Leather,P(0,0,Roof-.126),P(2.*A-.142,Span*1.973,.061));
    for (double S:{-1.,1.})
    {
        auto Side=[&](double X0,double Y0,double Z0){return P(X0,S*Y0,Z0);};
        M.Block(Carbon,Side(0,Span,Belt+.037),P(2.*A-.128,.077,.096));
        M.Block(Carbon,Side(0,Span,Roof-.121),P(2.*A-.128,.077,.094));
        for (int I=0;I<Windows;I++)
        {
            const double T=-A+.242+Spacing*(I+.5),Lo=T-Spacing*.5,Hi=T+Spacing*.5;
            auto Pane=[&](double X0,double Z0){return Side(X0,Span*.995,Z0);};
            Screen.Quad(Glass,Pane(Lo,Sill),Pane(Hi,Sill),Pane(Hi,Top),Pane(Lo,Top),Y*S);
            M.Block(Charcoal,Pane(Lo,(Sill+Top)*.5),P(.071,.077,Top-Sill));
            M.Block(Gun,Side(T,Span+.021,Top-.212),P(Spacing,.031,.039));
            const double HandleY=Span*(Coach?.641:.398);
            const P Rail=Side(T,HandleY,Roof-.306);
            if (Coach)
            {
                Screen.Press(Leather,Side(T,Span*.779,Roof-.287),P(Spacing-.012,.463,.244),.044);
                Screen.Block(Grey,Side(T,Span*.575,Roof-.321),P(Spacing-.063,.041,.093));
                for (int J=0;J<3;J++)
                    Screen.Rod(Seat,Side(Lo+.037*J,Span-.097,Sill+.234),Side(Lo+.051*J,Span-.118,Top),.028,6);
            }
            else
            {
                Screen.Rod(Handle,Rail-X*Spacing*.504,Rail+X*Spacing*.504,.018);
                Screen.Rod(Grey,Rail,Rail+Z*.196,.014);
                if (I%3==1&&I<Windows-1)
                    Screen.Rod(Handle,Rail,Side(T,HandleY,Sill),.018);
                for (double Offset:{-.27,.27})
                {
                    const P Pin=Rail+X*(Offset*Spacing);
                    Screen.Bar(Leather,Pin,Pin-Z*.115,.023,.034);
                    Screen.Ring(Handle,Pin-Z*.178,Y,.069,.012,10,5);
                }
            }
            Screen.Block(Light,Side(T,Span*.354,Roof-.161),P(Spacing*.77,.039,.017));
        }
        M.Block(Carbon,Side(A-.153,Span,(Sill+Top)*.5),P(.246,.093,Top-Sill));
        M.Block(D.Paint,Side(-A+.123,Span,(Sill+Top)*.5),P(.269,.096,Top-Sill));
        M.Block(Coach?Carbon:D.Accent,Side(0,Span+.023,Belt-.211),P(2.*A-.219,.039,.143));
        if (Coach)
        {
            M.Block(D.Paint,Side(-A*.821,Span+.046,(Belt+Roof)*.5),P(A*.291,.089,Roof-Belt));
            for (int J=0;J<5;J++)
                M.Block(Gun,Side(-A*.82,Span+.097,Belt+.164+.19*J),P(A*.226,.022,.061));
            for (int J=-2;J<=2;J++)
            {
                M.Press(Grey,Side(J*1.101,B*.991,R+.061),P(1.049,.041,.482));
                M.Block(Gun,Side(J*1.101,B*1.013,R+.164),P(.149,.034,.056));
            }
        }
        else
        {
            for (double T:{A-1.116,-.73})
            {
                // A two-leaf set of boarding doors on the kerb side.
                if (S<0.) continue;
                for (double U:{-.51,0.,.51})
                    M.Block(Carbon,Side(T+U,Span+.068,(Belt-.881+Top)*.5),P(.041,.099,Top-Belt+.881));
                for (double U:{-.251,.251})
                {
                    M.Block(Glass,Side(T+U,Span+.089,Belt-.39),P(.462,.046,.784));
                    M.Block(Gun,Side(T+U,Span+.121,Belt-.319),P(.314,.031,.051));
                }
                M.Block(Handle,Side(T,Span+.136,Belt-.881),P(1.016,.054,.057));
            }
        }
        // Two banks of seats, with a gap at the kerb-side boarding doors.
        const double Last=Coach?-A*.67:-A+.309;
        const int Rows=int((A-1.763-Last)/.873);
        for (int I=0;I<Rows;I++)
        {
            const double T=Last+I*.873;
            if (S>0.&&!Coach&&FMath::Abs(T+.73)<.691) continue;
            for (double At:{.381,.754})
            {
                const P Base=Side(T,Span*At,Sill+.136);
                const P High=Base+P(-.097,0,Coach?.761:.601);
                Screen.Block(Charcoal,Base-Z*.106,P(.271,.281,.167));
                Screen.Block(Seat,Base+X*.134,P(.391,.373,.126));
                Screen.Bar(Seat,Base,High,.386,.106);
                Screen.Press(Coach?White:D.Paint,High,P(.149,.329,.136),.031,.441);
                if (Coach) Screen.Bar(Grey,Base+Y*(S*.196)+Z*.197,Base+P(.289,S*.196,.197),.039,.046);
                else Screen.Rod(Handle,High+P(.051,-.117,.026),High+P(.051,.117,.026),.018);
            }
        }
        const P Bracket=Side(A-.086,Span,Top-.081);
        const P Size(.108,.203,.369);
        const P Mirror=WingMirror::Station(Side(A+.061,Span+.237,D.Eye.Z+.027),D.Eye,
            Side(A-.127,Span-.081,Sill),Side(A-.127,Span-.081,Top),Size,.108)-X*.117;
        M.Rod(Carbon,Bracket,Mirror+Z*.143,.032);
        WingMirror::Fit(D,M,Mirror,Size,Charcoal);
    }
    for (double Sign:{-1.,1.})
    {
        auto ScreenPoint=[&](double U,double V){
            return P(Sign*(A-.049-.087*U),Span*(2.*V-1.),Lerp(Sill,Top,U));};
        Screen.Quad(Glass,ScreenPoint(0.,0.),ScreenPoint(0.,1.),ScreenPoint(1.,1.),ScreenPoint(1.,0.),X*Sign);
        if (Sign>0.) D.WindshieldTrim(Screen,ScreenPoint);
        for (double S:{-1.,1.})
            M.Block(D.Paint,P(Sign*(A-.069),S*(Span-.049),(Top+Sill)*.5),P(.161,.176,Top-Sill));
        M.Press(Carbon,P(Sign*(A-.026),0,Roof-.163),P(.132,Span*1.917,.291));
        Destination(M,P(Sign*(A+.052),0,Roof-.15),Coach,Sign,.032);
        M.Block(Carbon,P(Sign*(A-.019),0,Sill+.017),P(.096,Span*1.913,.074));
    }
}

void FDesign::TruckBody()
{
    const bool Transit=Is(TEXT("bus"))||Is(TEXT("coach"));
    const bool Van=Is(TEXT("van"))||Is(TEXT("icecream"))||Is(TEXT("camper"))||Is(TEXT("ambulance"));
    const bool Box=Van||Is(TEXT("armored"))||Is(TEXT("fire"))||Is(TEXT("rescue"));
    const bool Semi=Is(TEXT("truck"))||Is(TEXT("semi"))||Is(TEXT("rig"));
    const bool Racing=Is(TEXT("rig"));
    const bool Hood=Is(TEXT("semi"))||Is(TEXT("armored"))||Is(TEXT("snowplow"))||Is(TEXT("carrier"));
    const bool Flashing=Is(TEXT("fire"))||Is(TEXT("ambulance"))||Is(TEXT("rescue"));
    const bool Crew=Is(TEXT("fire"))||Is(TEXT("carrier"))||Is(TEXT("rescue"));
    FMesh& M=Add();
    FMesh& Screen=Add(Outside);
    FMesh& Stops=Add(BrakeLamp);
    double Deck=R*2.061;
    double Front=A-(Hood?A*.428:Van?.671:.206);
    double Rear=Transit?A-.996:FMath::Max(-A*.416,Front-(Crew?2.944:Racing?1.744:Van?1.405:2.134));
    double Belt=Deck+(Van?.568:Transit?.529:1.024);
    if (Is(TEXT("dump"))) Belt=H*.54;
    double Roof=H-(Is(TEXT("cement"))?.441:.21);
    double Span=B*.934;
    double Length=FMath::Max(1.,Rear+A-.144);
    double Center=-A+Length*.5;
    FFinish Panel=Livery?Accent:Paint;

    M.Press(Carbon,P(0,0,R*.976),P(2.*A-.076,B*1.126,R*.792),.082);
    M.Press(Gun,P(0,0,Deck-.099),P(2.*A-.044,B*1.17,.171),.029);
    for (double D:{-1.,1.})
    {
        M.Rod(Gun,P(W*D,-B*.866,R),P(W*D,B*.866,R),R*.257,12);
        M.Rod(Carbon,P(W*D,-B*.328,R),P(W*D,B*.328,R),R*.473,12);
    }
    double CabinRear=Transit?-A+.126:Rear;
    M.Press(Paint,P((CabinRear+A)*.5,0,(Deck+Belt)*.5),P(A-CabinRear,2.*Span,Belt-Deck+.076),.051);
    const double DriverZ=FMath::Min(Roof-(Transit?.602:.333),Belt+.753);
    Cabin(Span,Belt,DriverZ,Front-.926,Front-.062);
    if (Transit) TransitCabin(*this,M,Screen,Span,Belt,Roof);
    else
    {
        FFinish Outer=Van?Paint:Panel;
        M.Press(Outer,P((Rear+Front)*.5,0,Belt-.144),P(Front-Rear,Span*2.,.276),.032);
        CabinFrame(*this,M,Screen,Rear,Front,Span,Belt,Roof,Van?.479:Racing?.39:.157);
        if (Hood||Van)
        {
            M.Press(Paint,P((A+Front)*.5,0,Belt-.221),P(A-Front,B*(Van?1.689:1.286),.539),.083);
            M.Block(Carbon,P(A+.009,0,Belt-.199),P(.047,B*1.099,.419));
            for (int J=0;J<5;J++)
                M.Block(Grey,P(A+.036,0,Belt-.343+.071*J),P(.033,B*.986,.032));
        }
        if (Box)
        {
            double Top=Roof+.11;
            M.Press(Paint,P(Center,0,(Deck+Top)*.5),P(Length,B*1.977,Top-Deck),.081);
            M.Block(Carbon,P(-A-.017,0,(Deck+Top)*.5),P(.044,B*1.722,Top-Deck-.219));
            for (double D:{-1.,1.})
            {
                M.Block(Is(TEXT("armored"))?Grey:Panel,P(-A-.048,D*B*.437,(Deck+Top)*.5),P(.052,B*.847,Top-Deck-.293));
                M.Rod(Alloy,P(-A-.103,D*.11,Deck+.264),P(-A-.103,D*.11,Top-.236),.023);
                if (!Is(TEXT("fire")))
                    M.Press(Glass,P(-A-.077,D*B*.46,Top-.486),P(.074,B*.594,.374),.027);
                if (Flashing)
                {
                    M.Block(White,P(Center,D*B,(Deck+Top)*.5),P(Length-.184,.039,.449));
                    if (Is(TEXT("ambulance")))
                    {
                        // Original turquoise pulse mark.
                        const FFinish Teal(21,164,172);
                        const P C(Center,D*(B+.061),(Deck+Top)*.5);
                        const P Trace[]={P(-.774,0,0),P(-.329,0,0),P(-.139,0,.361),P(.051,0,-.309),
                            P(.251,0,.206),P(.373,0,0),P(.774,0,0)};
                        for (int K=0;K<6;K++) M.Bar(Teal,C+Trace[K],C+Trace[K+1],.061,.081);
                    }
                    else
                    {
                        int N=FMath::Max(2,int(Length/1.167));
                        for (int I=0;I<N;I++)
                        {
                            double T=-A+(I+.5)*Length/N;
                            M.Press(Grey,P(T,D*(B+.023),Deck+.729),P(Length/N-.132,.09,1.184));
                            for (int J=0;J<6;J++)
                                M.Block(Alloy,P(T,D*(B+.077),Deck+.276+.171*J),P(Length/N-.211,.027,.031));
                        }
                    }
                }
                if (Is(TEXT("camper"))||Is(TEXT("icecream")))
                {
                    M.Press(Glass,P(Center,D*B,Top-.578),P(Length*.713,.093,.644),.043);
                    M.Bar(White,P(Center-Length*.386,D*(B+.197),Top-.144),P(Center+Length*.39,D*(B+.197),Top-.144),.642,.072);
                    M.Block(Accent,P(Center,D*(B+.043),Top-1.137),P(Length*.871,.064,.207));
                }
                if (Is(TEXT("armored")))
                {
                    for (int I=0;I<5;I++)
                    {
                        P T(-A+(I+.5)*Length/5.,D*B,Top-.674);
                        M.Block(Carbon,T,P(.391,.097,.159));
                        M.Block(Glass,T+Y*D*.063,P(.306,.057,.074));
                        M.Block(Gun,T-Z*.649,P(Length/5.-.064,.081,.729));
                    }
                }
            }
            if (Is(TEXT("fire")))
            {
                for (double D:{-1.,1.})
                {
                    M.Rod(Alloy,P(-A+.071,D*.344,H+.091),P(A-.531,D*.344,H+.091),.042);
                    M.Rod(Gun,P(-A+.071,D*.344,H+.024),P(A-.531,D*.344,H+.024),.043);
                }
                for (int J=0;J<17;J++)
                {
                    double T=Lerp(-A+.142,A-.629,J/16.);
                    M.Rod(Alloy,P(T,-.344,H+.089),P(T,.344,H+.089),.026);
                }
            }
            if (Is(TEXT("icecream")))
            {
                M.Tube(Amber,P(Center,0,Top),P(Center,0,Top+.617),.087,.293,12);
                M.Sphere(White,P(Center,0,Top+.684),P(.331,.328,.33),14);
                M.Sphere(Red,P(Center+.088,0,Top+.968),P(.178,.181,.193),14);
            }
        }
    }
    for (double D:{-1.,1.})
    {
        for (double Axle:{-W,W})
        {
            double Clearance=R+.064;
            if (Tandem() && Axle<0)
            {
                M.Press(Trim,P(Axle,D*B*.784,Deck+.047),P(4.426*R,.447*B,.131));
                M.Block(Black,P(Axle-R*2.203,D*B*.803,R*.986),P(.083,B*.374,R*1.453));
                continue;
            }
            auto Arch=[&](double U,double V)
            {
                double Theta=.042+U*(Half-.084);
                return P(Axle+FMath::Cos(Theta)*Clearance,D*B*(.569+.449*V),R+FMath::Sin(Theta)*Clearance);
            };
            M.Surface(Gun,18,2,Arch,[](double,double){return Z;});
            M.Surface(Paint,18,1,[&](double U,double V){return Arch(U,1.)-Z*.077*V;},[&](double,double){return Y*D;});
            M.Block(Black,P(Axle-R-.092,D*B*.823,R*.884),P(.063,B*.37,R*1.122));
        }
        if (Semi)
        {
            M.Rod(Alloy,P(-.694,D*B*.729,R+.071),P(.331,D*B*.729,R+.071),R*.571,16);
            for (double T:{-.578,.202}) M.Rod(Gun,P(T,D*B*.729,R+.071),P(T+.061,D*B*.729,R+.071),R*.59,16);
            if (!Racing)
            {
                P Base(Rear-.129,D*B*.83,Deck-.216);
                P End(Rear-.129,D*B*.83,H+.147);
                M.Rod(Alloy,Base,End,.077,14);
                M.Rod(Grey,Base,End-Z*.918,.119,14);
                M.Rod(Black,End,End+Z*.01,.064,12);
            }
        }
        if (Transit||Box)
        {
            double Extra=Tandem()?R*1.12:0.;
            M.Press(Panel,P(Extra*.5,D*B*.823,R+.059),P(W*2.-2.*R-.311-Extra,.342,R*.996),.067);
            M.Block(Trim,P(Extra*.5,D*(B*.823+.181),R+.158),P(W*2.-2.*R-.379-Extra,.022,.072));
        }
        M.Press(Carbon,P(A-.301,D*B*.811,R+.218),P(.543,.344,.343));
        M.Block(Ice,P(A-.017,D*B*.796,R+.263),P(.084,.288,.124));
        M.Block(Orange,P(A-.017,D*B*.796,R+.108),P(.084,.293,.071));
        M.Block(Gun,P(-A+.066,D*B*.716,R+.278),P(.202,.316,.312));
        M.Block(Scarlet,P(-A-.026,D*B*.716,R+.324),P(.049,.216,.084));
        Stops.Block(RedHot,P(-A-.054,D*B*.716,R+.324),P(.016,.243,.087));
        if (Box||Transit)
        {
            const P Stop(-A-.086,D*Span*.784,Roof-.066);
            M.Press(Charcoal,Stop+X*.046,P(.186,.237,.103),.02);
            M.Press(Scarlet,Stop-X*.047,P(.019,.196,.076),.01);
            Stops.Block(RedHot,Stop-X*.058,P(.01,.204,.081));
        }
        M.Block(Orange,P(-A-.026,D*B*.716,R+.221),P(.049,.216,.061));
        if (!Transit)
        {
            M.Block(Gun,P(A+.039,D*B*.772,Deck+.039),P(.052,B*.322,.164));
            M.Block(Ice,P(A+.076,D*B*.771,Deck+.062),P(.032,B*.219,.068));
            M.Block(Orange,P(A+.062,D*B*.896,Deck+.032),P(.034,B*.061,.086));
            P Hinge(Rear+.097,D*(Span+.012),Deck+.214);
            M.Bar(Gun,Hinge,Hinge+Z*(Belt-Deck-.244),.016,.016);
            if (Crew)
            {
                P Split=Lerp(Rear,Front,.434)*X+Y*D*(Span+.014)+Z*(Deck+.083);
                M.Rod(Carbon,Split,Split+Z*(Roof-Deck-.069),.019);
                M.Block(Carbon,Split+P(.281,0,Belt-Deck-.221),P(.231,.046,.045));
            }
            if (Flashing || Racing || Livery)
            {
                FFinish Band=Flashing?White:Accent;
                M.Block(Band,P((Rear+A)*.5,D*(Span+.013),Belt-.331),P(A-Rear-.097,.041,.101));
                M.Block(Band,P(A+.038,D*B*.766,Belt-.331),P(.051,B*.267,.101));
            }
            for (int J=0;J<2;J++)
            {
                double T=Rear+.231+.224*J;
                M.Block(Orange,P(T,D*(Span+.021),Deck+.089),P(.111,.037,.046));
            }
        }
        if (Flashing)
        {
            auto& Signals=Add(D>0?BeaconBlue:BeaconRed);
            FFinish Color=D>0?Plasma:RedHot;
            Signals.Block(Color,P(Front-.482,D*.504,H+.013),P(.291,.621,.166));
            Signals.Block(Color,P(-A+.029,D*B*.792,H-.19),P(.219,.296,.146));
        }
    }
    M.Press(Racing?Paint:Grey,P(A-.014,0,R-.011),P(.229,B*1.934,.234));
    M.Press(Gun,P(-A+.018,0,R-.034),P(.203,B*1.927,.171));
    // Tie in the rear protection beam, tail lights and underbody trim.
    const double TailReach=FMath::Max(.157,A-W-R*(Tandem()?2.278:1.294));
    M.Press(Transit?Paint:Panel,P(-A+.108,0,(Deck+R)*.5),P(.179,B*1.885,Deck-R+.086),.029);
    for (double S:{-1.,1.})
    {
        M.Block(Carbon,P(-A+.192,S*.537*B,R+.049),P(.371,.137,.196));
        M.Block(White,P(-A-.087,S*.542*B,R-.028),P(.025,.446,.048));
        M.Block(Red,P(-A-.091,S*.821*B,R-.028),P(.024,.191,.048));
        if (Transit||Box)
        {
            const P Skirt(-A+.054+TailReach*.5,S*B*.819,(Deck+R)*.5-.011);
            M.Press(Panel,Skirt,P(TailReach,.297,Deck-R+.158),.054);
            M.Block(Trim,Skirt+P(0,S*.156,.043),P(TailReach*.957,.024,.066));
            M.Block(Orange,Skirt+P(-TailReach*.359,S*.177,.039),P(.117,.031,.049));
        }
        if (!Transit)
        {
            const double Reach=FMath::Max(.154,A-W-R*1.128);
            M.Press(Paint,P(A-.081-Reach*.5,S*B*.777,(Deck+R)*.5),P(Reach,.338,Deck-R+.121),.034);
        }
    }
    const P Tag(-A-.026,0,R+.177);
    M.Press(Charcoal,Tag+X*.012,P(.097,.447,.199),.021);
    Registration::Fit(*this,M,Tag-X*.046,1.039);
    M.Press(Rubber,P(A+.017,0,Deck-.024),P(.117,B*1.272,Van?.339:.517));
    for (int J=0;J<5;J++)
        M.Block(Racing?White:Grey,P(A+.091,0,Deck+(J-2)*(Van?.056:.083)),P(.039,B*1.152,.023));
    if (!Hood&&!Van&&!Transit)
    {
        M.Press(Racing?White:Carbon,P(A+.013,0,Belt-.41),P(.089,B*1.359,.396));
        for (int J=-1;J<=1;J++)
            M.Block(Racing?Carbon:Gun,P(A+.069,0,Belt-.41+.097*J),P(.034,B*1.281,.05));
        for (double D:{-1.,1.})
            M.Bar(Bright,P(A+.101,0,Belt-.457),P(A+.101,D*.131,Belt-.357),.024,.023);
    }
    if (Semi)
    {
        M.Rod(Gun,P(-W,0,Deck),P(-W,0,Deck+.157),.513,16);
        M.Rod(Black,P(-W,0,Deck+.146),P(-W,0,Deck+.192),.327,16);
        M.Press(Carbon,P(Rear-.262,0,Deck+.289),P(.389,1.489,.776));
        if (M.Entry||Racing)
        {
            for (double S:{-1.,1.})
                HistoricGrid::Number(M,P(Front-.739,S*(Span+.057),Belt-.498),Y*S,Z,.279,32,Carbon);
        }
        if (Racing)
        {
            M.Block(Accent,P(-A+.361,0,Deck+.691),P(.458,B*1.863,.083),FRotator(-9,0,0));
            for (double D:{-1.,1.}) M.Bar(Carbon,P(-W,D*.641,Deck-.074),P(-A+.251,D*.671,Deck+.691),.061,.139);
            for (int I=-1;I<=1;I++) M.Block(Trim,P(Front+.174,.171*I,Belt-.249),P(.068,.083,.393),FRotator(0,0,18));
        }
    }
    else if (Is(TEXT("dump"))||Is(TEXT("snowplow"))||Is(TEXT("carrier"))||Is(TEXT("sanitation")))
    {
        double SideHeight=Is(TEXT("dump"))?1.529:1.021;
        M.Block(Gun,P(Center,0,Deck+.133),P(Length,B*1.886,.162));
        for (double D:{-1.,1.})
        {
            M.Press(Paint,P(Center,D*B*.903,Deck+SideHeight*.5+.131),P(Length,.163,SideHeight),.056);
            M.Block(Trim,P(Center,D*B*.903,Deck+SideHeight+.163),P(Length,.218,.063));
            for (int J=0;J<6;J++)
            {
                double T=Lerp(-A+.132,Rear-.303,J/5.);
                M.Block(Panel,P(T,D*B*.981,Deck+SideHeight*.5+.094),P(.131,.108,SideHeight+.111),FRotator(4,0,0));
            }
        }
        for (double Side:{-1.,1.})
            M.Block(Panel,P(Center+Side*(Length*.5-.073),0,Deck+SideHeight*.5+.115),P(.163,B*1.79,SideHeight));
        if (Is(TEXT("carrier")))
        {
            M.Press(Carbon,P(Center,0,Deck+1.529),P(Length-.033,B*1.881,1.262),.164);
            for (int J=0;J<6;J++)
            {
                double T=Lerp(-A+.166,Rear-.309,J/5.);
                M.Block(Gun,P(T,0,Deck+2.178),P(.047,B*1.697,.036));
            }
        }
        if (Is(TEXT("sanitation")))
        {
            M.Press(Panel,P(Center,0,Deck+1.337),P(Length-.117,B*1.837,1.916),.289);
            M.Press(Carbon,P(-A-.103,0,Deck+1.079),P(.293,B*1.648,1.331));
            M.Block(Amber,P(-A-.197,0,Deck+.438),P(.621,B*1.786,.187));
        }
        if (Is(TEXT("snowplow")))
        {
            Hazard(*this,P(Rear+.267,0,H-.061));
            for (double D:{-1.,1.})
            {
                P Tip(A+.512,D*.651,.421);
                Hydraulics(M,P(A-.221,D*.619,.812),Tip);
                M.Block(Paint,Tip+Y*D*.184,P(.196,1.822,.893),FRotator(-9,D*21,0));
                M.Block(Gun,Tip+Y*D*.184-Z*.314,P(.266,1.841,.143),FRotator(-9,D*21,0));
            }
        }
    }
    else if (Is(TEXT("cement")))
    {
        FMesh& Mixer=Add(Drum,P(Center,0,Deck+1.356));
        Mixer.Loft(Paint,{{-Length*.459,0,.484,.484},{-Length*.107,0,1.112,1.112},{Length*.282,0,1.079,1.079},{Length*.438,0,.638,.638}},1.,24);
        for (double D:{-1.,1.})
        {
            Mixer.Ring(White,P(Length*D*.168,0,0),X,D>0?1.096:1.008,.071,24,6);
            for (int I=0;I<5;I++)
            {
                P T=FQuat(X,Tau*I/5.).RotateVector(Y*1.108);
                Mixer.Bar(Accent,P(-.123,0,0)+T,P(.641,0,0)+T,.119,.12);
            }
        }
        M.Bar(Gun,P(-A+.321,0,Deck+1.686),P(-A-.482,0,Deck+.178),.412,.117);
    }
    else if (Is(TEXT("tanker")))
    {
        P Tail(-A+.537,0,Deck+1.126),Nose(Rear-.638,0,Deck+1.126);
        M.Rod(Alloy,Tail,Nose,1.074,24);
        M.Sphere(Alloy,Tail,P(.469,1.073,1.073),18);
        M.Sphere(Alloy,Nose,P(.471,1.073,1.073),18);
        for (double V:{.049,.30,.70,.934}) M.Ring(Paint,FMath::Lerp(Tail,Nose,V),X,1.077,.058,24,6);
        M.Rod(Gun,P(Center,0,Deck+2.078),P(Center,0,Deck+2.318),.321,14);
    }
    else if (Is(TEXT("tow"))||Is(TEXT("flatbed")))
    {
        M.Press(Grey,P(Center,0,Deck+.131),P(Length,B*1.911,.193));
        for (double D:{-1.,1.})
        {
            M.Block(Paint,P(Center,D*B*.911,Deck+.263),P(Length,.116,.166));
            for (int J=0;J<5;J++)
                M.Block(Orange,P(Lerp(-A+.316,Rear-.477,J*.25),D*B*.968,Deck+.249),P(.116,.041,.063));
        }
        if (Is(TEXT("tow")))
        {
            P End(-A+.448,0,H-.21);
            M.Bar(Paint,P(Rear-.789,0,Deck+.265),End,.351,.311);
            M.Rod(Gun,End,End-Z*1.061,.021);
            M.Ring(Grey,End-Z*1.171,Y,.137,.029,16,6);
            Hydraulics(M,P(-A+.648,0,Deck+.174),End,.087);
            Hazard(*this,P(Rear+.324,0,H-.058));
        }
    }
    GlazedCabin(Span,Belt,Transit?Front-1.671:Rear);
    if (Transit)
        M.Block(Paint,P(A-.168,0,(Deck+R)*.5),P(.212,B*1.879,Deck-R+.113));
    if (!Transit)
    {
        for (double S:{-1.,1.})
        {
            const P Post(Front-.089,S*Span*.863,Belt+.061);
            const P Grab(Front-(Van?.348:.181),Post.Y,FMath::Min(DriverZ+.06,Roof-.159));
            Screen.Rod(Carbon,Post,Grab,.018);
            Screen.Bar(Grey,Grab,Grab+Y*(S*.093),.026,.029);
            if (Crew)
            {
                const P Back(Rear+.351,S*Span*.491,Belt+.279);
                Screen.Press(Leather,Back,P(.193,.531,.677),.041);
                Screen.Press(Charcoal,Back+Z*.376,P(.143,.394,.251),.032);
                Screen.Bar(Amber,Back+P(.107,-.137,.293),Back+P(.107,.166,-.218),.048,.021);
            }
            if (!Van)
            {
                const P Step(Front-.633,S*(Span+.053),Deck-.179);
                M.Press(Grey,Step,P(.691,.276,.087),.018);
                M.Press(Carbon,Step+Z*.043,P(.599,.183,.019),.011);
                for (int J=-3;J<=3;J++)
                    M.Block(Alloy,Step+P(.079*J,0,.059),P(.021,.181,.013));
            }
        }
    }
}
}
