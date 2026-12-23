#include "VehicleDesign.h"
#include "VehicleCrashBay.h"
#include "VehicleMirrors.h"
#include "VehicleRegistration.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
// All panels are sampled from the same three continuous surfaces. This keeps
// the graphics on the metal when the chassis proportions or fenders change.
namespace Sculpted {
struct FShell
{
    FDesign& D;
    const Fleet::FProfile& S;
    FMesh& M;
    FMesh& G;
    FMesh& Stop;
    FMesh* FrontDeck;
    FMesh* RearDeck;
    const FFinish Paint, Ink;
    const double A,B,H,W,R,Base;
    const bool Classic,Race,Utility,Open,Brightwork,Electric;
    const double Tyre;
    FShell(FDesign& In) : D(In),S(*In.Profile),M(In.Add()),G(In.Add(Outside)),Stop(In.Add(BrakeLamp)),
        FrontDeck(&M),RearDeck(&M),
        Paint(In.Paint),Ink(In.Accent),A(In.A),B(In.B),H(In.H),W(In.W),R(In.R),Base(S.Floor),
        Classic(S.Has(TEXT("classic"))||S.Has(TEXT("retro"))||S.Has(TEXT("heritage"))),
        Race(S.Number||S.Has(TEXT("oval"))||S.Has(TEXT("touring"))),
        Utility(S.Has(TEXT("trail"))||S.Has(TEXT("baja"))||S.Has(TEXT("truck"))),
        Open(S.Has(TEXT("open"))||S.Has(TEXT("targa"))),
        Brightwork(Classic||S.Has(TEXT("luxury"))||S.Has(TEXT("limousine"))),
        Electric(In.Spec.Ability==TEXT("ev")),
        Tyre(R+FMath::Clamp(double(D.Spec.Travel)*.262,.025,.133)+(Utility?.056:.011)) {}

    double Flank(double U) const
    {
        const double A0=FMath::Abs(U);
        const double Hip=Bell((A*A0-W)/(R*1.43));
        return B*(1.-S.Flare*(1.-Hip)-S.Bow*.57*Ease((A0-.73)/.27));
    }
    P Deck(double U,double V) const
    {
        const double A0=FMath::Abs(U),V2=V*V;
        const double Taper=Ease((A0-.73)/.27)*S.Bow;
        const double Center=U*A-(U>0.?A:-A)*Taper*(.39*V2+.61*V2*V2*V2);
        const double Nose=U>0.?S.Nose:S.Tail;
        const double Line=H*Lerp(S.Waist,Nose,Ease((A0-.296)/.704));
        const double Rise=Bell((A*A0-W)/(Tyre*1.31));
        const double MinArch=(R+Tyre+.041-Line)*Rise;
        const double Lift=FMath::Max(MinArch,.082*Rise*(Classic?1.31:Utility?.36:.83));
        const double Shoulder=H*(.017*V2-.053*V2*V2*V2*V2*V2);
        const double Crown=Bell((FMath::Abs(V)-.75)/.267);
        const double Contour=Line+Shoulder+Lift*(.11+.89*Ease((FMath::Abs(V)-.29)/.49))
            +Crown*H*(Classic?.023:.009)+H*S.Flare*Bell((FMath::Abs(V)-.52)/.12)*.12;
        return P(Center,Flank(U)*V,FMath::Max(Base+.115,Contour));
    }
    P Side(double U,double V,double Sign) const
    {
        P C=Deck(U,Sign);
        const double Inset=.073*FMath::Cube(1.-V);
        C.Y*=1.-Inset+.023*FMath::Sin(V*Half)-.012*Bell((V-.371)/.114);
        C.Z=Lerp(Base,C.Z,V);
        return C;
    }
    P End(double Sign,double V,double Q) const
    {
        P Top=Deck(Sign,V);
        const double V2=V*V;
        const double Inset=.073*FMath::Cube(1.-Q);
        Top.Y*=1.-Inset+.023*FMath::Sin(Q*Half)-.012*Bell((Q-.371)/.114);
        Top.Z=Lerp(Base,Top.Z,Q);
        Top.X+=Sign*(1.-V2*V2)*(.022*FMath::Sin(Q*Half)-.046*FMath::Cube(1.-Q));
        return Top;
    }
    double Arch(double U) const
    {
        const double Span=FMath::Abs(U)*A-W;
        if (FMath::Abs(Span)>Tyre) return 0.;
        const double Cut=R+FMath::Sqrt(FMath::Max(0.,Tyre*Tyre-Span*Span));
        return FMath::Clamp((Cut-Base)/(Deck(U,1.).Z-Base),0.,.988);
    }
    void Body()
    {
        auto Up=[](double,double){return Z;};
        const double Spans[]={-1.,S.GlassRear,S.GlassFront,1.};
        // Leave integral air scoops, the cargo bed and fixed aero supports
        // on the structural sheet. Painted bands move with each loose lid.
        const bool Bonnet=D.Options.Addons!=2&&!S.Has(TEXT("blower"))&&
            !D.Is(TEXT("activeev"))&&!D.Is(TEXT("wingmuscle"))&&!D.Is(TEXT("spinegt"))&&
            !D.Is(TEXT("lowute"))&&!(Open&&S.Has(TEXT("drift")));
        const bool Boot=!Utility&&!S.Wing&&!D.Kit&&!D.Options.Wing&&D.Options.Addons<3&&
            !D.Is(TEXT("activeev"))&&!D.Is(TEXT("wingmuscle"))&&!S.Has(TEXT("derby"));
        for (int Panel=0;Panel<3;Panel++)
        {
            FMesh& DeckMesh=Panel==1?G:M;
            const double Begin=Spans[Panel],EndU=Spans[Panel+1];
            const int Steps=FMath::Max(4,FMath::RoundToInt((EndU-Begin)*42.));
            if (Panel==1&&(!Open||D.Is(TEXT("cabriosaloon"))))
            {
                const double Edge=FMath::Min(.881,S.Cabin+.053);
                DeckMesh.Surface(Leather,Steps,24,[&](double U,double V){
                    const double Depth=Ease(FMath::Min(U,1.-U)*14.)*Ease(FMath::Min(V,1.-V)*16.);
                    return Deck(Lerp(Begin,EndU,U),Edge*(2.*V-1.))-Z*(Depth*.301);},Up);
                for (double Sign:{-1.,1.}) DeckMesh.Surface(Paint,Steps,5,[&](double U,double V){
                    return Deck(Lerp(Begin,EndU,U),Sign*Lerp(Edge,1.,V));},Up);
                continue;
            }
            const bool Hinged=(EndU-Begin)*A>.34&&(Panel==2?Bonnet:Panel==0&&Boot);
            FMesh& Skin=Hinged?D.Add(Panel==2?HoodLid:BootLid):DeckMesh;
            if (Panel==2) FrontDeck=&Skin;
            if (Panel==0) RearDeck=&Skin;
            auto Sample=[&](double U,double V){return Deck(Lerp(Begin,EndU,U),V);};
            if (Hinged) CrashBay::Build(M,Skin,Paint,Steps,Panel==2,Electric,Sample);
            Skin.Surface(Paint,Steps,Hinged?16:26,[&](double U,double V){
                return Sample(U,(Hinged?CrashBay::Limit:1.)*(V*2.-1.));},Up);
        }
        M.Press(Black,P(0,0,Base+.054),P(A*1.881,B*1.197,.13),.052);
        M.Press(Shadow,P(0,0,Base+.104),P((W-Tyre)*2.,B*1.784,.18),.03);
        for (double Sign:{-1.,1.})
        {
            auto Out=[&](double,double){return Y*Sign;};
            auto Front=[&](double,double){return X*Sign;};
            M.Surface(Paint,30,10,[&](double U,double V){return End(Sign,U*2.-1.,V);},Front);
            const double Low=(-W-Tyre)/A,High=(-W+Tyre)/A;
            for (int I=0;I<5;++I)
            {
                const bool ArchZone=I==1||I==3;
                double Stops[]={-1.,Low,High,-High,-Low,1.};
                auto Along=[&](double T)
                {
                    if (ArchZone) return ((I==1?-W:W)-Tyre*FMath::Cos(T*Half))/A;
                    return Lerp(Stops[I],Stops[I+1],T);
                };
                M.Surface(Paint,ArchZone?24:I==2?22:11,9,[&](double U,double V){
                    const double T=Along(U);
                    return Side(T,Lerp(ArchZone?Arch(T):0.,1.,V),Sign);},Out);
                if (!ArchZone) continue;
                auto Hem=[&](double U,double V)
                {
                    const double T=Along(U);
                    P C=Side(T,Arch(T),Sign);
                    const P Radial=P(-FMath::Cos(U*Half),0,FMath::Sin(U*Half));
                    return C+Radial*(V*(Utility?.089:Race?.055:.029))+Y*(Sign*(.012+V*.002));
                };
                M.Surface(Utility?Charcoal:Race||D.Kit==3?D.Trim:Paint,24,1,Hem,Out);
                M.Surface(Black,24,1,[&](double U,double V){return Hem(U,0.)-Y*(Sign*V*D.TireWidth(I==3)*1.32);},
                    [](double U,double){return P(FMath::Cos(U*Half),0,-FMath::Sin(U*Half));});
                if (Brightwork||D.Kit==4)
                    M.Surface(Brightwork?Alloy:Ink,24,1,[&](double U,double V){return Hem(U,V*.246)+Y*(Sign*.007);},Out);
                for (double Edge:{0.,1.})
                {
                    const P Lip=Hem(Edge,0.);
                    P Lower=Lip; Lower.Z=Base;
                    M.Quad(Black,Lower,Lip,Lip-Y*Sign*.28,Lower-Y*Sign*.28,(Edge>0.?-X:X));
                }
            }
            const double Gap=(W-Tyre-.025)/A;
            const double Reach=Utility?.099:D.Kit?.072:.043;
            auto Rail=[&](double U,double V)
            {
                const double T=Lerp(-Gap,Gap,U);
                P C=Side(T,V*.136,Sign);
                C.Y+=Sign*(.011+(1.-V)*Reach);
                C.Z-=(1.-V)*(Utility?.069:.014);
                return C;
            };
            M.Surface(D.Kit||Race?Carbon:Utility?Gun:Paint,22,3,Rail,Out);
            M.Surface(Carbon,22,1,[&](double U,double V){
                return Rail(U,1.)-Y*(Sign*V*.185);},Up);
            M.Surface(Black,22,1,[&](double U,double V){return Rail(U,0.)-Y*(Sign*V*.245);},[](double,double){return -Z;});
            if (D.Kit||Race||Brightwork)
                M.Surface(Brightwork?Alloy:Ink,22,1,[&](double U,double V){return Rail(U,V*.273)+Y*(Sign*.004);},Out);
            if (Utility)
            {
                M.Rod(Gun,P(-Gap*A,Sign*B,Base-.013),P(Gap*A,Sign*B,Base-.013),.043);
                for (double Dir:{-1.,1.})
                    M.Bar(Carbon,P(Gap*A*Dir*.881,Sign*B,Base-.014),P(Gap*A*Dir*.881,Sign*B*.767,Base+.036),.069,.055);
            }
        }
    }
    P Roof(double U,double V) const
    {
        const double Edge=FMath::Square(U*2.-1.);
        const double Bias=Classic?.033:Utility?.014:.061;
        const double TX=Lerp(S.RoofRear,S.RoofFront,U);
        return P(A*(TX-(U*2.-1.)*V*V*Bias*.354),
            B*S.Cabin*V*(1.-Bias*Edge),
            H*(1.-Bias*(.48*Edge+.569*V*V+.268*FMath::Pow(V,8.))));
    }
    P Rim(double U,double V) const
    {
        const double T=Lerp(S.GlassRear,S.GlassFront,U);
        const double Span=FMath::Min(.943,S.Cabin+.149);
        return Deck(T-(U*2.-1.)*V*V*S.Bow*.384,V*Span)-Z*.009;
    }
    P Pane(double U,double V,double Q) const
    {
        const double Bow=FMath::Sin(Half*Q)*.031;
        return Rim(U,V)*(1.-Q)+Roof(U,V)*Q+P(Bow*(U*2.-1.),Bow*V,Bow);
    }
    void Greenhouse()
    {
        const bool Targa=S.Has(TEXT("targa"));
        const bool GlassRoof=S.Has(TEXT("glass"))||Electric||S.Has(TEXT("luxury"));
        const bool BlackRoof=D.Kit==4||Race;
        const bool Long=S.Doors>=4;
        const bool Stretch=S.Has(TEXT("limousine"));
        const bool Rack=(S.Has(TEXT("estate"))&&!S.Has(TEXT("derby")))||S.Has(TEXT("trail"));
        const FFinish Trim=Brightwork?Alloy:Carbon;
        auto Up=[](double,double){return Z;};
        const double Seat=A*S.RoofFront-FMath::Clamp(.166*H,.187,.381);
        const double Width=B*S.Cabin;
        D.Cabin(Width,H*S.Waist+.06,H*.857,Seat,A*S.GlassFront-.122);
        if (!Open||D.Is(TEXT("cabriosaloon"))) D.GlazedCabin(Width,H*S.Waist,S.RoofRear*A);
        for (double Sign:{-1.,1.})
        {
            auto Out=[&](double,double){return Y*Sign;};
            if (!Open||Targa||Sign>0.)
            {
                double Front=Sign<0.?0.:1.;
                auto EndView=[&](double U,double V){return Pane(Front,U*2.-1.,V);};
                G.Surface(Glass,22,9,EndView,[&](double,double){return X*Sign+Z*.39;});
                if (Sign>0.&&D.Laminate) D.WindshieldTrim(G,[&](double U,double V){return EndView(V,U);});
                else if (Sign>0.) D.Windshield.Capture([&](double U,double V){return EndView(V,U);});
                for (double EndQ:{0.,1.})
                {
                    M.Surface(Trim,22,1,[&](double U,double V){
                        return EndView(U,Lerp(EndQ,.5,V*.079))+P(Sign*.006,0,.005);},Up);
                }
                if (Sign<0.&&S.Has(TEXT("louver")))
                {
                    for (int I=1;I<=6;I++)
                    {
                        M.Surface(Carbon,16,1,[&](double U,double V){
                            return EndView(U,(I+.31*V)/7.5)+P(-.038+.029*V,0,.009);},Up);
                    }
                }
            }
            auto SideView=[&](double U,double V){return Pane(U,Sign,V);};
            // Hold a real post width even on the stretched limousine.
            const double Pillar=FMath::Clamp(.089/(A*(S.GlassFront-S.GlassRear)),.011,.048);
            if (!Open)
            {
                G.Surface(Glass,28,7,SideView,Out);
                const double Back=Long?.083:S.Has(TEXT("fastback"))?.292:.206;
                M.Surface(Paint,8,7,[&](double U,double V){
                    return SideView((Back-.036*V)*U,V)+Y*(.008*Sign);},Out);
                M.Surface(Paint,2,7,[&](double U,double V){return SideView(1.-Pillar*(1.-U),V)+Y*(.007*Sign);},Out);
                const int Posts=Stretch?3:Long?2:1;
                for (int I=1;I<=Posts;I++)
                {
                    const double At=Long?.124+I*.468/Posts:Back+.17;
                    M.Surface(Trim,1,7,[&](double U,double V){
                        return SideView(At+(U-.5)*.036+.019*V,V)+Y*(.01*Sign);},Out);
                }
                M.Surface(Trim,28,1,[&](double U,double V){
                    return SideView(U,.927+.073*V)+P(0,.011*Sign,.005);},Out);
            }
            M.Surface(Trim,28,1,[&](double U,double V){
                return SideView(U,.056*V)+Y*(.012*Sign);},Out);
            if (!Open||Targa)
            {
                for (double EndU:{0.,1.})
                {
                    for (int I=0;I<8;I++)
                    {
                        const double V=I/8.;
                        M.Rod(EndU>0.?Paint:BlackRoof?Carbon:Paint,SideView(EndU,V),SideView(EndU,V+.125),.026,6);
                    }
                }
            }
            else for (int I=0;I<7;I++)
                M.Rod(Brightwork?Bright:Carbon,SideView(1.,I/7.),SideView(1.,(I+1)/7.),.021,6);
            if (Rack)
            {
                for (double U:{.123,.878})
                    M.Bar(Grey,Roof(U,Sign*.837),Roof(U,Sign*.837)+Z*.079,.067,.042);
                M.Bar(Gun,Roof(.1,Sign*.837)+Z*.077,Roof(.898,Sign*.837)+Z*.077,.052,.046);
            }
            const P Size=Utility?P(.143,.224,.148):P(.136,.203,.109);
            const P Mirror=WingMirror::Station(SideView(.907,.063)+P(.017,Sign*.201,.099),D.Eye,
                SideView(1.-Pillar*.5,0.),SideView(1.-Pillar*.5,1.),Size,.061)+X*(D.Is(TEXT("cragsman"))?.126:0.);
            const P Mount=SideView(FMath::Clamp((Mirror.X/A-S.GlassRear-.013)/(S.GlassFront-S.GlassRear),.907,.969),.063);
            M.Bar(Trim,Mount,Mirror+X*.034,.034,.041);
            WingMirror::Fit(D,M,Mirror,Size,D.Kit==2||Race?Ink:Paint,Classic,!Classic);
        }
        if (!Open||Targa)
        {
            M.Surface(BlackRoof?Carbon:S.Has(TEXT("twoTone"))?Ink:Paint,18,16,[&](double U,double V){return Roof(U*(Targa?.273:1.),V*2.-1.);},Up);
            D.Add(Interior).Surface(Leather,18,16,[&](double U,double V){
                return Roof(U*(Targa?.273:1.),V*2.-1.)-Z*.009;
            },[](double,double){return -Z;});
            if (GlassRoof&&!Targa)
                G.Surface(Glass,14,12,[&](double U,double V){return Roof(.091+.837*U,(V*2.-1.)*.87)+Z*.006;},Up);
            if (Targa)
                M.Surface(Trim,3,16,[&](double U,double V){return Roof(.977+.023*U,V*2.-1.);},Up);
        }
        if (Open&&!D.Laminate)
        {
            const double Top=H*S.Waist;
            G.Press(Leather,P(Seat,0,Top-.022),P(1.11,Width*1.892,.18),.046);
            for (double Sign:{-1.,1.})
            {
                const P Chair(Seat-.125,Sign*Width*.493,Top+.148);
                G.Press(Carbon,Chair,P(.162,.394,.398),.059,.43);
                G.Press(Leather,Chair+X*.061,P(.097,.349,.346),.043,.451);
                G.Press(Carbon,Chair+Z*.191,P(.148,.233,.171),.055,.477);
                if (!Classic)
                    M.Ring(Alloy,Chair+P(-.144,0,.123),X,.164,.022,20,6);
            }
            const P Hub(Seat+.392,-Width*.493,Top+.093);
            D.OpenHelm(Hub,.163,Classic?FFinish(119,61,29):Rubber);
            D.WheelPilot(Ink,P(Seat-.017,-Width*.493,Top-.136),P(Seat+.031,-Width*.493,H-.113),Hub,
                P(Seat+.392,.163,Top+.093),P(Seat+.585,.139,Top-.393),.892,false);
        }
    }
    // Stamped front and rear panels. Patches take normalized transverse and
    // height coordinates so a lamp or a slot follows the end panel's curvature.
    void Patch(FMesh& Part,FFinish Finish,double SideX,double V0,double V1,double Q0,double Q1,
        double Depth=.01,double Taper=0.,double Sweep=0.)
    {
        auto At=[&](double U,double V)
        {
            const double Distance=Lerp(V0,V1,U);
            return End(SideX,Distance*Lerp(1.-Taper,1.,V),
                Lerp(Q0,Q1,V)+Sweep*(FMath::Abs(Distance)-FMath::Abs(V0)))+X*(SideX*Depth);
        };
        const int N=FMath::Max(2,FMath::CeilToInt(FMath::Abs(V1-V0)*17.));
        Part.Surface(Finish,N,2,At,[&](double,double){return X*SideX;});
    }
    void Roundel(double SideX,double U,double V,double Radius,bool Small=false)
    {
        const bool Front=SideX>0.;
        const P C=End(SideX,U,V)+X*(SideX*.027);
        const P Normal=P(SideX,S.Bow*A*U*2.3,0).GetSafeNormal();
        const P Center=C+Normal*.017;
        const FFinish Lens=Front?(Classic?FFinish(255,215,132,EMat::Lamp):Ice):Scarlet;
        M.Rod(Brightwork?Alloy:Carbon,C-Normal*.101,Center,Radius,20);
        M.Rod(Black,Center,Center+Normal*.011,Radius*.883,20);
        M.Rod(Lens,Center+Normal*.012,Center+Normal*.018,Radius*.768,20);
        if (!Small)
        {
            M.Rod(Front?Grey:FFinish(97,9,25),Center+Normal*.018,Center+Normal*.023,Radius*.578,16);
            M.Rod(Front?Ice:Red,Center+Normal*.023,Center+Normal*.027,Radius*.353,12);
        }
        if (!Front)
            Stop.Rod(RedHot,Center+Normal*.029,Center+Normal*.036,Radius*.641,16);
    }
    void Lamps()
    {
        const bool Round=S.Lamp(TEXT("round"))||S.Lamp(TEXT("quad"))||S.Lamp(TEXT("pop"));
        const bool Vertical=S.Lamp(TEXT("tower"));
        const bool Matrix=S.Lamp(TEXT("matrix"));
        const bool Square=S.Lamp(TEXT("square"));
        const bool Bar=S.Lamp(TEXT("bar"))||S.Lamp(TEXT("split"));
        const bool Quad=S.Lamp(TEXT("quad"));
        const bool Split=S.Lamp(TEXT("split"));
        const FFinish Lens=Classic?FFinish(255,233,166,EMat::Lamp):Ice;
        const FFinish Garnish=Brightwork?Alloy:Grey;
        const double Height=End(1.,.64,1.).Z-Base;
        const double Radius=FMath::Clamp(FMath::Min(Height*.214,.122*B),.057,.13);
        if (Bar)
        {
            Patch(M,Carbon,1.,-.718,.718,.633,.893,.021);
            Patch(M,Ice,1.,-.66,.66,.749,.812,.034);
        }
        if (!Round&&!Vertical)
        {
            Patch(M,Black,-1.,-.926,.926,.532,.861,.014);
            Patch(M,Scarlet,-1.,-.81,.81,.721,.761,.024);
            if (Matrix||S.Lamp(TEXT("blade")))
                Patch(M,Scarlet,-1.,-.79,.79,.574,.602,.027);
            if (Bar) Patch(Stop,RedHot,-1.,-.84,.84,.701,.798,.038);
        }
        for (double Sign:{-1.,1.})
        {
            if (Round)
            {
                if (S.Lamp(TEXT("pop")))
                {
                    const P C=Deck(.801,Sign*.707);
                    M.Loft(Paint,{{C.X-.221,C.Z-.053,.118,.062,C.Y},
                        {C.X+.089,C.Z+.021,.167,.109,C.Y},{C.X+.109,C.Z+.021,.167,.109,C.Y}},.277,16);
                    M.Press(Black,C+P(.104,0,.044),P(.039,.316,.144),.011);
                    M.Press(Lens,C+P(.122,0,.048),P(.024,.267,.096),.009);
                    Patch(M,Orange,1.,Sign*.676,Sign*.854,.651,.744,.026);
                }
                else
                {
                    Roundel(1.,Sign*(Quad?.826:.774),.651,Radius*(Quad?.828:1.));
                    if (Quad) Roundel(1.,Sign*.571,.651,Radius*.827);
                    Patch(M,Orange,1.,Sign*.709,Sign*.851,.357,.429,.034);
                }
                Roundel(-1.,Sign*.787,.67,Radius*.841);
                Roundel(-1.,Sign*.548,.67,Radius*(Quad?.841:.619));
            }
            else if (S.Has(TEXT("wedge"))||S.Has(TEXT("hyper")))
            {
                // A recessed canopy above each front haunch gives very low cars
                // a visible light signature even from steep chase angles.
                auto Canopy=[&](double U,double V){
                    const double Run=.747+.228*U;
                    const double Cross=(.708-.084*U)+V*(.146+.059*U);
                    return Deck(Run,Sign*Cross)+Z*.013;
                };
                auto Up=[](double,double){return Z;};
                M.Surface(Carbon,12,6,Canopy,Up);
                for (int I=0;I<3;I++)
                {
                    double At=I*.262+.159;
                    M.Surface(Lens,5,2,[&](double U,double V){
                        return Canopy(U*.721+.209,At+.089*V)+Z*.011;},Up);
                }
                Patch(M,Shadow,1.,Sign*.472,Sign*.899,.526,.749,.029,.097);
                Patch(M,Lens,1.,Sign*.513,Sign*.877,.599,.651,.043,.027);
                Patch(M,Scarlet,-1.,Sign*.474,Sign*.906,.614,.669,.033,.033,.251);
                Patch(M,Scarlet,-1.,Sign*.729,Sign*.911,.689,.763,.035,.009,.194);
                Patch(Stop,RedHot,-1.,Sign*.492,Sign*.88,.564,.688,.046,.034);
            }
            else if (Vertical)
            {
                for (double EndX:{-1.,1.})
                {
                    Patch(M,Carbon,EndX,Sign*.715,Sign*.924,.244,.928,.017,.037);
                    Patch(M,EndX>0.?Lens:Scarlet,EndX,Sign*.834,Sign*.89,.321,.899,.028,.014);
                    for (int I=0;I<3;I++)
                        Patch(M,EndX>0.?Ice:Red,EndX,Sign*.746,Sign*.817,.341+I*.18,.462+I*.18,.034,.021);
                }
                Patch(Stop,RedHot,-1.,Sign*.752,Sign*.832,.323,.857,.04);
            }
            else if (Square)
            {
                Patch(M,Garnish,1.,Sign*.509,Sign*.938,.489,.906,.021);
                Patch(M,Black,1.,Sign*.524,Sign*.918,.514,.88,.031);
                Patch(M,Lens,1.,Sign*.543,Sign*.775,.551,.843,.042);
                Patch(M,Orange,1.,Sign*.793,Sign*.896,.551,.841,.043);
                Patch(M,Scarlet,-1.,Sign*.531,Sign*.866,.579,.791,.028);
                Patch(M,Amber,-1.,Sign*.796,Sign*.891,.578,.694,.032);
                Patch(Stop,RedHot,-1.,Sign*.528,Sign*.787,.579,.791,.036);
            }
            else
            {
                const double Sweep=Bar?.049:S.Has(TEXT("wedge"))?.319:.201;
                Patch(M,Carbon,1.,Sign*.467,Sign*.961,.536,.842,.023,.044,Sweep);
                Patch(M,Lens,1.,Sign*.492,Sign*.93,.749,.791,.033,.009,Sweep);
                if (Matrix||Bar)
                {
                    int Count=Matrix?5:3;
                    for (int I=0;I<Count;I++)
                    {
                        const double Q=.509+I*.382/Count;
                        Patch(M,Lens,1.,Sign*Q,Sign*(Q+.264/Count),.586+I*.008,.682+I*.008,.037,.038);
                    }
                }
                else Patch(M,Ice,1.,Sign*.679,Sign*.911,.634,.665,.034,.018,Sweep);
                if (Split)
                {
                    Patch(M,Black,1.,Sign*.706,Sign*.893,.234,.491,.031,.077);
                    Patch(M,Lens,1.,Sign*.728,Sign*.844,.293,.404,.04,.018);
                }
                Patch(M,Orange,1.,Sign*.882,Sign*.933,.711,.769,.037);
                if (Matrix)
                {
                    for (int I=0;I<4;I++)
                    {
                        double U=.548+I*.089;
                        Patch(M,Scarlet,-1.,Sign*U,Sign*(U+.042),.577,.794,.031,-.063);
                    }
                }
                else
                {
                    Patch(M,Scarlet,-1.,Sign*.474,Sign*.906,.614,.669,.033,.033,.251);
                    Patch(M,Scarlet,-1.,Sign*.729,Sign*.911,.689,.763,.035,.009,.194);
                }
                Patch(Stop,RedHot,-1.,Sign*.492,Sign*.88,.564,.688,.046,.034);
            }
        }
    }
    void Fascia()
    {
        const bool Tall=S.Has(TEXT("luxury"))||S.Has(TEXT("limousine"))||Utility;
        const bool Wide=Classic||S.Has(TEXT("retro"))||S.Lamp(TEXT("tower"));
        const double Aperture=Tall?.581:Wide?.491:.434;
        const double Lip=Tall?.21:Wide?.423:.13;
        const double Top=Tall?.892:Wide?.871:.569;
        if (!Electric)
        {
            Patch(M,Brightwork?Alloy:D.Trim,1.,-Aperture,Aperture,Lip,Top,.012,Wide?.034:-.112);
            Patch(M,Shadow,1.,-Aperture*.951,Aperture*.951,Lip+.035,Top-.038,.022,Wide?.034:-.112);
            if (S.Has(TEXT("luxury"))||S.Has(TEXT("limousine")))
            {
                for (int I=-10;I<=10;I++)
                    Patch(M,Alloy,1.,I*.046-.008,I*.046+.008,Lip+.041,Top-.041,.029,.016);
            }
            else
            {
                int Count=Utility?4:Classic?6:3;
                for (int I=1;I<=Count;I++)
                {
                    double V=Lerp(Lip,Top,double(I)/(Count+1));
                    const double Width=Aperture*.883;
                    Patch(M,Classic||Utility?Grey:Gun,1.,-Width,Width,V-.009,V+.009,.033);
                }
            }
        }
        if (Electric||Wide)
        {
            Patch(M,Carbon,1.,-.546,.546,.086,.298,.019,.053);
            Patch(M,Gun,1.,-.486,.486,.147,.182,.029);
        }
        if (!Wide&&!S.Lamp(TEXT("split")))
        {
            for (double Sign:{-1.,1.})
            {
                const double Edge=Tall?.655:.621;
                Patch(M,Black,1.,Sign*Edge,Sign*.899,.107,.423,.019,.114);
                for (int I=0;I<3;I++)
                    Patch(M,Gun,1.,Sign*(Edge-.009+I*.017),Sign*(.799+I*.021),.168+I*.078,.186+I*.078,.032);
            }
        }
        if (Brightwork||Utility||D.Kit)
        {
            const double V=Wide?.312:.089,Depth=Utility?.12:.064;
            for (double SideX:{-1.,1.})
            {
                auto Bumper=[&](double U,double Q){
                    const double Along=U*2.-1.;
                    return End(SideX,Along,V+.082*Q)+X*(SideX*Depth*(1.-.216*Q));};
                FFinish Metal=Brightwork?Bright:D.Kit==3?Ink:Carbon;
                M.Surface(Metal,30,1,Bumper,[&](double,double){return X*SideX;});
                for (double T:{0.,1.})
                    M.Surface(Metal,30,1,[&](double U,double Q){
                        return Bumper(U,T)-X*(SideX*Q*Depth*1.46);},[&](double,double){return Z*(T*2.-1.);});
            }
        }
        if (!Brightwork)
        {
            auto Splitter=[&](double U,double V){
                const double Along=(U*2.-1.)*.997;
                return End(1.,Along,V*.059)+P((1.-V)*(Race||D.Kit?.103:.048),Along*.037,-.006);};
            M.Surface(Carbon,28,1,Splitter,[](double,double){return X+Z;});
            M.Surface(Race||D.Kit?Ink:Carbon,28,1,[&](double U,double V){return Splitter(U,0.)-Z*V*.021;},
                [](double,double){return X;});
        }
        Patch(M,Black,-1.,-.794,.794,.038,.327,.017,-.028);
        if (!Brightwork)
        {
            for (int I=-3;I<=3;I++)
            {
                const P A0=End(-1.,I*.118,.111);
                M.Foil(Gun,A0-P(.109,0,.081),A0+P(.111,0,-.071),A0+P(.111,0,.074),A0+P(-.064,0,.069),.018,Y);
            }
        }
        if (!Electric&&!D.Options.Exhaust)
        {
            for (double Sign:{-1.,1.})
            {
                const int Count=Race||D.Kit>=2||S.Has(TEXT("hyper"))?2:1;
                for (int I=0;I<Count;I++)
                {
                    const double Size=FMath::Clamp(B*.063,.043,.079);
                    const P Center=End(-1.,Sign*(.662-I*.149),.164)+P(-.103,0,.019);
                    M.Tube(Alloy,Center+X*.26,Center,Size*.91,Size,16);
                    M.Rod(Shadow,Center,Center-X*.004,Size*.787,16);
                    auto& Jet=D.Add(Flame,Center);
                    Jet.Tube(Orange,-X*(Race?.681:.39),O,.008,Size*.763,9);
                    Jet.Tube(Ice,-X*.279,O,.001,Size*.886,9);
                }
            }
        }
        // A pressed, inset registration surround with built-up characters.
        if (!S.Has(TEXT("spare")))
            Registration::Fit(D,M,End(-1.,0.,D.Is(TEXT("fins"))?.538:.406)-X*.036,.908);
        for (double SideX:{-1.,1.})
        {
            const P Badge=End(SideX,0.,SideX>0.?.67:.837)+X*(SideX*.047);
            M.Block(Black,Badge,P(.016,.082,.082),FRotator(0,0,45));
            M.Block(Bright,Badge+X*(SideX*.011),P(.013,.055,.055),FRotator(0,0,45));
            M.Block(Ink,Badge+X*(SideX*.019),P(.012,.031,.031),FRotator(0,0,45));
        }
        Lamps();
    }
    void Chevron(double Sign,FFinish Finish,double U0,double U1,double V0,double V1,double Sweep,double Depth)
    {
        M.Surface(Finish,13,8,[&](double U,double V){
            const double T=Lerp(U0,U1,U)+(V-.5)*Sweep;
            const double Q=Lerp(V0,V1,V);
            return Side(T,Q,Sign)+Y*(Sign*Depth);},[&](double,double){return Y*Sign;});
    }
    void Numerals(double Sign,double Up,double Height,double Center)
    {
        RaceMark::Paint(M,Y*Sign,Carbon,S.Number?S.Number:27,[&](double U,double V,double Layer){
            const double T=Center+U*Height*Sign/A;
            const double Depth=Deck(T,1.).Z-Base;
            return Side(T,Up+V*Height/Depth,Sign)+Y*(Sign*(.044+Layer));
        });
    }
    void Panels()
    {
        const double Gap=(W-Tyre-.027)/A;
        const bool Slashes=D.Livery==3||S.Has(TEXT("slash"));
        const bool Stripe=D.Livery==1||D.Livery==2||S.Has(TEXT("stripe"))||S.Has(TEXT("oval"));
        const bool TwoTone=S.Has(TEXT("twoTone"))||S.Has(TEXT("trail"));
        const bool Vent=S.Has(TEXT("hyper"))||S.Has(TEXT("wedge"))||S.Has(TEXT("vent"))||D.Kit>2;
        const bool Wrap=Race||D.Livery==4;
        const bool Stretch=S.Has(TEXT("limousine"));
        const double Start=FMath::Max(-Gap,S.GlassRear+(S.Doors>=4?.05:.24));
        const double EndU=FMath::Min(Gap,S.GlassFront-.015);
        for (double Sign:{-1.,1.})
        {
            if (Brightwork||TwoTone||D.Livery==2)
            {
                const double Height=TwoTone?.337:.782;
                auto StripeSide=[&](double U,double V){
                    double T=U*1.938-.969;
                    const double Q=Lerp(Height,Height+(TwoTone?.214:.017),V);
                    return Side(T,FMath::Max(Q,Arch(T)+.035),Sign)+Y*(Sign*.008);};
                M.Surface(TwoTone||D.Livery==2?Ink:Alloy,74,1,StripeSide,[&](double,double){return Y*Sign;});
            }
            if (Slashes||Wrap||M.Entry)
            {
                if (Slashes||Wrap) Chevron(Sign,Ink,-Gap+.083,Gap-.131,.129,.312,.066,.014);
                for (int I=0;I<3&&(Slashes||Wrap);I++)
                {
                    double Rear=Gap-.183-I*.091;
                    Chevron(Sign,I==1?D.Trim:Ink,Rear-.039,Rear,.153,.946,.139,.019);
                }
                if (Wrap||M.Entry)
                {
                    const double Mid=-.049;
                    const double Height=FMath::Min3((Deck(Mid,1.).Z-Base)*.446,Gap*A*.627,.465);
                    const double Width=Height*.831/A;
                    Chevron(Sign,White,Mid-Width,Mid+Width,.228,.847,.037,.031);
                    Numerals(Sign,.533,Height,Mid);
                    for (int I=0;I<4;I++)
                    {
                        double T=-Gap+.024+I*Gap*.334;
                        Chevron(Sign,I%2?Ink:Carbon,T,T+Gap*.24,.087,.131,.01,.026);
                    }
                }
            }
            const int Count=Stretch?3:S.Doors>=4?2:1;
            for (int I=0;I<=Count;I++)
            {
                const double T=Lerp(Start,EndU,double(I)/Count);
                auto Seam=[&](double U,double V){
                    const double TX=T-.031*(1.-V);
                    return Side(TX+.004*(U-.5),Lerp(FMath::Max(.117,Arch(TX)),.981,V),Sign)+Y*(Sign*.013);};
                M.Surface(Gun,1,11,Seam,[&](double,double){return Y*Sign;});
                if (I==Count||Race) continue;
                const double Position=T+.052;
                const P Handle=Side(Position,.829,Sign)+Y*Sign*.016;
                M.Press(Brightwork?Alloy:D.Kit==4?Ink:Carbon,Handle,P(.154,.029,.027),.009);
                if (Brightwork) M.Rod(Black,Handle-Y*(Sign*.023),Handle+Y*(Sign*.018),.009);
            }
            if (Vent)
            {
                Chevron(Sign,Carbon,-Gap+.044,-Gap+.166,.236,.824,-.084,.024);
                Chevron(Sign,Black,-Gap+.098,-Gap+.174,.283,.759,-.037,.032);
                for (int I=0;I<3;I++)
                {
                    double At=.312+I*.117;
                    Chevron(Sign,Grey,-Gap+.091,-Gap+.144,At,At+.017,.007,.041);
                }
            }
            if (Stripe)
            {
                auto Bands=[&](FFinish F,double Offset,double Breadth)
                {
                    const double Spans[]={-1.,S.GlassRear,S.GlassFront,1.};
                    for (int Panel=0;Panel<3;Panel++)
                    {
                        FMesh& DeckMesh=Panel==1?G:Panel==2?*FrontDeck:*RearDeck;
                        DeckMesh.Surface(F,34,2,[&](double U,double V){
                            return Deck(Lerp(Spans[Panel],Spans[Panel+1],U),Sign*(Offset+V*Breadth))+Z*.006;
                        },[](double,double){return Z;});
                    }
                    if (!Open&&!Electric&&!S.Has(TEXT("glass")))
                        M.Surface(F,13,2,[&](double U,double V){
                            return Roof(U,Sign*(Offset+V*Breadth)/S.Cabin)+Z*.009;},[](double,double){return Z;});
                };
                Bands(Ink,.041,.162);
                Bands(D.Livery==2?Grey:Ink,.234,.021);
            }
            if (S.Has(TEXT("hood"))||D.Kit>=3||Race)
            {
                for (int I=0;I<4;I++)
                {
                    const double T=S.GlassFront+.057+I*.043;
                    FrontDeck->Surface(Carbon,2,6,[&](double U,double V){
                        return Deck(T+.028*U-.038*V,Sign*(.281+V*.211))+Z*(.009+U*.016);},[](double,double){return Z;});
                }
            }
        }
    }
    void Aero()
    {
        const int Mode=D.Kit==1?1:D.Kit==2?2:D.Kit==3?3:D.Kit>=4?4:S.Wing;
        if (!Mode) return;
        const bool Hatch=Mode==4&&S.GlassRear<-.819;
        const double Width=B*(Mode==3?1.023:Mode==4?.891:.806);
        const double Back=Hatch?S.RoofRear*A-.131:-A*.938;
        const double Span=Hatch?.267:Mode==1?.114:Mode==2?.179:.241;
        const double Rise=Hatch?.039:Mode==1?.073:Mode==2?.239:Mode==3?.453:.363;
        const double Level=Hatch?Roof(.04,0).Z+Rise:Deck(-.931,.944).Z+Rise+.063;
        if (Mode==1)
        {
            for (int I=0;I<14;I++)
            {
                auto Edge=[&](int J,double Depth){
                    double V=(J/7.-1.)*.874;
                    return Deck(-.897-.087*Depth,V)+Z*(.018+Depth*.071);};
                M.Foil(Paint,Edge(I,1.),Edge(I,0.),Edge(I+1,0.),Edge(I+1,1.),.043);
            }
            return;
        }
        for (double Sign:{-1.,1.})
        {
            const double SpanY=Sign*(Mode==3?.512:.761);
            const P Anchor=Hatch?Roof(.037,SpanY):Deck(-.875,SpanY);
            const P Foot(Back+.018,Anchor.Y,Level-.012);
            M.Foil(Mode==2?Paint:Carbon,Anchor-X*.076,Anchor+X*.058,Foot+X*.048,Foot-X*.041,.033,Y);
            if (Mode>=3&&!Hatch)
            {
                const P Center(Back,Sign*Width,Level);
                M.Foil(D.Kit>=3?Ink:Paint,Center-P(Span*.601,0,.023),Center+P(Span*.646,0,-.072),
                    Center+P(Span*.476,0,.049),Center+P(-Span*.619,0,.121),.023,Y);
            }
        }
        auto Plane=[&](double U,double V){
            return P(Back+Span*(U-.5)+.069*V*V,Width*V,Level+.029*V*V-.046*U+.015*FMath::Sin(Half*U));};
        for (int I=0;I<16;I++)
        {
            const double V=I*.125-1.;
            M.Foil(Mode==2||Hatch?Paint:Carbon,Plane(0.,V),Plane(1.,V),Plane(1.,V+.125),Plane(0.,V+.125),.034);
        }
        M.Surface(Ink,16,1,[&](double U,double V){return Plane(0.,U*2.-1.)+P(-.003,0,.028*(V-.5));},
            [](double,double){return -X;});
    }
    void Cargo()
    {
        const bool Baja=S.Has(TEXT("baja"));
        const bool Bed=Baja||S.Has(TEXT("truck"));
        const bool Spare=S.Has(TEXT("spare"));
        auto Wheel=[&](P Center,P Axis,double Radius)
        {
            P U,V;
            Axis.FindBestAxisVectors(U,V);
            M.Ring(Rubber,Center,Axis,Radius*.749,.252*Radius,26,8);
            M.Rod(Grey,Center-Axis*Radius*.319,Center+Axis*Radius*.319,Radius*.516,20);
            M.Rod(Gun,Center-Axis*Radius*.327,Center+Axis*Radius*.327,Radius*.411,20);
            M.Rod(Alloy,Center-Axis*Radius*.347,Center+Axis*Radius*.347,Radius*.193,16);
            for (int I=0;I<6;I++)
            {
                const P Spoke=U*FMath::Cos(Tau*I/6.)+V*FMath::Sin(Tau*I/6.);
                M.Bar(Grey,Center+Axis*.34*Radius,Center+(Spoke*.48+Axis*.34)*Radius,Radius*.141,.023);
            }
        };
        if (Bed)
        {
            auto Liner=[&](double U,double V){
                return Deck(Lerp(-.958,S.GlassRear-.051,U),V*.723)+Z*.016;};
            M.Surface(Black,24,17,[&](double U,double V){return Liner(U,V*2.-1.);},[](double,double){return Z;});
            for (int I=-6;I<=6;I++)
                M.Surface(Gun,24,1,[&](double U,double V){return Liner(U,I*.138+.022*V)+Z*.011;},[](double,double){return Z;});
            const P Tail=Liner(0,0),Front=Liner(1.,0.);
            for (double Sign:{-1.,1.})
            {
                auto Edge=[&](double U,double V){return Liner(U,Sign)+Z*(.177*V);};
                M.Surface(Carbon,24,1,Edge,[&](double,double){return -Y*Sign;});
                M.Surface(Paint,24,1,[&](double U,double V){return Edge(U,V)+Y*(Sign*.044);},[&](double,double){return Y*Sign;});
                M.Surface(Carbon,24,1,[&](double U,double V){return Edge(U,1.)+Y*(Sign*.044*V);},[](double,double){return Z;});
                for (int I=0;I<4;I++)
                {
                    const P Link=Edge(.041+I*.293,1.);
                    M.Press(Alloy,Link,P(.112,.065,.037),.011);
                }
                const P Back=Edge(.318,.886),BaseR=Edge(.96,.041);
                const P Top=BaseR+P(-.14,-Sign*.116,H-BaseR.Z-.134);
                M.Rod(Baja?Ink:Gun,Back,Top,.046,10);
                M.Rod(Baja?Ink:Gun,BaseR,Top,.046,10);
                M.Rod(Baja?Ink:Gun,Top,Top*P(1,0,1),.046,10);
                if (Baja)
                {
                    const P Hub0=Liner(.377,Sign*.373)+Z*(R*.343);
                    Wheel(Hub0,P(-.227,0,.974).GetSafeNormal(),R*.921);
                    M.Bar(Amber,Liner(.043,Sign*.69)+Z*.033,Hub0+P(0,0,R*.336),.046,.024);
                    M.Bar(Amber,Hub0+P(0,0,R*.336),Liner(.811,Sign*.691),.046,.024);
                    M.Rod(Carbon,Top,Liner(.475,-Sign*.731)+Z*.045,.031);
                }
            }
            M.Press(Paint,Tail+Z*.079,P(.086,B*1.395,.179),.031);
            M.Press(Gun,Tail+P(-.045,0,.106),P(.023,.184,.051),.01);
            M.Press(Carbon,Front+Z*.072,P(.106,B*1.258,.179),.041);
            if (S.Has(TEXT("service")))
            {
                M.Press(Alloy,Front+P(-.29,0,.177),P(.49,B*1.22,.301),.04);
                M.Press(Gun,Front+P(-.29,0,.298),P(.531,B*1.24,.063),.02);
                for (double Sign:{-1.,1.})
                    M.Press(Carbon,Front+P(-.542,Sign*.371,.229),P(.046,.121,.067),.017);
            }
        }
        if (Spare)
        {
            const P Center=End(-1.,0.,.793)-X*(R*.363);
            Wheel(Center,-X,R);
            M.Rod(Gun,Center+X*.25,Center-X*.14,.125,12);
            M.Press(Paint,Center-X*.161,P(.061,.411,.173),.019);
            Registration::Fit(D,M,Center-X*.214,.89);
        }
        if (S.Has(TEXT("camp"))||S.Has(TEXT("spare")))
        {
            const P Top=Roof(.424,0.)+Z*.108;
            const double Length=A*(S.RoofFront-S.RoofRear)*.786;
            const double Width=B*S.Cabin*.846;
            M.Press(Gun,Top,P(Length,Width*2.,.061),.023);
            for (double Sign:{-1.,1.})
            {
                for (int I=0;I<3;I++)
                {
                    const P Pin=Top+P((I-1)*Length*.481,Sign*Width,0);
                    M.Rod(Carbon,Pin,Pin+Z*.109,.016);
                }
                M.Rod(Carbon,Top+P(Length*.481,Sign*Width,.109),Top+P(-Length*.481,Sign*Width,.109),.021);
            }
            M.Press(FFinish(121,110,77,EMat::Matte),Top+P(-Length*.191,0,.129),P(Length*.433,Width*1.68,.206),.061,.666);
            for (double SideY:{-1.,1.})
                M.Press(Rubber,Top+P(-Length*.191,SideY*.277,.132),P(Length*.439,.043,.219),.048,.675);
        }
        const P Low=End(1.,0.,.176)+X*.133;
        const double Beam=Utility?.637:.576;
        M.Rod(Gun,Low-Y*Beam*B,Low+Y*Beam*B,.069);
        for (double Sign:{-1.,1.})
        {
            const P BaseR=Low+Y*(Beam*B*Sign);
            const P High=BaseR+P(-.046,0,S.Has(TEXT("trail"))||D.Is(TEXT("uterally"))?.174:.254);
            M.Rod(Carbon,BaseR,High,.047);
            M.Rod(Carbon,High,High-Y*(Beam*B*Sign),.043);
            M.Rod(Gun,BaseR,BaseR-X*.326,.05);
            M.Ring(Amber,BaseR+P(.042,-Sign*.057,-.068),X,.046,.013,12);
        }
        if (Baja)
        {
            const P Strip=Roof(.846,0.)+Z*.039;
            M.Press(Gun,Strip,P(.149,B*1.248,.124),.011);
            for (int I=-6;I<=6;I++)
                M.Block(Ice,Strip+P(.081,I*.089*B,.004),P(.026,.061*B,.069));
            for (double Sign:{-1.,1.})
            {
                const P Fender=Side(-.588,.818,Sign);
                M.Rod(Gun,Fender,Fender+P(-.196,0,.921),.009,6);
                M.Sphere(Orange,Fender+P(-.196,0,.921),P(.019,.019,.031),8);
            }
        }
    }
    void Pursuit()
    {
        const P Strip=Roof(.51,0.)+Z*.081;
        M.Press(Carbon,Strip,P(.257,B*1.29,.081),.023);
        FMesh& Blue=D.Add(BeaconBlue);
        FMesh& Crimson=D.Add(BeaconRed);
        const FFinish Azure(33,104,255,EMat::Neon);
        for (double Sign:{-1.,1.})
        {
            const P Center=Strip+P(0,Sign*B*.308,.041);
            M.Press(White,Center,P(.223,B*.581,.053),.012);
            M.Block(Carbon,Strip+P(0,Sign*B*.522,-.049),P(.11,.072,.101));
            FMesh& Light=Sign>0.?Blue:Crimson;
            const FFinish Glow=Sign>0.?Azure:RedHot;
            Light.Press(Glow,Center,P(.231,B*.597,.067),.02);
            const P Nose=End(1.,Sign*.391,.336);
            Light.Block(Glow,Nose+X*.053,P(.039,.146,.043));
            const P Back=End(-1.,Sign*.407,.718);
            Light.Block(Glow,Back-X*.059,P(.041,.147,.039));
            Chevron(Sign,White,-.348,.353,.314,.676,.043,.025);
            for (int I=0;I<4;I++)
                Chevron(Sign,I%2?Ink:Carbon,-.307+I*.092,-.254+I*.092,.337,.647,.086,.037);
            const P Shield=Side(.168,.501,Sign)+Y*(.041*Sign);
            M.Block(Amber,Shield,P(.147,.041,.147),FRotator(45,0,0));
            M.Block(Gun,Shield+Y*(.023*Sign),P(.1,.017,.1),FRotator(45,0,0));
        }
    }
    void Gravel()
    {
        const bool Ute=D.Is(TEXT("uterally")),Safari=D.Is(TEXT("liftback"));
        const bool Wedge=D.Is(TEXT("groupb")),Buggy=D.Is(TEXT("desertEV"));
        if (!Ute&&!Safari&&!Wedge&&!Buggy) return;
        // A passing lamp and separate main beam leave a readable pair of
        // rings at night even when the lenses throw a single pool of light.
        auto Lamp=[&](P Base,double Radius,bool AmberBeam){
            M.Rod(Carbon,Base-X*.079,Base+X*.033,Radius*1.168,16);
            M.Rod(Alloy,Base+X*.029,Base+X*.051,Radius,16);
            M.Rod(AmberBeam?FFinish(255,198,93,EMat::Lamp):Ice,
                Base+X*.052,Base+X*.067,Radius*.906,18);
            M.Ring(Gun,Base+X*.07,X,Radius*.667,.008,18,5);
            M.Rod(Carbon,Base-X*.046,Base-X*.041-Z*Radius*1.759,.027);};
        auto Spare=[&](P Center,P Axis,double Radius){
            M.Ring(Rubber,Center,Axis,Radius*.759,Radius*.255,26,8);
            M.Rod(Grey,Center-Axis*Radius*.239,Center+Axis*Radius*.239,Radius*.524,18);
            M.Rod(Carbon,Center+Axis*Radius*.233,Center+Axis*Radius*.257,Radius*.42,18);
            M.Rod(Grey,Center+Axis*Radius*.251,Center+Axis*Radius*.264,Radius*.172,14);};
        for (double Sign:{-1.,1.})
        {
            for (double Axle:{-W,W})
            {
                const P BaseR=Side((Axle-Tyre)/A,.079,Sign);
                const P Flap=BaseR-Y*Sign*.143-Z*.09;
                M.Press(Charcoal,Flap,P(.061,.331,.292),.014);
                M.Bar(Ink,Flap+P(-.033,-.153,-.089),Flap+P(-.033,.153,-.089),.013,.039);
            }
            if (Safari||Ute)
            {
                const P Stopper=End(-1.,Sign*.581,.218);
                M.Ring(Amber,Stopper-P(.117,0,.063),X,.051,.013,14,5);
                M.Rod(Gun,Stopper-P(.117,0,.028),Stopper+X*.031,.02);
            }
            if (Safari)
            {
                const P BaseR=End(1.,Sign*.544,.343)+X*.149;
                const P Arch=BaseR+P(-.151,0,.399);
                M.Rod(Black,BaseR,Arch,.031);
                M.Rod(Gun,Arch,Arch*P(1.,0.,1.),.034);
                M.Rod(Gun,BaseR,BaseR*P(1.,0.,1.),.044);
                M.Rod(Carbon,BaseR,BaseR-X*.396,.053);
                for (int I=0;I<2;I++)
                    Lamp(Arch+P(.051,Sign*(-.336+I*.229),.043),.101,I==0);
                const P Top=Roof(.36,Sign*.756);
                M.Rod(Gun,Top,Top+Z*.131,.018);
                const P Foot=Roof(.697,Sign*.716);
                M.Rod(Gun,Foot,Foot+Z*.158,.018);
            }
            if (Wedge||Buggy)
            {
                const P Start=Side(-.273,.929,Sign);
                const P Back=Side(-.461,.947,Sign);
                const double Rise=Wedge?.281:.219;
                M.Loft(Paint,{{Back.X-.221,Back.Z+.039,.111,.09,Sign*.769},
                    {Back.X,Back.Z+Rise*.544,.193,Rise*.687,Back.Y-Sign*.11},
                    {Start.X,Start.Z+Rise*.421,.174,Rise*.661,Start.Y-Sign*.061}},.433,18);
                const P Mouth=Start+P(.011,-Sign*.061,Rise*.469);
                M.Press(Shadow,Mouth,P(.044,.292,Rise*.946),.019,.397);
                for (int I=-1;I<=1;I++)
                    M.Bar(Grey,Mouth+P(.023,Sign*.124,I*.049),Mouth+P(.023,-Sign*.124,I*.049),.017,.017);
                const P Rear=Deck(-.841,Sign*.804);
                for (int I=0;I<3;I++)
                {
                    const double At=-.551-I*.091;
                    const P Top=Deck(At,Sign*.804);
                    M.Bar(Carbon,Top+P(-.016,Sign*.126,-.027),Top+P(.037,-Sign*.123,.033),.074,.059);
                }
                if (Buggy)
                {
                    M.Rod(Carbon,Rear,Roof(.069,Sign*.973),.044,10);
                    M.Rod(Grey,Rear,Deck(-.481,Sign*.681),.037);
                    const P SideStep=Side(-.353,.016,Sign);
                    M.Rod(Carbon,SideStep,Side(.279,.016,Sign),.051);
                    M.Rod(Ink,SideStep+P(0,Sign*.061,.039),Side(.279,.014,Sign)+P(0,Sign*.061,.039),.016);
                }
            }
        }
        if (Ute)
        {
            const P SpareCenter=Deck(-.684,0)+Z*.125;
            Spare(SpareCenter,Z,R);
            for (double Sign:{-1.,1.})
            {
                M.Bar(Amber,SpareCenter+P(-.217,Sign*.011,.101),Deck(-.813,Sign*.693)+Z*.131,.033,.041);
                M.Bar(Amber,SpareCenter+P(.217,Sign*.011,.101),Deck(-.419,Sign*.693)+Z*.117,.033,.041);
                M.Bar(Amber,SpareCenter+P(-.214,Sign*.011,.101),SpareCenter+P(.214,Sign*.011,.101),.029,.031);
            }
            const P KitBox=Deck(-.347,0)+Z*.127;
            M.Press(Red,KitBox,P(.299,.677,.207),.036);
            M.Press(Gun,KitBox+Z*.097,P(.316,.686,.047),.014);
        }
        if (Safari)
        {
            const P Center=Roof(.441,0.)+Z*.121;
            M.Press(Gun,Center,P(.924,1.139,.061),.017);
            const P Pack=Center+P(-.051,-.123,.138);
            Spare(Pack,Z,R);
            M.Bar(Amber,Pack+P(-.399,0,.116),Pack+P(.399,0,.116),.061,.027);
            M.Press(Amber,Center+P(0,.389,.141),P(.687,.247,.213),.052);
            for (double Sign:{-1.,1.})
            {
                M.Bar(Amber,Pack+P(Sign*.399,0,.116),Pack+P(Sign*.399,0,-.124),.061,.027);
                M.Bar(Rubber,Center+P(Sign*.213,.264,.254),Center+P(Sign*.213,.521,.254),.067,.029);
                M.Bar(Rubber,Center+P(Sign*.213,.521,.254),Center+P(Sign*.213,.521,.029),.067,.027);
                M.Rod(Carbon,Center+P(.434,Sign*.52,.041),Center+P(.434,Sign*.52,.183),.021);
                Lamp(Center+P(.437,Sign*.417,.149),.081,false);
            }
            M.Bar(Carbon,Center+P(.437,-.519,.174),Center+P(.437,.519,.174),.071,.073);
        }
        if (Wedge)
        {
            const P Top=Roof(.413,0.);
            M.Loft(Paint,{{Top.X-.371,Top.Z-.023,.15,.041},{Top.X-.083,Top.Z+.021,.199,.078},
                {Top.X+.203,Top.Z+.067,.24,.089}},.374,16);
            M.Press(Black,Top+P(.211,0,.076),P(.029,.397,.094),.012);
            const P Arch=Deck(-.583,0.)+Z*.098;
            M.Press(Carbon,Arch,P(.41,.969,.319),.061,.47);
            for (int I=0;I<7;I++)
            {
                const P Center=Arch+P(-.079-I*.096,0,.161-.039*I);
                M.Bar(Ink,Center-Y*.466,Center+Y*.466,.139,.051);
            }
            for (double Sign:{-1.,1.})
            {
                const P Center=Arch+P(-.073,Sign*.451,.134);
                M.Foil(Paint,Center+P(-.623,0,-.209),Center+P(.214,0,-.129),
                    Center+P(.127,0,.097),Center+P(-.614,0,-.134),.061,Y);
            }
        }
    }
    void Arena()
    {
        // A riveted plate belt, point-welded mesh and braced crash rails are
        // fitted to the body surfaces so they deform with the steel shell.
        const FFinish Dirt(83,44,24,EMat::Matte),Primer(158,163,152,EMat::Matte);
        const double StopRail=B*.844;
        for (double Face:{-1.,1.})
        {
            const double At=(A+.093)*Face;
            M.Press(Gun,P(At,0,.401),P(.174,1.883*B,.199),.031,.493);
            M.Bar(Grey,P(At+Face*.091,-StopRail,.484),P(At+Face*.091,StopRail,.484),.017,.019);
            for (int I=-6;I<=6;I++)
            {
                const P Bolt(At+Face*.094,I*.139,.392);
                M.Rod(Black,Bolt-X*.009,Bolt+X*.009,.027,8);
                M.Rod(Alloy,Bolt-X*.014,Bolt+X*.014,.017,6);
            }
            for (double Sign:{-1.,1.})
            {
                const P Catch(At,.506*Sign,.431);
                M.Bar(Grey,Catch+P(-.174*Face,0,-.063),Catch+Z*.329,.077,.074);
                M.Bar(Gun,Catch+P(.071*Face,0,-.174),Catch+Z*.336,.126,.131);
                M.Ring(Ink,Catch+P(.117*Face,Sign*.126,-.084),X,.059,.018,14,5);
                for (int I=0;I<3;I++)
                {
                    const P Dash(At+.093*Face,(.596+I*.111)*Sign,.376);
                    M.Bar(Ink,Dash+P(0,0,.077),Dash+P(0,Sign*.093,-.071),.011,.053);
                }
            }
        }
        for (double Sign:{-1.,1.})
        {
            const double Span=Sign*(B+.051);
            for (double Q:{.186,.874})
            {
                P First=Side(-.394,Q,Sign)+Y*.05*Sign;
                P Last=Side(.393,Q,Sign)+Y*.05*Sign;
                M.Bar(Grey,First,Last,.073,.059);
                for (int K=0;K<=8;K++)
                {
                    const P Bolt=FMath::Lerp(First,Last,K*.125);
                    M.Rod(Gun,Bolt+Y*.033*Sign,Bolt+Y*.046*Sign,.019,6);
                }
            }
            M.Bar(Gun,P(-1.053,Span,.271),P(1.056,Span,.271),.119,.093);
            for (double Begin:{.081,.389,.693})
            {
                for (double Height:{.104,.941})
                {
                    M.Bar(Carbon,Pane(Begin,Sign,Height),Pane(Begin+.221,Sign,.997-Height),.046,.058);
                    M.Bar(Grey,Pane(Begin,Sign,Height)+Y*.027*Sign,Pane(Begin+.221,Sign,.997-Height)+Y*.027*Sign,.017,.021);
                }
            }
            for (double U:{-.817,-.37,.359,.826})
            {
                const double Start=U-.037;
                Chevron(Sign,Primer,Start,U,.556,.699,-.034,.056);
                Chevron(Sign,Dirt,Start-.01,U+.009,.471,.527,.036,.048);
            }
            const P Pipe=Deck(.444,.636*Sign);
            M.Bar(Gun,Pipe-Z*.133,Pipe+Z*.144,.137,.144);
            for (int I=0;I<3;I++)
            {
                const P Base0=Pipe+P((I-1)*.131,0,.069);
                const P Tip=Base0+P(-.093,.051*Sign,.244);
                M.Rod(Grey,Base0-Z*.107,Tip,.057,12);
                M.Rod(Carbon,Tip,Tip+Z*.009,.047,12);
            }
            for (int I=0;I<7;I++)
            {
                const double T=.111+.124*I;
                M.Rod(Gun,Pane(0,T*Sign,.033),Pane(0,T*Sign,.989),.018);
            }
            M.Bar(Gun,Roof(.203,Sign*.717),Roof(.443,Sign*.167)+Z*.146,.057,.069);
        }
        const P Marker=Roof(.403,0.)+Z*.183;
        M.Press(Carbon,Marker,P(.618,.063,.333),.019);
        for (double Sign:{-1.,1.})
        {
            const P Face=Marker+Y*.038*Sign;
            M.Bar(Ink,Face-X*.289-Z*.139,Face+X*.289-Z*.139,.011,.041);
            M.Bar(Ink,Face-X*.289+Z*.139,Face+X*.289+Z*.139,.011,.041);
            HistoricGrid::Number(M,Face,Y*Sign,Z,.157,42,Black);
        }
    }
    void Roadster()
    {
        const double Seat=D.Eye.X;
        const double Spacing=B*S.Cabin*.747;
        const P Rear(Seat-.333,0,H+.023);
        M.Rod(Ink,Rear-Y*Spacing,Rear+Y*Spacing,.041,12);
        for (double Sign:{-1.,1.})
        {
            const P Corner=Rear+Y*Spacing*Sign;
            const P Anchor=Deck(-.648,Sign*.638);
            M.Rod(Ink,Corner,Corner-Z*.526,.044,12);
            M.Rod(Ink,Corner,Anchor,.043,12);
            M.Rod(Carbon,Corner,Rear-P(0,Spacing*.946*Sign,.457),.033,10);
            M.Press(Gun,Anchor,P(.22,.16,.066),.024);
            M.Rod(Black,Corner+Z*.011,Corner+P(.221,.074*Sign,-.399),.036);
            const P SidePipe(-.636,(B+.021)*Sign,.206);
            M.Bar(Carbon,P(-.706,.891*Sign,.178),P(.689,.893*Sign,.171),.142,.136);
            for (double Y0:{-.061,.061})
            {
                const P Tail=SidePipe+X*Y0;
                M.Rod(Grey,Tail-Y*.181*Sign,Tail,.053,16);
                M.Rod(Shadow,Tail,Tail+Y*.011*Sign,.044,14);
            }
            const P Coupler(A+.081,.453*Sign,.303);
            M.Rod(Alloy,Coupler,Coupler-Y*.17*Sign,.067,16);
            M.Rod(Alloy,Coupler,Coupler+P(-.287,.157*Sign,.114),.061,14);
            M.Rod(Ink,Coupler,Coupler-Y*.051*Sign,.071,14);
            M.Rod(Carbon,P(A+.052,.497*Sign,.213),P(A-.106,.734*Sign,.139),.034);
            for (int K=0;K<4;K++)
            {
                const P Vent=Deck(.437+.057*K,.534*Sign);
                M.Bar(Carbon,Vent-Y*.119*Sign+Z*.014,Vent+Y*.149*Sign+Z*.031,.056,.024);
            }
            for (double U:{-W/A,W/A})
            {
                for (int K=0;K<8;K++)
                {
                    const double T=.317+K*.356;
                    const double F=U+FMath::Cos(T)*(Tyre+.061)/A;
                    const P Rivet(F*A,Flank(F)*Sign,R+(Tyre+.071)*FMath::Sin(T));
                    M.Rod(Alloy,Rivet-Y*.044*Sign,Rivet+Y*.036*Sign,.014,6);
                }
            }
        }
        M.Press(Grey,P(A+.039,0,.304),P(.127,.753,.193),.034);
        for (int I=-3;I<=3;I++)
            M.Bar(Black,P(A+.111,-.326,.306+.021*I),P(A+.111,.326,.306+.021*I),.011,.009);
        for (double Sign:{-1.,1.})
            M.Bar(Alloy,P(A+.114,Sign*.237,.226),P(A+.114,Sign*.237,.374),.014,.022);
    }
    void Options()
    {
        if (D.Is(TEXT("lowute"))) DriftBed();
        else if (D.Is(TEXT("etouring"))) TouringEV();
        else if (D.Is(TEXT("midcompact"))) MidHatch();
        else if (D.Is(TEXT("turbokei"))) TurboKei();
        else if (D.Is(TEXT("activeev"))) ActiveWing();
        else if (D.Is(TEXT("cabriosaloon"))) Parade();
        else if (D.Is(TEXT("wingmuscle"))) Ironclad();
        else if (D.Is(TEXT("spinegt"))) Savile();
        else if (D.Is(TEXT("responsewagon"))) Medic();
        if (S.Has(TEXT("derby"))) Arena();
        if (Open&&S.Has(TEXT("drift"))) Roadster();
        if (Utility) Cargo();
        if (S.Has(TEXT("pursuit"))) Pursuit();
        const bool Rally=S.Has(TEXT("rally"))||S.Has(TEXT("trail"));
        const bool Taxi=S.Has(TEXT("taxi"));
        if (Rally)
        {
            for (double U:{-.382,-.121,.121,.382})
                Roundel(1.,U,.653,.101);
            for (double Sign:{-1.,1.})
            {
                const P Attachment=Side((-W-Tyre)/A,.139,Sign);
                M.Block(Ink,Attachment-Y*(Sign*.121)-Z*.061,P(.034,.261,.238));
                const P Hinge=Roof(.241,Sign*.61);
                M.Bar(Gun,Hinge,Hinge+Z*.115,.042,.043);
            }
            const P Center=Roof(.241,0.)+Z*.09;
            M.Press(Carbon,Center,P(.117,B*1.13,.087),.016);
            for (int I=-5;I<=5;I++)
                M.Block(Ice,Center+P(.063,I*B*.097,0),P(.014,B*.071,.049));
        }
        if (S.Has(TEXT("blower")))
        {
            const P Top=Deck(.586,0.);
            M.Press(Grey,Top+Z*.082,P(.493,.398,.207),.053);
            M.Loft(Alloy,{{Top.X-.181,Top.Z+.166,.141,.039},{Top.X+.141,Top.Z+.249,.227,.073},
                {Top.X+.247,Top.Z+.251,.229,.079}},.52,16);
            for (double Sign:{-1.,0.,1.})
            {
                const P V=Top+P(.244,Sign*.143,.25);
                M.Rod(Shadow,V-X*.007,V+X*.012,.057,14);
                M.Rod(Red,V+X*.009,V+X*.018,.048,14);
            }
        }
        if (Taxi)
        {
            const P Marker=Roof(.497,0.)+Z*.071;
            M.Press(Amber,Marker,P(.192,.446,.159),.026);
            for (int I=-2;I<=2;I++)
                M.Block(Black,Marker+P(.097,I*.063,0),P(.014,.044,.067));
            for (int I=0;I<16;I++)
                for (double Sign:{-1.,1.})
                {
                    const double T=-.333+I*.041;
                    Chevron(Sign,Black,T,T+.041,.527+(I%2)*.122,.649+(I%2)*.122,0.,.02);
                }
        }
        if (S.Has(TEXT("oval"))||S.Has(TEXT("touring")))
        {
            for (double Sign:{-1.,1.})
            {
                for (int I=0;I<8;I++)
                {
                    double U=.421+I*.067;
                    M.Bar(Rubber,Pane(U,Sign,.067)+Y*Sign*.011,Pane(U,Sign,.921)+Y*Sign*.011,.013,.014);
                }
                for (int I=1;I<4;I++)
                {
                    for (int J=0;J<4;J++)
                    {
                        const double U=.436+J*.119;
                        M.Bar(Rubber,Pane(U,Sign,I*.231)+Y*Sign*.013,Pane(U+.119,Sign,I*.231)+Y*Sign*.013,.013,.016);
                    }
                }
            }
        }
    }
    void DriftBed()
    {
        const P Core=Deck(-.684,0.)+Z*.193;
        M.Press(Gun,Core,P(.573,.421,.324),.091,.623);
        M.Rod(Carbon,Core+Z*.151,Core+Z*.231,.183,20);
        M.Ring(Bright,Core+Z*.226,Z,.171,.014,20,6);
        for (double Sign:{-1.,1.})
        {
            const P Tank=Deck(-.614,.441*Sign)+Z*.187;
            M.Rod(Bright,Tank-X*.317,Tank+X*.317,.134,18);
            M.Sphere(Bright,Tank-X*.32,P(.119,.132,.132),14);
            M.Sphere(Bright,Tank+X*.32,P(.119,.132,.132),14);
            for (double U:{-.181,.181})
            {
                const P Fix=Tank+X*U;
                M.Ring(Carbon,Fix,X,.131,.023,22,6);
                M.Press(Gun,Fix-Z*.127,P(.069,.269,.181),.024);
            }
            M.Rod(Ink,Tank+X*.41,Tank+X*.463,.043,10);
            M.Bar(Alloy,Tank+X*.457,Core+P(.11,0,.173),.036,.037);
            const P Exhaust=Side(-.349,.131,Sign);
            M.Tube(Carbon,Exhaust-Y*.107*Sign,Exhaust+Y*.117*Sign,.069,.081,16);
            M.Rod(Black,Exhaust+Y*.11*Sign,Exhaust+Y*.129*Sign,.063,16);
            const P Toe=End(1.,Sign*.649,.113);
            M.Foil(Carbon,Toe-X*.214,Toe+X*.231,Toe+P(.191,Sign*.419,.021),Toe+P(-.291,Sign*.356,.046),.031);
            M.Rod(Bright,Toe+P(.186,Sign*.331,.049),End(1.,Sign*.776,.523),.011);
            for (int I=0;I<4;I++)
            {
                const P Slit=Deck(.536+.051*I,Sign*.477);
                M.Bar(Gun,Slit-Y*.113*Sign+Z*.021,Slit+Y*.176*Sign+Z*.067,.057,.041);
            }
        }
    }
    void TouringEV()
    {
        const P Crown=Roof(.37,0.);
        M.Loft(Ink,{{Crown.X-.327,Crown.Z+.041,.191,.047},
            {Crown.X+.041,Crown.Z+.057,.264,.059},{Crown.X+.193,Crown.Z+.043,.257,.061}},.433);
        M.Press(Black,Crown+P(.196,0,.061),P(.028,.424,.073),.017,.433);
        for (double Sign:{-1.,1.})
        {
            const P Vent=End(-1.,Sign*.446,.231);
            M.Press(Carbon,Vent-X*.017,P(.071,.491,.146),.034,.456);
            for (int K=0;K<7;K++)
                M.Bar(K%2?Gun:Ink,Vent+P(-.063,Sign*(K*.066-.193),-.049),
                    Vent+P(-.064,Sign*(K*.066-.193),.059),.017,.017);
            M.Bar(Ice,Vent+P(-.067,-.237,.074),Vent+P(-.061,.24,.074),.019,.017);
            const P Gurney=End(1.,Sign*.847,.164);
            for (int K=0;K<2;K++)
            {
                const P C=Gurney+Z*.122*K;
                M.Foil(Ink,C-X*.133,C+X*.149,C+P(-.019,Sign*.269,.041),
                    C+P(-.323,Sign*.271,.057),.023);
            }
            for (int K=0;K<5;K++)
            {
                const P C=Deck(.603+.041*K,Sign*.743);
                M.Bar(Carbon,C-Y*.089*Sign+Z*.017,C+Y*.14*Sign+Z*.011,.029,.026);
            }
            auto Edge=[&](double U,double V){return Side(Lerp(-.338,.337,U),.076,Sign)+Y*Sign*(.009+.081*V);};
            M.Surface(Carbon,21,2,Edge,[](double,double){return Z;});
            M.Surface(Ice,21,1,[&](double U,double V){return Edge(U,1.)-Z*(.021*V);},
                [&](double,double){return Y*Sign;});
        }
    }
    void MidHatch()
    {
        const P Top=Roof(.101,0.);
        M.Loft(Paint,{{Top.X-.301,Top.Z+.021,.146,.039},
            {Top.X-.163,Top.Z+.059,.196,.063},{Top.X+.309,Top.Z+.037,.24,.093}},.391);
        M.Press(Shadow,Top+P(.313,0,.049),P(.029,.403,.11),.013,.463);
        M.Bar(Bright,Top+P(.337,-.19,.033),Top+P(.337,.19,.033),.011,.017);
        // Separate upper intake pods feed the rear engine through the glazing.
        for (double Sign:{-1.,1.})
        {
            auto Scoop=[&](double U,double V,double Offset=0.){
                const P Root=Pane(.096+.243*U,Sign,.083+.764*V);
                const double Thickness=.017+.146*U*(1.-.317*V)+Offset;
                return Root+Y*Sign*Thickness;};
            auto Out=[&](double,double){return Y*Sign;};
            M.Surface(Paint,9,6,[&](double U,double V){return Scoop(U,V);},Out);
            for (double V:{0.,1.})
                M.Surface(Paint,9,1,[&](double U,double T){
                    return FMath::Lerp(Scoop(U,V),Pane(.096+.243*U,Sign,.083+.764*V),T);},
                    [&](double,double){return Z*(V*2.-1.);});
            M.Surface(Black,2,6,[&](double U,double V){
                return FMath::Lerp(Scoop(1.,V),Pane(.339,Sign,.083+.764*V),U)+X*.009;},
                [](double,double){return X;});
            for (int I=0;I<4;I++)
            {
                const double V=.093+I*.207;
                M.Bar(Gun,Scoop(.991,V)+X*.023,Pane(.343,Sign,.083+.764*V)+X*.023,.021,.017);
            }
            for (int I=0;I<3;I++)
            {
                const double T=.661+I*.087;
                M.Bar(Ink,Scoop(T,.17,.011),Scoop(T-.216,.847,.009),.021,.027);
            }
            const P Duct=End(-1.,.319*Sign,.348)-X*.031;
            M.Press(Shadow,Duct,P(.073,.397,.271),.041,.417);
            M.Ring(Alloy,Duct-X*.044,X,.119,.013,18);
            for (int J=0;J<7;J++)
            {
                const P Point=FQuat(X,Tau*J/7.).RotateVector(Z*.114);
                M.Bar(Gun,Duct-X*.051,Duct-X*.049+Point,.019,.021);
            }
            M.Rod(Ink,Duct-X*.079,Duct-X*.041,.049,12);
            for (double SideX:{-1.,1.})
            {
                for (int J=0;J<14;J++)
                {
                    auto RimPoint=[&](int K){
                        const double Angle=K*Half/14.;
                        const double T=(W*SideX-Tyre*FMath::Cos(Angle))/A;
                        return Side(T,Arch(T),Sign)+Y*Sign*.047;};
                    M.Bar(Ink,RimPoint(J),RimPoint(J+1),.064,.043);
                    if (J%2==1) M.Sphere(Alloy,RimPoint(J)+Y*Sign*.033,P(.014),6);
                }
            }
            M.Bar(Ink,Side(-.343,.113,Sign),Side(.364,.093,Sign),.061,.087);
        }
    }
    void TurboKei()
    {
        // The single offset charge cooler leaves room for the driver's view.
        const P Scoop=Deck(.733,.257);
        FrontDeck->Loft(Ink,{{Scoop.X-.191,Scoop.Z+.066,.099,.059,Scoop.Y},
            {Scoop.X+.123,Scoop.Z+.049,.151,.084,Scoop.Y},
            {Scoop.X+.196,Scoop.Z+.021,.151,.067,Scoop.Y}},.474);
        FrontDeck->Press(Shadow,Scoop+P(.198,0,.037),P(.033,.249,.079),.013,.551);
        FrontDeck->Bar(Alloy,Scoop+P(.223,-.119,.049),Scoop+P(.223,.119,.049),.011,.013);
        const P Cooler=End(1.,0.,.282);
        M.Press(Grey,Cooler+X*.037,P(.107,.581,.151),.027,.393);
        for (int J=-3;J<=3;J++)
            M.Bar(Carbon,Cooler+P(.097,-.251,.017*J),Cooler+P(.097,.251,.017*J),.011,.011);
        for (double Sign:{-1.,1.})
        {
            M.Rod(Bright,Cooler+Y*.281*Sign+X*.036,End(1.,.571*Sign,.214)-X*.103,.039,10);
            const P Back=Deck(-.751,.616*Sign);
            M.Foil(Paint,Back-X*.166,Back+X*.019,Roof(.317,Sign*.931),Roof(.043,Sign*.93),.039,Y);
            M.Bar(Ink,Back-X*.137,Roof(.046,Sign*.961),.039,.043);
            M.Bar(Ink,Roof(.071,.904*Sign),Roof(.97,.94*Sign),.046,.059);
            const P Pipe=Side(-.274,.136,Sign);
            M.Rod(Gun,Pipe+X*.549,Pipe-X*.063,.063,14);
            M.Rod(Bright,Pipe-X*.037,Pipe-X*.146,.051,12);
            M.Rod(Shadow,Pipe-X*.139,Pipe-X*.157,.039,12);
            for (int J=0;J<4;J++)
            {
                const double U=.543+.046*J;
                M.Bar(Ink,Deck(U,.577*Sign)+Z*.016,Deck(U+.017,.834*Sign)+Z*.017,.019,.027);
            }
            M.Bar(Ink,End(-1.,.613*Sign,.091),End(-1.,.841*Sign,.163),.049,.047);
        }
        M.Bar(Scarlet,Roof(.019,-.414)+P(-.017,0,.003),Roof(.019,.414)+P(-.017,0,.003),.029,.021);
        Stop.Bar(RedHot,Roof(.019,-.414)+P(-.029,0,.017),Roof(.019,.414)+P(-.029,0,.017),.019,.021);
    }
    void ActiveWing()
    {
        const int Grade=D.Options.Wing;
        const bool Wide=Grade?Grade>=3:D.Options.Addons==3||D.Kit==3;
        const double Width=B*(Grade==4?1.039:Wide?.97:Grade==1||D.Kit==1?.653:.803);
        const double Depth=Grade==1?.137:Wide?.409:D.Kit>=2||Grade==2?.337:.279;
        const P Pivot(-.829*A,0,Deck(-.842,.743).Z+(Grade==4?.306:Wide?.144:.079));
        FMesh& Plane=D.Add(SpeedBrake,Pivot);
        auto Point=[&](double U,double V){
            return P(-Depth*U+.071*V*V,Width*V,.043*V*V+.037*U+.021*FMath::Sin(Half*U));};
        for (int J=0;J<14;J++)
        {
            const double V=J/7.-1.,Next=V+1./7.;
            Plane.Foil(Carbon,Point(1.,V),Point(.46,V),Point(.46,Next),Point(1.,Next),.033);
            Plane.Foil(Paint,Point(.46,V),Point(0.,V),Point(0.,Next),Point(.46,Next),.037);
            Plane.Bar(Ink,Point(1.,V),Point(1.,Next),.026,.039);
            if (Grade==4)
                Plane.Foil(Paint,Point(.811,V)+Z*.129,Point(.153,V)+Z*.129,
                    Point(.153,Next)+Z*.129,Point(.811,Next)+Z*.129,.031);
        }
        for (double Sign:{-1.,1.})
        {
            const P Root=Deck(-.833,.59*Sign);
            const P Hinge=Pivot+Y*(Width*.669*Sign);
            M.Foil(Carbon,Root-X*.114,Root+X*.056,Hinge+X*.043,Hinge-X*.031,.041,Y);
            M.Rod(Gun,Hinge-Y*.073,Hinge+Y*.073,.034,10);
            if (Wide) Plane.Foil(Ink,Point(1.,Sign),Point(.031,Sign),
                Point(0.,Sign)+Z*.061,Point(.907,Sign)+Z*.116,.024,Y);
            // Raised shoulders fair the charge ducts into the rear glass.
            M.Foil(Paint,Deck(-.869,.759*Sign),Deck(-.519,.769*Sign),
                Pane(.131,Sign,.804),Pane(.037,Sign,.799),.061,Y);
            M.Bar(Carbon,Deck(-.823,.698*Sign),Pane(.063,Sign,.814),.057,.061);
            auto Inlet=[&](double U,double V){
                return Deck(Lerp(.761,.979,U),Sign*(.19+.331*V+.139*U))+
                    Z*(.039+.027*FMath::Sin(Half*U));};
            M.Surface(Carbon,11,6,Inlet,[](double,double){return Z;});
            for (int J=0;J<4;J++)
            {
                const double T=.111+.197*J;
                M.Bar(J==0?Ink:Grey,Inlet(T,0.)+Z*.027,Inlet(T+.131,1.)+Z*.016,.023,.031);
            }
            const P In=Side(-.271,.829,Sign),Out=Side(.349,.171,Sign);
            M.Foil(Carbon,Out,Out+Z*.157,In+P(-.091,Sign*.117,.056),In-Y*Sign*.061,.079,Y);
            M.Bar(Ink,Out+P(.029,Sign*.019,.074),In+Y*Sign*.121,.037,.041);
            const P Lamp=End(-1.,.736*Sign,.351);
            M.Ring(Carbon,Lamp-X*.031,X,.114,.032,18);
            M.Ring(Scarlet,Lamp-X*.069,X,.108,.017,18);
            Stop.Ring(RedHot,Lamp-X*.077,X,.107,.016,18);
            M.Rod(Black,Lamp-X*.049,Lamp+X*.066,.091,14);
            for (int J=0;J<4;J++)
            {
                const P Rear=End(-1.,(.116*J+.133)*Sign,.136);
                M.Foil(Carbon,Rear-X*.061,Rear+X*.167,Rear+P(.141,0,-.099),Rear+P(-.113,0,-.076),.029,Y);
                M.Bar(Ink,Rear+P(-.121,0,-.067),Rear-X*.067,.031,.021);
            }
        }
    }
    void Medic()
    {
        const P Rack=Roof(.261,0.)+Z*.144;
        M.Press(Paint,Rack,P(.686,1.107,.289),.083,.394);
        M.Press(White,Rack+Z*.086,P(.741,1.164,.127),.063,.571);
        M.Bar(Carbon,Rack+P(.381,-.454,.039),Rack+P(.389,.457,.039),.046,.116);
        for (int K=-3;K<=3;K++) M.Block(Orange,Rack+P(.417,.117*K,.039),P(.029,.089,.07));
        const P Bar=Roof(.789,0.)+Z*.077;
        M.Press(Black,Bar,P(.183,1.317,.121),.037);
        for (double Sign:{-1.,1.})
        {
            FMesh& Light=D.Add(Sign<0.?BeaconRed:BeaconBlue);
            const auto Color=Sign<0.?RedHot:Plasma;
            const P Bulb=Bar+P(0,.339*Sign,.037);
            M.Press(Glass,Bulb,P(.177,.554,.114),.031);
            Light.Press(Color,Bulb,P(.214,.591,.136),.037);
            const P Tail=End(-1.,.617*Sign,.859),Front=End(1.,.297*Sign,.396);
            Light.Block(Color,Tail-X*.031,P(.071,.219,.051));
            Light.Block(Color,Front+X*.073,P(.037,.149,.037));
            M.Bar(Gun,Front+P(.086,0,-.146),Front+P(.086,0,.063),.071,.074);
            Chevron(Sign,White,-.379,.364,.367,.704,0.,.017);
            Chevron(Sign,Ink,-.386,.371,.229,.379,0.,.021);
            for (int K=0;K<6;K++)
                Chevron(Sign,K%2?White:Paint,-.373+K*.066,-.331+K*.066,.304,.656,.079,.036);
            const P Insignia=Side(.19,.547,Sign)+Y*Sign*.046;
            for (int K=0;K<3;K++)
            {
                const P Ray=FQuat(Y,Half*K/3.).RotateVector(Z*.141);
                M.Bar(Ink,Insignia-Ray,Insignia+Ray,.031,.071);
            }
            M.Bar(White,Insignia+P(0,.034*Sign,-.103),Insignia+P(0,.034*Sign,.103),.016,.023);
            for (int K=0;K<4;K++)
            {
                const P Start=End(-1.,Sign*(.266+.123*K),.063);
                M.Bar(K%2?White:Amber,Start-X*.046,Start+P(-.046,Sign*.121,.294),.071,.067);
            }
        }
        M.Bar(Carbon,End(1.,-.391,.281)+X*.113,End(1.,.391,.281)+X*.113,.061,.074);
    }
    void Parade()
    {
        const auto Cream=FFinish(237,213,174,EMat::Matte);
        const auto RedHide=FFinish(114,29,24,EMat::Matte);
        const double Back=-.424*A,Top=S.Waist*H;
        G.Press(RedHide,P(Back+.193,0,Top-.237),P(.619,B*1.476,.194),.081,.456);
        G.Press(Cream,P(Back,0,Top+.027),P(.266,B*1.501,.591),.093,.514);
        G.Press(RedHide,P(Back-.254,0,Top+.131),P(.399,B*1.559,.247),.095,.521);
        for (int J=-8;J<=8;J++)
        {
            const P Bottom(Back+.113,.082*J,Top-.166);
            G.Bar(Cream,Bottom,Bottom+P(.003,0,.389),.073,.056);
            G.Bar(RedHide,Bottom+Z*.289,Bottom+Z*.316,.021,.023);
        }
        const P Center=End(-1.,0.,.887)-X*.184;
        M.Rod(Gun,Center+X*.191,Center,.329,32);
        M.Rod(Rubber,Center+X*.063,Center-X*.116,.417,32);
        M.Ring(Cream,Center-X*.119,X,.346,.043,32,7);
        M.Rod(Bright,Center-X*.144,Center-X*.093,.304,32);
        M.Sphere(Paint,Center-X*.133,P(.071,.291,.291),24);
        M.Ring(Alloy,Center-X*.201,X,.197,.014,24);
        M.Rod(Grey,Center-X*.217,Center-X*.137,.146,20);
        M.Ring(Gold,Center-X*.221,X,.119,.013,20,5);
        M.Rod(Bright,Center-X*.227,Center-X*.219,.09,18);
        for (int J=-8;J<=8;J++)
        {
            const double V=.062*J;
            M.Bar(Bright,End(1.,V,.457)+X*.081,End(1.,V,.866)+X*.081,.014,.023);
        }
        for (double Sign:{-1.,1.})
        {
            const P Edge=Rim(.417,Sign*.927);
            G.Bar(RedHide,Edge-X*.717,Edge+X*1.109,.13,.066);
            G.Bar(Cream,Edge-X*.681+Z*.039,Edge+X*1.014+Z*.039,.071,.036);
            G.Rod(Alloy,Edge-X*.233,Edge-X*.146+Z*.343,.019,8);
            G.Rod(Bright,Edge-X*.146+Z*.343,Edge-X*.134+Z*.447,.027);
            G.Rod(Grey,Edge-X*.146+Z*.443,Edge-X*.226+Z*.459,.024);
            M.Rod(Alloy,Center+P(.041,.239*Sign,-.226),End(-1.,.601*Sign,.124),.04);
            M.Foil(Paint,Deck(-.99,.889*Sign),Deck(-.591,.946*Sign),
                Deck(-.671,.953*Sign)+Z*.119,Deck(-.987,.929*Sign)+Z*.243,.083,Y);
            M.Bar(Alloy,Deck(-.986,.931*Sign)+Z*.243,Deck(-.606,.933*Sign)+Z*.033,.041,.043);
            const P Fin=Deck(-.993,.914*Sign);
            M.Bar(Scarlet,Fin-X*.021,Fin+P(-.024,0,.221),.067,.067);
            Stop.Bar(RedHot,Fin-X*.041,Fin+P(-.041,0,.229),.063,.059);
            M.Bar(Bright,Side(-.316,.783,Sign)+Y*Sign*.026,Side(.241,.851,Sign)+Y*Sign*.026,.027,.03);
            M.Bar(Bright,Side(.241,.851,Sign)+Y*Sign*.026,Side(.469,.89,Sign)+Y*Sign*.021,.027,.029);
            M.Bar(Carbon,End(1.,.721*Sign,.246)+X*.077,End(1.,.721*Sign,.544)+X*.093,.091,.069);
            M.Bar(Bright,End(1.,.72*Sign,.244)+X*.124,End(1.,.719*Sign,.531)+X*.141,.063,.049);
        }
        const P Crest=Deck(.948,0.);
        FrontDeck->Ring(Gold,Crest+Z*.126,X,.059,.009,15);
        FrontDeck->Rod(Gold,Crest,Crest+Z*.081,.012);
    }
    void Ironclad()
    {
        // Boxed vertical fins carry the blade above the roofline.
        const int Grade=D.Options.Wing;
        const double Height=Grade==1?H*.71:Grade==2?H*.799:Grade==3?H*.897:H+.121+(D.Kit==2?.124:0.);
        const double Width=(Grade==3?.979:Grade==4?.913:.864)*B;
        const P Rear(-.913*A,0,Height);
        M.Press(Paint,Rear,P(.326,2.086*Width,.069),.03,.561);
        M.Bar(Carbon,Rear+P(-.163,-Width,.017),Rear+P(-.163,Width,.017),.036,.069);
        M.Bar(Ink,Rear+P(.137,-Width,.039),Rear+P(.137,Width,.039),.027,.023);
        M.Bar(Scarlet,Rear+P(-.194,-.309,.017),Rear+P(-.194,.309,.017),.031,.033);
        Stop.Bar(RedHot,Rear+P(-.214,-.309,.017),Rear+P(-.214,.309,.017),.029,.033);
        if (Grade==4) M.Press(Carbon,Rear+P(.016,0,-.131),P(.219,Width*2.033,.049),.023);
        const P BaseH=Deck(.569,0.);
        M.Loft(Paint,{{BaseH.X-.351,BaseH.Z+.109,.234,.069},
            {BaseH.X-.016,BaseH.Z+.093,.279,.137},{BaseH.X+.449,BaseH.Z+.013,.284,.113}},.554);
        M.Press(Shadow,BaseH+P(.451,0,.047),P(.061,.531,.111),.027,.423);
        for (double Sign:{-1.,1.})
        {
            auto V=[&](double U,double Out,double Up){return P(U,Sign*Out,Up);};
            const P Upper=Rear+Y*Sign*Width,Heel=Deck(-.943,.917*Sign)-Z*.026;
            M.Foil(Paint,Heel-X*.049,Deck(-.721,.871*Sign),Upper+X*.139,Upper-X*.129,.074,Y);
            M.Bar(Ink,Heel+V(.027,.051,0),Upper+V(-.057,.043,0),.044,.04);
            M.Bar(Bright,Heel+V(.126,.049,0),Upper+V(.019,.049,0),.021,.021);
            M.Bar(Ink,BaseH+V(.481,.233,.059),BaseH+V(.479,.034,.059),.021,.016);
            M.Bar(Grey,BaseH+V(.469,.019,.019),BaseH+V(.469,.019,.113),.027,.016);
            for (int J=0;J<5;J++)
            {
                const double U=.531+.033*J;
                M.Bar(Black,Deck(U,.514*Sign)+Z*.019,Deck(U+.019,.763*Sign)+Z*.021,.046,.027);
            }
            M.Bar(Ink,End(1.,.791*Sign,.231)+X*.057,End(1.,.954*Sign,.273)+X*.041,.031,.043);
            M.Bar(Black,End(1.,.289*Sign,.174)+X*.091,End(1.,.317*Sign,.649)+X*.061,.043,.039);
            M.Press(Gun,V(A+.037,.301,.184),P(.104,.089,.104),.031);
            if (!D.Options.Exhaust)
            {
                const P Pipe=Side(-.31,.11,Sign)+V(0,.027,-.027);
                M.Rod(Grey,Pipe,Pipe+X*1.471,.081,12);
                for (double Offset:{.181,.913,1.374})
                {
                    const P Hook=Pipe+X*Offset;
                    M.Ring(Gun,Hook,X,.087,.013,14);
                    M.Rod(Gun,Hook+Z*.059,Hook+V(0,-.186,.097),.024);
                }
                M.Rod(Alloy,Pipe+X*.047,Pipe+V(-.153,.066,.046),.079,14);
                M.Rod(Shadow,Pipe+V(-.161,.069,.049),Pipe+V(-.14,.06,.041),.064,14);
                for (int K=0;K<4;K++)
                {
                    P Out=Pipe+X*(1.263-.159*K);
                    M.Tube(Bright,Out,Out+V(.171,-.234,.164),.04,.048,10);
                }
            }
            const P Intake=Side(-.266,.577,Sign)+Y*Sign*.039;
            M.Foil(Ink,Intake-X*.217,Intake+X*.156,Intake+V(.367,.011,.233),Intake+V(-.169,.043,.18),.047,Y);
            M.Bar(Shadow,Intake+V(-.194,.057,.036),Intake+V(-.154,.067,.169),.051,.07);
        }
    }
    void Savile()
    {
        // A continuous centre rib divides the rear window, glass roof and bonnet.
        for (int J=0;J<17;J++)
        {
            auto Rib=[&](int K){return Roof(K/17.,0.)+Z*.019;};
            M.Bar(Paint,Rib(J),Rib(J+1),.157,.039);
            M.Bar(Ink,Rib(J)+Z*.023,Rib(J+1)+Z*.023,.019,.014);
        }
        for (int J=0;J<12;J++)
        {
            auto Fin=[&](int K){return Pane(0.,0.,K/12.)+P(-.023,0,.011);};
            M.Bar(Paint,Fin(J),Fin(J+1),.131,.047);
            M.Bar(Ink,Fin(J)-X*.027,Fin(J+1)-X*.027,.019,.023);
        }
        for (int J=0;J<13;J++)
        {
            auto Bonnet=[&](int K){return Deck(.416+.043*K,0.)+Z*.021;};
            M.Bar(Paint,Bonnet(J),Bonnet(J+1),.094,.031);
            M.Bar(Ink,Bonnet(J)+Z*.019,Bonnet(J+1)+Z*.019,.023,.017);
        }
        for (double Sign:{-1.,1.})
        {
            auto Out=[&](double,double){return Y*Sign;};
            auto Intake=[&](double U,double V){
                return Deck(.53+.381*U,Sign*(.119+.266*V+.09*U))+
                    Z*(.031+.037*FMath::Sin(Half*U));};
            M.Surface(Gun,11,5,Intake,[](double,double){return Z;});
            for (double V:{0.,1.})
                for (int J=0;J<8;J++)
                    M.Bar(V>.5?Ink:Alloy,Intake(J/8.,V),Intake((J+1)/8.,V),.031,.037);
            for (int J=0;J<9;J++)
            {
                const double T=.076+.101*J;
                M.Bar(Carbon,Intake(T,0.)+Z*.016,Intake(T+.039,1.)+Z*.016,.021,.033);
            }
            auto Wing=[&](double U,double V){
                return FMath::Lerp(Deck(-.813+.149*U,Sign*(.664+.011*U)),Pane(.027+.087*U,Sign,.87),V)+
                    Y*Sign*(.021+.077*FMath::Sin(Half*V));};
            M.Surface(Paint,7,12,Wing,Out);
            for (int J=0;J<10;J++)
                M.Bar(Alloy,Wing(.016,J*.1),Wing(.016,(J+1)*.1),.051,.048);
            M.Bar(Carbon,Deck(-.753,.644*Sign),Pane(.11,Sign,.221),.107,.079);
            const P Start=Side(.213,.71,Sign)+Y*Sign*.049,EndP=Side(-.197,.246,Sign)+Y*Sign*.071;
            M.Foil(Carbon,EndP,Start-Z*.113,Start+Z*.114,EndP-X*.149,.043,Y);
            M.Bar(Bright,EndP-X*.157,Start+Z*.107,.019,.026);
            M.Bar(Ink,EndP,Start-Z*.094,.027,.026);
            for (double Rise:{-.04,.017,.069})
                M.Bar(Grey,Start+P(.019,.056*Sign,Rise),Start+P(-.197,.047*Sign,Rise-.073),.024,.019);
            for (int J=0;J<5;J++)
            {
                const P Cell=End(1.,(.143+J*.064)*Sign,.289)+X*.089;
                M.Bar(Carbon,Cell+Z*.137,Cell-Z*.051,.054,.036);
                M.Bar(Alloy,Cell+P(.029,0,.137),Cell+P(.029,0,-.051),.016,.026);
            }
            for (int J=0;J<3;J++)
            {
                const double V=.534+.127*J;
                const P Light=End(-1.,V*Sign,.883-.037*J)-X*.016;
                M.Press(Carbon,Light+P(.077,.029*Sign,-.049),P(.187,.117,.164),.051);
                M.Bar(Carbon,Light-X*.011+Z*.041,Light+Y*.066*Sign-Z*.109,.064,.071);
                M.Bar(Scarlet,Light-X*.041+Z*.039,Light+P(-.039,.066*Sign,-.103),.043,.037);
                Stop.Bar(RedHot,Light-X*.069+Z*.039,Light+P(-.069,.066*Sign,-.103),.039,.041);
            }
        }
    }
    void Make()
    {
        Body();
        Fascia();
        Greenhouse();
        Panels();
        if (D.Options.Addons!=3&&!D.Options.Wing&&!D.Is(TEXT("activeev"))&&!D.Is(TEXT("wingmuscle"))) Aero();
        Options();
        Gravel();
    }
};
}
void FDesign::Sculpt()
{
    Sculpted::FShell(*this).Make();
}
}
