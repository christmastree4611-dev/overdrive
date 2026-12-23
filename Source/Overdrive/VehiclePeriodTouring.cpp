#include "VehicleDesign.h"
#include "VehicleMirrors.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork::Period {
namespace {
// Two hand-formed shells. Cross sections meet at the sill, shoulder and
// scuttle. Each painted panel shares a parameterization with its striping.
struct FCoach
{
    FDesign& D;
    FMesh& M;
    FMesh& G;
    FMesh& Stops;
    const bool GT;
    const double A,B,H,W,R,Waist,Cowl,Tail,Door,FrontPost,BackPost;
    const FFinish Paint,Ink,Band,Brightwork;
    explicit FCoach(FDesign& In)
        :D(In), M(D.Add()), G(D.Add(Outside)), Stops(D.Add(BrakeLamp)), GT(D.Is(TEXT("rotarygt"))),
        A(D.A),B(D.B),H(D.H),W(D.W),R(D.R),Waist(GT?.738:.849),
        Cowl(GT?.956:.741),Tail(GT?-1.746:-1.431),Door(GT?.735:.808),
        FrontPost(GT?.237:.359),BackPost(GT?-.648:-1.019),
        Paint(D.Paint),Ink(D.Livery?D.Accent:GT?FFinish(244,167,46):FFinish(108,26,38)),
        Band(GT?White:FFinish(249,235,200)),Brightwork(GT?Carbon:Bright)
        {}
    static constexpr double Base=.147;
    double Span(double Ax) const
    {
        return B-(GT?.119:.089)*FMath::Pow(FMath::Abs(Ax/A),6.);
    }
    P Top(double Ax,double Side) const
    {
        const double Drop=FMath::Pow(FMath::Abs(Ax/A),4.)*(Ax>0.?(GT?.198:.067):(GT?-.027:.021));
        const double Rise=GT?.054:.046;
        const double Edge=FMath::Abs(Side);
        const double Hip=GT?.084*Bell((FMath::Abs(Ax)-W)/.389)*Bell((Edge-.876)/.124):0.;
        return P(Ax,Side*(Span(Ax)-.049),Waist-Drop+Rise*(1.-FMath::Pow(Edge,3.))+Hip);
    }
    P Skin(double Ax,double T,double Sign,double Offset=0.) const
    {
        const P Upper=Top(Ax,Sign);
        const double Inset=.082*FMath::Pow(Sat((.32-T)/.32),2.)+.049*FMath::Pow(T,10.);
        const double Crease=GT?.024*Bell((T-.486)/.083):.013*Bell((T-.764)/.129);
        return P(Ax,Sign*(Span(Ax)-Inset+Crease+Offset),Lerp(Base,Upper.Z,T));
    }
    P SkinZ(double Ax,double Up,double Sign,double Offset=0.) const
    {
        return Skin(Ax,Sat((Up-Base)/(Top(Ax,Sign).Z-Base)),Sign,Offset);
    }
    void Flank(double Sign)
    {
        const double Arch=R+(GT?.063:.057);
        const double SpanX[]={-A,-W-Arch,-W+Arch,W-Arch,W+Arch,A};
        const P Out=Y*Sign;
        auto Side=[&](double,double){return Out;};
        for (int I=0;I<5;I++)
        {
            const bool Wheel=I%2!=0;
            const int Steps=Wheel?23:I==2?18:8;
            auto Cut=[&](double U){
                const double Ax=Lerp(SpanX[I],SpanX[I+1],Wheel?.5-.5*FMath::Cos(U*Half):U);
                const double Level=Wheel?R+Arch*FMath::Sin(U*Half):Base;
                return SkinZ(Ax,Level,Sign);};
            M.Surface(Paint,Steps,15,[&](double U,double V){
                const P Q=Cut(U);
                return SkinZ(Q.X,Lerp(Q.Z,Top(Q.X,Sign).Z,V),Sign);},Side);
            if (!Wheel) continue;
            const double Center=I==1?-W:W;
            auto ArchEdge=[&](double U,double V){
                const double Ax=Center-(Arch+.048*V)*FMath::Cos(U*Half);
                const double Up=R+(Arch+.051*V)*FMath::Sin(U*Half);
                const double Lip=(GT?.047:.026)+(D.Kit?.022:0.);
                return SkinZ(Ax,Up,Sign,.007+Lip*(1.-V*V));};
            M.Surface(Shadow,Steps,1,[&](double U,double V){return LerpPoint(ArchEdge(U,0.),Cut(U)-Out*.324,V);},
                [&](double U,double){return P(Center,Sign*B,R)-Cut(U);});
            M.Surface(GT?Ink:Paint,Steps,4,ArchEdge,Side);
            M.Surface(Brightwork,Steps,1,[&](double U,double V){return ArchEdge(U,V*.177)+Out*.004;},Side);
            for (double K:{0.,1.})
            {
                const double End=K>0.?1.:-1.;
                M.Surface(GT?Ink:Paint,4,2,[&](double U,double V){
                    const P Edge=ArchEdge(K,V);
                    const P Low=Skin(Edge.X,.0,Sign,.026*(1.-V));
                    return LerpPoint(Low,Edge,U);},Side);
                M.Quad(Shadow,Skin(Center+Arch*End,0.,Sign),Cut(K),Cut(K)-Out*.31,
                    Skin(Center+Arch*End,0.,Sign)-Out*.31,-X*End);
                if (GT&&K==0.)
                    for (int Bolt=0;Bolt<4;Bolt++)
                    {
                        const P Screw=ArchEdge(.109+Bolt*.261,.568);
                        M.Rod(Alloy,Screw-Out*.005,Screw+Out*.011,.009,6);
                    }
            }
        }
        // The lower two-tone panel wraps onto each end cap.
        for (int I=0;I<=4;I+=2)
        {
            const int Steps=I==2?19:7;
            auto Stripe=[&](FFinish Finish,double Bottom,double Upper,double Depth){
                M.Surface(Finish,Steps,4,[&](double U,double V){
                    const double Ax=Lerp(SpanX[I],SpanX[I+1],U);
                    return Skin(Ax,Lerp(Bottom,Upper,V),Sign,Depth);},Side);};
            Stripe(Ink,.02,GT?.361:.224,.006);
            Stripe(Band,GT?.36:.254,GT?.408:.277,.009);
            if (GT) Stripe(Ink,.427,.454,.008);
            if (D.Livery>1) Stripe(Band,.116,.166,.015);
        }
        auto Crease=[&](double L,double T,double U,double V){
            for (int I=0;I<7;I++)
            {
                auto Path=[&](double Q){return Skin(Lerp(L,U,Q),Lerp(T,V,Q),Sign,.006);};
                M.Rod(Gun,Path(I/7.),Path((I+1)/7.),.004,6);
            }};
        const double Front=GT?.638:.591, Rear=GT?-.649:-1.047;
        Crease(Front,.987,Front-.067,.173);
        Crease(Rear,.99,Rear+.297,.169);
        Crease(Front-.067,.171,Rear+.297,.17);
        if (!GT) Crease(-.21,.99,-.179,.181);
        for (int J=0;J<(GT?1:2);J++)
        {
            const P Grip=Skin(GT?-.464:J?-.796:-.043,.815,Sign,.016);
            M.Press(Black,Grip,P(.166,.019,.039),.006,.61);
            M.Bar(Brightwork,Grip-X*.073+Out*.019,Grip+X*.073+Out*.019,.024,.019);
            M.Rod(Alloy,Grip-X*.103,Grip-X*.103+Out*.011,.011,8);
        }
        if (!GT)
        {
            for (int K=0;K<23;K++)
            {
                const double A0=Lerp(-A,A,K/23.),A1=Lerp(-A,A,(K+1.)/23.);
                M.Rod(Bright,Skin(A0,.962,Sign,.013),Skin(A1,.962,Sign,.013),.012,7);
            }
            if (!D.Options.Exhaust)
            {
                const P Outlet(-.738,Sign*(B+.039),.143);
                M.Rod(Grey,P(.537,.54*Sign,.167),Outlet+X*.189,.046,11);
                M.Rod(Bright,Outlet+X*.251,Outlet,.053,15);
                M.Rod(Black,Outlet,Outlet-X*.011,.041,14);
            }
        }
        else
        {
            const P Latch=Skin(-1.67,.841,Sign,.014);
            M.Rod(Grey,Latch-Out*.023,Latch+Out*.023,.061,16);
            M.Rod(Gun,Latch+Out*.023,Latch+Out*.031,.044,16);
            M.Bar(Alloy,Latch+Out*.035-X*.037,Latch+Out*.035+X*.037,.017,.013);
            for (int K=0;K<4;K++)
            {
                const double U=.696+K*.022;
                M.Bar(Black,Skin(U,.583,Sign,.005),Skin(U+.061,.828,Sign,.011),.014,.017);
            }
        }
        const P Number=Skin(GT?-.041:.202,GT?.57:.563,Sign);
        const double Radius=GT?.196:.221;
        RaceMark::Roundel(M,Out,Carbon,GT?72:64,[&](double U,double V,double Height){
            return SkinZ(Number.X+Sign*Radius*U,Number.Z+Radius*V,Sign,.021+Height);});
        const P Marker=Skin(A-.181,.617,Sign,.023);
        M.Press(Brightwork,Marker,P(.122,.026,.044),.009);
        M.Press(Orange,Marker+Out*.016,P(.089,.021,.031),.006);
        if (D.Kit)
        {
            M.Bar(Carbon,Skin(-W+Arch,.011,Sign),Skin(W-Arch,.011,Sign),.167,.072);
            M.Bar(Ink,Skin(-W+Arch,.06,Sign,.073),Skin(W-Arch,.06,Sign,.073),.043,.076);
        }
    }
    static P LerpPoint(P A0,P A1,double T) {return A0+(A1-A0)*T;}

    P Pillar(double Ax,double T,double Sign) const
    {
        const double Upper=Ax>0.?FrontPost:BackPost;
        const double Width=Door-(GT?.156:.132)*T;
        const double Sill=Top(Ax,Sign*Door/(Span(Ax)-.049)).Z;
        return P(Lerp(Ax,Upper,T),Sign*Width,Lerp(Sill,H-.071,T));
    }
    P Sky(double Ax,double Side) const
    {
        const double Camber=1.-FMath::Square(Side);
        const double T=(Ax-BackPost)/(FrontPost-BackPost);
        return P(Ax,Side*(Door-(GT?.156:.132)),H-.071+.041*Camber+.031*FMath::Sin(T*Half));
    }
    P Pane(double End,double U,double V) const
    {
        const double Along=End>0.?Cowl:Tail;
        const double Side=2.*V-1.;
        const double Ax=Lerp(Along,End>0.?FrontPost:BackPost,U);
        P BasePoint=Top(Along,Side*Door/(Span(Along)-.049));
        P Q=LerpPoint(BasePoint,Sky(End>0.?FrontPost:BackPost,Side),U);
        Q.X=Ax+End*(1.-Side*Side)*.043*FMath::Sin(U*Half);
        Q.Z+=.013*FMath::Sin(U*Half)*(1.-Side*Side);
        return Q;
    }
    void Canopy()
    {
        D.Cabin(Door,Waist+.021,H*(GT?.864:.838),GT?-.227:-.192,GT?.83:.692);
        D.Windshield.Capture([&](double U,double V){return Pane(1.,U,V);});
        D.GlazedCabin(Door,Waist,Tail);
        auto Roof=[&](double U,double V){return Sky(Lerp(BackPost,FrontPost,U),2.*V-1.);};
        G.Surface(GT?Paint:Ink,10,16,Roof,[](double,double){return Z;});
        FMesh& Inside=D.Add(Interior);
        Inside.Surface(Leather,9,8,[&](double U,double V){return Roof(U,V)-Z*.011;},[](double,double){return -Z;});
        for (double End:{-1.,1.})
        {
            auto Screen=[&](double U,double V){return Pane(End,U,V);};
            G.Surface(Glass,8,16,Screen,[&](double,double){return X*End+Z;});
            for (int I=0;I<16;I++)
            {
                auto Lip=[&](double T,double K){return Screen(T,(I+K)/16.);};
                M.Rod(Brightwork,Lip(0.,0.),Lip(0.,1.),.014,7);
                M.Rod(GT?Paint:Ink,Lip(1.,0.),Lip(1.,1.),.029,9);
                G.Rod(Brightwork,Lip(1.,0.)-Z*.026,Lip(1.,1.)-Z*.026,.009,7);
            }
            // Taped rear pane with a heated wire grid.
            if (End<0.) for (int K=0;K<7;K++)
                for (int I=0;I<8;I++)
                    G.Rod(Gun,Screen(.153+.111*K,I/8.)-Z*.004,
                        Screen(.153+.111*K,(I+1.)/8.)-Z*.004,.0019,4);
            const double Fender=End>0.?Cowl:Tail;
            const double Outer=End*A;
            M.Surface(Paint,15,22,[&](double U,double V){
                return Top(Lerp(Fender,Outer,U),2.*V-1.);},[](double,double){return Z;});
            if (End>0.||!GT)
            {
                const double Center=GT?-.227:0.;
                auto Tape=[&](double Offset,double Width,FFinish Color){
                    M.Surface(Color,14,5,[&](double U,double V){
                        return Top(Lerp(Fender,Outer,U),Center+Offset+Width*(2.*V-1.))+Z*.0055;},
                        [](double,double){return Z;});};
                Tape(0.,GT?.163:.136,Ink);
                for (double S:{-1.,1.}) Tape(S*(GT?.213:.171),.017,GT?Band:Ink);
            }
            M.Surface(Paint,16,12,[&](double U,double V){
                return Skin(Outer,V,U>.5?1.:-1.)*P(1.,FMath::Abs(2.*U-1.),1.)+
                    Z*(V*(Top(Outer,2.*U-1.).Z-Top(Outer,1.).Z));},[&](double,double){return X*End;});
        }
        for (double Sign:{-1.,1.})
        {
            const P Out=Y*Sign;
            M.Surface(Paint,22,4,[&](double U,double V){
                const double Ax=Lerp(Tail,Cowl,U);
                return Top(Ax,Sign*Lerp(Door/(Span(Ax)-.049),1.,V));},[](double,double){return Z;});
            auto Window=[&](double T,double U){
                P Q=LerpPoint(Pillar(Tail,U,Sign),Pillar(Cowl,U,Sign),T);
                Q.Z+=.031*FMath::Sin(T*Half)*U;
                if (U<.999)
                {
                    const double Ax=Lerp(Tail,Cowl,T);
                    const double Low=Top(Ax,Door/(Span(Ax)-.049)).Z;
                    Q.Z=Lerp(Low,H-.071+.031*FMath::Sin(T*Half),U);
                }
                return Q;};
            auto Face=[&](double,double){return Out;};
            G.Surface(Glass,21,5,Window,Face);
            M.Surface(GT?Paint:Ink,8,6,[&](double T,double U){
                return Window(T*(GT?.171:.137),U)+Out*.013;},Face);
            const double Divider=GT?.411:.489;
            M.Surface(Brightwork,1,6,[&](double T,double U){
                const double Start=Divider-(1.-U)*(GT?.059:.028);
                return Window(Start+.026*T,U)+Out*.019;},Face);
            for (int I=0;I<15;I++)
            {
                auto Path=[&](double T,double U){return Window((I+T)/15.,U);};
                M.Rod(Brightwork,Path(0.,0.),Path(1.,0.),.017,8);
                M.Rod(GT?Paint:Ink,Path(0.,1.),Path(1.,1.),.032,9);
                G.Rod(Brightwork,Path(0.,1.)-Z*.033,Path(1.,1.)-Z*.033,.009,7);
            }
            const P Foot=Window(1.,0.),Post=Window(1.,1.);
            M.Rod(Paint,Foot,Post,.034,9);
            M.Rod(Brightwork,Foot+Out*.033,Post+Out*.033,.011);
            M.Rod(GT?Paint:Ink,Window(0.,0.),Window(0.,1.),.051,9);
            if (GT)
            {
                for (int I=0;I<6;I++)
                {
                    const double T=.157+.035*I;
                    M.Bar(Carbon,Window(T,.087)+Out*.021,Window(T+.029,.903)+Out*.021,.043,.027);
                }
            }
            else
                M.Rod(Bright,Window(.856,.006)+Out*.011,Window(.951,.989)+Out*.011,.012);
            const P Size=GT?P(.117,.201,.116):P(.117,.154,.151);
            const P Station=WingMirror::Station(P(Cowl-.116,Sign*(B+.131),Waist+.133),D.Eye,Foot,Post,Size,.042);
            const P Plate=Foot+Out*.047-X*.083;
            M.Press(Brightwork,Plate,P(.143,.081,.057),.021,.64);
            M.Rod(Brightwork,Plate,Station,.016,8);
            WingMirror::Fit(D,M,Station,Size,GT?Ink:Bright,!GT);
            // Single hoop and diagonal stay behind both seats.
            const P Mount(-.753,Sign*(Door-.094),Waist-.061);
            const P Peak(GT?-.577:-.747,Sign*(Door-.202),H-.129);
            G.Rod(Alloy,Mount,Peak,.024);
            G.Rod(Alloy,Peak,P(Peak.X,0.,H-.086),.024);
            G.Rod(Grey,Peak,P(Tail,Sign*(Door-.164),Waist),.021);
            if (Sign>0.) G.Rod(Bright,Peak,Mount*P(1,-1,1),.017);
        }
    }

    void Plaque(P Center,FFinish Letter)
    {
        const double Scale=GT?.074:.093;
        RaceMark::Paint(M,-X,Letter,GT?72:64,[&](double U,double V,double Height){
            return Center-X*Height+Y*(U*Scale)+Z*(V*Scale);});
        for (double S:{-1.,1.})
        {
            const P Mount=Center+Y*(S*.173);
            M.Rod(Grey,Mount+X*.003,Mount-X*.011,.009,8);
            M.Bar(Letter,Center+Y*(S*.074),Center+Y*(S*.156),.007,.009);
            M.Bar(Letter,Center+Y*(S*.094)-Z*.017,Center+Y*(S*.144)-Z*.017,.007,.009);
        }
    }
    void Saloon()
    {
        const FFinish Warm(255,227,163,EMat::Lamp);
        M.Press(Bright,P(A,0,.604),P(.096,1.621,.301),.041,.54);
        M.Press(Black,P(A+.044,0,.608),P(.037,1.562,.233),.016,.53);
        M.Press(Alloy,P(A+.063,0,.604),P(.023,.76,.216),.011,.414);
        M.Press(Shadow,P(A+.079,0,.604),P(.029,.714,.182),.011,.423);
        for (int I=-8;I<=8;I++)
        {
            const P Bar0(A+.096,I*.039,.602);
            M.Rod(I%2?Alloy:Grey,Bar0-Z*.081,Bar0+Z*.081,.006,5);
        }
        M.Bar(Bright,P(A+.1,-.347,.606),P(A+.1,.347,.606),.014,.014);
        M.Rod(Bright,P(A+.093,0,.602),P(A+.129,0,.602),.056,15);
        M.Rod(Ink,P(A+.127,0,.602),P(A+.143,0,.602),.047,15);
        M.Block(Gold,P(A+.143,0,.606),P(.011,.051,.023),FRotator(0,0,41));
        M.Press(Shadow,P(A,0,.251),P(.063,1.226,.146),.027,.53);
        M.Press(Bright,P(-A,0,.619),P(.084,1.479,.169),.026,.41);
        M.Press(Ink,P(-A-.037,0,.619),P(.051,1.462,.116),.021,.451);
        M.Press(Black,P(-A-.069,0,.581),P(.049,.449,.171),.021,.449);
        M.Press(Band,P(-A-.093,0,.581),P(.013,.413,.143),.006,.37);
        Plaque(P(-A-.103,0,.581),Carbon);
        M.Rod(Alloy,P(-A-.028,0,.781),P(-A-.064,0,.781),.044,14);
        M.Rod(Ink,P(-A-.063,0,.781),P(-A-.071,0,.781),.034,14);
        M.Loft(Paint,{{.839,.883,.106,.02},{1.285,.881,.249,.069},
            {1.679,.874,.242,.066},{1.744,.866,.196,.062}},.614,20);
        M.Press(Alloy,P(1.742,0,.876),P(.039,.357,.077),.017,.493);
        M.Press(Black,P(1.759,0,.876),P(.019,.334,.061),.009,.538);
        for (double Sign:{-1.,1.})
        {
            const P End=X*Sign;
            M.Press(Bright,P(Sign*(A+.044),0,.372),P(.163,1.749,.131),.041,.588);
            M.Press(Rubber,P(Sign*(A+.119),0,.372),P(.024,1.671,.043),.011,.588);
            M.Rod(Bright,P(Sign*(A+.139),0,.417),P(Sign*(A+.139),0,.347),.017);
            for (double S:{-1.,1.})
            {
                const P Pad(Sign*(A+.122),S*.502,.344);
                M.Press(Alloy,Pad,P(.117,.084,.209),.028,.563);
                M.Bar(Carbon,Pad+End*.051-Z*.086,Pad+End*.051+Z*.093,.054,.037);
                M.Bar(Bright,P(Sign*(A+.064),S*.829,.372),P(Sign*(A-.233),S*.869,.372),.071,.093);
            }
            for (int K=0;K<2;K++)
            {
                const P Center(A+.077,Sign*(.476+K*.197),.609);
                M.Rod(Bright,Center-X*.044,Center+X*.017,.105,20);
                M.Rod(Gun,Center+X*.015,Center+X*.031,.092,20);
                M.Rod(Warm,Center+X*.027,Center+X*.043,.081,20);
                M.Ring(Bright,Center+X*.039,X,.082,.006,18,6);
                for (double K2:{-1.,1.})
                    M.Bar(Gun,Center+P(.046,-.056,-K2*.056),Center+P(.046,.056,K2*.056),.012,.012);
            }
            const P Lens(A+.047,Sign*.729,.269);
            M.Press(Bright,Lens,P(.049,.177,.083),.016,.713);
            M.Press(Orange,Lens+X*.029,P(.017,.143,.054),.007,.695);
            const P Catch=Top(1.884,Sign*.719);
            M.Rod(Bright,Catch-Z*.011,Catch+Z*.021,.039,16);
            M.Bar(Gun,Catch-X*.037+Z*.029,Catch+X*.037+Z*.024,.019,.019);
            const P Tower(-A-.026,Sign*.729,.633);
            M.Press(Bright,Tower,P(.141,.197,.359),.036,.721);
            M.Press(Gun,Tower-X*.071,P(.047,.163,.302),.021,.723);
            for (int I=-1;I<=1;I++)
            {
                const P Light=Tower-X*.094+Z*(I*.094);
                M.Press(I==1?Orange:Scarlet,Light,P(.027,.126,.074),.011,.73);
                if (I!=1) Stops.Press(RedHot,Light-X*.014,P(.017,.121,.066),.007,.73);
            }
            M.Rod(Bright,P(-A-.01,Sign*.809,.791),P(-1.451,Sign*.884,.852),.017,7);
            if (D.Kit>1)
            {
                const P Fog(A+.157,Sign*.322,.479);
                M.Rod(Bright,Fog-Z*.121,Fog,.021);
                M.Rod(Gun,Fog-X*.039,Fog+X*.021,.076,16);
                M.Rod(Warm,Fog+X*.017,Fog+X*.027,.063,16);
            }
        }
    }
    void Rotary()
    {
        // Both retractable lamps share a transverse spindle. The lenses stay
        // inside the nose when the pods fold down and face forward when lit.
        const P Pin(1.482,0,.742);
        FMesh& Pods=D.Add(LampPod,Pin);
        FMesh& Bulbs=D.Add(LampLens,Pin);
        const FQuat Inverse=LampAngle(1.).Inverse();
        const FRotator Rake=Inverse.Rotator();
        const FFinish Lamp(255,242,206,EMat::Lamp);
        M.Press(Carbon,P(A,0,.461),P(.094,1.494,.146),.033,.34);
        M.Press(Paint,P(A+.064,0,.352),P(.164,1.599,.123),.029,.437);
        M.Press(Ink,P(A+.037,0,.223),P(.119,1.629,.176),.03,.37);
        M.Press(Shadow,P(A+.087,0,.232),P(.067,1.292,.129),.031,.423);
        M.Press(Alloy,P(A+.152,0,.274),P(.134,.579,.233),.037,.289);
        M.Press(Gun,P(A+.214,0,.269),P(.029,.493,.19),.014,.349);
        for (int I=-4;I<=4;I++)
        {
            const P Fin(A+.233,0,.267+.019*I);
            M.Bar(Alloy,Fin-Y*.231,Fin+Y*.231,.011,.008);
        }
        M.Rod(Alloy,P(A+.042,0,.474),P(A+.061,0,.474),.059,3);
        M.Rod(Ink,P(A+.058,0,.474),P(A+.067,0,.474),.044,3);
        if (!D.Options.Bumper) M.Press(Gun,P(A+.037,0,.132),P(.311,1.774,.051),.021,.414);
        M.Press(Ink,P(-A,0,.796),P(.104,1.604,.141),.026,.411);
        M.Press(Black,P(-A-.04,0,.636),P(.127,1.551,.217),.033,.439);
        M.Press(Bright,P(-A-.101,0,.644),P(.037,.436,.13),.016,.473);
        M.Press(Shadow,P(-A-.119,0,.644),P(.021,.404,.103),.009,.494);
        Plaque(P(-A-.134,0,.644),Band);
        M.Press(Paint,P(-A-.066,0,.369),P(.183,1.59,.193),.044,.372);
        M.Press(Carbon,P(-A-.151,0,.403),P(.047,1.573,.064),.022,.311);
        M.Press(Gun,P(-A,0,.213),P(.119,1.613,.102),.027,.379);
        for (double S:{-1.,1.})
        {
            auto Rim=[&](double U,double V){
                const double Ax=Pin.X+.364*U;
                return Top(Ax,S*(.341+V*.302)/(Span(Ax)-.049))+Z*.012-Pin;};
            Pods.Surface(Paint,6,6,Rim,[](double,double){return Z;});
            for (double Edge:{0.,1.})
            {
                for (int I=0;I<5;I++)
                    Pods.Rod(Black,Rim(I/5.,Edge),Rim((I+1.)/5.,Edge),.007,5);
                Pods.Rod(Gun,Rim(Edge,0.),Rim(Edge,1.),.007,5);
                const P Low=Rim(1.,Edge)+P(-.094,0,-.144);
                Pods.Tri(Carbon,Rim(.021,Edge),Rim(1.,Edge),Low,Y*(Edge?.999:-.999)*S);
            }
            const P Target(.331,S*.492,.044);
            const P Aim=Inverse.RotateVector(Target);
            const P Beam=Inverse.GetAxisX();
            Pods.Block(Gun,Aim-Beam*.034,P(.088,.273,.139),Rake);
            Pods.Block(Shadow,Aim+Beam*.011,P(.019,.247,.112),Rake);
            Bulbs.Block(Lamp,Aim+Beam*.021,P(.016,.218,.086),Rake);
            for (int I=-3;I<=3;I++)
                Pods.Block(Alloy,Aim+Beam*.031+Y*(I*.027),P(.004,.004,.087),Rake);
            const P Flasher(A+.057,S*.602,.471);
            M.Press(Orange,Flasher,P(.029,.182,.061),.009,.366);
            M.Press(Lamp,Flasher-Y*(S*.169),P(.019,.128,.061),.009,.366);
            const P Feed(A+.197,S*.271,.313);
            const P Bend(A+.17,S*.39,.433);
            M.Rod(Rubber,Feed,Bend,.022,9);
            M.Rod(Rubber,Bend,Bend-X*.171,.022,9);
            M.Sphere(Rubber,Bend,P(.024),8);
            M.Rod(Gold,Feed-X*.019,Feed+Y*(S*.031)+Z*.027,.033);
            M.Rod(Gold,Bend-X*.093,Bend-X*.051,.031);
            const P Lip(-A-.039,S*.726,.769);
            if (!D.Options.Wing)
            {
                const P Kick(-.079,0,D.Kit?.16:.118);
                const P Edge=Lip+Kick;
                M.Foil(Ink,Edge,Lip+X*.246,Lip+X*.246-Y*(S*.726),Edge-Y*(S*.726),.051);
                M.Rod(Carbon,Edge+Z*.021,Edge+Z*.021-Y*(S*.726),.021,8);
            }
            for (int I=0;I<3;I++)
            {
                const P TailLamp(-A-.101,S*(.321+I*.168),.641);
                M.Press(Grey,TailLamp,P(.047,.161,.142),.019,.524);
                M.Press(I==2?Orange:Scarlet,TailLamp-X*.027,P(.027,.143,.116),.011,.503);
                if (I!=2) Stops.Press(RedHot,TailLamp-X*.044,P(.019,.136,.107),.009,.483);
                M.Block(Gun,TailLamp-X*.056,P(.011,.144,.011));
            }
            if (!D.Options.Exhaust&&S>0.)
            {
                const P Exit(-A-.139,S*.457,.172);
                M.Rod(Bright,Exit+X*.384,Exit,.094,20);
                M.Rod(Black,Exit,Exit-X*.014,.076,20);
            }
            for (int I=0;I<6;I++)
            {
                const double Ax=1.057+I*.069;
                auto Louvre=[&](double V){return Top(Ax,S*(.489+V*.191))+Z*.007;};
                M.Bar(Carbon,Louvre(0.),Louvre(1.),.051,.022);
                M.Bar(Grey,Louvre(0.)+P(-.018,0,.014),Louvre(1.)+P(-.018,0,.014),.017,.014);
            }
        }
    }
    void Build()
    {
        M.Press(Shadow,P(0,0,.301),P(2.*A-.109,B*1.212,.346),.063,.316);
        M.Press(Gun,P(0,0,.246),P(2.*(W-R)-.119,2.*B-.157,.219),.041,.417);
        for (double S:{-1.,1.}) Flank(S);
        Canopy();
        if (GT) Rotary(); else Saloon();
    }
};
}
void Touring(FDesign& D)
{
    FCoach(D).Build();
}
}
