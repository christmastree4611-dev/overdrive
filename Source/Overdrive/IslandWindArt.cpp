#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::WindFarm()
{
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector;
    const FColor Pearl=RGB(0xE5E7E1),Charcoal=RGB(0x37445C),Saffron=RGB(0xEC9846);
    const FColor Orange=RGB(0xF85939),Cyan=RGB(0x23C4D5);
    for(int32 Id=0;Id<FWindFarm::Count;++Id)
    {
        const FColor Signal=Id%2?Orange:Cyan;
        const FVector Hub=FWindFarm::Hub(Id),Head=Hub-X*6.4;
        const FVector Foot(Head.X,Head.Y,0.);
        const double Height=Head.Z;
        Pole(Foot-Up(62.),Foot+Up(7.),6.6,5.1,Charcoal,10);
        D.Wall(Foot-Up(26.),FVector(9.27,9.27,65.),X,false);
        Pole(Foot+Up(1.5),Foot+Up(7.1),5.64,5.18,Saffron,10);
        Pole(Foot+Up(6.7),Foot+Up(8.),8.1,8.1,Charcoal,12);
        Pole(Foot+Up(7.93),Foot+Up(8.03),8.08,.0,Pearl,12);
        Pole(Foot+Up(7.98),Head,4.5,2.47,Pearl,10);
        D.Wall(Foot+Up(Height*.5+2.),FVector(6.57,6.57,Height-5.),X,false);
        D.Wall(Head-X*.5,FVector(11.82,5.6,5.61),X,false);
        Pole(Foot+Up(58.1),Foot+Up(62.9),4.,3.94,Signal,10);
        Pole(Head-Up(7.9),Head-Up(6.84),2.87,2.84,Signal,10,EMat::Lamp);
        Box(Head-X*.9,FVector(12.,6.6,6.02),Pearl,EMat::Matte,X,true);
        Box(Head-X*7.06,FVector(.46,5.2,4.53),Charcoal,EMat::Metal,X,true);
        for(double Sign:{-1.,1.})
        {
            Box(Head-X*1.8+Y*(Sign*3.36),FVector(8.52,.19,4.5),Charcoal);
            Text(Head-X*1.8+Y*(Sign*3.51),Y*Sign,*FString::Printf(TEXT("%02d"),Id/2+1),2.82,Signal);
        }
        Pole(Head+Up(3.),Head+Up(6.3),.14,.14,Charcoal,5);
        Pole(Head+Up(6.),Head+Up(6.64),.39,.39,Orange,6,EMat::Lamp);
        if(!Owner) continue;
        Detail=21;
        PropKey=Id;
        // The blade has a tapered, closed airfoil. Its maximum half-chord
        // matches the moving contact volume, including the orange tips.
        for(int32 Blade=0;Blade<3;++Blade)
        {
            const double A=Blade*(2.*UE_DOUBLE_PI/3.);
            const FVector R(0.,FMath::Cos(A),FMath::Sin(A)),T=X^R;
            const double Bands[]={.021,.11,.31,.68,.82,.893,.957,.981,1.};
            const FColor Paint[]={Charcoal,Signal,Pearl,Pearl,Signal,Pearl,Signal,Signal};
            for(int32 K=0;K<8;++K)
            {
                const auto Point=[&](double U,int32 Corner)
                {
                    const double W=2.88-1.89*U;
                    return R*(U*FWindFarm::Span)+T*(W*(Corner==0?-1.:Corner==2?1.:0.))
                        +X*(W*(Corner==1?.39:Corner==3?-.27:0.));
                };
                for(int32 Face=0;Face<4;++Face)
                {
                    const int32 Next=(Face+1)%4;
                    Quad(Point(Bands[K],Face),Point(Bands[K+1],Face),Point(Bands[K+1],Next),
                         Point(Bands[K],Next),Paint[K],K==7?EMat::Lamp:EMat::Matte);
                }
                if(K==7) Quad(Point(1.,3),Point(1.,2),Point(1.,1),Point(1.,0),Signal,EMat::Lamp);
            }
        }
        Pole(-X*1.62,X*1.23,3.14,3.19,Signal,12);
        Pole(X*1.23,X*3.,3.2,1.29,Pearl,12);
        Pole(X*3.,X*3.35,1.29,0.,Charcoal,12);
        Detail=0;
    }
}
}
