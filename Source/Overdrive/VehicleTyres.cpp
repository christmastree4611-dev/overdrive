#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace TyreShop {
static P Radial(double T)
{
    return P(FMath::Cos(T*Tau),0,FMath::Sin(T*Tau));
}
static P At(double R,double Width,double Angle,double Y0,double Profile,double Rim)
{
    const double C=FMath::Pow(FMath::Abs(Y0),1./.72);
    return Radial(Angle)*(Lerp(Rim,R,FMath::Pow(FMath::Max(0.,1.-C*C),Profile*.5))+.0016)+Y*(Width*Y0);
}
}

void FDesign::RubberPattern(FMesh& M,double Radius,double Rim,double Width,bool Trail,bool Cycle)
{
    const int Grade=Options.Tyres;
    const double Crown=Cycle?.56:.24;
    if (Trail)
    {
        const int Count=Grade==4?19:Grade==3?22:Grade==2?25:27;
        const double Gap=1./Count;
        for (int J=0;J<Count;J++)
        {
            for (double Side:{-1.,1.})
            {
                // Opposing shoulders bite into loose ground under lateral slip.
                const double T=(J+(Side>0.?.273:0.))*Gap;
                const double Sweep=Grade==4?.434:Grade==3?.34:.263;
                const P Root=TyreShop::Radial(T)*(.957*R)+Y*(Width*Side*.041);
                const P End=TyreShop::Radial(T+Sweep*Gap)*(.944*R)+Y*(Width*Side*.819);
                const P Direction=TyreShop::Radial(T+.167*Gap);
                const P Edge=(Direction^Y)*R*(Grade>=3?.056:.041);
                M.Foil(Charcoal,Root+Edge,Root-Edge,End-Edge,End+Edge,.094*R,Direction);
                if (Grade>=2)
                {
                    const P Shoulder=TyreShop::Radial(T+Gap*.536);
                    M.Block(Rubber,Shoulder*(.873*R)+Y*Side*(Width*.937),
                        P(.116*R,.191*Width,.129*R),FRotator((T+Gap*.536)*360.,Side*11.,0));
                }
            }
        }
    }
    else if (Grade<4)
    {
        const FFinish Groove(10,14,18,EMat::Rubber);
        auto Surface=[&](double U,double V){return TyreShop::At(Radius,Width,U,V,Crown,Rim);};
        for (double Sign:{-1.,1.})
        {
            // Continuous drainage ribs, then swept shoulder sipes. The
            // highest grade uses a completely slick contact patch.
            const double Lane=Grade==1?.311:Grade==2?.254:.427;
            M.Surface(Groove,1,36,[&](double U,double V){
                return Surface(V,Sign*(Lane+.059*U));},[](double,double V){return TyreShop::Radial(V);},true);
            if (Grade==1)
                M.Surface(Groove,1,36,[&](double U,double V){
                    return Surface(V,Sign*(.59+.051*U));},[](double,double V){return TyreShop::Radial(V);},true);
            const int N=Grade==1?29:Grade==2?21:11;
            for (int J=0;J<N;J++)
            {
                const double Offset=(J+(Sign>0.?.249:0.))/N;
                const double Tail=Grade==1?.75:Grade==2?.833:.914;
                const double Tip=Grade==1?.374:Grade==2?.644:.459;
                P Outer=Surface(Offset,Sign*Tail),Inner=Surface(Offset+Tip/N,Sign*Lane);
                const P Normal=TyreShop::Radial(Offset);
                const P Forward=(Normal^Y)*(R*.011);
                M.Quad(Groove,Inner-Forward,Outer-Forward,Outer+Forward,Inner+Forward,Normal);
            }
        }
    }
}

void FDesign::Sidewall(FMesh& M,double Sign,double Outer,double Rim,double Width,bool Cycle)
{
    const int Grade=Options.Tyres;
    const FFinish Color[]={Grey,FFinish(209,220,231),FFinish(60,204,247),
        FFinish(242,81,55),FFinish(255,194,51)};
    auto Strip=Color[Grade];
    Strip.Mat=EMat::Rubber;
    const double Crown=Cycle?.56:.24;
    const double Height=Outer-Rim;
    auto Surface=[&](double Angle,double Amount)
    {
        const double S=FMath::Pow(Sat(Amount),1./Crown);
        const double Bulge=FMath::Pow(FMath::Max(0.,1.-S*S),.36);
        return Y*Sign*(Width*Bulge+.0027)+TyreShop::Radial(Angle)*(Rim+Height*Amount);
    };
    auto Dir=[&](double,double){return Y*Sign;};
    for (double Start:{.116,.616})
    {
        M.Surface(Strip,1,11,[&](double U,double V){
            return Surface(Start+.264*V,.163+.081*U);},Dir);
        for (int K=0;K<Grade;K++)
        {
            const double Cell=Start+.251+.018*K;
            M.Surface(Strip,1,1,[&](double U,double V){
                return Surface(Cell+.011*V+.016*U,.342+.358*U);},Dir);
        }
    }
    if (Bicycle()||Height<.034) return;
    // Five-by-seven lettering follows the wheel's rounded sidewall, with
    // a pair of moulded ODR legends opposite each other for balance.
    static constexpr uint8 Text[3][7]={{14,17,17,17,17,17,14},{30,17,17,17,17,17,30},{30,17,17,30,20,18,17}};
    const double Glyph=.429*Height;
    const double Advance=Glyph/(7.*Tau*(Rim+.521*Height));
    for (double Center:{.25,.75})
    {
        const double Toward=Center>.5?-1.:1.;
        for (int Letter=0;Letter<3;Letter++)
            for (int Row=0;Row<7;Row++)
            {
                const int Mask=Text[Letter][Row];
                for (int Col=0;Col<5;Col++)
                {
                    if ((Mask&(16>>Col))==0) continue;
                    const int First=Col;
                    while (Col<4&&(Mask&(8>>Col))) ++Col;
                    const double A0=Center-Sign*Toward*(Letter*6+First-8.5)*Advance;
                    const double A1=Center-Sign*Toward*(Letter*6+Col-7.45)*Advance;
                    const double Low=.51+Toward*(2.46-Row)*.061;
                    const double High=Low+Toward*.067;
                    M.Quad(Strip,Surface(A0,Low),Surface(A0,High),Surface(A1,High),Surface(A1,Low),Y*Sign);
                }
            }
    }
}

void FDesign::BrakeSet(FMesh& M,int I,double Sign,double Radius,double Width)
{
    const int Grade=Options.Brakes;
    const bool Bike=Spec.Kind==EKind::Bike;
    if (Bike&&((I==2&&Sign<0.)||(I==0&&Sign<0.&&Knobby()))) return;
    const FFinish Paints[]={Grey,FFinish(49,109,172),FFinish(225,49,42),
        FFinish(253,167,25),FFinish(238,220,109)};
    const auto Shade=Paints[Grade];
    const double Radius0=Radius*(Bike?(I<2?.584:.46):.742)*(1.+.026*Grade);
    const P Direction=Y*Sign;
    const P Center=Direction*(Width*(Bike?1.193:.592));
    const double Gauge=FMath::Min(.031,Radius0*.133);
    const P Face=Center+Direction*Gauge;
    FMesh& Clamp=Add(static_cast<EChannel>(CaliperFL+I),Hub(I));
    Clamp.Rod(Grey,Center,Face,Radius0*.986,28);
    Clamp.Rod(Grade==4?Gun:Alloy,Center,Face+Direction*.0017,Radius0*.946,28);
    M.Rod(Carbon,Center-Direction*Gauge,Face+Direction*.004,Radius0*.488,19);
    M.Ring(Grade==4?Gold:Grey,Face+Direction*.005,Y,Radius0*.43,.008,20,5);
    if (Grade==1)
    {
        for (int K=0;K<17;K++)
        {
            const P A0=Face+TyreShop::Radial(K/17.)*(Radius0*.919)+Direction*.003;
            const P B0=Face+TyreShop::Radial((K+.471)/17.)*(Radius0*.919)+Direction*.003;
            M.Bar(Carbon,A0,B0,Radius0*.033,Radius0*.023);
        }
    }
    else
    {
        const bool Slots=Grade==2;
        const int Count=Grade==4?17:12;
        for (int K=0;K<Count;K++)
        {
            const P Dir=TyreShop::Radial(K/double(Count));
            if (Slots)
            {
                const P Start=Face+Dir*Radius0*.569+Direction*.004;
                const P End=Face+FQuat(Y,.206*Sign).RotateVector(Dir)*Radius0*.909+Direction*.004;
                const P Edge=(Dir^Y)*Radius0*.021;
                M.Quad(Shadow,Start-Edge,Start+Edge,End+Edge,End-Edge,Direction);
            }
            else
            {
                const int Per=Grade==4?3:2;
                for (int J=0;J<Per;J++)
                {
                    const P Hub0=Face+FQuat(Y,Sign*.09*J).RotateVector(Dir)*Radius0*(.601+.119*J)+Direction*.003;
                    const P Right=Dir*(Radius0*.029),Up=Y^Right;
                    M.Quad(Shadow,Hub0-Right,Hub0-Up,Hub0+Right,Hub0+Up,Direction);
                }
            }
        }
    }
    if (Bike&&Sign<0.) return;
    const P Slot=Face+Direction*.019+X*(Radius0*(I<2?-.784:.784));
    const double Span=FMath::Min(.061,Radius0*.241);
    Clamp.Press(Shade,Slot,P(.359*Radius0,Span,.821*Radius0),.011,.499);
    for (int K=-1;K<=1;K++)
    {
        const P Cylinder=Slot+Z*Radius0*.239*K;
        Clamp.Rod(Shade,Cylinder,Cylinder+Direction*Span*.683,Radius0*.149,10);
    }
    Clamp.Bar(Grade==4?Black:White,Slot+Direction*Span*.719-Z*Radius0*.199,Slot+Direction*Span*.719+Z*Radius0*.199,.006,.016);
}
}
