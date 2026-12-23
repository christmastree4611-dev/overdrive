#include "VehicleProa.h"

namespace OD::Coachwork::Proa {
static void Rig(FDesign& D,FMesh& Hull,FFinish Ink)
{
    const FFinish Film(214,237,233,EMat::Matte),Tape(36,57,89);
    const P Foot=Heel();
    Hull.Rod(Carbon,P(1.063,-1.573,.409),Foot,.078,12);
    Hull.Rod(Carbon,P(3.424,-1.619,.369),Foot,.069,12);
    Hull.Rod(D.Paint,P(1.098,-1.569,.476),Foot-Z*.157,.061,12);
    Hull.Rod(White,Foot-Z*.132,Foot+Z*.081,.11,12);
    Hull.Ring(Gun,Foot-Z*.073,Z,.108,.021,14,5);
    Hull.Rod(Carbon,Foot+P(.149,0,-.197),Foot+P(-.133,0,-.176),.036,10);

    FMesh& Rigging=D.Add(Sailcloth,Foot);
    const P High=Peak(),Low=Clew();
    // Both slender spars converge at the fore pivot. The cloth spans their
    // curved lengths, with a scalloped leech and radial reef bands.
    auto Sail=[](double U,double V)
    {
        const double Radius=.014+.986*U;
        const P C=FMath::Lerp(Clew(),Peak(),V);
        const double Edge=FMath::Sin(V*Half);
        P Q=C*Radius;
        Q.X+=.547*Edge*FMath::Pow(Radius,4.)-.198*FMath::Sin(Radius*Half)*V;
        Q.Z+=.364*FMath::Sin(Radius*Half)*(V-.381)-.271*Edge*Radius*Radius;
        Q.Y=Edge*Radius*(1.181-.553*Radius);
        return Q;
    };
    for (double Side:{-1.,1.})
    {
        auto Normal=[&](double,double){return Y*Side;};
        for (int J=0;J<14;J++)
        {
            auto Band=[&](double U,double V){return Sail(U,(J+V)/14.)+Y*(Side*.011);};
            const FFinish Shade=J==0||J==13?Tape:J==1||J==8||J==12?Ink:J>=9?D.Paint:Film;
            Rigging.Surface(Shade,17,3,Band,Normal);
            if (J==0||J==13) continue;
            Rigging.Surface(J==2||J==6?D.Paint:Tape,17,1,[&](double U,double V){
                return Sail(U,(J+.037*V)/14.)+Y*(Side*.019);},Normal);
        }
        // Overlapping pennant motif, stitched onto the cambered main panel.
        for (int I=0;I<3;I++)
            Rigging.Surface(I==1?Ink:D.Paint,14,5,[&](double U,double V){
                const double Chevron=.133*FMath::Abs(2.*U-1.);
                return Sail(.849-.114*I-Chevron-.077*V,.185+U*.346)+Y*(Side*.036);
            },Normal);
        Rigging.Surface(Tape,2,24,[&](double U,double V){
            return Sail(.969+U*.031,V)+Y*(Side*.026);},Normal);
    }
    for (double Edge:{0.,1.})
    {
        for (int I=0;I<14;I++)
        {
            const P Start=I?Sail(I/14.,Edge):O,End=Sail((I+1.)/14.,Edge);
            Rigging.Rod(I==1||I==11?Ink:Carbon,Start,End,.073-.0027*I,10);
            if (I%3==0) Rigging.Ring(Bright,End,End-Start,.074-.0027*I,.011,12,4);
        }
    }
    Rigging.Rod(Alloy,High,High-Z*.213,.041);
    Rigging.Sphere(Scarlet,High,P(.057,.068,.062),10);
    Rigging.Ring(Gun,Low,Y,.071,.023,12,5);
    Rigging.Rod(Carbon,Low,Low+X*.594+Z*.019,.041);
    for (double Side:{-1.,1.})
    {
        FMesh& Line=D.Add(Side<0.?ProaSheetInner:ProaSheetOuter);
        Line.Rod(Side<0.?Gun:White,O,X,.014,7);
        Line.Rod(Orange,O,X*.049,.021,8);
        Line.Rod(Carbon,X*.916,X,.021,8);
    }
}
static void Foils(FDesign& D,FFinish Ink)
{
    for (bool Outboard:{false,true})
    {
        FMesh& Post=D.Add(Outboard?ProaPostR:ProaPostL);
        FMesh& Wing=D.Add(Outboard?ProaFoilR:ProaFoilL);
        Post.Foil(Carbon,P(-.121,0,-.793),P(.119,0,-.793),P(.221,0,.005),P(-.129,0,.005),.074,Y);
        Post.Foil(Ink,P(.052,0,-.779),P(.088,0,-.779),P(.163,0,-.047),P(.037,0,-.047),.079,Y);
        Wing.Loft(Carbon,{{-.483,0,.021,.018},{-.213,0,.074,.062},{.086,0,.084,.079},{.291,0,.029,.026}},.884,14);
        for (double S:{-1.,1.})
        {
            const double Dist=Outboard?.591:.763;
            Wing.Foil(Carbon,P(-.27,0,-.026),P(.228,0,.004),P(.071,S*Dist,-.129),P(-.173,S*Dist,-.129),.046);
            Wing.Foil(Ink,P(-.173,S*Dist,-.129),P(.071,S*Dist,-.129),
                P(-.127,S*(Dist+.141),-.047),P(-.271,S*(Dist+.141),-.047),.029);
        }
    }
    FMesh& Blade=D.Add(ProaRudder);
    Blade.Rod(Alloy,Z*.127,-Z*.819,.039,9);
    Blade.Foil(Carbon,P(-.356,0,-.893),P(-.073,0,-.891),P(.093,0,-.213),P(-.239,0,-.213),.067,Y);
    Blade.Foil(Ink,P(-.384,0,-.949),P(-.094,0,-.946),P(-.071,0,-.878),P(-.351,0,-.881),.069,Y);
    Blade.Foil(Carbon,P(-.31,-.336,-.863),P(-.131,-.336,-.863),P(-.131,.336,-.863),P(-.31,.336,-.863),.026);
    Blade.Bar(Carbon,Z*.098,P(.716,0,.143),.073,.07);
}
static void TravelerRig(FDesign& D,FMesh& M)
{
    const P Hip=Seat();
    const P Head=Hip+P(.073,0,.661),Grip=Hip+P(.434,.19,.369),Boot=Hip+P(.598,.131,-.262);
    FMesh& Chair=D.Add(ProaSeat);
    Chair.Press(Carbon,Hip-Z*.103,P(.436,.501,.103),.037,.417);
    Chair.Press(Leather,Hip-Z*.059,P(.413,.455,.066),.023);
    Chair.Bar(Leather,Hip-X*.148,Head-P(.217,0,.211),.387,.061);
    Chair.Rod(Grey,Hip+P(.426,0,-.273),Grip-Y*.19,.043,12);
    FMesh& Wheel=D.Add(ExternalSteer,Grip-Y*.19);
    Wheel.Ring(Gun,O,X,.183,.023,19,7);
    Wheel.Rod(Alloy,-X*.036,X*.038,.041);
    Wheel.Rod(Carbon,-Y*.183,Y*.183,.019);
    Wheel.Rod(Carbon,O,-Z*.183,.019);
    for (double S:{-1.,1.})
    {
        M.Rod(Carbon,Hip+P(.137*S,-1.484,-.203),Hip+P(.137*S,1.417,-.203),.061,14);
        M.Rod(Alloy,Hip+P(.137*S,-1.447,-.169),Hip+P(.137*S,1.424,-.169),.047,10);
        for (int I=-9;I<=9;I++)
        {
            const P Pin=Hip+P(.137*S,I*.131,-.159);
            M.Rod(Gun,Pin,Pin+Z*.043,.019,6);
        }
        Chair.Press(D.Paint,Hip+P(.137*S,0,-.175),P(.145,.574,.146),.037);
        Chair.Rod(Carbon,Hip+P(.137*S,-.288,-.176),Hip+P(.137*S,.288,-.176),.091,10);
        Chair.Bar(D.Paint,Hip+P(.147,.181*S,-.146),Hip+P(.641,.163*S,-.313),.043,.059);
    }
    Chair.Press(Gun,Hip+P(.57,0,-.319),P(.232,.381,.041),.017);
    const FFinish Mint(76,255,157,EMat::Lamp);
    auto ScalePoint=[&](double T){return Hip+P(-.169,.361*T,.197-.059*T*T);};
    for (int I=-8;I<8;I++)
    {
        const P Start=ScalePoint(I/8.),End=ScalePoint((I+1.)/8.);
        Chair.Bar(Carbon,Start,End,.073,.111);
        const int Level=FMath::Abs(I*2+1);
        const FFinish Color=Level<4?Mint:Level<10?Orange:Scarlet;
        Chair.Bar(Color,Start-X*.041,FMath::Lerp(Start,End,.88)-X*.041,.015,.054);
    }
    FMesh& Bubble=D.Add(ProaBubble);
    Bubble.Sphere(Ice,O,P(.031,.054,.061),12);
    Bubble.Ring(Gun,O,X,.059,.009,13,5);
    M.Press(Carbon,P(-1.361,-1.424,.499),P(.491,.243,.192),.023);
    for (double S:{-1.,1.})
    {
        const P Base=Hip+P(.137*S,-1.423,-.198);
        M.Rod(Grey,Base-Z*.281,Base,.049,10);
        M.Rod(Gun,Base+Y*.427,Base-Z*.291,.038);
        M.Ring(D.Paint,Base,Y,.063,.018,12,5);
        M.Ring(D.Paint,Base+Y*2.807,Y,.063,.018,12,5);
    }
    D.WheelPilot(D.Paint,Hip,Head,Grip-Y*.19,Grip,Boot,.976);
    D.Eye=Head+P(.127,0,.041);
    D.SmallConsole(Grip);
}
void Hull(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(30,205,209);
    FMesh& M=D.Add();
    FMesh& Float=D.Add(ProaFloat);
    constexpr double Port=-1.637,Outer=1.863;
    M.Loft(Paint,{{-3.886,.119,.134,.133,Port},{-3.367,.104,.264,.21,Port},
        {-2.26,.092,.376,.281,Port},{-.616,.078,.41,.367,Port},
        {1.073,.061,.467,.374,Port},{2.477,.039,.302,.377,Port},
        {3.691,.037,.083,.307,Port},{3.881,.037,.034,.241,Port}},.696,24);
    M.Loft(Carbon,{{-3.406,.299,.163,.052,Port},{-2.177,.373,.299,.064,Port},
        {-.28,.417,.364,.075,Port},{1.368,.417,.371,.069,Port},{3.374,.367,.111,.047,Port}},.437,18);
    Float.Loft(White,{{-2.914,.129,.06,.081,Outer},{-2.499,.074,.127,.138,Outer},
        {-1.181,.037,.231,.229,Outer},{.876,.031,.263,.253,Outer},{2.731,.055,.167,.214,Outer},
        {3.294,.016,.026,.129,Outer}},.852,20);
    Float.Loft(Paint,{{-2.613,.186,.079,.031,Outer},{-1.164,.212,.191,.081,Outer},
        {.719,.214,.219,.097,Outer},{2.472,.213,.138,.072,Outer},{3.207,.126,.029,.061,Outer}},.49,18);
    for (double S:{-1.,1.})
    {
        M.Bar(Ink,P(-3.661,Port+S*.221,.151),P(-2.258,Port+S*.378,.187),.039,.083);
        M.Bar(Ink,P(-2.258,Port+S*.378,.187),P(1.087,Port+S*.46,.169),.059,.079);
        M.Bar(Ink,P(1.087,Port+S*.46,.169),P(2.441,Port+S*.321,.151),.063,.081);
        M.Bar(Ink,P(2.441,Port+S*.321,.151),P(3.863,Port+S*.046,.111),.053,.077);
        Float.Bar(Carbon,P(-2.487,Outer+S*.136,.056),P(.864,Outer+S*.269,.083),.034,.067);
        Float.Bar(Carbon,P(.864,Outer+S*.269,.083),P(3.206,Outer+S*.061,.063),.039,.066);
        HistoricGrid::Number(M,P(1.041,Port+S*.489,.137),S*Y,Z,.237,7,Carbon);
        const double At=S*1.937;
        const P Start(At,Port,.37),Pin(At,RingPin().Y,RingPin().Z);
        const P End(At,Outer,.248);
        M.Bar(Carbon,Start,Pin,.173,.147);
        M.Rod(Alloy,Pin-X*.151,Pin+X*.151,.091,12);
        for (double K:{-1.,1.})
        {
            const P Collar=Pin+X*(.141*K);
            M.Ring(Ink,Collar,X,.087,.013,12,5);
        }
        auto ArmPoint=[&](double T){return FMath::Lerp(Pin,End,T)+P(.153*S,0,.187)*FMath::Sin(T*Half);};
        for (int I=0;I<12;I++) Float.Bar(I==7?Ink:Carbon,ArmPoint(I/12.),ArmPoint((I+1.)/12.),.149,.095);
        Float.Bar(Alloy,Pin,End,.043,.053);
        Float.Rod(Carbon,End,P(.721*S,Outer,.167),.043);
        if (S<0.) continue;
        // Lashed mesh passes between the beams and follows the float's
        // rotation as a single unit. Both ends sit on the beam's curve.
        auto Sling=[&](double U,double V){
            P Q=ArmPoint(V);
            Q.X*=U*2.-1.;
            Q.Z-=.137*FMath::Sin(U*Half)*FMath::Sin(V*Half);
            return Q;};
        for (int I=1;I<17;I++)
        {
            const double V=I/17.;
            for (int J=0;J<6;J++)
                Float.Bar(I==1||I==16?Ink:Gun,Sling(J/6.,V),Sling((J+1.)/6.,V),.026,.011);
        }
        for (int I=0;I<=12;I++)
        {
            const double U=I/12.;
            for (int J=0;J<8;J++)
                Float.Bar(I==0||I==12?Paint:Carbon,Sling(U,J*.125),Sling(U,(J+1.)*.125),.034,.014);
        }
        for (double K:{-1.,1.})
        {
            const double U=.5+K*.387;
            Float.Bar(Gun,Sling(U,0.),Sling(U,.99),.059,.047);
        }
    }
    M.Bar(Carbon,P(-2.527,Port,.419),P(-1.436,1.431,.641),.071,.103);
    M.Bar(Carbon,P(.147,Port,.434),P(-1.178,1.431,.631),.077,.114);
    M.Bar(Paint,P(-1.719,1.32,.66),P(-.868,1.32,.607),.116,.093);
    M.Bar(Gun,Corner(-1.),P(-2.568,Port,.279),.051,.069);
    Float.Bar(Gun,Corner(1.),P(-2.466,Outer,.186),.049,.073);
    M.Ring(Scarlet,Aft()+Z*.154,Z,.083,.013,12,4);
    Float.Press(FFinish(57,246,131,EMat::Lamp),P(2.484,Outer,.296),P(.117,.085,.041),.014);
    M.Press(Scarlet,P(2.629,Port,.412),P(.117,.085,.043),.014);
    M.Press(Ice,P(-3.522,Port,.36),P(.121,.129,.049),.014);
    Rig(D,M,Ink);
    Foils(D,Ink);
    TravelerRig(D,M);
}
}
