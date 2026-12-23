#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::SectorBoards()
{
    const FColor Ink=RGB(0x152338),Steel=RGB(0x56657B),White=RGB(0xEEF4EC);
    const FColor Dark=RGB(0x101725),Glow=RGB(0x69FFE2),Sun=RGB(0xFFB545);
    for(int32 End=0;End<2;++End)
    {
        const FVector Gate=FSpeedSector::Gate(End!=0);
        const FVector Out=End?-FVector::ForwardVector:FVector::ForwardVector,Across=-Right(Out);
        const double X=Gate.X-Out.X*280.;
        const FVector Base(X,Gate.Y,FSpeedSector::Deck(X)),Screen=Base+Up(16.68);

        for(double S:{-1.,1.})
        {
            // Scanner pair and the calibrated threshold on the road itself.
            const FVector Station=Gate+Across*(S*15.3);
            Solid(Station+Up(2.43),FVector(.8,.78,5.27),Ink,EMat::Metal,FVector::ForwardVector,false);
            Box(Station+Up(3.04)-Across*(S*.38),FVector(.49,.18,3.33),Glow,EMat::Lamp);
            Box(Station+Up(5.18),FVector(1.12,1.,.29),Sun);
            Pole(Station+Up(5.51),Station+Up(6.),.18,.19,Glow,6,EMat::Lamp);

            const FVector Stem=Base+Across*(S*16.27);
            Solid(Stem+Up(6.),FVector(1.68,1.31,15.1),Steel,EMat::Metal,FVector::ForwardVector,false);
            Box(Stem+Up(2.6),FVector(1.72,1.36,2.18),Sun);
            Pole(Stem+Up(5.5),Stem-Across*(S*5.)+Up(10.17),.25,.23,White,5);
            Box(Screen+Across*(S*16.21),FVector(1.65,.96,14.81),Steel);
            Box(Screen+Across*(S*16.21)+Out*.91,FVector(.19,.32,14.6),Glow,EMat::Lamp);
        }
        const auto OnRoad=[&](double F,double V)
        {
            const FVector P=Gate+Out*F+Across*V;
            return FVector(P.X,P.Y,FSpeedSector::Deck(P.X)+.082);
        };
        for(int32 I=-14;I<14;++I)
            for(int32 J=-1;J<=0;++J)
                Quad(OnRoad(J,I),OnRoad(J,I+1),OnRoad(J+1,I+1),OnRoad(J+1,I),((I+J+16)%2)?White:Ink);
        Stripe(OnRoad(-1.25,-14.),OnRoad(-1.25,14.),.23,Glow,EMat::Lamp);
        Stripe(OnRoad(1.25,-14.),OnRoad(1.25,14.),.23,Glow,EMat::Lamp);
        Solid(Screen,FVector(1.63,32.,14.3),Ink,EMat::Metal,FVector::ForwardVector,false);
        Box(Screen+Up(7.21),FVector(1.96,34.,.42),Steel);
        Box(Screen-Up(7.19),FVector(1.91,33.88,.29),Glow,EMat::Lamp,FVector::ForwardVector,true);
        Text(Screen-Out*.84+Up(2.65),-Out,TEXT("CROSSWIND"),2.74,White);
        Text(Screen-Out*.84-Up(2.83),-Out,TEXT("3 KM"),3.01,Sun);
        Box(Screen+Out*.83-Up(.92),FVector(.16,31.26,11.48),Dark);
        Text(Screen+Out*.981+Up(5.67),Out,TEXT("CROSSWIND   KMH"),1.83,Sun);
        for(int32 J=0;J<3;++J)
        {
            const FVector Row=Screen+Out*.99+Up(2.95-J*3.86);
            Text(Row-Across*7.89,Out,J==0?TEXT("AVG"):J==1?TEXT("EXIT"):TEXT("BEST"),2.35,White);
            if(J!=2) Box(Row-Up(1.93),FVector(.11,28.4,.063),Steel);
            Detail=22;
            PropKey=End;
            for(int32 Digit=0;Digit<4;++Digit)
            {
                const FVector Middle=Row+Across*(6.9+2.91*(Digit-1.5));
                constexpr double DX[]={0.,1.,1.,0.,-1.,-1.,0.};
                constexpr double DZ[]={1.43,.715,-.715,-1.43,-.715,.715,0.};
                for(int32 K=0;K<7;++K)
                {
                    const bool Bar=K==0||K==3||K==6;
                    const FVector C=Middle+Across*DX[K]+Up(DZ[K]);
                    const FVector W=Across*(Bar?.86:.159),H=Up(Bar?.137:.56);
                    Quad(C-W-H,C-W+H,C+W+H,C+W-H,(Digit==3&&K<6)?Glow:Dark,EMat::Lamp);
                }
            }
            Detail=0;
        }
    }
}
}
