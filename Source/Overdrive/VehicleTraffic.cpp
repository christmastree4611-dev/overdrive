#include "VehicleDesign.h"

namespace OD::Coachwork {
// The ambient population shares the fleet dimensions and physics. These
// dedicated meshes omit cockpit, accessories and high-frequency trim and
// use two finishes for the shell plus one per animated wheel.
void FDesign::Traffic()
{
    const bool Bike=Spec.Kind==EKind::Bike;
    const bool Truck=Is(TEXT("truck"))||Is(TEXT("semi"))||Is(TEXT("rig"));
    const bool Van=Is(TEXT("van"))||Is(TEXT("ambulance"))||Is(TEXT("camper"));
    const bool Bus=Is(TEXT("bus"))||Is(TEXT("coach"));
    const bool SUV=Is(TEXT("suv"))||Van||Bus;
    const bool Compact=Is(TEXT("hatch"))||Is(TEXT("rally"))||SUV;
    const bool Pickup=Is(TEXT("pickup"));
    const bool Sport=Is(TEXT("coupe"))||Is(TEXT("tuner"))||Is(TEXT("roadster"));
    const bool Sedan=Is(TEXT("muscle"))||Is(TEXT("police"));
    const FFinish Pane(29,47,67),GreyMetal(143,155,166),Tyre(21,23,29,EMat::Rubber),Hubcap(131,143,154,EMat::Rubber);
    FMesh& M=Add();
    FMesh& Stop=Add(BrakeLamp);
    if (Bike)
    {
        M.Loft(Paint,{{-A+.051,.837,.071,.041},{-.517,.736,.149,.096},{-.189,.674,.183,.163},
            {.157,.503,.191,.297},{.463,.497,.227,.311},{.591,.616,.217,.207},
            {.641,.839,.224,.156},{.851,.861,.111,.071}},.669,10);
        M.Rod(Carbon,Hub(2),P(.263,0,.423),.063,6);
        M.Sphere(Carbon,P(-.179,0,.791),P(.219,.147,.113),8);
        M.Tube(Carbon,P(-.206,0,.88),P(.087,0,1.232),.154,.203,8);
        M.Sphere(Carbon,P(.087,0,1.206),P(.214,.219,.154),8);
        M.Sphere(Paint,P(.269,0,1.344),P(.171,.153,.179),10);
        M.Sphere(Pane,P(.336,0,1.369),P(.144,.152,.099),8);
        M.Block(GreyMetal,P(.384,0,1.283),P(.089,.229,.04));
        for (double D:{-1.,1.})
        {
            M.Rod(Carbon,P(-.25,.118*D,.871),P(.136,.186*D,.647),.088,6);
            M.Rod(Carbon,P(.136,.186*D,.647),P(-.145,.21*D,.391),.066,6);
            const P Elbow(.154,.319*D,1.036),Grip(.394,.322*D,.934);
            M.Rod(Paint,P(.079,.171*D,1.206),Elbow,.073,6);
            M.Rod(Carbon,Elbow,Grip,.066,6);
            M.Rod(Carbon,Grip,P(.416,.171*D,.916),.031,6);
            M.Rod(Carbon,P(-.145,.21*D,.391),P(-.056,.204*D,.36),.076,6);
            M.Rod(GreyMetal,Hub(0)+Y*.106*D,P(.421,.107*D,.913),.034,6);
            M.Bar(GreyMetal,P(.137,.213*D,.573),P(.531,.226*D,.783),.023,.056);
        }
        M.Block(Scarlet,P(-A+.039,0,.858),P(.064,.172,.054));
        M.Block(Ice,P(.853,0,.871),P(.039,.188,.054));
        Stop.Block(RedHot,P(-A-.016,0,.858),P(.047,.183,.063));
        M.Press(Pane,P(.507,0,.966),P(.319,.299,.144),.031,.536);
        M.Rod(GreyMetal,P(-.201,.114,.384),P(-.843,.157,.493),.069,8);
        M.Rod(Carbon,P(-.204,0,.937),P(-.113,0,1.119),.121,8);
        M.Bar(GreyMetal,P(-.049,-.19,1.211),P(-.049,.19,1.211),.037,.043);
    }
    else if (Truck)
    {
        const double Front=A-.957,Rear=A-1.978;
        M.Press(Carbon,P(0,0,R+.069),P(A*1.973,B*1.213,R*.704),.103);
        M.Press(Paint,P(Front,0,H*.443),P(1.974,B*1.861,H*.281),.094);
        M.Press(Pane,P(Front-.059,0,H*.769),P(1.814,B*1.824,H*.376),.132);
        M.Press(Paint,P(Front-.077,0,H-.163),P(2.009,B*1.914,.291),.113);
        M.Block(Paint,P(Rear,0,H*.741),P(.183,B*1.841,H*.397));
        M.Block(GreyMetal,P(Rear-.096,0,H*.691),P(.04,1.137,.664));
        M.Block(Carbon,P(Rear-.129,0,H*.69),P(.047,1.019,.547));
        M.Block(Carbon,P(Front,0,H*.273),P(1.776,B*1.799,.286));
        M.Block(Paint,P(W,0,R*2.179),P(1.663,B*1.917,.149));
        M.Block(Carbon,P(A+.034,0,H*.436),P(.083,B*1.141,.766));
        M.Block(GreyMetal,P(A+.017,0,.647),P(.143,B*1.876,.383));
        M.Block(GreyMetal,P(-A,0,.627),P(.177,B*1.836,.409));
        M.Rod(Carbon,P(-W,0,.836),P(-W,0,.966),.511,12);
        for (double Side:{-1.,1.})
        {
            auto T=[&](double Ax,double Out,double Up){return P(Ax,B*Side*Out,Up);};
            M.Rod(GreyMetal,T(-1.107,.681,R+.02),T(.713,.681,R+.017),R*.496,10);
            for (double Ax:{-.729,.493}) M.Rod(Carbon,T(Ax,.681,.551),T(Ax+.099,.681,.549),R*.514,9);
            M.Block(Paint,T(-W,.791,2.*R+.102),P(R*4.193,B*.519,.141));
            M.Block(Carbon,T(-W-R*2.11,.791,R+.176),P(.071,B*.491,R*1.648));
            M.Block(Ice,T(A+.096,.761,R+.174),P(.051,.297,.139));
            M.Block(Scarlet,T(-A-.093,.681,R+.141),P(.076,.343,.137));
            Stop.Block(RedHot,T(-A-.146,.681,R+.141),P(.056,.349,.149));
            M.Rod(Paint,T(A-.031,.884,H*.569),T(A-.191,.883,H-.126),.064,6);
            M.Block(Paint,T(Rear+.374,.917,H*.767),P(.676,.103,H*.397));
            M.Bar(Carbon,T(Rear-.16,.893,1.183),T(Rear-.16,.893,H+.021),.143,.139);
            M.Rod(GreyMetal,T(Rear-.169,.896,H-.651),T(Rear-.169,.896,H+.157),.091,8);
            M.Bar(GreyMetal,T(Rear+.537,.749,R+.441),T(Rear+.537,.749,R-.164),.571,.134);
            M.Bar(Carbon,T(A-.37,.89,H*.731),T(A-.341,1.116,H*.73),.057,.071);
            M.Block(Carbon,T(A-.371,1.126,H*.734),P(.117,.154,.493));
            M.Block(Orange,T(A-.039,.791,H-.147),P(.071,.121,.071));
            M.Block(Carbon,T(A-.789,.937,H*.559),P(1.193,.031,.057));
            M.Block(GreyMetal,T(A-.847,.957,H*.491),P(.196,.041,.043));
            M.Block(Carbon,T(W-.686,.819,.71),P(.107,.417,.624));
            M.Rod(Carbon,T(Rear-.244,.537,1.036),T(Rear-.123,.533,2.101),.069,6);
        }
        for (int K=0;K<4;K++)
            M.Block(GreyMetal,P(A+.077,0,1.266+K*.161),P(.024,B*1.084,.036));
    }
    else
    {
        const bool Open=Is(TEXT("roadster")),Rally=Is(TEXT("rally"));
        const bool Electric=Is(TEXT("electric")),Tuner=Is(TEXT("tuner"));
        const bool Hatch=Is(TEXT("hatch"))||Rally;
        const bool Tall=SUV||Pickup;
        const bool FourDoor=!Sport&&!Sedan&&!Pickup;
        const double Sill=R*(Tall?.696:.554);
        const double Waist=FMath::Max(R*2.331,H*(Sport?.626:Bus?.483:Tall?.652:.612));
        const double HeightGlass=H-Waist;
        auto Level=[&](double Ax){
            const double Front=FMath::Max(0.,(Ax-.24*A)/(.76*A));
            const double Back=FMath::Max(0.,(-Ax-W)/(A-W));
            const double Arch=2.*R+(Tall?.187:.136)-1.27*FMath::Square(FMath::Abs(Ax)-W);
            return FMath::Max(Arch,Waist-Front*Front*HeightGlass*(Sport?.293:Tall?.149:.207)-Back*Back*.033);};
        auto Breadth=[&](double Ax){
            const double End=Sat((FMath::Abs(Ax)-W)/(A-W));
            const double Hip=FMath::Min(1.,FMath::Abs(Ax)/W);
            return B*(.942+.047*Hip*Hip-.119*End*End);};
        auto Deck=[&](double Ax,double V){
            return P(Ax,V*Breadth(Ax)*.953,Level(Ax)-V*V*.049);};
        // Fixed tessellation across a cut wheelhouse keeps the sidewall and
        // rims visible from low street-level viewpoints.
        struct FStation {double Ax,Height;};
        TArray<FStation,TInlineAllocator<36>> Stations;
        Stations.Add({-A,Sill+.081});
        const double Clearance=R+(Tall?.091:.057);
        const double Cut=FMath::Asin((R-Sill)/Clearance);
        for (double Axle:{-W,W})
        {
            if (Axle>0.) Stations.Add({0.,Sill});
            for (int I=0;I<=11;I++)
            {
                const double T=Half+Cut-(Half+Cut*2.)*I/11.;
                Stations.Add({Axle+Clearance*FMath::Cos(T),R+Clearance*FMath::Sin(T)});
            }
        }
        Stations.Add({A,Sill+.079});
        const int Segments=Stations.Num()-1;
        auto At=[&](double T){
            const double Cursor=T*Segments;
            const int Index=FMath::Min(Segments-1,int(Cursor+.0001));
            const auto& Start=Stations[Index];
            const auto& End=Stations[Index+1];
            return FStation{Lerp(Start.Ax,End.Ax,Cursor-Index),Lerp(Start.Height,End.Height,Cursor-Index)};};
        M.Surface(Paint,Segments,6,[&](double U,double V){return Deck(At(U).Ax,V*2.-1.);},
            [](double,double){return Z;});
        M.Block(Carbon,P(0,0,Sill+.087),P(A*1.969,B*1.166,.143));
        for (double Side:{-1.,1.})
        {
            auto Edge=[&](double U,double V){
                const auto Band=At(U);
                const double Height=FMath::Max(Band.Height+.016,Level(Band.Ax)-.049);
                const double Width=.938+.08*FMath::Sin(V*Half*.94);
                return P(Band.Ax,Side*Breadth(Band.Ax)*(V>.999?.953:Width),
                    Lerp(Band.Height,Height,1.-FMath::Square(1.-V)));};
            M.Surface(Paint,Segments,4,Edge,[&](double,double){return Y*Side+Z*.123;});
            M.Surface(Carbon,Segments,1,[&](double U,double V){
                return Edge(U,0.)+P(0,-Side*V*(R*.914),.09*V);},
                [&](double,double){return -Y*Side-Z;});
            M.Bar(Carbon,P(-W+Clearance,Side*B*.912,Sill),P(W-Clearance,Side*B*.912,Sill),.117,.103);
            if (Tall) M.Bar(GreyMetal,P(-W+Clearance,Side*B*.984,Sill),P(W-Clearance,Side*B*.984,Sill),.077,.044);
        }
        for (double End:{-1.,1.})
        {
            M.Surface(Paint,3,6,[&](double U,double V){
                const P Upper=Deck(A*End,V*2.-1.);
                return P(Upper.X,Upper.Y*(1.-.053*U),Lerp(Upper.Z,Sill+.056,U));},
                [&](double,double){return X*End;});
            M.Block(Carbon,P(A*End,0,Sill+.089),P(.164,B*1.567,.137));
        }
        const double Rear=A*(Pickup?-.244:Compact?-.956:Electric?-.822:-.674);
        const double Front=A*(Bus?.943:Van?.727:Sedan?.296:Sport?.456:Tall?.342:.532);
        const double Back=A*(Pickup?-.197:Compact?-.818:Electric?-.479:-.391);
        const double Nose=A*(Bus?.903:Van?.519:Sedan?.017:Sport?.108:Tall?.123:.189);
        const double RoofWidth=B*(Sport?.659:SUV?.864:.757);
        auto Window=[&](double T,double U,double V){
            const double Ax=Lerp(Lerp(Rear,Front,T),Lerp(Back,Nose,T),U);
            const P Low=Deck(Lerp(Rear,Front,T),V*.926);
            return P(Ax,V*Lerp(Breadth(Lerp(Rear,Front,T))*.883,RoofWidth,U),
                Lerp(Low.Z-.011,H-.031-.042*V*V,U));};
        for (double Side:{-1.,1.})
        {
            const double End=Side<0.?0.:1.;
            if (!Open||Side>0.)
                M.Surface(Pane,2,5,[&](double U,double V){return Window(End,U,V*2.-1.);},
                    [&](double,double){return X*Side+Z*.516;});
            if (!Open)
            {
                M.Surface(Pane,4,2,[&](double T,double U){return Window(T,U,Side);},
                    [&](double,double){return Y*Side;});
                M.Bar(Paint,Window(0.,0.,Side),Window(0.,1.,Side),.111,.109);
                M.Rod(Carbon,Window(.497,0.,Side),Window(.497,1.,Side),.034,5);
                M.Bar(Paint,Window(0.,1.,Side),Window(1.,1.,Side),.083,.084);
            }
            M.Rod(Paint,Window(1.,0.,Side),Window(1.,1.,Side),.044,6);
            M.Bar(Carbon,Window(Open?.671:0.,0.,Side),Window(1.,0.,Side),.049,.024);
            const P Mirror=Window(.913,.106,Side);
            M.Bar(Carbon,Mirror,Mirror+Y*Side*.267,.063,.034);
            M.Block(Paint,Mirror+P(.02,.243*Side,.043),P(.153,.189,.091),FRotator(0,Side*17.,0));
            for (int K=0;K<(FourDoor?2:1);K++)
            {
                const double Door=K==0?-.039*A:FMath::Max(-.586*A,-W+R*.941);
                const P Edge(Door,Side*Breadth(Door)*.993,Level(Door)-.163);
                M.Bar(Carbon,Edge,Edge+X*.146,.029,.036);
                M.Bar(Carbon,Edge+P(-.048,-.019*Side,.11),Edge+P(-.039,-.009*Side,-.267),.013,.013);
            }
        }
        if (Open)
        {
            M.Press(Carbon,P(-.107*A,0,Waist-.021),P(A*.76,B*1.439,.159),.059,.74);
            M.Bar(Carbon,Window(1.,1.,-1.),Window(1.,1.,1.),.063,.063);
            for (double Side:{-1.,1.})
            {
                const P Seat(-A*.227,Side*B*.403,Waist+.014);
                M.Block(Carbon,Seat,P(.147,.393,.193));
                M.Rod(GreyMetal,Seat-X*.119,Seat+P(-.119,0,.216),.071,7);
                M.Block(Carbon,Seat+Z*.157,P(.153,.249,.131));
                if (Side<0.)
                {
                    M.Sphere(Paint,Seat+P(.197,0,.227),P(.16,.151,.159),8);
                    M.Sphere(Pane,Seat+P(.257,0,.243),P(.133,.149,.073),8);
                }
            }
        }
        else
        {
            M.Surface(Electric?Pane:Paint,3,6,[&](double T,double V){
                return Window(T,1.,2.*V-1.)+Z*.046*FMath::Sin(Half*T);},
                [](double,double){return Z;});
            M.Bar(Paint,Window(0.,1.,-1.),Window(0.,1.,1.),.077,.056);
        }
        if (Pickup)
        {
            M.Block(Carbon,P(-A*.586,0,Waist+.008),P(.743*A,B*1.663,.059));
            for (double Side:{-1.,1.})
            {
                M.Rod(Carbon,P(Rear,Side*B*.741,Waist),P(Rear,Side*B*.729,H-.034),.049,6);
                M.Rod(Carbon,P(Rear,Side*B*.729,H-.034),P(-.637*A,Side*B*.763,Waist),.046,6);
            }
        }
        if (SUV)
        {
            M.Rod(Carbon,P(-A+.034,0,Waist),P(-A-.187,0,Waist),R*.821,12);
            M.Rod(GreyMetal,P(-A-.184,0,Waist),P(-A-.193,0,Waist),R*.477,12);
            for (double Side:{-1.,1.})
                M.Bar(Carbon,Window(0.,1.,Side*.843)+Z*.097,Window(1.,1.,Side*.843)+Z*.097,.041,.063);
        }
        if (Rally||Tuner)
        {
            const P Wing(Rally?Back-.139:-A*.853,0,Rally?H+.067:Waist+.313);
            for (double Side:{-1.,1.})
            {
                const P Post=Wing+Y*Side*B*.516;
                M.Bar(Carbon,Post,Post-Z*(Rally?.216:.387),.053,.089);
            }
            M.Block(Paint,Wing,P(.293,1.861*B,.059),FRotator(-9.,0.,0.));
        }
        const double TailLevel=Level(-A)-.143,Face=Level(A)-.176;
        M.Block(Carbon,P(-A-.013,0,TailLevel),P(.043,B*1.506,Tall?.203:.146));
        if (Tall)
        {
            M.Block(Carbon,P(A+.017,0,Face-.091),P(.071,1.396*B,.367));
            M.Block(GreyMetal,P(A+.044,0,Sill+.167),P(.113,1.613*B,.119));
            if (Pickup) for (int I=-2;I<=2;I++)
                M.Block(GreyMetal,P(A+.066,0,Face-.104+.056*I),P(.024,.963*B,.027));
            else for (int I=-3;I<=3;I++)
                M.Block(GreyMetal,P(A+.071,I*.134*B,Face-.119),P(.034,.049,.281));
        }
        else if (Sedan||Tuner)
        {
            M.Block(Carbon,P(A+.016,0,Face-.027),P(.073,1.531*B,.181));
            M.Block(Carbon,P(A+.031,0,Sill+.124),P(.134,.989*B,.117));
            for (double Side:{-1.,1.})
            {
                const P Foot(A*.649,.301*Side,Level(A*.649));
                M.Block(Carbon,Foot,P(.449,.221,.057),FRotator(-4.,Side*4.,0));
                M.Block(Pane,Foot+X*.224,P(.021,.181,.053));
            }
        }
        else
        {
            M.Block(Carbon,P(A+.019,0,Face-.123),P(.119,B*(Sport?1.26:.863),.174));
            M.Block(GreyMetal,P(A+.081,0,Face-.127),P(.027,.386,.091));
            M.Block(Pane,P(A+.021,0,Face+.031),P(.067,B*.891,.061));
        }
        const P Plate(-A-.047,0,TailLevel-.167);
        M.Block(Carbon,Plate,P(.093,.471,.129));
        M.Block(GreyMetal,Plate-X*.051,P(.027,.361,.081));
        for (double Side:{-1.,1.})
        {
            auto Q=[&](double Ax,double Out,double Up){return P(Ax,Side*B*Out,Up);};
            if (Sedan||Rally)
            {
                for (double Gap:{.496,.687})
                {
                    const P Light=Q(A+.051,Gap,Face);
                    M.Rod(Carbon,Light-X*.071,Light+X*.047,.104,8);
                    M.Rod(Ice,Light+X*.043,Light+X*.069,.079,8);
                }
                if (Rally)
                {
                    const P Pod=Q(A+.107,.146,Face-.073);
                    M.Rod(Carbon,Pod-X*.037,Pod+X*.077,.117,9);
                    M.Rod(Ice,Pod+X*.076,Pod+X*.087,.084,9);
                }
            }
            else
            {
                M.Block(Pane,Q(A+.034,.619,Face),P(.081,B*.343,.147));
                M.Block(Ice,Q(A+.081,.627,Face+.016),P(.027,B*.312,Sport?.051:.083));
                M.Block(Orange,Q(A+.081,.766,Face-.043),P(.034,B*.066,.044));
                if (Sport||Electric)
                {
                    M.Block(Carbon,Q(A+.036,.669,Face-.164),P(.071,B*.227,.146));
                    M.Block(GreyMetal,Q(A+.076,.669,Face-.169),P(.019,B*.167,.029));
                }
            }
            if (Tall||Hatch)
            {
                const P Stack=Q(-A-.041,.734,TailLevel-.096);
                M.Block(Carbon,Stack,P(.099,.171,.437));
                for (int K=-1;K<=1;K++)
                    M.Block(K==0?Orange:Scarlet,Stack-X*.061+Z*(K*.142),P(.026,.129,.103));
                Stop.Block(RedHot,Stack-X*.081+Z*.142,P(.027,.141,.111));
            }
            else if (Tuner||Sedan)
            {
                for (double Outer:{.437,.666})
                {
                    const P Lamp=Q(-A-.044,Outer,TailLevel);
                    M.Rod(Scarlet,Lamp,Lamp-X*.03,.091,8);
                    M.Rod(Carbon,Lamp-X*.031,Lamp-X*.043,.051,8);
                    Stop.Rod(RedHot,Lamp-X*.044,Lamp-X*.057,.097,8);
                }
            }
            else
            {
                const P Lamp=Q(-A-.054,.549,TailLevel);
                M.Block(Scarlet,Lamp,P(.031,.377,.073));
                Stop.Block(RedHot,Lamp-X*.019,P(.029,.393,.076));
            }
            if (!Electric&&!Tall)
            {
                const P Pipe=Q(-A-.043,.593,Sill+.079);
                M.Rod(GreyMetal,Pipe,Pipe-X*.109,.071,8);
                M.Rod(Pane,Pipe-X*.111,Pipe-X*.117,.053,8);
            }
        }
        if (Electric)
        {
            M.Block(Scarlet,P(-A-.057,0,TailLevel+.017),P(.031,.813,.039));
            M.Block(Ice,P(A+.079,0,Face+.024),P(.023,.991,.029));
        }
        if (!Open&&!SUV) Stop.Block(RedHot,P(Rear-.027,0,Waist+.021),P(.044,.368,.029));
    }
    for (int I=0;I<4;I+=(Bike?2:1))
    {
        double D=I%2?1.:-1.;
        P Position=Hub(I);
        if (!Bike) Position.Y+=D*.027;
        const bool TallRim=Truck||SUV||Pickup;
        const P Pair=Truck&&I>=2?X*R*1.073:O;
        FMesh& Rim=Add(static_cast<EChannel>(RimFL+I),Position+Pair);
        double Width=TireWidth(I<2)*.5;
        Rim.Rod(Tyre,-Y*Width,Y*Width,R,16);
        for (double Side:{-1.,1.})
        {
            if (!Bike && D!=Side) continue;
            P Base=Y*Side*Width;
            Rim.Rod(Hubcap,Base,Base+Y*Side*.012,R*.686,14);
            Rim.Rod(Tyre,Base+Y*Side*.011,Base+Y*Side*.025,R*.53,12);
            for (int K=0;K<5;K++)
            {
                P Hub0=Base+Y*Side*.032;
                Rim.Bar(Hubcap,Hub0,Hub0+FQuat(Y,K*Tau/5.).RotateVector(X*R*.611),R*.083,R*(TallRim?.193:.119));
            }
        }
        if (!Pair.IsZero()) Add(static_cast<EChannel>(RimFL+I),Position-Pair)=Rim;
    }
}
}
