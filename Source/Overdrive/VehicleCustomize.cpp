#include "VehicleDesign.h"

bool OD::SupportsNumber(const FSpec& Vehicle)
{
    if (Fleet::FindShape(Vehicle.Body)||Vehicle.Kind==EKind::Bike) return true;
    static constexpr const TCHAR* Shells[]={
        TEXT("coupe"),TEXT("blade"),TEXT("roadster"),TEXT("muscle"),TEXT("hatch"),TEXT("tuner"),
        TEXT("suv"),TEXT("pickup"),TEXT("monster"),TEXT("electric"),TEXT("amphicar"),TEXT("rocket"),
        TEXT("maglev"),TEXT("rally"),TEXT("police"),TEXT("wings"),TEXT("drag"),
        TEXT("formula"),TEXT("kart"),TEXT("buggy"),TEXT("sixwheel"),TEXT("silverscreen"),TEXT("compactcart"),
        TEXT("vintageGP"),TEXT("ecircuit"),TEXT("dragster"),TEXT("ekart"),TEXT("prototype"),
        TEXT("sprintcar"),TEXT("rockbug"),TEXT("crosskart"),TEXT("canam"),TEXT("r969"),TEXT("lsr"),TEXT("clubman"),
        TEXT("truck"),TEXT("semi"),TEXT("rig"),TEXT("minitruck"),TEXT("sandrig"),
        TEXT("quad"),TEXT("sportquad"),TEXT("equad"),TEXT("quadboat"),TEXT("snowmobile"),TEXT("trike"),
        TEXT("jetski"),TEXT("standup"),TEXT("foilbike"),TEXT("delta"),TEXT("ultralight"),TEXT("gyro"),TEXT("skyballoon"),
        TEXT("flyingcar"),TEXT("magkart"),TEXT("fanracer"),TEXT("hydrocar"),TEXT("suitjet"),
        TEXT("fighter"),TEXT("vtol"),TEXT("scout"),TEXT("floatplane"),TEXT("flyingboat"),TEXT("cargo"),
        TEXT("stealth"),TEXT("swept"),TEXT("rocketplane"),TEXT("business"),TEXT("passenger"),TEXT("regional"),
        TEXT("biplane"),TEXT("pylonprop"),TEXT("bush"),TEXT("sailplane"),TEXT("tiltfan"),TEXT("pushfloat"),
        TEXT("airbrake"),TEXT("amphfloat"),TEXT("speedliner"),TEXT("heavyprop"),TEXT("microjet"),TEXT("gyrostrike"),TEXT("showheli"),
        TEXT("powerboat"),TEXT("hover"),TEXT("airboat"),TEXT("racehydro"),TEXT("riverjet"),TEXT("outrigger"),
        TEXT("outlaw"),TEXT("racecushion"),TEXT("drifttruck"),TEXT("stretch"),TEXT("crabclaw"),TEXT("torpedogp"),
        TEXT("saloon64"),TEXT("rotarygt"),TEXT("sandrail"),TEXT("monsterbus"),TEXT("icesail"),TEXT("mechanic"),
        TEXT("paddlebike"),TEXT("boardtrack"),TEXT("motocross"),TEXT("jetstream"),TEXT("hydro"),TEXT("catracer"),
        TEXT("racer"),TEXT("stuntmono"),TEXT("crop"),TEXT("dustbiplane"),TEXT("attack"),TEXT("bubble"),TEXT("coastguard")
    };
    for (const TCHAR* Name:Shells) if (Vehicle.Body==Name) return true;
    return false;
}

bool OD::SupportsBumper(const FSpec& Vehicle)
{
    if (Vehicle.Kind!=EKind::Car&&Vehicle.Kind!=EKind::Amphibian) return false;
    if (Fleet::FindShape(Vehicle.Body)) return true;
    static constexpr const TCHAR* Shells[]={
        TEXT("coupe"),TEXT("blade"),TEXT("roadster"),TEXT("muscle"),TEXT("hatch"),
        TEXT("rally"),TEXT("tuner"),TEXT("suv"),TEXT("pickup"),TEXT("monster"),
        TEXT("electric"),TEXT("truck"),TEXT("police"),TEXT("amphicar"),TEXT("rocket"),
        TEXT("wings"),TEXT("drag"),TEXT("maglev"),TEXT("minitruck"),TEXT("drifttruck"),
        TEXT("van"),TEXT("armored"),TEXT("camper"),TEXT("ambulance"),TEXT("icecream"),
        TEXT("rescue"),TEXT("microbubble"),TEXT("divecoupe"),TEXT("hydrocar"),
        TEXT("saloon64"),TEXT("rotarygt")
    };
    for (const TCHAR* Name:Shells) if (Vehicle.Body==Name) return true;
    return false;
}

namespace OD::Coachwork {
namespace Garage {
struct FMounts
{
    FDesign& D;
    const int Parts;
    FMesh& M;
    const double A,B,H,W,R;
    const bool Bike,Small,Heavy,Plane,Boat,Electric;
    const double Belly;
    FMounts(FDesign& In):D(In),Parts(In.Parts.Num()),M(In.Add()),A(In.A),B(In.B),H(In.H),W(In.W),R(In.R),
        Bike(D.Spec.Kind==EKind::Bike),Small(D.QuadBike()||D.Circuit()||D.Is(TEXT("formula"))||D.Is(TEXT("kart"))||D.Is(TEXT("buggy"))),
        Heavy(D.Commercial()||D.Industrial()||D.Spec.Ability==TEXT("tank")||D.Spec.Ability==TEXT("dozer")),Plane(D.Spec.Air()),
        Boat(D.Spec.Sea()||D.Spec.Kind==EKind::Hover),Electric(D.Spec.Ability==TEXT("ev")||D.Bicycle()),
        Belly(D.Is(TEXT("drifttruck"))?.26:D.Is(TEXT("sprayer"))?1.973:D.Profile?D.Profile->Floor:D.Is(TEXT("monster"))?1.16:Heavy?.52:Bike?R*.71:D.Knobby()?.32:
            D.Is(TEXT("coupe"))||D.Is(TEXT("hatch"))?.182:Small?.097:.139) {}

    // Project an anchor onto the static shell at build time. Moving wheels,
    // props, lights and other added accessories do not become mounting points.
    double Surface(P Point,int Axis,double Sign,double Fallback) const
    {
        const int I=(Axis+1)%3,J=(Axis+2)%3;
        double Best=-1.e6;
        for (int K=0;K<Parts;K++)
        {
            const auto& Part=*D.Parts[K];
            if (Part.Channel!=Body&&Part.Channel!=Outside) continue;
            const P Where=(Point-Part.Origin)*100.;
            for (const auto& Pair:Part.Mesh.Sections)
            {
                if (Pair.Key==EMat::Lamp||Pair.Key==EMat::Neon) continue;
                const auto& Section=Pair.Value;
                const FBox& Bounds=Section.SectionLocalBox;
                if (Where[I]<Bounds.Min[I]||Where[I]>Bounds.Max[I]||Where[J]<Bounds.Min[J]||Where[J]>Bounds.Max[J]) continue;
                const auto& Indices=Section.ProcIndexBuffer;
                const auto& Vertices=Section.ProcVertexBuffer;
                for (int Idx=0;Idx+2<Indices.Num();Idx+=3)
                {
                    const P& P0=Vertices[Indices[Idx]].Position;
                    const P& P1=Vertices[Indices[Idx+1]].Position;
                    const P& P2=Vertices[Indices[Idx+2]].Position;
                    if (Where[I]<FMath::Min3(P0[I],P1[I],P2[I])||Where[I]>FMath::Max3(P0[I],P1[I],P2[I])||
                        Where[J]<FMath::Min3(P0[J],P1[J],P2[J])||Where[J]>FMath::Max3(P0[J],P1[J],P2[J])) continue;
                    const P E1=P1-P0,E2=P2-P0,T=Where-P0;
                    const double Det=E1[I]*E2[J]-E1[J]*E2[I];
                    if (FMath::Abs(Det)<1.e-7) continue;
                    const double U=(T[I]*E2[J]-T[J]*E2[I])/Det;
                    const double V=(E1[I]*T[J]-E1[J]*T[I])/Det;
                    if (U<-.0001||V<-.0001||U+V>1.0001) continue;
                    Best=FMath::Max(Best,Sign*((P0[Axis]+U*E1[Axis]+V*E2[Axis])*.01+Part.Origin[Axis]));
                }
            }
        }
        return Best< -999.?Fallback:Best*Sign;
    }
    P Top(double X0,double Y0,double Height) const
    {
        return P(X0,Y0,Surface(P(X0,Y0,0),2,1.,Height));
    }
    P Bottom(double X0,double Y0,double Height) const
    {
        return P(X0,Y0,Surface(P(X0,Y0,0),2,-1.,Height));
    }
    P Side(double X0,double Z0,double Dir,double Width) const
    {
        return P(X0,Surface(P(X0,0,Z0),1,Dir,Dir*Width),Z0);
    }
    bool OverCab() const
    {
        return D.Is(TEXT("truck"))||D.Is(TEXT("semi"))||D.Is(TEXT("rig"))||
            D.Is(TEXT("tractor6"))||D.Is(TEXT("winchrig"))||D.Is(TEXT("tow"))||D.Is(TEXT("flatbed"))||
            D.Is(TEXT("dump"))||D.Is(TEXT("cement"))||D.Is(TEXT("sanitation"));
    }

    // Trucks carry their loads high. The lowest solid point can be an axle,
    // track support or differential. A neon rail fixed at tyre height on a
    // sprayer leaves a visibly unattached strip under the machine.
    P UnderRail(double Ax,double Sign,double Height) const
    {
        const bool Tracked=D.Spec.Ability==TEXT("dozer")||D.Spec.Ability==TEXT("tank");
        const double Span=B*(Tracked?.456:D.Is(TEXT("sprayer"))?.584:.766);
        const P Anchor(Ax,Span*Sign,Height);
        const double Target=FMath::Min(.414*B,Span*.81);
        P Hit=Bottom(Ax,Sign*Target,H+1.);
        if (Hit.Z>=H||Hit.Z<.061) Hit=Bottom(Ax,0.,Height+.079);
        const P Joint(Hit.X,Hit.Y,Height+.019);
        M.Bar(Carbon,Hit+Z*.028,Joint,.077,.037);
        M.Bar(Gun,Joint,Anchor,.067,.039);
        return Anchor;
    }

    P RearOutlet(double Sign,double Span,double Level,double Radius) const
    {
        const double MinWidth=FMath::Max(2.51*Radius,B*.224);
        const double Base=D.Is(TEXT("sprayer"))?2.36:Level;
        // Trace at the desired tip height first. High clearance, skids,
        // tapered tails and open-wheel rear frames need a closer root.
        for (double Lift:{0.,.083,.179,.271,.379,-.054})
        for (double Factor:{1.,.757,.541,.389})
        {
            const double Height=FMath::Max(Radius*1.489,Base+Lift*H);
            const double SpanY=Sign*FMath::Max(MinWidth,Span*Factor);
            const double Tail=Surface(P(0,SpanY,Height),0,-1.,0.);
            if (Tail<-.651*A) return P(Tail,SpanY,Height);
        }
        const double Ax=-A*.734;
        const P Anchor=Bottom(Ax,Sign*MinWidth,Base+Radius);
        return Anchor-Z*Radius*.413;
    }
    void Glow(int Option)
    {
        const FFinish Tones[]={Black,FFinish(52,104,255,EMat::Neon),FFinish(33,255,134,EMat::Neon),
            FFinish(255,39,31,EMat::Neon),FFinish(189,39,255,EMat::Neon)};
        const FFinish Glow=Tones[Option];
        if (D.Spec.Ability==TEXT("canopy"))
        {
            M.Press(Glow,P(-.397,0,.988),P(.02,.29,.044),.007);
            for (double Sign:{-1.,1.}) M.Rod(Glow,P(-.394,Sign*.122,1.),P(-.357,Sign*.132,1.21),.012);
            return;
        }
        for (double Sign:{-1.,1.})
        {
            const double Gap=FMath::Clamp(W-R-.108,.131,A*.594);
            const double Rail=Heavy?FMath::Max(.082,Bottom(0.,Sign*B*.393,R*.72).Z-.044):0.;
            P Last=O;
            for (int J=0;J<=4;J++)
            {
                const double T=.25*J;
                P Q;
                if (Plane)
                {
                    const double SideY=Sign*FMath::Min(B*.028,A*.081);
                    Q=Bottom(A*Lerp(-.314,.378,T),SideY,H*.184)-Z*.014;
                }
                else if (Boat)
                {
                    const double Water=D.Spec.Kind==EKind::Hover?-.043:D.Spec.Kind==EKind::Sub?.049:.173;
                    Q=Side(A*Lerp(-.616,.493,T),Water,Sign,B*.876)+Y*Sign*.017;
                }
                else if (Bike)
                {
                    Q=Side(.847*Gap*(T*2.-1.),Belly+.021,Sign,B*.36)+Y*(Sign*.013);
                }
                else if (Heavy)
                {
                    Q=UnderRail(Gap*(T*2.-1.),Sign,Rail);
                }
                else
                {
                    const double Long=Gap*(T*2.-1.);
                    Q=Side(Long,Belly+.028,Sign,B*(Small?.712:.941));
                    if (!Small&&!D.Profile)
                        Q.Y=Sign*FMath::Max(B*(D.Is(TEXT("monster"))?.652:.959),FMath::Abs(Q.Y));
                    Q.Y+=Sign*.017;
                    Q.Z=FMath::Max(.047,Belly-.018);
                }
                if (J)
                {
                    const double Radius=Bike?.008:Plane||Boat?.024:.013;
                    M.Rod(Glow,Last,Q,Radius,6);
                    M.Rod(Carbon,Last-Y*Sign*Radius,Q-Y*Sign*Radius,Radius*1.29,6);
                }
                Last=Q;
            }
        }
    }
    void Pod(P Center,double Radius,bool Ring=true)
    {
        M.Tube(Carbon,Center-X*Radius*.868,Center,Radius*.639,Radius,14);
        M.Rod(Black,Center,Center+X*Radius*.105,Radius*.928,14);
        M.Rod(Ice,Center+X*Radius*.109,Center+X*Radius*.192,Radius*.746,16);
        if (Ring) M.Ring(Alloy,Center+X*Radius*.116,X,Radius*.863,Radius*.049,16,5);
    }
    void Lamps(P Anchor,double Width,int Count)
    {
        const double Radius=FMath::Min(.108,Width*.817/Count);
        M.Press(Carbon,Anchor,P(.151,2.*Width,.069),.019);
        for (int I=0;I<Count;I++)
        {
            const double T=double(I)/(Count-1)*2.-1.;
            const P Position=Anchor+P(Radius*.283,T*(Width-Radius),Radius+.023);
            Pod(Position,Radius);
        }
    }
    void Basket(P Anchor,double Length,double Width,bool Case)
    {
        const double Scale=FMath::Min(Width,.932);
        M.Press(Gun,Anchor,P(Length,Width*2.,.042),.013);
        for (double Sign:{-1.,1.})
        {
            const P Edge=Anchor+Y*Sign*Width;
            M.Rod(Carbon,Edge-X*Length*.506,Edge+X*Length*.506,.024,6);
            for (double T:{-.441,0.,.441})
                M.Rod(Gun,Edge+X*(T*Length),Edge+P(T*Length,0,.102),.014,6);
            M.Rod(Carbon,Edge+P(-Length*.5,0,.102),Edge+P(Length*.5,0,.102),.019);
        }
        if (Case)
        {
            const P Center=Anchor+Z*(Scale*.214+.027);
            M.Press(Charcoal,Center,P(.846*Length,1.564*Width,.413*Scale),.073,.439);
            M.Press(D.Paint,Center+Z*(Scale*.123),P(.862*Length,1.571*Width,.213*Scale),.07,.461);
            for (double Sign:{-1.,1.})
                M.Press(Alloy,Center+P(-.43*Length,Sign*.433*Width,.004),P(.041,.071,.088),.011);
        }
        else
        {
            const P Center=Anchor+P(-Length*.134,0,Scale*.229+.024);
            M.Press(FFinish(157,124,73,EMat::Matte),Center,P(Length*.529,Width*1.868,Scale*.461),.087,.741);
            for (double Sign:{-1.,1.})
            {
                M.Press(Carbon,Center+Y*(Width*.432*Sign),P(Length*.533,.059,Scale*.482),.063,.714);
                const P Roll=Anchor+P(Length*.286,Sign*Width*.241,.053+Width*.111);
                M.Rod(D.Accent,Roll,Roll+Y*Sign*Width*.531,Width*.149,12);
                M.Rod(Grey,Roll+Y*Sign*Width*.217,Roll+Y*Sign*Width*.269,Width*.166,12);
            }
        }
    }
    void Lip()
    {
        if (D.Options.Bumper) return;
        const double Full=B*(D.Is(TEXT("monster"))?.668:.888);
        const double Center=Surface(P(0,0,Belly+.072),0,1.,A);
        const double Level=FMath::Max(.047,Belly-.022);
        auto Arc=[&](double U,double V){
            const double SideY=U*2.-1.;
            return P(Center+.088-.168*SideY*SideY-V*.241,SideY*Full,Level+.026*FMath::Abs(SideY));};
        for (int I=0;I<10;I++)
        {
            const double T=I*.1;
            M.Foil(Carbon,Arc(T,1.),Arc(T,0.),Arc(T+.1,0.),Arc(T+.1,1.),.041);
            M.Bar(D.Accent,Arc(T,0.)+X*.009,Arc(T+.1,0.)+X*.009,.013,.016);
        }
        for (double Sign:{-1.,1.})
        {
            const P Foot=Arc(Sign<0.?.131:.869,.189);
            M.Rod(Grey,Foot,Foot+P(-.124,0,.139),.011);
        }
    }
    void Airfoil(P Anchor,double Width,double Height)
    {
        const double Depth=FMath::Clamp(Width*.279,.129,.403);
        const P Deck=Anchor+Z*Height;
        for (double Sign:{-1.,1.})
        {
            const double At=Sign*Width*.531;
            const P Pylon=Top(Anchor.X+.052,At,Anchor.Z)-Z*.046;
            const P Tip=Deck+P(-.028,At,.016);
            M.Foil(Gun,Pylon-X*.084,Pylon+X*.094,Tip+X*.043,Tip-X*.035,.043,Y);
            M.Press(Carbon,Pylon+Z*.046,P(.193,.093,.051),.014);
            const P Edge=Deck+Y*(Sign*Width);
            M.Foil(D.Paint,Edge+P(-Depth*.659,0,-.071),Edge+P(Depth*.583,0,-.121),
                Edge+P(Depth*.406,0,.059),Edge+P(-Depth*.666,0,.113),.031,Y);
            M.Bar(D.Accent,Edge+P(-Depth*.578,Sign*.021,.068),Edge+P(Depth*.311,Sign*.021,.013),.012,.024);
        }
        M.Foil(Carbon,Deck+P(-Depth*.611,-Width,.083),Deck+P(Depth*.474,-Width,-.034),
            Deck+P(Depth*.474,Width,-.034),Deck+P(-Depth*.611,Width,.083),.039);
        M.Bar(D.Accent,Deck+P(-Depth*.596,-Width*.982,.089),Deck+P(-Depth*.596,Width*.982,.089),.038,.031);
    }
    void Road(int Option)
    {
        const bool Open=D.Is(TEXT("roadster"))||(D.Profile&&(D.Profile->Has(TEXT("open"))||D.Profile->Has(TEXT("targa"))));
        const bool Truck=D.Is(TEXT("pickup"))||D.Is(TEXT("monster"))||(D.Profile&&(D.Profile->Has(TEXT("truck"))||D.Profile->Has(TEXT("baja"))));
        if (Option==1)
        {
            if (!Small&&!Heavy) Lip();
            const double Limit=FMath::Max(.146,W-R-.092);
            for (double Sign:{-1.,1.})
            {
                const P Front=Side(Limit*.821,Belly+.083,Sign,B*.911)+Y*(Sign*.033);
                const P Back=Side(-Limit*.867,Belly+.083,Sign,B*.911)+Y*(Sign*.033);
                if (!Electric&&!D.Options.Exhaust)
                {
                    M.Tube(Grey,Front,Back,.051,.068,10);
                    M.Tube(Bright,Back,Back+P(-.069,Sign*.092,.013),.067,.071,12);
                    M.Rod(Shadow,Back+P(-.069,Sign*.092,.013),Back+P(-.072,Sign*.096,.013),.054,12);
                    M.Tube(Carbon,Front-Y*Sign*.176,Front,.061,.051,10);
                }
                M.Bar(D.Accent,Back-Z*.066,Front-Z*.066,.087,.023);
                for (double Q:{.241,.731})
                {
                    const P Band=FMath::Lerp(Back,Front,Q);
                    M.Bar(Carbon,Band+Z*.071,Band-Z*.057,.115,.039);
                }
            }
        }
        if (Option==2)
        {
            const double X0=Small?.526*A:Heavy?.623*A:.697*A;
            const double Span=Small?.197:Heavy?.617:.441;
            const P Hub=Top(X0,0,H*.61);
            const double At=FMath::Max(Hub.Z,Top(X0,Span*.66,H*.574).Z)+.041;
            for (double Sign:{-1.,1.})
            {
                const P Pylon(X0,Sign*Span*.74,At);
                M.Bar(Gun,Pylon,Top(Pylon.X,Pylon.Y,Belly+.19)-Z*.023,.056,.031);
                for (double Axle:{-W,W})
                {
                    const double Width=D.TireWidth(Axle>0.);
                    const P Mudguard(Axle-R-.062,Sign*(B-.576*Width),R*.714);
                    M.Block(Carbon,Mudguard,P(.034,Width*1.08,R*.965),FRotator(-11,0,0));
                    M.Block(D.Accent,Mudguard-P(.049,0,R*.32),P(.026,Width*.981,.057),FRotator(-11,0,0));
                }
            }
            Lamps(P(X0,0,At),Span,Small?2:4);
        }
        if (Option==3)
        {
            if (D.Is(TEXT("activeev"))||D.Is(TEXT("wingmuscle"))) {Lip();return;}
            if (Small)
            {
                for (double Sign:{-1.,1.})
                {
                    const P Position=Top(A*.891,Sign*B*.273,R*.592);
                    const P Edge(Position.X,Sign*B*.918,Position.Z+.04);
                    const double Depth=FMath::Clamp(A*.066,.064,.173);
                    M.Foil(Carbon,Position-X*Depth,Position+X*Depth,Edge+X*Depth*.81,Edge-X*Depth*.78,.034);
                    M.Foil(D.Paint,Edge-X*Depth,Edge+X*Depth,Edge+P(.031,Sign*.024,.082),Edge+P(-Depth,Sign*.024,.117),.016,Y);
                    M.Bar(D.Accent,Position-X*Depth,Edge-X*Depth*.79,.023,.033);
                }
                return;
            }
            const double Location=OverCab()?D.Eye.X-.399:-A*(Truck?.887:.941);
            const P Hub=Top(Location,0,H*.641);
            const double Height=FMath::Clamp(Hub.Z,H*.256,H*1.083);
            const double Span=B*(Small?.746:D.Is(TEXT("monster"))?.693:.983);
            const double Rise=FMath::Clamp(H*.371,.251,.619);
            if (!D.Options.Wing) Airfoil(P(Location,0,Height),Span,Rise);
            if (!Small&&!Heavy) Lip();
        }
        if (Option==4)
        {
            // Mount luggage on a closed roof, pickup bed or exposed rear deck.
            const bool Rear=Truck||Open||Small||Heavy;
            const double X0=OverCab()?D.Eye.X+.184:(Rear?-.642:-.143)*A;
            const double Length=FMath::Clamp(A*(Rear?.383:.551),.261,OverCab()?.653:1.281);
            const double Width=B*(Small?.363:Truck?.524:.557);
            double Height=Top(X0,0,H*(Rear?.626:1.)).Z;
            for (double Sign:{-1.,1.})
                Height=FMath::Max(Height,Top(X0+Sign*.391*Length,Width*.874,Height).Z);
            const P Center(X0,0,Height+.083);
            for (double Sign:{-1.,1.})
                for (double End:{-1.,1.})
                {
                    const P Rail=Center+P(Length*End*.376,Sign*Width*.854,0);
                    const P Mount=Top(Rail.X,Rail.Y,Height-.193)-Z*.017;
                    M.Rod(Gun,Mount,Rail,.031);
                    M.Press(Carbon,Mount+Z*.019,P(.17,.089,.042),.013);
                }
            Basket(Center,Length,Width,Small||Open);
        }
    }
    void TwoWheels(int Option)
    {
        const bool Cycle=D.Bicycle();
        if (Option==1)
        {
            for (double Sign:{-1.,1.})
            {
                const P Mid(-W*.303,Sign*B*.513,R+.119);
                const P Tail(-W*1.081,Sign*B*.547,R+.247);
                if (Electric)
                {
                    M.Bar(D.Paint,Mid,Tail,.042,.066);
                    M.Bar(Ice,Mid+Y*(Sign*.022),Tail+Y*(Sign*.024),.019,.017);
                }
                else
                {
                    M.Tube(Grey,Mid,Tail,.046,.071,12);
                    M.Tube(Bright,Tail,Tail-X*.057,.071,.052,12);
                    M.Rod(Shadow,Tail-X*.056,Tail-X*.061,.039,10);
                    M.Rod(Carbon,Mid,Mid-Y*Sign*.086,.044);
                }
            }
        }
        else if (Option==2)
        {
            const P Cross(W*.79,0,R*(Cycle?2.347:2.401));
            for (double Sign:{-1.,1.})
            {
                const P End=Cross+Y*(Sign*.142);
                M.Rod(Gun,Cross-X*.176,End,.021);
                Pod(End,Cycle?.051:.074);
                M.Bar(D.Accent,End+Y*(Sign*.047),End+P(-.124,Sign*B*.548,.059),.089,.041);
            }
        }
        else if (Option==3)
        {
            const P Center(W*.638,0,R*2.214);
            for (double Sign:{-1.,1.})
            {
                M.Foil(D.Paint,Center+P(-.216,Sign*.071,.016),Center+P(.158,Sign*.067,.083),
                    Center+P(.066,Sign*B*.867,.017),Center+P(-.123,Sign*B*.833,-.117),.036);
                M.Rod(Carbon,Center,Center+P(-.176,Sign*.126,-.083),.031);
            }
        }
        else
        {
            for (double Sign:{-1.,1.})
            {
                const P Center(-W*.913,Sign*(Cycle?.161:.247),R*1.589);
                M.Bar(Gun,Center,Center-Y*(Sign*.176)+Z*.113,.037,.044);
                M.Press(Charcoal,Center,P(.366,.188,.275),.056,.419);
                M.Press(D.Paint,Center+Z*.097,P(.384,.191,.126),.033,.47);
                M.Block(Scarlet,Center-P(.184,0,.032),P(.017,.117,.031));
                M.Press(Grey,Center+P(0,Sign*.096,.063),P(.057,.023,.061),.011);
            }
        }
    }
    void Aircraft(int Option)
    {
        const double Width=FMath::Clamp(FMath::Min(A*.119,B*.121),.179,.857);
        const P Mount=Bottom(.296*A,0,H*.269);
        if (Option==1||Option==3)
        {
            for (double Sign:{-1.,1.})
            {
                const P Root=Bottom(.082*A,Sign*Width,H*.238);
                const P Tip=Root+P(-Width*.731,Sign*Width*1.782,-Width*.541);
                if (Option==1)
                {
                    M.Bar(D.Paint,Root-Z*.017,Tip,.068,.067);
                    M.Rod(D.Accent,Tip-X*Width,Tip+X*Width,Width*.113,10);
                    M.Sphere(Ice,Tip+X*Width,P(.039,.038,.038),10);
                }
                else
                {
                    M.Foil(D.Paint,Root-X*Width,Root+X*Width,Tip+X*.226*Width,Tip-X*.721*Width,Width*.103);
                    M.Foil(Carbon,Tip-X*.754*Width,Tip+X*.239*Width,
                        Tip+P(-.091,Sign*.093,-Width*.368),Tip+P(-Width*.91,Sign*.093,-Width*.431),Width*.084,Y);
                }
            }
        }
        else if (Option==2)
        {
            M.Rod(Gun,Mount+Z*.034,Mount-Z*.141,.047);
            Lamps(Mount-Z*.163,Width*.861,4);
        }
        else
        {
            const P PodCenter=Bottom(-.174*A,0,H*.169)-Z*Width*.331;
            M.Press(Gun,PodCenter+Z*Width*.264,P(.461*Width,Width*.848,.423*Width),.042);
            M.Sphere(Carbon,PodCenter,P(Width*1.461,Width*.459,Width*.453),16);
            M.Sphere(D.Paint,PodCenter-X*Width*.261,P(Width*1.281,Width*.478,Width*.439),16);
            M.Ring(White,PodCenter-X*Width*.311,X,Width*.459,.012,18);
        }
    }
    void Marine(int Option)
    {
        const double Width=FMath::Clamp(B*.569,.181,.91);
        const double Aft=-A*.696;
        const P Post=Top(Aft,0,H*.584);
        if (Option==3)
        {
            Airfoil(Post,Width,.428);
            return;
        }
        if (Option==2)
        {
            const P Bow=Top(A*.422,0,H*.483);
            Lamps(Bow+Z*.032,Width*.754,4);
            return;
        }
        for (double Sign:{-1.,1.})
        {
            if (Option==1)
            {
                const P Anchor=Side(-A*.462,.143,Sign,B*.787);
                M.Bar(Gun,Anchor,Anchor+P(-.046,Sign*.231,.054),.051,.062);
                const P Tip=Anchor+P(-.046,Sign*.231,.054);
                M.Rod(Carbon,Tip-X*.538,Tip+X*.31,.079,14);
                M.Tube(D.Paint,Tip+X*.31,Tip+X*.613,.082,.019,14);
                M.Ring(D.Accent,Tip-X*.394,X,.081,.011,12);
            }
            else
            {
                const P Seat=Top(Aft,Width*Sign,Post.Z);
                M.Rod(Alloy,Seat,Seat+Z*.353,.024);
                M.Ring(Amber,Seat+P(0,Sign*.016,.223),Y,.169,.046,20);
                M.Bar(White,Seat+P(-.116,Sign*.014,.346),Seat+P(-.071,Sign*.016,.313),.096,.098);
                M.Bar(White,Seat+P(.116,Sign*.014,.346),Seat+P(.071,Sign*.016,.313),.096,.098);
            }
        }
    }
    void Tailpipes(int Grade)
    {
        if (D.Is(TEXT("torpedogp"))) return;
        if (Electric||Plane||Boat||D.Spec.Ability==TEXT("rocket")||D.Spec.Ability==TEXT("icesail")) return;
        const FFinish Straw(210,163,101,EMat::Metal),Oxide(73,105,182,EMat::Metal);
        const bool Twin=Grade==3;
        const bool SideExit=Grade==4;
        const double Radius=FMath::Clamp(B*(Twin?.059:.076),Bike?.031:.044,Heavy?.127:.086);
        for (double Sign:{-1.,1.})
        {
            if (Bike&&Sign<0.&&Grade<3) continue;
            auto V=[&](double Ax,double Out,double Up){return P(Ax,Sign*Out,Up);};
            const double Guard=D.Options.Bumper>2&&!SideExit?.217:D.Options.Bumper&&!SideExit?.081:0.;
            const double Level=D.Is(TEXT("sprayer"))?2.184:Bike?R*1.356:Small?FMath::Clamp(R*.823,.151,.447):
                FMath::Max(.132,FMath::Min(H*.401,Belly+Radius*1.476+Guard));
            if (Bike||SideExit)
            {
                const double Run=FMath::Max(.171,W-R-.063);
                const P Start=Side(.714*Run,Level,Sign,B*.794);
                const P Angle=Bike?V(-.943,.096,.312):V(-.79,.61,.071);
                const P Exit=Bike?V(-.896*W,FMath::Max(B*.631,.193),R*1.846):
                    Side(-.817*Run,Level,Sign,B*.886)+V(-.021,.173,.019);
                const P Elbow=Exit-Angle*.24;
                const P Front=Bike?V(.157,.19,R+.021):V(.731*Run,FMath::Abs(Elbow.Y),Level);
                M.Rod(Gun,Start,Front,.051);
                M.Tube(Bright,Front,Elbow,.044,Radius*.867,14);
                M.Tube(Grade==2?Oxide:Alloy,Elbow,Exit,Radius*.861,Radius,16);
                M.Ring(Bright,Exit,Angle,Radius,.007,16);
                M.Rod(Shadow,Exit-Angle*.031,Exit+Angle*.007,Radius*.83,16);
                M.Bar(Gun,FMath::Lerp(Front,Elbow,.77),FMath::Lerp(Front,Elbow,.77)+V(0,-.153,.057),.061,.037);
                if (Grade==2) M.Ring(Straw,Exit-Angle*.073,Angle,Radius,.011,16);
                D.Add(Flame,Exit,Angle.ToOrientationQuat()).Tube(Orange,O,X*.379,Radius*.724,.004,10);
                continue;
            }
            const double Width=B*(Small?.354:Heavy?.646:.604);
            const P Root=RearOutlet(Sign,Width,Level,Radius);
            const double Spacing=Twin?1.117*Radius:0.;
            const FFinish Material0=Grade==2?Oxide:Grade==3?Gun:Bright;
            M.Press(Carbon,Root,P(.153,Radius*(Twin?4.859:2.61),Radius*2.477),Radius*.813,.584);
            M.Press(Gun,Root-X*.069,P(.051,Radius*(Twin?4.59:2.44),Radius*2.276),.021,.619);
            // Scale jet pulses from the outlet, keeping the hot end pinned
            // to the exhaust even on long vehicles and twin side pipes.
            const P Nozzle=Root-X*(.194+Guard*.582);
            FMesh& Flames=D.Add(Flame,Nozzle);
            for (int K=0;K<(Twin?2:1);K++)
            {
                const P Offset=V(K?.027:0.,Spacing*(K?1.:-1.),0.);
                const P Outlet=Nozzle+Offset;
                const P Entry=Outlet+X*.359;
                M.Tube(Material0,Entry,Outlet,Radius*.813,Radius,20);
                M.Rod(Shadow,Outlet+X*.016,Outlet-X*.003,Radius*.869,20);
                M.Ring(Grade==2?Oxide:Bright,Outlet,X,Radius,.007,20,5);
                if (Grade==2)
                {
                    M.Ring(Straw,Outlet+X*.079,X,Radius*.946,.009,20,5);
                    M.Ring(FFinish(125,65,131,EMat::Metal),Outlet+X*.056,X,Radius*.969,.009,20,5);
                    M.Ring(Alloy,Outlet+X*.109,X,Radius*.959,.017,20,5);
                }
                else
                    M.Ring(Alloy,Outlet+X*.061,X,Radius*.979,.009,20,5);
                const double Length=Radius*(Grade==2?7.61:K?4.391:5.439);
                Flames.Tube(Orange,Offset,Offset-X*(Length*.686),Radius*.817,Radius*.334,12);
                Flames.Tube(Plasma,Offset-X*(Length*.684),Offset-X*Length,Radius*.334,.001,12);
            }
        }
    }
    void Spoiler(int Grade)
    {
        if (Plane||Boat||D.Spec.Ability==TEXT("tank")||D.Spec.Ability==TEXT("dozer")||
            D.Spec.Ability==TEXT("icesail")||D.Is(TEXT("activeev"))||D.Is(TEXT("formula"))||D.Is(TEXT("wingmuscle"))) return;
        // For two-wheelers the same slots select progressively larger
        // pairs of carbon winglets mounted to the front fairing.
        if (Bike)
        {
            if (D.Bicycle()||D.Is(TEXT("splitrim"))) return;
            for (double S:{-1.,1.})
            {
                const double Level=FMath::Min(H*.639,R*2.557);
                const P Mount=Side(W*.729,Level,S,B*.494);
                const P Root=Mount-Y*S*.037;
                const P Tip=Mount+P(-.031,S*(.071+.043*Grade),.011+.011*Grade);
                M.Foil(Carbon,Root-X*.109,Root+X*.113,Tip+X*.043,Tip-X*.099,.023);
                M.Bar(D.Paint,Tip-X*.097,Tip+X*.043,.029,.043);
                if (Grade>=3)
                    M.Foil(D.Paint,Root+P(-.101,0,.054),Root+P(.094,0,.054),
                        Tip+P(.046,0,.061),Tip+P(-.091,0,.061),.019);
                if (Grade==4) M.Bar(D.Accent,Tip-X*.056,Tip-X*.046+Z*.079,.041,.099);
            }
            return;
        }
        const bool Hatch=D.Is(TEXT("hatch"))||D.Is(TEXT("rally"))||D.Is(TEXT("suv"))||
            (D.Profile&&(D.Profile->Has(TEXT("estate"))||D.Profile->GlassRear<-.885));
        // Tractor air deflectors sit over the cab, leaving the hitch clear.
        const bool Cab=OverCab();
        const double Along=Cab?D.Eye.X-.448:Hatch?-.783*A:Heavy?-.839*A:Small?-.833*A:-.9*A;
        const double Scale=FMath::Clamp(B,.549,1.249);
        const double Width=B*(Grade==4?1.046:Grade==3?.979:Grade==2?.901:.823);
        const double Center=Top(Along,0,H*.611).Z;
        const P Post=Top(Along,.553*Width,Center);
        const double Base=FMath::Max(Center,Post.Z);
        if (Grade<3)
        {
            const bool Kick=Grade==2;
            const double Height=(Kick?.21:.074)*Scale,Depth=(Kick?.234:.146)*Scale;
            auto LipAt=[&](double U,double V){
                const double C=FMath::Abs(U);
                return P(Along+.087*C*C-Depth*V,Width*U,
                    Lerp(Center,Post.Z,C*C)+V*Height*(1.+(Kick?.324:.141)*C)-.036*(1.-V));};
            for (int J=0;J<18;J++)
            {
                const double U=J/9.-1.,T=U+1./9.;
                M.Foil(Kick?D.Paint:Carbon,LipAt(U,0),LipAt(T,0),LipAt(T,1),LipAt(U,1),.046*Scale);
                M.Bar(Kick?Carbon:D.Paint,LipAt(U,1),LipAt(T,1),.031*Scale,.051*Scale);
            }
            for (double Side0:{-1.,1.})
            {
                const P Root=LipAt(Side0*.771,.014);
                M.Bar(Gun,Root,Top(Root.X+.023,Root.Y,Root.Z)-Z*.061,.091,.089);
                if (Kick) M.Foil(Carbon,LipAt(Side0,0),LipAt(Side0,1),
                    LipAt(Side0,1)+Z*.041,LipAt(Side0,0)+X*.097,.033,Y);
            }
            return;
        }
        if (Grade==3)
        {
            Airfoil(P(Along,0,Base),Width,FMath::Clamp(.297*Scale,.137,.476));
            return;
        }
        const double Height=FMath::Clamp(.494*Scale,.281,.799);
        const double Depth=.321*Scale;
        auto ProfileAt=[&](double U,double T,bool Upper)
        {
            const double V=U*U;
            const double Span=Upper?.661:1.;
            return P(Along-.119*Scale+Scale*.059*V-Depth*T*Span+
                Depth*(Upper?.287:.523),Width*U,Base+Height+
                Scale*(Upper?.161:0.)+.044*V*Scale+T*Scale*(Upper?.067:.074));
        };
        for (bool Upper:{false,true})
        for (int J=0;J<16;J++)
        {
            const double U=J/8.-1.,T=U+.125;
            M.Foil(Upper?D.Paint:Carbon,ProfileAt(U,0.,Upper),ProfileAt(T,0.,Upper),
                ProfileAt(T,1.,Upper),ProfileAt(U,1.,Upper),.039*Scale);
            M.Bar(Upper?D.Accent:D.Paint,ProfileAt(U,1.,Upper),ProfileAt(T,1.,Upper),.031,.037);
        }
        for (double S:{-1.,1.})
        {
            const P Foot=Top(Along,.481*Width*S,Base)-Z*.041;
            const P Hinge=ProfileAt(.481*S,.117,false);
            M.Foil(Gun,Foot-X*.077,Foot+X*.139,Hinge+X*.113,Hinge-X*.016,.053,Y);
            M.Bar(Bright,Foot+P(.091,.031*S,0),Hinge+P(.066,.031*S,.011),.023,.033);
            M.Press(Carbon,Foot+Z*.041,P(.293,.123,.077),.029);
            const P Front=ProfileAt(S,0.,false),Rear=ProfileAt(S,1.,false);
            M.Foil(Carbon,Rear-X*.073-Z*.081,Front+X*.084-Z*.059,
                Front+P(.039,0,.23),Rear+P(-.047,0,.221),.036,Y);
            M.Bar(D.Accent,Front+P(.046,.021*S,.031),Rear+P(-.031,.021*S,.186),.029,.067);
            M.Bar(Ice,Front+P(.063,.031*S,.117),Front+P(.044,.031*S,.216),.016,.039);
        }
    }
    // Sample the shell once per bumper. The four fixed stations avoid following
    // individual vents, number plates and exhaust tips into the body.
    void Bumpers(int Option)
    {
        const bool BigFoot=D.Is(TEXT("monster"));
        const double S=FMath::Clamp(B,.731,1.241);
        const double Span=B*(BigFoot?.619:D.Is(TEXT("microbubble"))?.791:Heavy?.872:.911);
        for (double Sign:{-1.,1.})
        {
            const bool Front=Sign>0.;
            const P Out=X*(Sign*S),Up=Z*S;
            const double Under=Bottom(Sign*.82*A,.264*Span,Belly).Z;
            const double Base=FMath::Clamp(Under,FMath::Max(.083,Belly-.112),Belly+.236);
            const double Level=Base+(Option==3?.094:Option==4?.042:.007)*S;
            auto Probe=[&](double T,double Expected){
                const double Nose=Sign*Surface(P(0,Span*T,Base+.127*S),0,Sign,Expected*Sign);
                return FMath::Clamp(Nose,Expected-.112*S,Expected+.101*S);
            };
            const double Crown=Probe(0.,A);
            const double Inner=Probe(.421,Crown-.014*S);
            const double Corner=Probe(.814,Inner-.067*S);
            const double Edge=FMath::Min(Corner,Probe(.957,Corner-.139*S));
            auto Rim=[&](double Offset,double Depth=0.,double Height=0.){
                const double T=FMath::Abs(Offset);
                const double Reach=T<.421?Lerp(Crown,Inner,T/.421):
                    T<.814?Lerp(Inner,Corner,(T-.421)/.393):Lerp(Corner,Edge,(T-.814)/.143);
                const double Rise=Option==1?.073*Ease((T-.481)/.534):Option==2?.031*T*T:0.;
                return P(Sign*(Reach+Depth*S),Span*Offset,Level+S*(Height+Rise));
            };
            auto Link=[&](P Target,double Radius){
                const double Where=Surface(Target,0,Sign,Sign*.872*A);
                M.Rod(Gun,P(Sign*FMath::Clamp(Sign*Where-.081,.721*A,A),Target.Y,Target.Z),Target,Radius*S);
            };
            if (Option==1||Option==2)
            {
                const bool GT=Option==2;
                // A continuous lip curls up onto the cheeks. On a race car it
                // becomes a flat splitter up front and an upswept exit aft.
                auto Blade=[&](double T){
                    const double Shoulder=Ease((FMath::Abs(T)-.547)/.466);
                    return Rim(T,GT?(Front?.221:.186):.134,
                        GT?(Front?-.023:.039-.035*Shoulder):-.011);
                };
                for (int I=-8;I<8;I++)
                {
                    const double T=I/8.,U=(I+1.)/8.;
                    const P L=Blade(T),Q=Blade(U);
                    const P L0=Rim(T,-.249,GT&&!Front?-.043:.011);
                    const P Q0=Rim(U,-.249,GT&&!Front?-.043:.011);
                    M.Foil(Carbon,L0,L,Q,Q0,.037*S);
                    M.Bar(D.Accent,L+Out*.003,Q+Out*.003,.012*S,.017*S);
                    if (!GT)
                    {
                        const P L1=L+Up*.039-Out*.026,Q1=Q+Up*.039-Out*.026;
                        M.Foil(D.Paint,L1-Out*.223,L1,Q1,Q1-Out*.223,.059*S);
                        if (FMath::Abs(T+U)>.94)
                        {
                            const P L2=Rim(T,-.048,.133),Q2=Rim(U,-.048,.133);
                            M.Foil(D.Paint,L1,L2,Q2,Q1,.043*S,X);
                        }
                    }
                }
                for (double SideSign:{-1.,1.})
                {
                    const P End=Blade(SideSign);
                    const P Fix=Blade(SideSign*.317)-Out*.212;
                    const P Backing=Bottom(Sign*A*.811,Fix.Y,Base+.094);
                    M.Foil(Gun,Fix+Out*.079,Backing-Out*.073,Backing-Out*.054+Up*.156,
                        Fix+Out*.085+Up*.036,.054*S,Y);
                    if (!GT)
                    {
                        const P L=Blade(SideSign*.54)+Up*.073-Out*.018;
                        const P Q=Blade(SideSign*.85)+Up*.074-Out*.022;
                        M.Bar(Shadow,L-Out*.027,Q-Out*.027,.084*S,.054*S);
                        M.Bar(Front?Ice:Scarlet,L+Out*.019,Q+Out*.019,.019*S,.022*S);
                        M.Foil(D.Paint,End-Out*.194,End,End-Out*.039+Up*.091,End-Out*.279+Up*.106,.026*S,Y);
                    }
                    else if (Front)
                    {
                        const P Brace=Blade(SideSign*.427)-Out*.029;
                        M.Rod(Alloy,Brace,Rim(SideSign*.393,-.039,.169),.011*S);
                        M.Rod(Gun,Brace,Brace+Up*.029,.024*S);
                        const P Tip=End+Up*.134-Out*.073;
                        M.Foil(Carbon,End-Out*.24,End,Tip,Tip-Out*.174+Up*.038,.022*S,Y);
                        for (int K=0;K<2;K++)
                        {
                            const double H0=.089+.102*K;
                            const P Root=Rim(SideSign*.716,.067,H0);
                            const P Outboard=Rim(SideSign*1.07,.091,H0+.064);
                            M.Foil(Carbon,Root-Out*.103,Root,Outboard,Outboard-Out*.201+Up*.038,.021*S);
                            M.Bar(D.Accent,Root+Out*.007,Outboard+Out*.007,.017*S,.021*S);
                        }
                    }
                }
                if (GT&&!Front)
                {
                    for (int K=-3;K<=3;K++)
                    {
                        const P End=Blade(K*.261)+Out*.042;
                        M.Foil(Carbon,End-Out*.392-Up*.078,End-Up*.074,
                            End+Up*.063,End-Out*.338+Up*.113,.018*S,Y);
                        M.Bar(D.Accent,End-Up*.061,End+Up*.052,.026*S,.011*S);
                    }
                    const P Rain=Blade(0.)+Up*.101-Out*.013;
                    M.Press(Black,Rain-Out*.067,P(.187,.236,.112)*S,.017);
                    M.Press(Scarlet,Rain+Out*.029,P(.018,.181,.054)*S,.008);
                    for (int I=-2;I<=2;I++)
                        M.Block(Gun,Rain+Out*.043+Y*(S*I*.033),P(.016,.009,.056)*S);
                }
                continue;
            }
            if (Option==3)
            {
                // Wrapping bumper tubes, tied into both chassis horns.
                const double Rise=Front?.453:.176;
                const P Beam=Rim(0,.177);
                M.Press(Gun,Beam,P(.213*S,1.161*Span,.146*S),.033);
                for (double SideSign:{-1.,1.})
                {
                    const P Strut=Beam+Y*(SideSign*.386*Span);
                    const P Peak=Strut+Up*Rise-Out*.046;
                    Link(Strut,.047);
                    M.Foil(Carbon,Strut-Out*.131-Up*.107,Strut+Out*.089-Up*.066,
                        Peak+Out*.083+Up*.044,Peak-Out*.058+Up*.064,.076*S,Y);
                    M.Bar(Grey,Strut+Out*.096-Up*.061,Peak+Out*.093+Up*.031,.056*S,.024*S);
                    for (double Offset:{-.018,.114})
                    {
                        const P Start=Strut+Up*Offset,Joint=Rim(SideSign*.812,.132,Offset);
                        const P Tip=Rim(SideSign*.921,-.201,Offset);
                        M.Rod(Alloy,Start,Joint,.036*S,10);
                        M.Rod(Alloy,Joint,Tip,.036*S,10);
                        M.Sphere(Alloy,Joint,P(.037,.037,.037)*S,10);
                        if (Offset<0.) M.Rod(Gun,Tip,Tip+Up*.132,.047*S);
                    }
                    M.Rod(Carbon,Strut+Up*.043,Peak,.047*S);
                    const P Tow=Beam+P(S*.111*Sign,SideSign*.264*Span,-.034*S);
                    M.Bar(Gun,Tow-Out*.086,Tow,.034*S,.059*S);
                    M.Ring(Red,Tow-Up*.034,X,.049*S,.013*S,14,6);
                    M.Press(Front?Orange:Scarlet,Rim(SideSign*.711,.179,.115),P(.034,.094,.039)*S,.009);
                }
                for (int I=0;I<(Front?3:1);I++)
                {
                    const P Cross=Beam+Up*(Rise-I*.134)-Out*.024;
                    M.Rod(Front?Gun:Alloy,Cross-Y*.386*Span,Cross+Y*.386*Span,.033*S);
                }
                const P Center=Beam-Out*.011+Up*.081;
                if (!Front)
                {
                    M.Press(Black,Center,P(.214*S,.677*Span,.029*S),.009);
                    for (int I=-5;I<=5;I++)
                        M.Block(Grey,Center+Y*(Span*I*.057)+Up*.019,P(.158,.021,.019)*S);
                }
                continue;
            }
            // Rally skid plate and cage with protected driving lamps up front.
            const double Full=Span*.569;
            const P Deck=Rim(0.,.173,.076);
            M.Foil(Alloy,Deck-Y*Full-Out*.378-Up*.123,Deck-Y*Full,
                Deck+Y*Full,Deck+Y*Full-Out*.378-Up*.123,.042*S);
            M.Rod(Carbon,Deck-Y*Full,Deck+Y*Full,.047*S,10);
            for (double SideSign:{-1.,1.})
            {
                const P CornerPost=Deck+Y*(Full*SideSign);
                const P Stop=Rim(SideSign*.904,.113,.138);
                Link(CornerPost,.038);
                M.Rod(Carbon,CornerPost,Stop,.046*S,10);
                M.Rod(Gun,Stop,Stop-Out*.294,.041*S);
                M.Ring(Alloy,CornerPost,Y,.047*S,.011*S,12,5);
                const P SideLamp=Stop-Out*.042+Up*.079;
                M.Press(Carbon,SideLamp,P(.105,.141,.114)*S,.027);
                M.Press(Front?Orange:Scarlet,SideLamp+Out*.056,P(.021,.106,.059)*S,.012);
                if (!Front&&D.Options.Addons!=2&&!D.Is(TEXT("rally")))
                {
                    const double Width=D.TireWidth(false)*1.12;
                    const int Axle=D.Spec.Ability==TEXT("bogie")?4:2;
                    const P Wheel=D.LinkedHub(Axle+(SideSign>0.?1:0));
                    const P Flap(Wheel.X-R-.087,Wheel.Y,R*.796);
                    const P Hanger=Flap+P(.028,0,R*.481);
                    const P Bracket=Hanger-Y*(SideSign*.496*Width);
                    M.Rod(Grey,Bracket,Hanger+Y*(SideSign*.466*Width),.027*S);
                    M.Rod(Gun,Bracket,Deck+Y*(SideSign*.851*Full),.026*S);
                    M.Block(Rubber,Flap,P(.028,Width,R*1.023),FRotator(-9,0,0));
                    M.Block(Red,Flap+P(-.048,0,-R*.323),P(.026,Width*.973,.042),FRotator(-9,0,0));
                }
            }
            if (Front) Lamps(Deck+Out*.023,Full*.819,D.Is(TEXT("rally"))?2:4);
            else
            {
                const P Handle=Deck+Y*(Full*.647)+Out*.058;
                M.Rod(Gun,Handle-Out*.119,Handle,.038*S);
                M.Ring(Red,Handle-Up*.019,X,.066*S,.016*S,16,6);
                for (int I=-2;I<=2;I++)
                    M.Block(Gun,Deck-Out*.174-Up*.036+Y*(Full*I*.367),P(.163,.031,.013)*S,FRotator(18,0,0));
            }
        }
    }
    void Accessory(int Option)
    {
        if (D.Spec.Ability==TEXT("canopy"))
        {
            const P Pack(-.384,0,1.111);
            M.Press(Option%2?D.Paint:D.Accent,Pack,P(.079,.287,.198),.026,.467);
            for (double Sign:{-1.,1.})
            {
                M.Bar(Carbon,Pack+P(-.041,Sign*.093,-.106),Pack+P(-.041,Sign*.093,.117),.046,.022);
                if (Option>=3) M.Rod(Orange,Pack+P(-.039,Sign*.117,0),Pack+P(-.056,Sign*.202,0),.019,6);
            }
            return;
        }
        if (Bike) TwoWheels(Option);
        else if (Plane) Aircraft(Option);
        else if (Boat) Marine(Option);
        else Road(Option);
    }
};
}
// Separate power-switched bulbs from running lights, tail lamps and indicators.
// Individual indices are moved once during construction, so switching lamps
// can change one material without rebuilding panels or losing collision dents.
void FDesign::SignalLamps()
{
    if (Is(TEXT("stretch"))) return;
    FMesh& Bulbs=Add(Headlamps);
    const double MinimumX=.13*A;
    for (auto& Part:Parts)
    {
        if (Part->Channel!=Body&&Part->Channel!=Outside) continue;
        FProcMeshSection* Lamps=Part->Mesh.Sections.Find(EMat::Lamp);
        if (!Lamps||Lamps->ProcIndexBuffer.IsEmpty()) continue;
        FProcMeshSection& Socket=Bulbs.Sections.FindOrAdd(EMat::Lamp);
        auto& Indices=Lamps->ProcIndexBuffer;
        const auto& Points=Lamps->ProcVertexBuffer;
        TArray<int32> Mapped;
        Mapped.Init(-1,Points.Num());
        int32 Keep=0;
        for (int K=0;K+2<Indices.Num();K+=3)
        {
            const auto& First=Points[Indices[K]];
            const FColor Tone=First.Color;
            if (First.Position.X*.01+Part->Origin.X>MinimumX&&(Tone.G>52||Tone.B>79))
            {
                for (int J=0;J<3;J++)
                {
                    const int32 Index=Indices[K+J];
                    int32& Next=Mapped[Index];
                    if (Next<0)
                    {
                        Next=Socket.ProcVertexBuffer.Add(Points[Index]);
                        auto& Point=Socket.ProcVertexBuffer[Next];
                        Point.Position+=Part->Origin*100.;
                        Socket.SectionLocalBox+=Point.Position;
                    }
                    Socket.ProcIndexBuffer.Add(Next);
                }
            }
            else
            {
                for (int J=0;J<3;J++) Indices[Keep++]=Indices[K+J];
            }
        }
        Indices.SetNum(Keep,EAllowShrinking::No);
        if (!Keep) Part->Mesh.Sections.Remove(EMat::Lamp);
    }
    if (Bulbs.Sections.Contains(EMat::Lamp)&&Bulbs.Sections[EMat::Lamp].ProcIndexBuffer.IsEmpty())
        Bulbs.Sections.Remove(EMat::Lamp);
    if (Is(TEXT("combine"))||Is(TEXT("hinge"))||Is(TEXT("tipper"))||Is(TEXT("dray"))) return;
    if (Spec.Kind==EKind::Bike||Bicycle()||Spec.Ability==TEXT("icesail")||
        Spec.Ability==TEXT("tank")||Spec.Ability==TEXT("dozer")) return;
    Garage::FMounts Mounts(*this);
    FMesh& Reverse=Add(ReverseLamp);
    const double Breadth=FMath::Clamp(B*.127,.064,.186);
    const double Level=FMath::Max(R*.91,FMath::Min(.37*H,.84));
    for (double Sign:{-1.,1.})
    {
        const double Span=Sign*B*(Commercial()?.697:.497);
        double Hit=Mounts.Surface(P(0,Span,Level),0,-1.,0.);
        if (Hit>-.693*A) continue;
        const P Lens(Hit-.023,Span,Level);
        Mounts.M.Press(Carbon,Lens+X*.021,P(.064,Breadth*1.166,.054),.017,.481);
        Mounts.M.Press(Grey,Lens-X*.011,P(.014,Breadth,.033),.006);
        Reverse.Press(Ice,Lens-X*.021,P(.013,Breadth,.039),.006);
    }
}

void FDesign::Customize()
{
    const bool FieldKit=Is(TEXT("combine"))||Is(TEXT("hinge"))||Is(TEXT("tipper"))||Is(TEXT("dray"))||Is(TEXT("stretch"));
    if (!FieldKit&&(Options.Glow||Options.Addons||Options.Exhaust||Options.Wing||Options.Bumper))
    {
        Garage::FMounts PartsBuilder(*this);
        if (Options.Glow) PartsBuilder.Glow(Options.Glow);
        if (Options.Addons) PartsBuilder.Accessory(Options.Addons);
        if (Options.Exhaust) PartsBuilder.Tailpipes(Options.Exhaust);
        if (Options.Wing) PartsBuilder.Spoiler(Options.Wing);
        if (Options.Bumper) PartsBuilder.Bumpers(Options.Bumper);
    }
    const FFinish Tints[]={Glass,FFinish(13,17,25),FFinish(103,65,44),FFinish(22,65,127),FFinish(132,163,183)};
    const FFinish Lamps[]={Ice,FFinish(255,217,156),FFinish(99,190,255),FFinish(255,147,32),FFinish(255,113,178)};
    for (auto& Part:Parts)
    {
        if (Part->Channel!=Body&&Part->Channel!=Outside&&!BeamPart(Part->Channel)) continue;
        if (Options.Tint)
            if (auto* Pane=Part->Mesh.Sections.Find(EMat::Glass))
                for (auto& Point:Pane->ProcVertexBuffer)
                    if (Point.Color==Glass.Color) Point.Color=Tints[Options.Tint].Color;
        if (Options.Lights)
            if (auto* Lamp=Part->Mesh.Sections.Find(EMat::Lamp))
                for (auto& Point:Lamp->ProcVertexBuffer)
                    if (Point.Color.G>69&&Point.Color.B>46) Point.Color=Lamps[Options.Lights].Color;
    }
}
}
