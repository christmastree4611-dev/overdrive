#include "VehicleDesign.h"

namespace OD::Coachwork {
// V-bottom, round-bilge and twin hulls share a common deck coordinate system.
// T runs aft to bow, V runs keel to gunwale and the water surface is z=0.
struct FHull
{
    double A,B,Freeboard,Draft,Taper,Flare;
    double Edge(double T) const
    {
        return B*(.902+.099*FMath::Sin(T*Half)-.871*FMath::Pow(T,Taper));
    }
    double Height(double T) const {return Freeboard*(.963+.062*T+Flare*FMath::Pow(T,4.));}
    double Bottom(double T) const {return -Draft+FMath::Pow(T,4.)*(Draft+Height(1.)*.96);}
    P Deck(double T,double Side) const
    {
        return P(Lerp(-A,A,T),Edge(T)*Side,Height(T)+.039*(1.-Side*Side));
    }
    P Skin(double T,double V,double D) const
    {
        double Width=Edge(T)*D;
        const double Span=V<.389?.91*FMath::Sin(V*(1.571/.389)):.91+.09*(V-.389)/.611;
        return P(Lerp(-A,A,T),Width*Span,Lerp(Bottom(T),Height(T),V));
    }
    void Shell(FMesh& M,FFinish Paint,FFinish Stripe,FFinish Upper) const
    {
        for (double D:{-1.,1.})
        {
            auto Normal=[D](double,double){return Y*D-Z*.277;};
            M.Surface(Carbon,26,5,[&](double T,double V){return Skin(T,.335*V,D);},Normal);
            M.Surface(Paint,26,6,[&](double T,double V){return Skin(T,.335+.665*V,D);},Normal);
            M.Surface(Stripe,26,3,[&](double T,double V){return Skin(T,.475+.149*V+.269*T,D)+Y*(D*.008);},Normal);
            M.Surface(Rubber,26,1,[&](double T,double V){return Skin(T,.931+.069*V,D)+Y*(D*.01);},Normal);
            M.Surface(Upper,26,6,[&](double T,double V){return Deck(T,V*D);},[](double,double){return Z;});
            M.Surface(Paint,1,8,[&](double T,double V){return Skin(0.,V,D)*P(1,T,1);},[](double,double){return -X;});
        }
        P Bow=Deck(1.,0.);
        M.Rod(Grey,Bow-Z*.074,Bow+Z*.047,.043);
    }
    void Railing(FMesh& M,double T0,double T1,double Rise,int Segments) const
    {
        for (double D:{-1.,1.})
        {
            for (int I=0;I<=Segments;I++)
            {
                double T=Lerp(T0,T1,double(I)/Segments);
                P Foot=Deck(T,D*.931),Top=Foot+Z*Rise;
                M.Rod(Grey,Foot,Top,.016,6);
                if (I>0)
                {
                    P Prev=Deck(Lerp(T0,T1,(I-1.)/Segments),D*.931)+Z*Rise;
                    M.Rod(Bright,Prev,Top,.021,7);
                    M.Rod(Alloy,Prev-Z*(Rise*.57),Top-Z*(Rise*.57),.011,5);
                }
            }
        }
    }
};

// Deck hardware doubles as scale reference on larger craft.
static void DeckFittings(FDesign& D,FMesh& M,const FHull& Hull,bool Sailing,bool Yacht,bool Tug)
{
    const double A=Hull.A,B=Hull.B;
    const FFinish Cork(142,88,48,EMat::Matte);
    const FFinish Lines(233,222,191,EMat::Matte);
    const FFinish Wake(52,252,187,EMat::Lamp);
    const double Start=.031,Finish=Yacht?.43:.379;
    if (!Tug) Hull.Railing(M,Start,Finish,Sailing?.529:Yacht?.468:.356,6);
    for (double S:{-1.,1.})
    {
        // Keel wear line and metal rub strip track both rocker and bow flare.
        for (int I=0;I<18;I++)
        {
            const double T0=I/18.,T1=(I+1)/18.;
            M.Rod(Yacht||Sailing?Alloy:Gun,Hull.Skin(T0,.966,S),Hull.Skin(T1,.966,S),.026,7);
            M.Rod(Tug?White:Carbon,Hull.Skin(T0,.431+.096*T0,S),
                Hull.Skin(T1,.431+.096*T1,S),.017,6);
        }
        // Fairleads and stern navigation lamps.
        const P Lamp=Hull.Deck(.063,S*.853)+Z*.067;
        M.Press(Gun,Lamp,P(.213,.113,.157),.041);
        M.Press(S>0.?Wake:Scarlet,Lamp+Y*(S*.042)+Z*.021,P(.137,.077,.087),.031);
        const P Bow=Hull.Deck(.914,S*.591);
        M.Rod(Alloy,Bow,Bow+Z*.124,.063);
        M.Rod(Gun,Bow+Z*.137-X*.139,Bow+Z*.137+X*.137,.039);
        const P Bollard=Hull.Deck(.139,S*.679);
        M.Rod(Gun,Bollard,Bollard+Z*.148,.096,12);
        M.Rod(Alloy,Bollard+Z*.124,Bollard+Z*.167,.141,12);
        for (int K=0;K<3;K++)
            M.Ring(Lines,Bollard+Z*(.021+.036*K),Z,.116,.019,14,5);
        const P Tie=Hull.Deck(.212,S*.849)+Z*.057;
        M.Rod(Lines,Bollard+Z*.097,Tie,.017);
        M.Rod(Grey,Tie-Z*.081,Tie+Z*.067,.021);
        if (S>0.&&!Tug)
        {
            // Swim ladder stowed at the transom.
            const P Top(-A-(Yacht?.733:.176),S*B*.481,Yacht?.797:Hull.Freeboard*.804);
            for (double Out:{-1.,1.})
            {
                const P Stile=Top+Y*(Out*.17);
                M.Rod(Alloy,Stile+X*.248,Stile,.021);
                M.Rod(Alloy,Stile,Stile-Z*.667,.021);
                M.Rod(Alloy,Stile-Z*.615,Stile+X*.187-Z*.615,.023);
            }
            for (int K=0;K<4;K++)
                M.Rod(Grey,Top-Z*(K*.157+.069)-Y*.168,Top-Z*(K*.157+.069)+Y*.168,.021);
        }
        if (Yacht||Sailing)
        {
            for (int I=0;I<5;I++)
            {
                const double T=.074+.16*I;
                const P Post=Hull.Deck(T,S*.883);
                M.Rod(Grey,Post,Post+Z*.16,.013,6);
                M.Rod(Ice,Post+Z*.137,Post+Z*.167,.026,7);
            }
        }
    }
    if (Tug)
    {
        const P Stem(-A-.084,0,Hull.Freeboard*.479);
        for (int I=-3;I<=3;I++)
        {
            const P Wheel=Stem+Y*(I*.462);
            M.Ring(Rubber,Wheel,X,.186,.079,16,6);
            M.Bar(Gun,Wheel+Z*.173,Wheel+X*.121+Z*.534,.061,.044);
        }
    }
    else if (Yacht||Sailing)
    {
        // Aft decking planks are slightly crowned with the underlying deck.
        for (int I=-8;I<=8;I++)
        {
            const double At=I*.106;
            M.Rod(Cork,Hull.Deck(.014,At)+Z*.003,Hull.Deck(.243,At)+Z*.003,.008,5);
        }
    }
    const P Locker=Hull.Deck(.864,0.);
    M.Press(Yacht||Sailing?White:Gun,Locker+Z*.046,P(.437,.403,.107),.041,.476);
    M.Rod(Grey,Locker+Z*.076,Locker+Z*.174,.126,12);
    M.Rod(Alloy,Locker+Z*.167,Locker+Z*.202,.157,14);
    M.Rod(Carbon,Locker+Z*.173,Hull.Deck(.983,0.)+Z*.057,.027);
}

// A stepped, spoon-shaped racing sponson. Strakes, livery bands and spray
// rails follow the exact same displaced section as the hull shell.
static void RaceFloat(FDesign& D,FMesh& M,double Center,double HalfWidth,bool Hydro)
{
    const double A=D.A,Sign=Center>0.?1.:-1.;
    const FFinish Ink=D.Livery?D.Accent:Hydro?Carbon:White;
    const double Bow=Hydro?.63:.73;
    auto Point=[&](double T,double V){
        const double Wave=FMath::Sin(T*Half);
        const double Tip=Ease((T-Bow)/(1.-Bow));
        const double Beam=(.827+.168*Wave)*(1.-.956*Tip);
        const double Deck=(.331+.019*Wave)*(1.-.818*Tip);
        const double Bottom=(.364+.053*Wave)*(1.-.92*Tip);
        const double Theta=Tau*V;
        const double Up=FMath::Cos(Theta);
        const double Keel=Up<0.?Bottom:Deck;
        return P(Lerp(-A+.029,A,T),Center+HalfWidth*Beam*Super(FMath::Sin(Theta),.626),
            .071+.072*T+.177*Tip+Keel*Super(Up,.723));
    };
    auto Normal=[](double,double V){return P(0.,FMath::Sin(V*Tau),FMath::Cos(V*Tau));};
    M.Surface(D.Paint,30,24,Point,Normal,true);
    const P Hub(-A+.029,Center,.071);
    for (int J=0;J<24;J++)
    {
        M.Tri(Carbon,Hub,Point(0.,J/24.),Point(0.,(J+1)/24.),-X);
        M.Tri(D.Paint,P(A,Center,.32),Point(1.,J/24.),Point(1.,(J+1)/24.),X);
    }
    auto Strip=[&](FFinish Finish,double Span0,double Span1,double T0,double T1,double V0,double V1,double Offset){
        M.Surface(Finish,28,2,[&](double U,double V){
            const double T=Lerp(T0,T1,U);
            const double Phase=Sign*(Lerp(V0,V1,U)+Lerp(Span0,Span1,U)*(V-.5));
            return Point(T,Phase)+Normal(T,Phase)*Offset;
        },[&](double U,double){return Normal(0.,Sign*Lerp(V0,V1,U));});
    };
    Strip(Carbon,.169,.081,0.,.959,.383,.337,.012);
    Strip(Ink,.106,.011,.022,.944,.219,.108,.014);
    Strip(Hydro?White:Carbon,.011,.007,.022,.887,.278,.138,.019);
    Strip(Carbon,.116,.061,.286,.849,0.,0.,.014);
    Strip(Ink,.051,.007,.308,.911,0.,0.,.026);
    Strip(Ice,.018,.006,.614,.893,.097,.051,.021);
    for (int J=0;J<7;J++)
    {
        const double T=.237+J*.031;
        M.Bar(Gun,Point(T,Sign*.059)+Z*.014,Point(T+.011,Sign*.134)+Normal(T,Sign*.134)*.021,.044,.024);
    }
    const P Socket=Point(.853,0.)+Z*.023;
    M.Press(Carbon,Socket,P(.257,.137,.091),.032,.579);
    M.Press(Sign>0.?FFinish(36,241,161,EMat::Lamp):Scarlet,Socket+P(.014,Sign*.049,.019),P(.161,.069,.051),.024,.667);
    const P Root(-A*.777,Center,.511);
    for (double S:{-1.,1.})
    {
        const P Base=Root+Y*(S*.023);
        M.Foil(Ink,Base-X*.247,Base+X*.463,Base+P(.331,0,.146),Base+P(-.289,0,.119),.013,Y);
        HistoricGrid::Number(M,Base+P(.029,S*.013,.269),Y*S,Z,.141,Hydro?7:32,Black);
    }
    M.Bar(Carbon,P(-A*.912,Center,D.H*.823),P(-A*.743,Center,D.H*.792),.082,.046);
    const P Head(-A*.585,Center,.416);
    M.Foil(Ink,Head-X*.712,Head,Head+P(.463,-Sign*.478,.016),Head+P(-.763,-Sign*.439,.009),.039);
    M.Bar(Gun,P(-A*.426,Sign*.146,.517),P(-A*.637,Center,.384),.104,.061);
}

static void Screw(FDesign& D,P Hub,double Radius,int N=5,EChannel Channel=Prop)
{
    FMesh& Fan=D.Add(Channel,Hub);
    Fan.Rod(Grey,-X*Radius*.219,X*Radius*.233,Radius*.216,12);
    for (int J=0;J<N;J++)
    {
        FQuat Q(X,Tau*J/N);
        auto Blade=[&](double T,double V)
        {
            double Span=Lerp(.132,1.,T);
            return Radius*Q.RotateVector(P(V*.18,T*.089+V*(.156+.184*FMath::Sin(T*Half)),Span));
        };
        Fan.Foil(Alloy,Blade(0,0),Blade(0,1),Blade(1,1),Blade(1,0),Radius*.056,X);
    }
}
static void Lifebuoy(FMesh& M,P At)
{
    M.Ring(Amber,At,X,.214,.059,24,7);
    for (int I=0;I<4;I++)
    {
        P Axis=FQuat(X,I*Tau/4.).RotateVector(Y);
        P Center=At+Axis*.213,Halfway=(Axis^X)*.047;
        M.Rod(White,Center-Halfway,Center+Halfway,.063,10);
    }
}
static void Outboard(FDesign& D,P Origin,double Scale)
{
    FMesh& M=D.Parts[0]->Mesh;
    M.Press(Carbon,Origin+Z*(.178*Scale),P(.449,.408,.663)*Scale);
    M.Press(D.Trim,Origin+Z*(.481*Scale),P(.547,.423,.194)*Scale);
    M.Block(D.Paint,Origin+P(-.243,0,.341)*Scale,P(.049,.349,.116)*Scale);
    M.Rod(Grey,Origin-Z*(.133*Scale),Origin-Z*(.66*Scale),.087*Scale);
    M.Rod(Gun,Origin-Z*(.592*Scale),Origin-P(.221,0,.592)*Scale,.119*Scale);
    Screw(D,Origin-P(.263,0,.592)*Scale,.172*Scale,4);
}
static void Wheelhouse(FDesign& D,P Base,double Length,double Width,double Height,bool Flybridge=false)
{
    FMesh& M=D.Parts[0]->Mesh;
    FMesh& S=D.Add(Outside);
    double End=Base.X+Length*.5,Rear=End-Length;
    double Floor=Base.Z,Top=Base.Z+Height,Sill=Base.Z+Height*.438;
    auto Corner=[&](double U,double V,double Sign)
    {
        return P(Lerp(Rear+.059*V,End-Height*(Flybridge?.437:.186)*V,U),Base.Y+Width*.5*Sign*(1.-.114*V),Lerp(Sill,Top,V));
    };
    M.Press(D.Paint,Base+Z*(Height*.213),P(Length,Width,.436*Height));
    for (double Sign:{-1.,1.})
    {
        S.Quad(Glass,Corner(0,0,Sign),Corner(1,0,Sign),Corner(1,1,Sign),Corner(0,1,Sign),Y*Sign);
        for (double U:{0.,.456,1.}) M.Rod(Carbon,Corner(U,0,Sign),Corner(U,1,Sign),.041);
        M.Rod(Gun,Corner(0,0,Sign),Corner(1,0,Sign),.038);
        M.Rod(Carbon,Corner(0,1,Sign),Corner(1,1,Sign),.041);
    }
    for (double U:{0.,1.})
    {
        S.Quad(Glass,Corner(U,0,-1.),Corner(U,0,1.),Corner(U,1,1.),Corner(U,1,-1.),X*(2.*U-1.));
        M.Rod(Carbon,Corner(U,0,0),Corner(U,1,0),.024);
    }
    double RoofX=Base.X-(Flybridge?.213:.086)*Height;
    M.Press(White,P(RoofX,Base.Y,Top+.033),P(Length-(Flybridge?.301:.054)*Height,Width*1.059,.131));
    if (Flybridge)
    {
        M.Rod(Grey,P(RoofX,Base.Y,Top+.101),P(RoofX,Base.Y,Top+.429),.068,10);
        D.Add(Radar,P(RoofX,Base.Y,Top+.467)).Block(Carbon,O,P(.194,Width*.609,.124));
        M.Rod(Gun,P(Rear+.206,.354,Top+.044),P(Rear-.153,.354,Top+1.31),.012);
    }
    D.WindshieldTrim(S,[&](double U,double V){return Corner(1.,U,2.*V-1.);});
    // Seat, helm and instrument recesses are positioned inside the sloped panes.
    const double Helm=End-(Flybridge?1.226:1.089);
    D.Cabin(.48*Width,Sill,Top-.271,Helm,End-.207);
    D.GlazedCabin(.48*Width,Sill,Rear);
    const FFinish Deck(141,96,58,EMat::Matte);
    const FFinish SeaLight(49,245,175,EMat::Lamp);
    const double Span=.5*Width;
    for (double Sign:{-1.,1.})
    {
        const P Hinge=Corner(.161,0.,Sign)+Y*(Sign*.021);
        M.Rod(Grey,Hinge-Z*.394,Hinge-Z*.036,.019);
        const P Bow=Corner(1.,0.,Sign);
        M.Rod(Carbon,Bow-Z*.106,Corner(0.,0.,Sign)-Z*.107,.033);
        M.Rod(Alloy,Corner(.056,.839,Sign)+Y*(Sign*.052),
            Corner(.843,.839,Sign)+Y*(Sign*.052),.018);
        M.Rod(Grey,Corner(.056,.839,Sign),Corner(.056,.839,Sign)+Y*(Sign*.067),.022);
        M.Rod(Grey,Corner(.843,.839,Sign),Corner(.843,.839,Sign)+Y*(Sign*.067),.022);
        const P Lamp=Corner(.865,1.,Sign)+Y*(Sign*.054)+Z*.064;
        M.Press(Gun,Lamp,P(.284,.158,.122),.037,.586);
        M.Press(Sign>0.?SeaLight:Scarlet,Lamp+P(.041,.071*Sign,.001),P(.166,.061,.083),.021,.466);
        M.Press(Gun,Bow-Z*.079,P(.174,.247,.147),.031,.439);
        M.Press(Ice,Bow+P(.083,0,-.079),P(.047,.216,.089),.021);
        if (Length>3.744)
        {
            const P Bench(Rear+.394,Sign*.636*Span,Sill+.153);
            S.Press(Leather,Bench,P(.521,.436*Span,.323),.049);
            S.Press(White,Bench+P(-.189,0,.284),P(.143,.414*Span,.393),.037);
            S.Bar(Deck,Bench+P(.173,-.196*Span,.219),Bench+P(.173,.196*Span,.219),.191,.034);
        }
        const P Lever(Helm+.509,Sign*.697*Span,Sill+.166);
        S.Bar(Carbon,Lever,Lever+Z*.093-X*.047,.027,.039);
        S.Sphere(Red,Lever+Z*.093-X*.047,P(.028,.047,.021),10);
    }
    // Aft rail, weather seal and stainless companionway steps.
    M.Press(Carbon,P(Rear-.019,0,Floor+.443*(Sill-Floor)),P(.054,.677,.817*(Sill-Floor)),.021);
    M.Press(White,P(Rear-.046,0,Floor+.453*(Sill-Floor)),P(.031,.594,.769*(Sill-Floor)),.019);
    M.Block(Gun,P(Rear-.073,-.178,Sill-.239),P(.057,.121,.041));
    for (double Sign:{-1.,1.})
        M.Rod(Alloy,P(Rear-.116,Sign*.276,Floor),P(Rear-.116,Sign*.276,Sill-.037),.018);
    for (int K=0;K<3;K++)
        M.Rod(Alloy,P(Rear-.116,-.276,Floor+(Sill-Floor)*(.119+K*.266)),
            P(Rear-.116,.276,Floor+(Sill-Floor)*(.119+K*.266)),.021);
}

static void WindRig(FDesign& D,P Foot,double Height,double Boom,double JibLength)
{
    FMesh& M=D.Parts[0]->Mesh;
    P Peak=Foot+Z*Height;
    M.Rod(Alloy,Foot,Peak,.052,10);
    M.Sphere(Scarlet,Peak,P(.066,.066,.094),8);
    for (double Sign:{-1.,1.})
        M.Rod(Grey,Foot+P(-.517,D.B*Sign*.889,0),Peak,.011,5);
    M.Rod(Grey,Foot+X*JibLength,Peak-Z*.261,.013,5);
    for (bool Front:{false,true})
    {
        FMesh& Cloth=D.Add(Front?Jib:Sailcloth,Foot);
        double Span=Front?JibLength:Boom;
        auto Surface=[&](double U,double V)
        {
            double Leech=Front?Span*(1.-V)*(.33+.66*U):-Span*U*(1.-V*.941);
            // Keep the boom and the jib clew above the helm through a tack.
            double Rise=Lerp(Front?1.341:1.486,Height-(Front?.384:.063),V);
            double Belly=(Front?.453:.669)*FMath::Sin(U*Half)*FMath::Sin((.197+.801*V)*Half);
            return P(Leech,Belly,Rise);
        };
        for (int I=0;I<7;I++)
        {
            FFinish F=(I==1||I==5)?D.Paint:I==6?D.Trim:White;
            Cloth.Surface(F,12,3,[&](double U,double V){return Surface(U,(I+V)/7.);},[](double,double){return Y;});
        }
        if (!Front) Cloth.Rod(Carbon,Surface(0,0),Surface(1,0),.067);
        Cloth.Rod(Gun,Surface(1,0),Surface(1,1),.015,6);
    }
}

void FDesign::Watercraft()
{
    FMesh& M=Add();
    FMesh& Screen=Add(Outside);
    const bool Cat=Is(TEXT("catamaran")),Yacht=Is(TEXT("yacht")),Sail=Is(TEXT("sailboat"))||Cat;
    const bool Rescue=Is(TEXT("lifeboat")),Rib=Is(TEXT("rib"))||Rescue;
    const bool Patrol=Is(TEXT("patrol")),Fishing=Is(TEXT("trawler")),Tug=Is(TEXT("tug"));
    const bool Ferry=Is(TEXT("ferry"));
    const FFinish Decking(168,117,71),Canvas(215,219,215);
    if (Spec.Kind==EKind::Sub)
    {
        bool Bubble=Is(TEXT("bathysphere"));
        double R0=B*(Bubble?.528:.799);
        if (Bubble)
        {
            M.Press(Paint,P(0,0,-.293),P(A*1.611,B*1.717,.423));
            Screen.Sphere(Glass,P(.267,0,.371),P(1.061,.949,.981),28);
            M.Ring(Alloy,P(.267,0,.409),Y,1.012,.039,28,6);
            M.Ring(Carbon,P(.267,0,.361),Z,1.012,.042,24,6);
            M.Rod(Grey,P(.267,0,1.218),P(.267,0,1.403),.321,16);
            M.Rod(Scarlet,P(.267,0,1.401),P(.267,0,1.506),.068,10);
            for (double D:{-1.,1.})
            {
                P Motor(-A*.811,D*B*.72,-.083);
                M.Ring(Gun,Motor,X,.347,.061,20,6);
                Screw(*this,Motor,.286);
                M.Rod(Grey,P(-1.149,D*.657,-.74),P(1.144,D*.657,-.74),.057);
                M.Rod(Carbon,P(-.761,D*.657,-.741),P(-.761,D*.657,-.36),.043);
                M.Rod(Carbon,P(.879,D*.657,-.741),P(.879,D*.657,-.36),.043);
                P Shoulder(.327,D*.981,-.184),Knuckle(.947,D*1.136,.261),Wrist(1.48,D*.811,-.074);
                M.Rod(Amber,Shoulder,Knuckle,.071,10);
                M.Rod(Alloy,Knuckle,Wrist,.057,10);
                M.Sphere(Carbon,Knuckle,P(.105,.105,.107),12);
                for (double Side:{-1.,1.})
                {
                    P Claw=Wrist+P(.153,0,.112*Side);
                    M.Rod(Grey,Wrist,Claw,.024);
                    M.Rod(Gun,Claw,Claw+P(.139,0,-Side*.083),.02);
                }
                M.Sphere(Ice,P(1.123,D*.639,-.172),P(.13,.13,.13),12);
            }
            Cabin(.679,.084,.824,.301,.897,true);
            GlazedCabin(.679,.084,-.613,true);
            for (double S:{-1.,1.})
            {
                const P Cage(-.141,S*.434,.53);
                M.Rod(Gun,Cage-Z*.664,Cage+Z*.426,.021);
                M.Rod(Amber,Cage-Z*.503,Cage+Z*.323,.026);
                M.Bar(Grey,Cage+Z*.323,Cage+P(-.159,-S*.173,.683),.041,.039);
                M.Rod(Grey,Cage-Z*.363,P(.661,S*.423,.171),.019);
                const P Tank(-.401,S*.216,.257);
                M.Rod(FFinish(215,176,55,EMat::Metal),Tank,Tank+Z*.513,.106,14);
                M.Rod(Gun,Tank+Z*.116,Tank+Z*.164,.109,14);
                M.Rod(Gun,Tank+Z*.367,Tank+Z*.414,.109,14);
                M.Sphere(Alloy,Tank+Z*.511,P(.104,.104,.079),12);
            }
        }
        else
        {
            const FFinish HullColor=Is(TEXT("sonar"))?Carbon:Paint;
            M.Loft(HullColor,{{-A*.916,.042,.164,.169},{-A*.748,0,R0*.607,R0*.561},
                {-A*.404,0,R0*.937,R0*.891},{.011,0,R0,R0*.937},{A*.541,0,R0*.984,R0*.889},
                {A*.829,.037,R0*.783,R0*.68},{A*.983,.046,R0*.34,R0*.297},{A,.043,.09,.084}},.931,24);
            // Sealed observation blister over a stepped sail. Its lower coaming
            // hides the pressure-hull join while the pilot can see over the nose.
            const bool Stealth=Is(TEXT("sonar"));
            const double Sill=R0*1.314+.214;
            const double Arc=Stealth?.639:.746,Radius=Stealth?.473:.529;
            const FFinish Frame=Stealth?Gun:Paint;
            M.Loft(HullColor,{{-.867,R0*.941,.149,.264},{-.304,R0*1.087,.394,.427},
                {.247,R0*1.109,Radius,.473},{1.266,R0*1.092,Radius*.947,.384},{1.686,R0,.189,.237}},.499,22);
            M.Press(Frame,P(.566,0,Sill-.093),P(2.174,Radius*2.073,.235),.077,.603);
            auto Port=[&](double U,double V){
                const double T=2.*V-1.;
                return P(.538+Super(FMath::Cos(U*Tau),Stealth?.611:.861)*(1.063-.304*V)-.089*V,
                    Radius*Super(FMath::Sin(U*Tau),.744)*(1.-.147*V),Sill+Arc*V-.091*T*T);
            };
            Screen.Surface(Glass,32,6,Port,[&](double U,double){return P(FMath::Cos(U*Tau),FMath::Sin(U*Tau),.219);});
            M.Press(Frame,P(.452,0,Sill+Arc-.101),P(1.671,Radius*1.867,.106),.039,.646);
            for (int I=0;I<32;I++)
            {
                const double T=I/32.;
                for (double At:{0.,1.}) M.Rod(Gun,Port(T,At),Port(T+.03125,At),.036);
                if (I==4||I==9||I==14||I==18||I==23||I==28)
                    M.Rod(Frame,Port(T,0.),Port(T,1.),.032);
            }
            M.Rod(Grey,P(.166,0,Sill+Arc-.147),P(.166,0,H*.793),.041);
            M.Press(Gun,P(.214,0,H*.793),P(.214,.144,.122),.027);
            M.Rod(Ice,P(.32,0,H*.793),P(.329,0,H*.793),.041,10);
            M.Rod(Scarlet,P(.166,0,H*.793),P(.166,0,H*.793+.118),.031);
            for (double Sign:{-1.,1.})
            {
                const P Panel(1.398,Sign*.307,Sill-.079);
                M.Rod(Gun,Panel-X*.144,Panel+X*.109,.083,12);
                M.Rod(Ice,Panel+X*.093,Panel+X*.116,.066,12);
                M.Rod(Alloy,P(-1.321,Sign*.299,R0*.871),P(-.391,Sign*.291,R0*1.214),.022,8);
                for (int I=0;I<6;I++)
                    M.Block(Gun,P(-A*.324+I*.167,Sign*R0*.749,R0*.532),P(.061,.126,.181),FRotator(-14.,0,Sign*28.));
            }
            Cabin(Radius*.883,Sill,Sill+Arc-.241,.589,1.219,true);
            GlazedCabin(Radius*.883,Sill,-.367,true);
            P Tail(-A*.927,0,0);
            M.Ring(Gun,Tail,X,.526,.064,24,6);
            Screw(*this,Tail,.466,6);
            for (double D:{-1.,1.})
            {
                M.Foil(Paint,P(-A*.901,0,0),P(-A*.514,0,0),P(-A*.717,D*B*1.073,.056),P(-A*.876,D*B*.981,.051),.069);
                M.Foil(Carbon,P(-A*.931,0,0),P(-A*.456,0,0),P(-A*.716,0,D*1.133),P(-A*.93,0,D*1.141),.067,Y);
                M.Foil(Paint,P(A*.181,D*R0*.765,.043),P(A*.353,D*R0*.614,.044),P(A*.21,D*B*1.137,.04),P(A*.142,D*B*1.117,.041),.067);
                M.Bar(Accent,P(-A*.181,D*R0,.15),P(A*.457,D*R0*.991,.163),.047,.039);
                if (Is(TEXT("sonar")))
                {
                    M.Rod(Paint,P(-A*.721,D*B,0),P(A*.279,D*B,0),.256,16);
                    M.Rod(Plasma,P(-A*.726,D*B,0),P(-A*.797,D*B,0),.191,14);
                    M.Sphere(Glass,P(A*.289,D*B,0),P(.436,.249,.249),14);
                }
            }
        }
        return;
    }
    if (Spec.Kind==EKind::Hover)
    {
        M.Loft(Rubber,{{-A+.057,-.256,B*.749,.301},{-A*.78,-.286,B,.501},
            {A*.649,-.281,B,.487},{A*.93,-.219,B*.784,.351},{A,-.205,B*.382,.247}},.532,20);
        M.Press(Paint,P(-.311,0,.094),P(A*1.594,B*1.739,.41));
        Wheelhouse(*this,P(.576,0,.291),A*.937,B*1.141,1.412);
        for (double D:{-1.,1.})
        {
            P Hub0(-A*.827,D*B*.499,1.11);
            M.Ring(Paint,Hub0,X,.788,.119,26,7);
            M.Ring(Carbon,Hub0-X*.116,X,.781,.038,24,6);
            M.Rod(Gun,Hub0,Hub0-Z*.892,.083);
            Screw(*this,Hub0,.697,6);
            M.Foil(Carbon,Hub0-X*.317-Z*.614,Hub0-X*.073-Z*.697,Hub0-X*.184+Z*.741,Hub0-X*.441+Z*.612,.049,Y);
            M.Bar(White,P(-A*.681,D*B*.881,.166),P(A*.591,D*B*.889,.181),.091,.081);
        }
        return;
    }
    if (Is(TEXT("standup")))
    {
        FHull Hull{A,B,.32,.263,3.819,.49};
        Hull.Shell(M,Paint,Accent,Carbon);
        M.Press(Rubber,P(-.427,0,.414),P(1.399,B*1.448,.184));
        M.Loft(Paint,{{-.108,.451,.283,.109},{.282,.623,.37,.258},{.803,.651,.314,.162},{1.219,.554,.174,.074}},.641,16);
        M.Rod(Carbon,P(.667,0,.672),P(.111,0,1.178),.067,10);
        M.Rod(Grey,P(.113,-.382,1.191),P(.113,.382,1.191),.028);
        M.Rod(Gun,P(-A+.113,0,.097),P(-A-.102,0,.097),.119,14);
        Rider(Add(Occupant),Paint,P(-.427,0,1.159),P(-.094,0,1.669),P(.114,.328,1.196),P(-.471,.212,.561));
        Eye=P(.033,0,1.718);
        return;
    }
    if (Is(TEXT("hydro"))||Is(TEXT("catracer"))||Cat||Ferry)
    {
        // Twin sponsons leave an open tunnel at speed.
        const double Scale=Ferry?1.667:Cat?1.104:.819;
        double Edge=B*(Ferry?.69:Cat?.821:.716);
        double Float=B-Edge;
        for (double D:{-1.,1.})
        {
            if (!Ferry&&!Cat)
            {
                RaceFloat(*this,M,D*Edge,Float,Is(TEXT("hydro")));
                if (!Is(TEXT("hydro"))) Outboard(*this,P(-A+.016,D*Edge,.257*Scale),Scale*.954);
                continue;
            }
            M.Loft(Paint,{{-A+.046,.069,Float*.773,.322*Scale,D*Edge},
                {-A*.641,.023,Float,.388*Scale,D*Edge},{A*.439,.054,Float,.477*Scale,D*Edge},
                {A*.869,.057,Float*.792,.441*Scale,D*Edge},{A,.212*Scale,.052,.041,D*Edge}},.417,16);
            M.Bar(Accent,P(-A*.597,D*B,.112),P(A*.423,D*B,.164),.018,.097);
            M.Rod(Carbon,P(-A*.826,D*Edge,.331*Scale),P(A*.713,D*Edge,.436*Scale),.044);
            if (!Cat&&!Is(TEXT("hydro"))) Outboard(*this,P(-A+.016,D*Edge,.257*Scale),Scale*.954);
        }
        if (Ferry)
        {
            M.Press(White,P(-.146,0,.636),P(A*1.726,B*1.899,.417));
            M.Press(Paint,P(-.157,0,1.181),P(A*1.546,B*1.811,.844));
            Screen.Press(Glass,P(-.255,0,1.907),P(A*1.516,B*1.746,.751));
            M.Press(White,P(-.331,0,2.379),P(A*1.626,B*1.887,.222));
            M.Press(Carbon,P(-A*.803,0,1.563),P(.344,1.613,1.611));
            for (int K=0;K<3;K++) M.Block(Gun,P(-A*.844-K*.125,0,1.281-K*.181),P(.311,1.429,.091));
            for (double D:{-1.,1.})
            {
                Lifebuoy(M,P(-A*.808,D*B*.627,1.75));
                M.Block(Scarlet,P(-A*.798,D*B*.861,1.021),P(.119,.153,.176));
                for (int J=0;J<9;J++)
                {
                    P T(Lerp(-A*.783,A*.713,J/8.),D*B*.873,1.549);
                    M.Rod(Paint,T,T+Z*.786,.046,6);
                    M.Block(FFinish(173,223,247,EMat::Unlit),P(T.X,D*B*.476,2.258),P(.579,.046,.033));
                    if (J<8)
                    {
                        const P Seat(T.X+.543,D*B*.597,1.778);
                        M.Press(Leather,Seat,P(.184,.757,.461),.046);
                        M.Press(White,Seat+Z*.224,P(.171,.709,.099),.027);
                        M.Bar(Decking,Seat+P(.209,-.329,-.116),Seat+P(.209,.329,-.116),.311,.067);
                    }
                }
                M.Bar(Carbon,P(-A*.764,D*B*.906,1.291),P(A*.756,D*B*.906,1.291),.061,.066);
            }
            Wheelhouse(*this,P(A*.201,0,2.479),A*.689,B*1.232,1.513,true);
        }
        else if (Cat)
        {
            M.Press(Carbon,P(-.264,0,.374),P(A*1.139,B*1.71,.103));
            for (double T:{-A*.547,A*.139,A*.627}) M.Rod(Alloy,P(T,-Edge,.429),P(T,Edge,.429),.051);
            WindRig(*this,P(.312,0,.418),H-.493,A*.893,A*.829);
            Rider(Add(Occupant),Paint,P(-1.091,.816,.671),P(-1.186,.816,1.174),P(-.731,.198,.926),P(-.478,.147,.523));
            Eye=P(-.991,.816,1.231);
        }
        else
        {
            bool Hydro=Is(TEXT("hydro"));
            FMesh* Struts=Hydro?&Add(FoilLeg):nullptr;
            FMesh* Wings=Hydro?&Add(FoilWing):nullptr;
            M.Loft(Carbon,{{-A*.904,.126,B*.441,.211},{-A*.617,.162,B*.672,.229},
                {A*.361,.231,B*.661,.218},{A*(Hydro?.668:.821),.263,B*.417,.149}},.37,16);
            M.Loft(Paint,{{-A*.961,.269,.284,.211},{-A*.389,.351,.511,.327},
                {A*.148,.372,.484,.267},{A*.683,.304,.254,.119},{A*.909,.269,.129,.063}},.641,18);
            Screen.Sphere(Glass,P(.014,0,.583),P(A*.359,.441,.467),26);
            for (double Along:{-.51,.417})
            {
                auto Band=[&](double U){
                    const double Angle=(U-.5)*Half;
                    const double Factor=FMath::Sqrt(1.-FMath::Square(Along/(A*.359)));
                    return P(.014+Along,.441*Factor*FMath::Sin(Angle),.583+.467*Factor*FMath::Cos(Angle));
                };
                for (int K=0;K<16;K++)
                    Screen.Rod(Along<0.?Paint:Carbon,Band(K/16.),Band((K+1)/16.),Along<0.?.039:.013);
            }
            for (double D:{-1.,1.})
            {
                M.Foil(Paint,P(-A*.877,D*Edge,.254),P(-A*.408,D*Edge,.283),
                    P(-A*.732,D*Edge,H*.794),P(-A*.91,D*Edge,H*.831),.039,Y);
                if (Hydro)
                {
                    const P Cap(-A+.031,D*Edge,.097);
                    M.Press(Charcoal,Cap,P(.063,.532,.313),.029,.431);
                    M.Press(Scarlet,Cap+P(-.039,0,.071),P(.029,.439,.051),.011);
                    M.Press(Accent,Cap+P(-.043,0,-.041),P(.023,.422,.027),.007);
                    M.Bar(Accent,P(-A*.88,D*Edge,.736),P(-A*.659,D*Edge,.671),.051,.096);
                    M.Rod(Grey,P(-A*.751,D*Edge,.359),P(-A*.847,0,.889),.024);
                    const P Mount(A*.241,D*Edge,.093);
                    M.Press(Grey,Mount,P(.417,.186,.319),.049);
                    Struts->Foil(Gun,P(A*.134,D*Edge,-.414),P(A*.221,D*Edge,-.414),
                        P(A*.277,D*Edge,.013),P(A*.199,D*Edge,.013),.059,Y);
                    Wings->Foil(Carbon,P(A*.094,0,-.517),P(A*.281,0,-.487),
                        P(A*.346,D*B,-.403),P(A*.161,D*B,-.414),.051);
                    Wings->Foil(Paint,P(A*.122,D*B*.918,-.421),P(A*.332,D*B*.919,-.411),
                        P(A*.346,D*B,-.398),P(A*.161,D*B,-.414),.067);
                    Wings->Foil(Carbon,P(-A*.783,0,-.414),P(-A*.593,0,-.414),
                        P(-A*.683,D*B*.618,-.38),P(-A*.809,D*B*.618,-.38),.053);
                }
            }
            if (Hydro)
            {
                M.Block(Trim,P(-A*.849,0,H*.826),P(.491,Edge*2.233,.072),FRotator(-11,0,0));
                Struts->Foil(Grey,P(-A*.719,0,-.414),P(-A*.641,0,-.414),
                    P(-A*.59,0,.031),P(-A*.704,0,.031),.068,Y);
                Wings->Tube(Gun,P(-A*.589,0,-.421),P(-A*.811,0,-.413),.064,.109,12);
                Screw(*this,P(-A*.831,0,-.413),.227,5,FoilScrew);
                M.Tube(Grey,P(-A*.413,0,.542),P(-A*.984,0,.423),.308,.216,16);
                M.Ring(Bright,P(-A*.984,0,.423),X,.218,.022,20,6);
                M.Rod(Shadow,P(-A*.983,0,.423),P(-A*.995,0,.423),.174,16);
            }
            if (!Hydro)
            {
                const P Hatch(-A*.969,0,.267);
                M.Press(Gun,Hatch,P(.122,.541,.358),.048,.683);
                M.Press(Carbon,Hatch-X*.061,P(.049,.473,.309),.036,.771);
                for (int I=-1;I<=1;I++)
                    M.Press(Scarlet,Hatch+P(-.087,0,I*.066),P(.019,.347,.047),.011,.418);
                for (double S:{-1.,1.})
                {
                    const P End(-A*.909,Edge*S,.211);
                    M.Rod(Alloy,Hatch+Y*(.181*S),End,.026);
                    M.Rod(Gun,Hatch+P(.046,.161*S,.137),End+P(.179,0,.187),.023);
                }
                M.Press(White,P(-A*.179,0,.832),P(.493,.631,.236));
                M.Press(Carbon,P(-A*.27,0,.851),P(.037,.532,.148));
                M.Rod(Gun,P(-.687,.341,.567),P(A*.621,.241,.477),.093,12);
                M.Rod(Gun,P(-.687,-.341,.567),P(A*.621,-.241,.477),.093,12);
            }
            Cabin(.387,.466,.896,.098,.768,true);
            GlazedCabin(.387,.466,-.546,true);
        }
        return;
    }

    double Freeboard=Rib?.427:Yacht?1.331:Tug?1.169:Fishing?.843:Sail?.721:.737;
    FHull Hull{A,B,Freeboard,Yacht?.983:Tug?.894:Rib?.367:.578,Tug?6.2:Rib?5.42:4.091,Tug?.095:Rib?.284:.371};
    Hull.Shell(M,Paint,Accent,Yacht||Sail?Decking:Canvas);
    if (Rib)
    {
        for (double D:{-1.,1.})
        {
            for (int J=0;J<10;J++)
            {
                P Q0=Hull.Deck(J/10.,D*.935),Q1=Hull.Deck((J+1.)/10.,D*.935);
                M.Rod(Carbon,Q0,Q1,.224,12);
                M.Sphere(Carbon,Q0,P(.224,.224,.224),10);
                M.Rod(Rescue?Orange:Grey,FMath::Lerp(Q0,Q1,.36),FMath::Lerp(Q0,Q1,.49),.231,12);
            }
            M.Rod(Gun,P(-A*.574,D*.557,.623),P(-A*.541,D*.53,1.834),.031);
            if (Rescue) Outboard(*this,P(-A-.037,D*.397,.219),.966);
        }
        if (!Rescue) Outboard(*this,P(-A-.092,0,.238),1.217);
        M.Rod(Gun,P(-A*.541,-.53,1.834),P(-A*.541,.53,1.834),.026);
        M.Rod(Grey,P(-A*.541,.317,1.834),P(-A*.583,.317,2.517),.009);
        M.Press(White,P(.457,0,.779),P(.621,.793,.721));
        Laminate=true;
        Screen.Press(Glass,P(.614,0,1.199),P(.161,.759,.359),.077);
        M.Press(Carbon,P(-.376,0,.693),P(.511,.829,.544));
        Rider(Add(Occupant),Rescue?Amber:Paint,P(-.289,0,.969),P(-.232,0,1.527),P(.154,.177,1.108),P(.042,.221,.547));
        if (Rescue)
        {
            M.Press(Paint,P(-.381,0,1.961),P(2.051,1.474,.137));
            for (double D:{-1.,1.})
            {
                M.Rod(Grey,P(.486,D*.599,.523),P(.387,D*.563,1.953),.023);
                Add(D<0?BeaconRed:BeaconBlue).Block(D<0?RedHot:Plasma,P(-.164,D*.393,2.11),P(.237,.31,.129));
            }
        }
        Eye=P(-.093,0,1.551);
        return;
    }
    Hull.Railing(M,.551,.969,Tug?.469:.511,9);
    DeckFittings(*this,M,Hull,Sail,Yacht,Tug);
    for (double D:{-1.,1.})
    {
        P Stern=Hull.Deck(.027,D*.731);
        M.Rod(Grey,Stern,Stern+Z*.094,.061);
        M.Bar(Gun,Stern+P(0,-.112,.094),Stern+P(0,.112,.094),.047,.044);
        M.Block(Scarlet,P(-A-.021,D*B*.713,.771*Freeboard),P(.046,.149,.071));
    }
    if (Sail)
    {
        WindRig(*this,P(A*.157,0,.817),H-.879,A*.883,A*.789);
        M.Loft(White,{{-A*.492,.876,.759,.126},{-.894,1.019,.897,.254},{.794,1.061,.817,.262},{A*.489,.913,.566,.121}},.443,16);
        for (double D:{-1.,1.})
        {
            M.Block(Glass,P(-.17,D*.896,1.088),P(1.343,.043,.179));
            M.Rod(Alloy,P(-A*.649,D*.876,.773),P(-A*.549,D*.794,1.391),.021);
            M.Rod(Carbon,P(-A*.690,D*.612,.831),P(-A*.533,D*.607,.918),.127,10);
        }
        const P Helm(-A*.534,-.792,1.319),Hip(-A*.637,-.792,1.194);
        const P Head=Hip+P(-.039,0,.606);
        M.Rod(Grey,Helm-Z*.611,Helm,.046);
        M.Press(Canvas,Hip-Z*.121,P(.413,.667,.157),.036);
        M.Press(Decking,Hip-Z*.297,P(.397,.624,.313),.028);
        M.Press(White,Hip-X*.224+Z*.047,P(.123,.646,.416),.033);
        FMesh& Steering=Add(ExternalSteer,Helm);
        Steering.Ring(Gun,O,X,.269,.019,24,6);
        Steering.Rod(Grey,-X*.047,X*.066,.049,10);
        for (int J=0;J<6;J++)
            Steering.Rod(Alloy,O,FQuat(X,Half*J/3.).RotateVector(Y*.269),.011);
        WheelPilot(Paint,Hip,Head,Helm,P(Helm.X,.241,Helm.Z+.119),P(Hip.X+.256,.153,.807));
        Eye=Head+P(.137,0,.061);
        SmallConsole(Helm+P(.187,0,.124));
    }
    else if (Yacht)
    {
        M.Press(White,P(-.714,0,1.576),P(A*1.463,B*1.601,.554),.136);
        M.Press(Glass,P(-.712,0,1.86),P(A*1.183,B*1.587,.393),.139);
        M.Press(White,P(-.846,0,2.014),P(A*1.229,B*1.591,.197),.090);
        Wheelhouse(*this,P(.031,0,2.109),A*.911,B*1.219,1.747,true);
        for (double D:{-1.,1.})
        {
            for (int J=0;J<6;J++)
            {
                double T=.119+.087*J;
                P Q=Hull.Skin(T,.741,D)+Y*D*.019;
                M.Sphere(Glass,Q,P(.226,.064,.123),12);
            }
            M.Press(Canvas,P(A*.658,D*.571,1.591),P(1.881,.984,.13),.051);
            M.Rod(Grey,P(-A*.642,D*B*.576,1.987),P(-A*.364,D*B*.536,3.61),.06);
            M.Press(White,P(-A*.644,D*.893,2.069),P(1.19,.81,.619));
            Screw(*this,P(-A-.079,D*.779,-.193),.259);
        }
        M.Press(Decking,P(-A-.293,0,.791),P(.823,B*1.589,.13));
        for (int K=0;K<3;K++)
            M.Block(White,P(-A-.028-K*.135,0,1.237-K*.154),P(.24,1.133,.103));
        M.Press(White,P(-A*.738,0,1.914),P(.723,B*1.167,.449));
        M.Press(Canvas,P(-A*.737,0,2.209),P(.694,B*1.127,.183));
        for (double D:{-1.,1.}) Lifebuoy(M,P(-A*.803,D*.917,1.931));
        M.Rod(Alloy,P(-A*.863,0,1.34),P(-A*.863,0,3.051),.063);
        M.Sphere(White,P(-A*.863,0,3.149),P(.262,.262,.257),14);
    }
    else if (Patrol)
    {
        Wheelhouse(*this,P(-.174,0,.814),A*.649,B*1.249,1.586,true);
        for (double D:{-1.,1.})
        {
            Add(D>0?BeaconRed:BeaconBlue).Block(D>0?RedHot:Plasma,P(.19,D*.377,2.56),P(.31,.452,.194));
            Outboard(*this,P(-A-.031,D*.391,.268),1.299);
            M.Bar(White,Hull.Skin(.491,.481,D)+Y*.021*D,Hull.Skin(.634,.869,D)+Y*.023*D,.097,.217);
            M.Rod(Carbon,P(-1.227,D*.713,.873),P(-1.139,D*.684,2.818),.042);
        }
        M.Rod(Grey,P(A*.668,0,1.019),P(A*.668,0,1.422),.139,12);
        M.Rod(Gun,P(A*.638,0,1.443),P(A*.751,0,1.443),.161,12);
        M.Rod(Ice,P(A*.741,0,1.443),P(A*.763,0,1.443),.124,14);
    }
    else
    {
        Wheelhouse(*this,P(A*.197,0,Freeboard+.061),A*.641,B*1.272,Tug?1.924:1.587,false);
        if (Tug)
        {
            P Stack(-A*.391,0,Freeboard);
            M.Rod(Carbon,Stack,Stack+Z*2.511,.391,14);
            M.Rod(White,Stack+Z*1.776,Stack+Z*2.198,.407,14);
            M.Rod(Gun,Stack+Z*2.493,Stack+Z*2.579,.431,14);
            M.Rod(Shadow,Stack+Z*2.569,Stack+Z*2.591,.351,14);
            M.Rod(Carbon,P(-A*.69,0,Freeboard),P(-A*.69,0,Freeboard+.421),.24,12);
            M.Rod(White,P(-A*.69,0,Freeboard+.419),P(-A*.69,0,Freeboard+.514),.329,14);
            M.Ring(Gun,P(-A*.69,0,Freeboard+.169),Z,.291,.097,18,6);
            Lifebuoy(M,P(-A*.154,.632,Freeboard+.717));
        }
        else
        {
            M.Rod(Gun,P(-A*.431,0,.925),P(-A*.447,0,3.737),.063);
            M.Rod(Carbon,P(-A*.447,0,3.737),P(-A*.912,-.834,3.039),.036);
            M.Rod(Grey,P(-A*.912,-.834,3.039),P(-A*.912,-.834,1.589),.009);
            M.Press(Amber,P(-A*.522,.551,1.189),P(1.014,.786,.597));
            Lifebuoy(M,P(-A*.203,.367,1.639));
            for (double D:{-1.,1.})
            {
                M.Rod(Gun,P(-A*.716,D*.917,.946),P(-A*.991,D*1.611,2.713),.014,6);
                M.Rod(Alloy,P(-A*.716,D*.917,.946),P(-A*.776,D*1.083,1.351),.029,6);
                M.Sphere(Orange,P(-A*.821,D*.712,1.091),P(.151,.151,.151),10);
            }
        }
        for (double D:{-1.,1.})
        {
            for (int I=0;I<4;I++)
            {
                double T=.067+.164*I;
                M.Ring(Rubber,Hull.Skin(T,.873,D)+Y*D*.118,Y,.239,.081,16,6);
            }
            M.Rod(Grey,P(A*.09,D*.839,Freeboard+1.611),P(A*.058,D*.941,H),.021);
            M.Sphere(Orange,P(A*.058,D*.941,H),P(.066,.063,.071),10);
        }
        Screw(*this,P(-A-.073,0,-.237),.388);
    }
}
}
