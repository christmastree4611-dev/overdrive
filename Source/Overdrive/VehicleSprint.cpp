#include "VehicleDesign.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork::Sprint {
static void Axle(FDesign& D,FMesh& Bodywork,bool Front)
{
    const double Dir=Front?1.:-1.;
    const double Long=Dir*D.W;
    Bodywork.Press(Carbon,P(Long,0,.274),P(.431,.443,.313),.063,.713);
    for (double Side:{-1.,1.})
    {
        const int Corner=(Front?0:2)+(Side>0.?1:0);
        const P Hub=D.Hub(Corner),Pin(Long,Side*.184,.289);
        const P Knuckle=Hub-Y*(.064*Side);
        const P Mount(Long-Dir*.091,Side*.159,.481);
        const auto Channel=EChannel(LinkFL+Corner);
        FMesh& Links=D.Add(Channel,Pin);
        for (double K:{-1.,1.})
        {
            const P Toe=Pin+P(K*.204,0,-.093),Top=Pin+P(K*.169,0,.092);
            Bodywork.Rod(Grey,Toe,Top,.028);
            Links.Bar(Carbon,Toe,Knuckle-Z*.069,.061,.033);
            Links.Bar(Carbon,Top,Knuckle+Z*.061,.039,.026);
        }
        Links.Rod(Carbon,Knuckle-Z*.093,Knuckle+Z*.112,.063,12);
        Links.Rod(Gun,Hub,Pin,.037,10);
        Links.Rod(Alloy,Pin+X*.126,Knuckle+X*.12,.013);
        Bodywork.Rod(Carbon,Pin,Mount,.057,10);
        FMesh& Strut=D.Add(Channel,Mount);
        Strut.Rod(Alloy,Mount,Hub,.021,10);
        Strut.Rod(Gun,Mount,FMath::Lerp(Mount,Hub,.368),.036,10);
        for (int I=0;I<4;I++)
        {
            const double T=.043+.073*I;
            Strut.Rod(D.Accent,FMath::Lerp(Mount,Hub,T),FMath::Lerp(Mount,Hub,T+.031),.039,10);
        }
    }
}

void Chassis(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(239,252,119);
    const FFinish Pulse(66,225,247,EMat::Lamp);
    const FFinish Socket(45,56,64,EMat::Metal);
    FMesh& Hull=D.Add();
    FMesh& Nose=D.Add(SprintNose);
    FMesh& Tail=D.Add(SprintTail);
    FMesh& Beam=D.Add(Headlamps);
    FMesh& Stop=D.Add(BrakeLamp);
    FMesh& Reverse=D.Add(ReverseLamp);
    FMesh& Halo=D.Add(Outside);
    const P Head(-.329,0,.824),Grip(.122,.141,.567);
    HistoricGrid::Seat(D,Hull,P(-.163,0,.221),Head,Grip,P(.614,.118,.223),.929,Paint);
    Hull.Loft(Carbon,{{-.729,.164,.258,.091},{-.494,.122,.57,.063},{-.269,.114,.624,.053},
        {.316,.12,.614,.051},{.647,.147,.279,.081},{.804,.193,.184,.094}},.427,24);
    Hull.Loft(Paint,{{-.733,.356,.261,.173},{-.572,.491,.329,.337},{-.467,.493,.327,.378},
        {-.381,.403,.293,.194},{-.163,.338,.318,.171},{.129,.354,.324,.178},
        {.343,.404,.299,.214},{.621,.351,.276,.21},{.837,.316,.203,.157}},.541,28);
    Hull.Loft(Leather,{{-.449,.537,.244,.11},{-.243,.455,.267,.097},
        {.117,.492,.274,.078},{.298,.551,.219,.057}},.51);
    Hull.Loft(Carbon,{{-.69,.672,.111,.156},{-.536,.768,.152,.263},{-.471,.803,.142,.223}},.749);
    Hull.Loft(Paint,{{-.661,.87,.111,.094},{-.519,.941,.177,.121},{-.469,.954,.143,.107}},.526);
    Hull.Press(Shadow,P(-.459,0,.959),P(.038,.227,.118),.011,.512);
    Hull.Bar(Pulse,P(-.434,-.074,.958),P(-.434,.074,.958),.012,.011);
    Axle(D,Nose,true);
    Axle(D,Tail,false);
    Nose.Loft(Paint,{{1.198,.313,.221,.156},{1.374,.331,.233,.179},{1.625,.291,.216,.153},
        {1.874,.231,.144,.093},{2.097,.163,.083,.057}},.467,20);
    Nose.Loft(Carbon,{{1.272,.151,.206,.042},{1.739,.127,.173,.049},
        {1.978,.09,.319,.038},{2.111,.094,.179,.036}},.379,16);
    Nose.Foil(Ink,P(1.487,-.097,.51),P(1.906,-.041,.319),P(1.906,.041,.319),
        P(1.487,.097,.51),.022);
    HistoricGrid::Number(Nose,P(1.386,0,.532),Z,-X,.154,2,Carbon);
    Tail.Loft(Paint,{{-1.967,.268,.327,.134},{-1.721,.307,.291,.159},
        {-1.381,.348,.239,.177},{-1.196,.341,.241,.157}},.416,22);
    Tail.Press(Black,P(-1.969,0,.271),P(.047,.586,.191),.021,.514);
    Tail.Press(Scarlet,P(-1.994,0,.273),P(.011,.469,.047),.004);
    Stop.Press(RedHot,P(-2.001,0,.273),P(.014,.463,.051),.005);
    for (int K=-3;K<=3;K++)
        Tail.Foil(Carbon,P(-2.042,.127*K,.066),P(-1.367,.127*K,.067),
            P(-1.356,.127*K,.148),P(-2.039,.127*K,.229),.016,Y);
    const int Wing=D.Options.Wing;
    const double Span=Wing?.514+.079*Wing:.691;
    const P Pivot(-1.899,0,Wing?.638+.054*Wing:.776);
    FMesh& Blade=D.Add(SprintFoil,Pivot);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        Hull.Loft(Paint,{{-.573,.332,.117,.107,S*.343},{-.457,.347,.187,.144,S*.411},
            {-.191,.367,.193,.199,S*.434},{.203,.396,.207,.209,S*.447},
            {.37,.389,.171,.182,S*.444},{.495,.347,.098,.106,S*.398}},.484,18);
        Hull.Loft(Carbon,{{.26,.393,.136,.109,S*.465},{.382,.39,.143,.116,S*.458},
            {.471,.389,.107,.109,S*.428},{.543,.351,.069,.078,S*.396}},.448,14);
        // Match the rounded cross section of the side intake. The stripe
        // follows each intermediate ring even at the narrow end of the duct.
        const FContour Panels[]={{-.457,.347,.187,.144,.411},{-.191,.367,.193,.199,.434},
            {.203,.396,.207,.209,.447},{.37,.389,.171,.182,.444}};
        Hull.Surface(Ink,3,5,[&](double U,double T){
            const auto& Part=Panels[FMath::RoundToInt(U*3.)];
            const double A=.5*U-.291+T*.182;
            return V(Part.Axial,Part.OffsetY+.006+Part.RadiusY*Super(FMath::Cos(A),.484),
                Part.CenterZ+Part.RadiusZ*Super(FMath::Sin(A),.484));},[&](double,double){return Y*S;});
        Hull.Bar(Carbon,V(-.508,.54,.149),V(.331,.593,.141),.094,.089);
        Hull.Bar(Ink,V(-.497,.584,.175),V(.327,.638,.171),.019,.026);
        HistoricGrid::Number(Hull,V(-.024,.663,.391),Y*S,Z,.134,2,Carbon);
        for (int I=0;I<6;I++)
            Hull.Bar(Gun,V(-.347+.069*I,.318,.51+.014*I),V(-.404+.068*I,.499,.493+.014*I),.021,.023);
        Halo.Rod(Carbon,V(-.48,.197,.735),V(-.303,.239,.813),.033,10);
        Halo.Rod(Carbon,V(-.303,.239,.813),V(.183,.241,.772),.027,10);
        Halo.Rod(Carbon,V(.183,.241,.772),V(.293,.137,.633),.024,10);
        WingMirror::Race(D,Hull,V(.198,.29,.55),V(.273,.491,.719),D.Eye,P(.123,.181,.086),Paint);
        // Opposed polished sliders disappear inside the fixed cockpit sill.
        // The marked sleeve and collars remain stationary at all wheelbases.
        for (double Dir:{-1.,1.})
        {
            FMesh& Moving=Dir>0.?Nose:Tail;
            for (double Level:{.197,.372})
            {
                const P SocketEnd=V(.775*Dir,.151,Level);
                Hull.Rod(Socket,V(.491*Dir,.151,Level),SocketEnd,.079,12);
                Hull.Rod(Carbon,SocketEnd-X*.043,SocketEnd+X*.043,.091,12);
                Hull.Rod(Ink,SocketEnd-X*.016,SocketEnd+X*.016,.096,12);
                Moving.Rod(Alloy,V(.735*Dir,.151,Level),V(1.349*Dir,.151,Level),.054,14);
                for (int I=0;I<6;I++)
                {
                    const double U=.874+.056*I;
                    Moving.Rod(I%2?Gun:Ink,V(U*Dir,.151,Level),V((U+.012)*Dir,.151,Level),.055,12);
                }
            }
        }
        Nose.Foil(Carbon,V(1.751,0,.137),V(2.101,0,.068),
            V(2.091,.887,.079),V(1.837,.821,.134),.052);
        for (int K=0;K<2;K++)
        {
            const double U=2.079-.12*K,L=.103+.051*K;
            Nose.Foil(K?Ink:Paint,V(U-.146,.117,L+.033),V(U,.123,L),V(U-.048,.864,L+.036),
                V(U-.189,.872,L+.079),.024);
        }
        Nose.Foil(Paint,V(1.818,.874,.059),V(2.097,.878,.067),V(2.098,.877,.176),V(1.849,.872,.329),.049,Y);
        Nose.Bar(Carbon,V(2.105,.873,.119),V(1.866,.871,.315),.061,.039);
        Beam.Bar(Ice,V(2.122,.872,.129),V(1.883,.872,.324),.037,.029);
        const P Tip=Pivot+Y*(.283*S);
        Tail.Bar(Carbon,V(-1.695,.198,.389),Tip,.057,.088);
        Tail.Bar(Alloy,V(-1.897,.148,.363),Tip,.033,.047);
        Tail.Rod(Grey,Tip-Y*.042,Tip+Y*.042,.062,10);
        Tail.Bar(Scarlet,V(-1.998,.241,.204),V(-2.008,.274,.343),.018,.029);
        Stop.Bar(RedHot,V(-2.011,.238,.205),V(-2.02,.271,.341),.019,.027);
        Reverse.Bar(Ice,V(-2.008,.139,.209),V(-2.009,.216,.209),.012,.026);
        Blade.Foil(Carbon,V(-.177,0,.053),V(.127,0,-.052),V(.168,Span,-.053),V(-.173,Span,.068),.064);
        if (Wing!=1) Blade.Foil(Ink,V(-.216,0,.159),V(-.087,0,.098),V(-.11,Span,.125),
            V(-.213,Span,.18),.034);
        Blade.Foil(Paint,V(-.19,Span,-.127),V(.181,Span,-.126),V(.104,Span,.098),V(-.211,Span,.211),.042,Y);
        Blade.Bar(Pulse,V(-.216,Span,.172),V(-.201,Span,-.103),.037,.023);
        HistoricGrid::Number(Blade,V(-.014,Span+.026,.02),S*Y,Z,.102,2,Carbon);
        if (D.Options.Glow)
        {
            const FFinish GlowTones[]={Pulse,Pulse,FFinish(136,73,253,EMat::Neon),
                FFinish(240,68,99,EMat::Neon),FFinish(78,246,113,EMat::Neon)};
            const auto Glow=GlowTones[D.Options.Glow];
            Hull.Bar(Glow,V(-.474,.547,.088),V(.349,.584,.091),.047,.026);
            Nose.Bar(Glow,V(1.931,.204,.042),V(1.919,.794,.073),.041,.017);
            Tail.Bar(Glow,V(-2.032,.061,.127),V(-2.031,.342,.127),.026,.016);
        }
    }
}
}
