#include "VehicleDesign.h"
#include "VehicleMirrors.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork::Period {
// Narrow, front-engined single-seater. Suspension pickup points stay on
// the body, while the drum, wishbones and shock follow the wheel in jounce.
static void Corner(FDesign& D,FMesh& Tub,int Id)
{
    const P Hub=D.Hub(Id);
    const bool Front=Id<2;
    const double Sign=Id%2==0?-1.:1.;
    const auto Channel=static_cast<EChannel>(LinkFL+Id);
    const P Anchor(Hub.X,Sign*(Front?.211:.236),.329);
    const P Drum=Hub-Y*(Sign*(Front?.086:.113));
    const P Bearing=Drum-Y*(Sign*.033);
    const P Tower=Anchor+P(Front?-.069:.047,.024*Sign,.161);
    FMesh& Legs=D.Add(Channel,Anchor);
    Tub.Rod(Grey,Anchor-Z*.079,Tower,.029,9);
    Legs.Rod(Alloy,Hub,Bearing,.143,20);
    Legs.Rod(Grey,Bearing,Bearing-Y*(Sign*.021),.111,20);
    Legs.Rod(Gun,Anchor,Hub,Front?.021:.056,11);
    for (int I=0;I<5;I++)
        Legs.Ring(Grey,Drum+Y*(Sign*I*.011),Y,.146,.006,22,4);
    for (double K:{-1.,1.})
    {
        const P Mount=Anchor+P(K*.219,0,-.091);
        Tub.Rod(Black,Anchor+Z*.074,Mount,.017);
        Tub.Rod(Black,Mount,Mount-X*(K*.109),.033);
        Legs.Rod(Gun,Mount,Bearing-Z*.093,.024,8);
        Legs.Rod(Bright,Tower+X*(.107*K),Bearing+Z*.087,.017,8);
        Legs.Rod(Grey,Bearing,Bearing+Z*(K*.101),.028,8);
    }
    FMesh& Damper=D.Add(Channel,Tower);
    Damper.Rod(Alloy,Tower,Hub,.016,10);
    Damper.Rod(Gun,Tower,FMath::Lerp(Tower,Hub,.264),.031,10);
    const P Axis=(Hub-Tower).GetSafeNormal();
    for (int I=0;I<7;I++)
        Damper.Ring(D.Paint,FMath::Lerp(Tower,Hub,.158+.053*I),Axis,.037,.008,10,4);
}
static void Exhaust(FMesh& Bodywork,FDesign& D)
{
    const auto Steel=FFinish(147,135,114,EMat::Metal);
    const int Style=D.Options.Exhaust;
    const FFinish Tips=Style==1?Bright:Style==2?FFinish(84,124,193,EMat::Metal):
        Style==3?FFinish(208,147,76,EMat::Metal):Style==4?Carbon:Alloy;
    const double Radius=Style==3?.061:Style?.052:.046;
    // Each pair of primaries meets a swept collector on the right sill.
    for (int I=0;I<4;I++)
    {
        const double Long=.228+I*.154;
        const P Port(Long,.291,.448);
        const P Bend(Long-.021,.426,.437);
        const P Gather(-.117,.444,.179+.039*I);
        Bodywork.Rod(Carbon,Port,Port+Y*.071,.046,10);
        Bodywork.Rod(Steel,Port+Y*.049,Bend,.034,10);
        Bodywork.Sphere(Steel,Bend,P(.036,.036,.036),10);
        Bodywork.Rod(Steel,Bend,Gather,.031,10);
        Bodywork.Ring(Alloy,Bend-X*.076,X,.032,.007,10,5);
        if (I%2) continue;
        const P End(Style==4?-.734:-1.391,.427,.184+.047*I);
        Bodywork.Tube(Grey,Gather+P(.033,0,.021),End,.061,.039,12);
        const P Tip=End+P(Style==4?-.211:-.298,Style==4?.069:.016,.014+Style*.014);
        Bodywork.Rod(Tips,End,Tip,Radius,14);
        Bodywork.Rod(Black,Tip,Tip-X*.011,Radius-.011,14);
        Bodywork.Ring(Alloy,End,X,Radius,.005,16);
    }
    for (int I=0;I<4;I++)
    {
        if (Style==4&&I>1) break;
        const P Pier(-.261-.313*I,.436,.236);
        Bodywork.Bar(Grey,Pier-Z*.1,Pier+Z*.101,.059,.026);
        Bodywork.Bar(Gun,Pier-X*.034,Pier-Y*.204,.037,.026);
    }
}

void Laurel(FDesign& D)
{
    FMesh& M=D.Add(),&Glasswork=D.Add(Outside),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint;
    const auto Ink=D.Livery?D.Accent:FFinish(247,223,171);
    const auto Hide=FFinish(104,43,24,EMat::Matte);
    const auto Band=FFinish(116,59,33);
    const auto Headlamp=FFinish(255,224,164,EMat::Lamp);
    const P Hip(-.451,0,.261),Helmet(-.584,0,.892),Grip(-.117,.18,.588),Shoe(.324,.11,.19);
    M.Loft(Gun,{{-1.903,.311,.119,.039},{-.983,.166,.274,.054},{-.184,.165,.299,.054},
        {.796,.161,.248,.038},{1.377,.19,.221,.033},{1.939,.281,.174,.033}},.461,22);
    M.Loft(Paint,{{-2.007,.589,.037,.062},{-1.916,.564,.109,.129},{-1.706,.518,.207,.184},
        {-1.386,.456,.279,.263},{-1.057,.434,.327,.294},{-.837,.414,.367,.309},
        {-.741,.383,.388,.237},{-.584,.332,.394,.187},{-.291,.327,.393,.178},
        {-.149,.364,.379,.213},{-.038,.421,.367,.279},{.309,.443,.346,.291},
        {1.087,.419,.318,.276},{1.574,.397,.291,.226},{1.804,.388,.289,.174},
        {1.953,.379,.271,.134}},.834,30);
    // Keep the pad below the driver's ear line at chase camera height.
    M.Loft(Paint,{{-1.971,.624,.061,.049},{-1.693,.663,.091,.064},
        {-1.31,.696,.114,.071},{-1.009,.711,.124,.096},{-.836,.693,.136,.118},
        {-.777,.657,.129,.109}},.797,22);
    M.Loft(Ink,{{-1.919,.683,.018,.014},{-1.693,.727,.027,.011},
        {-1.31,.767,.032,.013},{-1.009,.806,.036,.014},{-.841,.808,.04,.011}},.576);
    M.Press(Hide,P(-.763,0,.704),P(.097,.247,.193),.043,.726);
    M.Press(Leather,P(-.722,0,.749),P(.074,.233,.141),.026,.673);
    M.Sphere(Hide,P(-.444,0,.459),P(.364,.334,.134),22);
    M.Sphere(Leather,P(-.447,0,.486),P(.337,.307,.121),22);
    M.Bar(Band,P(-.237,0,.471),P(-.041,0,.578),.461,.083);
    HistoricGrid::Seat(D,M,Hip,Helmet,Grip,Shoe,.948,Paint);

    // An oval grille cap with a cut-back intake lip and a central spine.
    M.Loft(Ink,{{1.781,.39,.296,.184},{1.875,.383,.304,.169},
        {1.962,.38,.292,.138},{1.992,.379,.267,.124}},.84,30);
    M.Loft(Bright,{{1.983,.379,.257,.116},{2.009,.379,.249,.109}},.818,30);
    M.Loft(Black,{{2.006,.38,.231,.089},{2.014,.38,.226,.084}},.875,26);
    for (int I=-3;I<=3;I++)
    {
        const double Width=.223*FMath::Sqrt(1.-FMath::Square(I*.276));
        M.Bar(Grey,P(2.017,-Width,.381+I*.021),P(2.017,Width,.381+I*.021),.011,.006);
    }
    M.Rod(Alloy,P(2.021,0,.281),P(2.021,0,.489),.013,7);
    M.Sphere(Bright,P(2.019,0,.383),P(.019,.064,.026),12);
    M.Rod(Paint,P(2.031,0,.383),P(2.042,0,.383),.024,12);
    M.Bar(Ink,P(-.031,0,.706),P(.321,0,.735),.164,.021);
    auto Bonnet=[](double Ax,double Out){
        const FContour Skin[]={{.309,.443,.346,.291},{1.087,.419,.318,.276},
            {1.574,.397,.291,.226},{1.804,.388,.289,.174},{1.953,.379,.271,.134}};
        const int I=Ax<1.087?0:Ax<1.574?1:Ax<1.804?2:3;
        const FContour& L=Skin[I];
        const FContour& U=Skin[I+1];
        const double T=Sat((Ax-L.Axial)/(U.Axial-L.Axial));
        const double Side=Out/Lerp(L.RadiusY,U.RadiusY,T);
        const double Up=FMath::Pow(1.-FMath::Pow(FMath::Abs(Side),2./.834),.834*.5);
        return P(Ax,Out,Lerp(L.CenterZ,U.CenterZ,T)+Lerp(L.RadiusZ,U.RadiusZ,T)*Up);};
    M.Surface(Ink,29,6,[&](double U,double V){
        return Bonnet(.309+1.482*U,(V-.5)*.162)+Z*.006;},[](double,double){return Z;});
    M.Loft(Paint,{{.189,.706,.046,.022},{.416,.723,.113,.051},{.666,.72,.102,.054},
        {.763,.722,.096,.036}},.646,18);
    M.Press(Gun,P(.767,0,.721),P(.011,.149,.041),.004,.379);
    RaceMark::Roundel(M,Z,Carbon,53,[&](double U,double V,double Height){
        return Bonnet(1.134-.171*V,-.171*U)+Z*(.011+Height);});
    M.Press(Black,P(-1.986,0,.591),P(.037,.146,.124),.017,.816);
    M.Rod(Scarlet,P(-1.989,0,.597),P(-2.017,0,.597),.051,14);
    Stops.Rod(RedHot,P(-2.015,0,.597),P(-2.021,0,.597),.051,14);
    M.Rod(Grey,P(-1.921,0,.492),P(-1.98,0,.492),.037,12);
    D.Add(ReverseLamp).Rod(Headlamp,P(-1.978,0,.492),P(-1.987,0,.492),.027,12);
    const P Cap(-1.318,-.227,.656);
    M.Rod(Alloy,Cap-Z*.049,Cap+Z*.017,.071,14);
    M.Press(Gun,Cap+Z*.036,P(.181,.061,.033),.014,.831);
    D.Laminate=true;
    auto Pane=[](double U,double V){
        const double Side=U*2.-1.;
        return P(.054-.097*V-.119*Side*Side,.28*Side,.662+.138*V-.064*Side*Side);};
    Glasswork.Surface(Glass,14,3,Pane,[](double,double){return X+Z*.394;});
    for (int J=0;J<12;J++)
        M.Rod(Bright,Pane(J/12.,0.),Pane((J+1.)/12.,0.),.012,6);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Post=V(-.09,.296,.594);
        M.Rod(Alloy,Post,V(-.14,.287,.749),.013,8);
        WingMirror::Race(D,M,Post,V(-.016,.457,.683),D.Eye,P(.083,.146,.122),Bright,true);
        M.Bar(Hide,V(-.777,.296,.603),V(-.509,.334,.523),.036,.046);
        M.Bar(Hide,V(-.509,.334,.523),V(-.236,.337,.521),.036,.046);
        M.Bar(Hide,V(-.236,.337,.521),V(-.04,.29,.639),.036,.046);
        M.Bar(Band,V(.016,.352,.413),V(.061,.288,.62),.046,.026);
        M.Press(Alloy,V(.031,.356,.484),P(.086,.037,.067),.014);
        for (int I=0;I<9;I++)
        {
            const double U=.226+.071*I;
            const double Side=.361-(U-.214)*.037;
            M.Bar(Black,V(U,Side,.471),V(U-.033,Side-.047,.58),.019,.043);
            M.Bar(Paint,V(U+.017,Side+.003,.474),V(U-.016,Side-.043,.583),.017,.031);
        }
        M.Bar(Ink,V(-1.621,.254,.481),V(-1.062,.333,.469),.016,.047);
        M.Bar(Ink,V(-1.062,.333,.469),V(-.743,.383,.438),.016,.047);
        RaceMark::Roundel(M,Y*S,Carbon,53,[&](double U,double T,double Height){
            const double Ax=-.474+.134*S*U;
            const double Level=.346+.134*T;
            const double Up=(Level-.329)/.181;
            const double Side=.397*FMath::Pow(1.-FMath::Pow(FMath::Abs(Up),2./.834),.834*.5);
            return V(Ax,Side+.009+Height,Level);});
        const P Light=V(1.633,.339,.463);
        M.Rod(Bright,V(1.571,.231,.304),Light,.017);
        M.Tube(Paint,Light-X*.143,Light,.023,.062,16);
        M.Ring(Alloy,Light,X,.062,.009,14,5);
        M.Rod(Headlamp,Light,Light+X*.011,.049,14);
        if (D.Kit>0)
        {
            M.Bar(Ink,V(-.723,.362,.299),V(-.191,.389,.303),.026,.034);
            M.Rod(Carbon,V(-.726,.154,.514),V(-.829,.144,1.046),.021,9);
            M.Rod(Carbon,V(-.829,.144,1.046),V(-.829,0.,1.057),.021,9);
            M.Rod(Alloy,V(-1.263,.211,.673),V(-.829,.144,1.046),.019);
        }
    }
    M.Loft(Paint,{{-.157,.394,.058,.046,-.341},{.099,.441,.081,.071,-.362},
        {.739,.441,.082,.076,-.346},{1.163,.433,.039,.042,-.334}},.647,16);
    M.Press(Shadow,P(1.166,-.333,.437),P(.019,.071,.056),.009,.61);
    for (int I=0;I<4;I++) Corner(D,M,I);
    Exhaust(M,D);
}
}
