#include "VehicleDesign.h"
namespace OD::Coachwork {
void FDesign::Parafoil()
{
    // Fourteen cells with open leading edge intakes, closed tips and a
    // separately hinged brake surface on each side of the trailing edge.
    constexpr int Count=14;
    const bool Motor=Is(TEXT("paramotor"));
    const FFinish Edge=Kit==1?Charcoal:Kit>=2?Accent:White;
    const FFinish Band=Livery?Accent:FFinish(32,57,92);
    const FFinish Cord(216,224,224,EMat::Matte);
    const FFinish Harness(34,43,56,EMat::Matte);
    const P Hip(.016,0,.823),Head(-.107,0,1.441),Boot=Motor?P(.571,.193,.501):P(.217,.129,.089);
    const P Shoulder(-.122,0,1.279);
    Eye=Head+P(.125,0,.016);
    FMesh& Pilot=Add(Occupant);
    Rider(Pilot,Paint,Hip,Head,O,Boot,1.,true,false);
    Pilot.Press(Harness,P(-.242,0,1.037),P(.251,.421,.533),.091,.523);
    Pilot.Press(Band,P(-.334,0,1.114),P(.111,.341,.313),.057,.511);
    Pilot.Press(Edge,P(-.357,0,.911),P(.087,.349,.101),.039,.561);
    Pilot.Bar(Charcoal,Hip-Y*.182,Hip+Y*.182,.241,.066);
    Pilot.Press(Gun,Hip+P(.139,0,.066),P(.059,.251,.077),.018);
    Pilot.Press(Orange,Hip+P(.172,0,.068),P(.021,.057,.046),.009);

    FMesh& Main=Add(CanopyMain);
    auto Skin=[&](int Cell,double U,double V,double Face)
    {
        const double Panel=(Cell+V)*2./Count-1.;
        const double P2=Panel*Panel;
        const double Span=FMath::Sin(Panel*1.081)/FMath::Sin(1.081);
        const double Sweep=Motor?.163-.623*P2:.095-.417*P2;
        const double Chord=A*(Motor?.851-.303*P2:.987-.267*P2);
        const double Camber=.096*FMath::Sin(Half*U)-.116*U;
        const double Arch=Motor?.969*P2+.211*P2*P2:1.119*P2+.325*P2*P2;
        const double Airfoil=.071*(1.-U)+.137*FMath::Sin(Half*FMath::Pow(U,.623));
        const double Puff=.065*FMath::Sin(Half*V)*FMath::Sin(Half*(.081+.919*U));
        const double Thickness=Face*(Airfoil+Puff);
        return P(Sweep+Chord*(1.-2.*U),B*Span+Thickness*Panel*.565,
            H-.294-Arch+Camber+Thickness*(1.-.281*P2));
    };
    auto Riser=[&](double Sign){return P(-.024,Sign*.241,1.571);};
    for (int SideI=0;SideI<2;SideI++)
    {
        const double Sign=SideI?1.:-1.;
        const int Start=SideI?Count/2:0;
        const P Hinge=Skin(Start+3,.749,.51,0.)-Z*.177;
        FMesh& Brake=Add(SideI?CanopyBrakeR:CanopyBrakeL,Hinge);
        for (int I=Start;I<Start+Count/2;I++)
        {
            const int Tip=I<Count/2?I:Count-1-I;
            FFinish Base=Tip==0||Tip==5?Band:Tip==1?Edge:Paint;
            if (Motor) Base=Tip==0||Tip==3?Edge:Tip%3==2?Band:Paint;
            if (Livery==3) Base=Tip%3==0?Band:Tip%3==1?Paint:White;
            if (Livery==4) Base=Tip%2?Band:Paint;
            for (double Face:{-1.,1.})
            {
                auto Facing=[&](double,double){return P(0,Sign*.351,1.)*Face;};
                auto Fabric=[&](double U,double V){return Skin(I,.773*U,V,Face);};
                Main.Surface(Base,12,6,Fabric,Facing);
                Brake.Surface(Tip<2?Paint:Tip==2?Band:Base,7,6,[&](double U,double V){
                    return Skin(I,.664+U*.336,V,Face*(.811+.189*Ease((U-.306)/.197)))-Hinge;},Facing);
                auto Mark=[&](FFinish Color,double At,double Width)
                {
                    Main.Surface(Color,2,6,[&](double U,double V){
                        double T=(I+V)*2./Count-1.;
                        const double Position=At+FMath::Abs(T)*.266+Width*U;
                        return Skin(I,Position,V,Face)+P(0,Sign*.005,.009)*Face;
                    },Facing);
                };
                if (Tip>0&&Livery!=4)
                {
                    Mark(Tip==5?Paint:Band,.173,.163);
                    Mark(Edge,.367,.037);
                }
                if (Tip>=3)
                    Brake.Surface(Band,1,6,[&](double U,double V){
                        return Skin(I,.951+.036*U,V,Face)+Z*(Face*.007)-Hinge;},Facing);
            }
            // Dark openings sit inside the rounded mouths of the cells.
            Main.Surface(Shadow,6,2,[&](double U,double V){
                return Skin(I,.022,U,V*2.-1.);},[](double,double){return X;});
            for (double Face:{-1.,1.})
                Main.Surface(Edge,6,1,[&](double U,double V){
                    return Skin(I,0.,U,Face*(1.-V*.174))+X*.004;},[](double,double){return X;});
            Main.Rod(Cord,Skin(I,0.,0.,-1.),Skin(I,0.,0.,1.),.008,5);
            if (Tip==0)
            {
                const double V=I==0?0.:1.;
                Main.Surface(Band,9,2,[&](double U,double T){return Skin(I,U*.773,V,T*2.-1.);},
                    [&](double,double){return Y*Sign;});
                Brake.Surface(Edge,4,2,[&](double U,double T){return Skin(I,.736+.264*U,V,T*2.-1.)-Hinge-Y*(Sign*.003);},
                    [&](double,double){return Y*Sign;});
            }
        }
        const P Point=Shoulder+Y*(Sign*.177);
        const P Hold=CanopyHand(Sign);
        const P Elbow=Point+P(-.024,Sign*.163,.136);
        FMesh& Arm=Add(SideI?CanopyArmR:CanopyArmL,Point);
        Arm.Tube(Paint,O,Elbow-Point,.081,.065,10);
        Arm.Sphere(Carbon,Elbow-Point,P(.076,.063,.066),10);
        Arm.Tube(Harness,Elbow-Point,Hold-Point,.059,.043,10);
        Arm.Sphere(Rubber,Hold-Point,P(.053,.044,.058),12);
        Arm.Ring(Amber,Hold-Point+Z*.026,Y,.055,.012,12,5);
        Arm.Bar(Edge,FMath::Lerp(Elbow,Hold,.32)-Point,FMath::Lerp(Elbow,Hold,.417)-Point,.107,.099);
        const P Hook=Riser(Sign);
        Pilot.Bar(Harness,Hip+P(.076,Sign*.144,.025),Point+X*.136,.058,.033);
        Pilot.Bar(Harness,Point+X*.136,Point-X*.153,.067,.043);
        Pilot.Bar(Harness,Hip+P(.163,Sign*.136,-.042),Hip+P(-.112,Sign*.117,-.043),.092,.038);
        Pilot.Ring(Alloy,Point+P(.082,Sign*.016,.031),X,.044,.009,12);
        Main.Bar(Harness,Point+X*.091,Hook,.041,.027);
        Main.Bar(Harness,Point-X*.097,Hook,.037,.022);
        Main.Ring(Alloy,Hook,X,.033,.007,10);
        // Cascade the A/B/C lines into paired risers and the rear toggles.
        for (int Set=0;Set<3;Set++)
        {
            const double U=.122+.286*Set;
            for (int Branch=0;Branch<2;Branch++)
            {
                const double BaseV=Branch?.807:.297;
                const P Upper=Skin(Start+(Branch==SideI?5:1),U,.487,-1.);
                const P Split=FMath::Lerp(Hook,Upper,.46+BaseV*.067);
                Main.Rod(Cord,Hook,Split,.0051,5);
                for (int Line=0;Line<3;Line++)
                {
                    const int Offset=Branch?4+Line:Line;
                    const int Cell=Start+(SideI?Offset:6-Offset);
                    const P Tip=Skin(Cell,U,.487,-1.);
                    Main.Rod(Cord,Split,Tip,.0039,5);
                }
            }
        }
        const P Cross=Skin(SideI?Count-3:2,.974,.531,-1.)-Z*.594;
        for (int I=0;I<5;I++)
        {
            const P End=Skin(SideI?Count-1-I:I,.987,.518,-1.);
            Brake.Rod(Amber,Cross-Hinge,End-Hinge,.0046,5);
        }
        // Unit length cord follows the pilot's hand and the moving brake fan.
        FMesh& Lead=Add(SideI?CanopyLineR:CanopyLineL,Cross);
        Lead.Rod(Amber,O,X,.0061,5);
    }
}
}
