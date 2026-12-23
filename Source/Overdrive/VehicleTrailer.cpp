#include "VehicleDesign.h"

namespace OD::Coachwork {
void FDesign::Trailer()
{
    // Trailer origin is the ground point below the kingpin. Independent towing
    // physics supplies the actor orientation, wheel travel and axle rotation.
    const bool Tank=Spec.Id==TEXT("trailertank"),Flat=Spec.Id==TEXT("trailerflat");
    const FFinish Band=Livery?Accent:White;
    const FFinish Oak(183,115,67),Ribbon(249,203,35,EMat::Lamp);
    FMesh& M=Add(),&Stop=Add(BrakeLamp);
    M.Press(Gun,P(-3.377,0,1.186),P(8.631,2.399,.274),.061);
    M.Bar(Charcoal,P(-7.601,-1.229,1.087),P(-7.601,1.229,1.087),.177,.417);
    M.Rod(Grey,P(0,0,1.067),P(0,0,1.341),.069,12);
    M.Rod(Carbon,P(0,0,1.093),P(0,0,1.207),.479,20);
    for (int J=0;J<2;J++)
    {
        const P Axis(-5.87+(J?-.561:.561),0,R);
        M.Rod(Gun,Axis-Y*1.049,Axis+Y*1.049,.091,12);
        M.Rod(Grey,Axis-Y*.337,Axis+Y*.337,.119,12);
    }
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Bar(Carbon,V(-7.491,.657,.911),V(-1.936,.657,.911),.149,.347);
        M.Bar(Paint,V(-7.603,1.182,1.19),V(.921,1.182,1.19),.071,.163);
        M.Block(Charcoal,V(-6.992,1.021,.57),P(.081,.424,.937));
        M.Block(Alloy,V(-7.039,1.018,.207),P(.023,.379,.059));
        M.Block(Black,V(-7.423,.863,.746),P(.161,.367,.219));
        M.Block(Scarlet,V(-7.541,.863,.746),P(.091,.369,.173));
        Stop.Block(RedHot,V(-7.599,.862,.751),P(.039,.337,.136));
        M.Block(Grey,V(-7.14,.697,.599),P(.139,.121,.747));
        M.Bar(Alloy,V(-7.613,.864,.366),V(-7.113,.676,.537),.089,.119);
        for (int J=0;J<11;J++)
        {
            const double U=-7.387+J*.797;
            M.Block(J%2?White:Ribbon,V(U,1.224,1.17),P(.359,.021,.049));
        }
        for (double U:{-4.137,-2.79})
            M.Block(Gun,V(U,.984,.811),P(.082,.127,.619));
        for (double Height:{.556,.797})
            M.Bar(Alloy,V(-4.457,1.039,Height),V(-2.491,1.039,Height),.071,.116);
        const P Strut=V(-1.914,.849,1.041);
        M.Block(Charcoal,Strut-Z*.206,P(.167,.163,.536));
        FMesh& Jack=Add(Stabilizer,Strut-Z*.39);
        Jack.Block(Grey,-Z*.317,P(.107,.109,.636));
        Jack.Block(Gun,-Z*.616,P(.334,.294,.057));
        M.Bar(Gun,Strut+Y*S*.053,Strut+V(-.141,.251,-.11),.041,.041);
    }
    M.Block(Alloy,P(-7.627,0,.343),P(.161,2.314,.166));
    M.Block(White,P(-7.719,0,.36),P(.019,.383,.089));
    if (Tank)
    {
        M.Rod(White,P(-6.494,0,2.562),P(-.233,0,2.562),1.087,36);
        for (double U:{-6.499,-.231}) M.Sphere(Alloy,P(U,0,2.562),P(.954,1.087,1.087),22);
        for (int J=0;J<6;J++)
        {
            const double U=-6.436+1.233*J;
            M.Ring(J==0||J==5?Paint:Grey,P(U,0,2.562),X,1.087,.041,34);
            M.Block(Carbon,P(U,0,1.411),P(.177,1.731,.299));
            if (J%2)
            {
                M.Rod(Grey,P(U,0,3.579),P(U,0,3.77),.216,16);
                M.Rod(Paint,P(U,0,3.743),P(U,0,3.819),.241,16);
            }
        }
        for (double S:{-1.,1.})
        {
            M.Block(Paint,P(-3.367,1.073*S,2.537),P(6.117,.091,.484));
            M.Block(Band,P(-3.367,1.131*S,2.411),P(6.117,.029,.054));
            M.Bar(Alloy,P(-6.414,.373*S,3.603),P(-.294,.373*S,3.603),.107,.057);
            M.Rod(Alloy,P(-7.617,.231*S,1.14),P(-7.617,.231*S,3.377),.031);
            M.Rod(Grey,P(-7.617,.231*S,3.377),P(-6.714,.231*S,3.559),.031);
        }
        for (int J=0;J<9;J++)
            M.Rod(Grey,P(-7.624,-.227,1.336+.227*J),P(-7.624,.227,1.336+.227*J),.023);
    }
    else if (Flat)
    {
        M.Press(Oak,P(-3.387,0,1.369),P(8.579,2.419,.114),.041);
        M.Block(Paint,P(.873,0,2.1),P(.139,2.396,1.446));
        for (int K=-3;K<=3;K++)
            M.Bar(Grey,P(.791,.349*K,1.393),P(.791,.349*K,2.869),.049,.067);
        for (int J=0;J<3;J++)
        {
            const P Base(-1.089-2.287*J,0,1.48);
            M.Press(Gun,Base,P(2.154,1.889,.117),.043);
            for (int K=0;K<4;K++)
            {
                const P Center=Base+P(0,(K%2?1.:-1.)*.427,.47+.834*(K/2));
                M.Press(K%2?Band:Paint,Center,P(1.949,.813,.819),.054);
                M.Block(Grey,Center-X*.989,P(.037,.773,.047));
            }
            for (double S:{-1.,1.})
            {
                const P Edge=Base+X*S*.618;
                M.Bar(Amber,Edge+P(0,-.886,1.757),Edge+P(0,.886,1.757),.081,.033);
                for (double Side:{-1.,1.})
                    M.Bar(Amber,Edge+P(0,.886*Side,1.767),Edge+P(0,1.091*Side,-.11),.061,.071);
            }
        }
    }
    else
    {
        M.Press(Paint,P(-3.396,0,2.552),P(8.583,2.386,2.553),.066);
        M.Press(Band,P(-3.4,0,3.807),P(8.651,2.439,.097),.047);
        M.Press(Alloy,P(.937,0,3.077),P(.151,1.227,1.084),.073);
        for (int K=0;K<6;K++)
            M.Block(Black,P(1.024,0,2.714+.111*K),P(.027,1.033,.047));
        for (double S:{-1.,1.})
        {
            auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
            M.Block(White,V(-7.673,.577,2.569),P(.116,1.113,2.227));
            M.Block(Grey,V(-7.744,.584,2.543),P(.043,.037,2.091));
            M.Block(Gun,V(-7.766,.479,2.011),P(.051,.339,.081));
            for (double Height:{1.741,2.539,3.339})
                M.Block(Alloy,V(-7.747,1.084,Height),P(.059,.213,.116));
            M.Block(Scarlet,V(-7.693,.974,3.731),P(.069,.284,.091));
            for (double U:{-7.611,.876})
            {
                M.Block(Alloy,V(U,1.198,2.55),P(.076,.046,2.446));
                M.Block(Orange,V(U,1.216,3.691),P(.119,.031,.11));
            }
            for (int J=0;J<28;J++)
                M.Block(Grey,V(-7.339+.289*J,1.189,2.587),P(.013,.021,2.301));
            for (double Height:{1.619,1.819})
                M.Bar(Band,V(-7.56,1.213,Height),V(.84,1.213,Height),.023,.091);
            for (int J=0;J<3;J++)
            {
                const double U=-4.721+.873*J;
                M.Foil(J==1?Amber:Band,V(U,1.213,2.034),V(U+.636,1.213,2.034),
                    V(U+1.464,1.213,3.497),V(U+.833,1.213,3.497),.019,Y);
            }
        }
    }
}
}
