#include "IslandGale.h"

namespace OD::Aurora::Gale
{
const FVector Summit(-180.,3440.,211.);
const FVector East(1.,0.,0.),South(0.,1.,0.);
const FColor Light=RGB(0xEDEAD8),Teal=RGB(0x52EADF),Amber=RGB(0xF6B640),Iron=RGB(0x374559);

void Sculpt(FCity& City,const TArray<float>& Distance,TArray<float>& Temp)
{
    // Soften the spires between switchbacks. The mask never reaches the
    // rally shoulders, the southern exit, or any beach below the treeline.
    auto& Map=City.D.Height;
    for(int32 Pass=0;Pass<4;++Pass)
    {
        for(int32 J=356;J<=399;++J)
            for(int32 I=204;I<=298;++I)
            {
                const int32 K=J*(NX+1)+I;
                const double H=Map[K];
                const double Blend=.55*Ramp(42.,84.,Distance[K])*Ramp(35.,77.,H);
                const double Mean=.25*(Map[K-1]+Map[K+1]+Map[K-NX-1]+Map[K+NX+1]);
                Temp[K]=float(FMath::Lerp(H,Mean,Blend));
                if(Pass!=3) continue;
                const double R=FVector::Dist2D(FVector(X0+I*Grid,Y0+J*Grid,0.),Summit);
                if(R>78.) continue;
                const double Wall=207.+48.*Ramp(25.,49.,R);
                const double Cut=Ramp(78.,44.,R)*Ramp(48.,72.,Distance[K]);
                Temp[K]=float(FMath::Lerp(double(Temp[K]),Wall,Cut));
            }
        for(int32 J=356;J<=399;++J)
            for(int32 I=204;I<=298;++I)
                Map[J*(NX+1)+I]=Temp[J*(NX+1)+I];
    }
}

static void Basalt(FCity& City,FVector Foot,double Radius,double Height,double Yaw,FRandomStream& Gen)
{
    const FVector Cap=Foot+Up(Height);
    const FColor Slate=Mix(RGB(0x303844),RGB(0x565256),Gen.FRand());
    const FColor Oxide=Mix(RGB(0x855134),RGB(0xBE7841),Gen.FRand());
    const FColor Crown=Gen.FRand()<.35f?RGB(0x8F9160):RGB(0x85837B);
    const FVector Wash=Az(Yaw+Gen.FRandRange(0.f,2.f));
    const double Fall=Gen.FRandRange(.3f,1.3f);
    FVector Low[6],Edge[6],Top[6];
    for(int32 J=0;J<6;++J)
    {
        const FVector V=Az(Yaw+J*(UE_DOUBLE_PI/3.))*Radius*Gen.FRandRange(.89f,1.1f);
        const double Raise=(V|Wash)*.148;
        Top[J]=Cap+V+Up(Raise);
        Edge[J]=Cap+V*1.026+Up(Raise-Fall);
        Low[J]=Foot+V*1.17;
        Low[J].Z=FMath::Min(City.D.Bed(Low[J].X,Low[J].Y)-.58,Top[J].Z-Height*.6);
    }
    for(int32 J=0;J<6;++J)
    {
        const int32 Next=(J+1)%6;
        City.Quad(Low[J],Low[Next],Edge[Next],Edge[J],Shade(Slate,Gen.FRandRange(.84f,1.17f)));
        City.Quad(Edge[J],Edge[Next],Top[Next],Top[J],Gen.FRand()<.48f?Oxide:Shade(Slate,1.2));
        City.Tri(Cap,Top[J],Top[Next],Crown);
        City.D.Face(Cap,Top[J],Top[Next],ESurface::Gravel);
    }
    City.D.Wall((Foot+Cap)*.5,FVector(Radius*1.44,Radius*1.46,Height),Az(Yaw),false);
}

static void FieldStation(FCity& City)
{
    // A calm landing pocket inside the crater. Nothing protrudes into the
    // marked twenty-metre radius at any approach angle.
    constexpr double R=20.;
    City.Pole(Summit-Up(5.),Summit,R-.88,R,Iron,32);
    for(int32 I=0;I<32;++I)
    {
        const FVector A=Summit+Az(I*(UE_DOUBLE_PI/16.))*R;
        const FVector B=Summit+Az((I+1)*(UE_DOUBLE_PI/16.))*R;
        City.Tri(Summit,A,B,RGB(0x586879),EMat::Road);
        City.D.Face(Summit,A,B,ESurface::Asphalt);
        City.Pole(A-Up(.57),B-Up(.57),.143,.143,Amber,4);
        if(I%2==0) City.Box(A+Up(.036),FVector(.51,.54,.071),Teal,EMat::Lamp);
    }
    City.D.Wall(Summit-Up(2.54),FVector(27.8,27.8,4.97),East,false);
    City.Ring(Summit+Up(.037),13.5,.98,Amber,48);
    City.Ring(Summit+Up(.037),18.14,.28,Light,48);
    City.Paint(Summit+Up(.042),East,TEXT("H"),12.9,Light);
    City.Paint(Summit-East*10.+Up(.042),East,TEXT("GALE"),2.12,Light);
    if(City.Owner) City.D.StreetLight(Summit+Up(19.),RGB(0xCDECF8),1580.f,34.f);

    // A two-tier volcanic survey station on the rim. The aerial sits
    // behind the approach lights and is visible along the lower rally road.
    const FVector Deck=Summit+FVector(-41.,0.,51.);
    City.Solid(Deck-Up(5.28),FVector(18.,25.,10.56),Iron);
    for(double Long:{-7.,7.})
        for(double Lateral:{-10.,10.})
        {
            const FVector Top=Deck+East*Long+South*Lateral-Up(9.);
            const double H=Top.Z-City.D.Bed(Top.X,Top.Y)+1.;
            if(H>0.) City.Solid(Top-Up(H*.5),FVector(2.,2.,H),Iron,EMat::Metal,East,false);
        }
    City.Solid(Deck+Up(2.14),FVector(14.,21.,4.28),Light);
    City.Solid(Deck+Up(6.14),FVector(14.35,21.39,3.72),RGB(0x326780),EMat::Glass);
    City.Box(Deck+Up(8.41),FVector(16.5,23.93,.82),Light,EMat::Metal,East,true);
    City.Box(Deck+Up(8.04),FVector(16.69,24.07,.21),Teal,EMat::Lamp,East,true);
    for(double Side:{-1.,1.})
    {
        const FVector Arm=Deck+South*(10.66*Side);
        for(int32 I=-2;I<=2;++I)
            City.Box(Arm+East*(3.05*I)+Up(6.1),FVector(.24,.33,4.2),Iron);
        City.Text(Arm+South*(.22*Side)+Up(2.2),South*Side,TEXT("GALE"),2.5,Iron,EMat::Matte);
    }
    const FVector Mast=Deck+Up(9.);
    for(int32 I=0;I<10;++I)
    {
        const double R0=2.85-I*.21,R1=R0-.21;
        for(int32 J=0;J<3;++J)
        {
            const FVector Arm=Az(J*2.*UE_DOUBLE_PI/3.);
            const FVector Next=Az((J+1)*2.*UE_DOUBLE_PI/3.);
            const FVector A=Mast+Arm*R0+Up(I*5.),B=Mast+Arm*R1+Up(I*5.+5.);
            const FVector C=Mast+Next*R0+Up(I*5.);
            City.Pole(A,B,.192,.173,I%2?Light:Amber,5);
            City.Pole(A,C,.108,.108,Iron,4);
            City.Pole(C,B,.115,.115,Light,4);
        }
        City.D.Wall(Mast+Up(I*5.+2.5),FVector(R0*1.6,R0*1.6,5.),East,false);
    }
    for(double Rise:{16.,31.,50.})
        City.Pole(Mast+Up(Rise),Mast+Up(Rise+.96),1.21,1.21,RGB(0xFF512F),8,EMat::Lamp);
    for(int32 I=0;I<16;++I)
    {
        const FVector F=Az(I*UE_DOUBLE_PI/8.);
        if(F.X<-.78) continue;
        const FVector End=Summit+F*46.+Up(48.);
        FVector Ground=End;
        Ground.Z=City.D.Bed(End.X,End.Y)-2.;
        City.Pole(Ground,End,.34,.17,Iron,6);
        City.Pole(End,End+Up(1.84),.52,.52,I%2?Teal:Light,6,EMat::Lamp);
    }
}

void Build(FCity& City)
{
    FRandomStream Gen(410287);
    FieldStation(City);
    // Fault lines follow the slope across a headwall. Varying the number
    // of columns and their weathered caps leaves some grass cuts exposed.
    for(int32 I=0;I<208;++I)
    {
        FVector C(Gen.FRandRange(-1120.f,222.f),Gen.FRandRange(3076.f,3718.f),0.);
        FVector N;
        C.Z=City.D.Bed(C.X,C.Y,&N);
        if(C.Z<44.||N.Z>.79||N.Z<.26||FVector::DistSquared2D(C,Summit)<88.*88.||
           !City.Open(C,31.,51,51)) continue;
        const FVector Along=Right(N).GetSafeNormal();
        const double Radius=Gen.FRandRange(2.17f,5.17f),Height=Gen.FRandRange(8.f,23.f);
        const double Yaw=Gen.FRandRange(0.f,3.f);
        const int32 Count=Gen.RandRange(3,7);
        for(int32 J=0;J<Count;++J)
        {
            const double T=J-(Count-1)*.5;
            FVector P=C+Along*(T*Radius*1.65)+N.GetSafeNormal2D()*Gen.FRandRange(-2.f,2.f);
            P.Z=City.D.Bed(P.X,P.Y);
            if(P.Z<20.||!City.Open(P,Radius+10.,51,51)||FVector::DistSquared2D(P,Summit)<72.*72.||
                (P.Y>3660.&&!City.Open(P,Radius+10.,113,114))) continue;
            const double Length=Height*(1.-FMath::Abs(T)*.128)*Gen.FRandRange(.7f,1.22f);
            Basalt(City,P,Radius*Gen.FRandRange(.91f,1.15f),Length,Yaw,Gen);
        }
    }

    for(int32 I=0;I<285;++I)
    {
        FVector C(Gen.FRandRange(-1190.f,350.f),Gen.FRandRange(3020.f,3816.f),0.);
        C.Z=City.D.Bed(C.X,C.Y);
        if(C.Z<5.||C.Z>156.||FVector::DistSquared2D(C,Summit)<111.*111.) continue;
        const int32 Count=Gen.RandRange(5,12);
        for(int32 J=0;J<Count;++J)
        {
            FVector P=C+Az(Gen.FRandRange(-3.14f,3.14f))*Gen.FRandRange(2.f,44.f);
            FVector N;
            P.Z=City.D.Bed(P.X,P.Y,&N);
            if(P.Z<3.9||N.Z<.72||P.Z>154.||!City.Open(P,7.,51,51)||
                (P.Y>3670.&&!City.Open(P,13.,113,114))) continue;
            const double H=Gen.FRandRange(6.8f,18.6f)*(1.-.38*Ramp(78.,155.,P.Z));
            City.Detail=H>11.?0:1;
            City.Pine(P,H);
            City.Detail=0;
        }
    }
}
}
