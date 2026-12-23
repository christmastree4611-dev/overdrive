#include "IslandPrivate.h"
#include "IslandLumen.h"
#include "IslandWhitepine.h"
#include "IslandVale.h"
#include "IslandTandem.h"
#include "IslandTern.h"
#include "IslandStarlingPrivate.h"
#include "IslandMirador.h"
#include "IslandSakura.h"
#include "IslandBelvederePrivate.h"
#include "IslandWorldDetail.h"

namespace OD::Aurora
{
static double Cays(double X,double Y)
{
    struct FIslet { double X,Y,Width,Depth,Peak; };
    constexpr FIslet Outlying[]={
        {-4290.,-2230.,650.,460.,248.},{-2260.,-3150.,650.,540.,310.},
        {-520.,-2730.,420.,280.,95.},{1090.,-3120.,765.,540.,268.},
        {2740.,-2610.,415.,320.,138.},{4400.,-1880.,600.,510.,346.},
        {4490.,780.,510.,760.,304.},{2440.,3250.,730.,430.,173.},
        {-380.,3430.,870.,520.,351.},{-3900.,2270.,665.,719.,212.}
    };
    double Z=-60.;
    for(const auto& Island:Outlying)
    {
        const double A=(X-Island.X)/Island.Width,B=(Y-Island.Y)/Island.Depth;
        if(A*A+B*B>2.7) continue;
        const double Wave=FMath::Sin(X*.026)*FMath::Cos(Y*.024);
        const double Ridge=FMath::Sin(X*.010+Y*.008)*FMath::Cos(X*.002-Y*.016);
        const double R=FMath::Sqrt(A*A+B*B)+.081*Ridge+.037*Wave;
        const double Land=Ramp(1.,.86,R)*6.+Ramp(.92,.23,R)*Island.Peak*(.81+.23*Ridge+.08*Wave);
        Z=FMath::Max(Z,Land-Ramp(1.,1.46,R)*60.);
    }
    return Z;
}

static double NaturalGrade(double X,double Y)
{
    const double North=1030.+85.*FMath::Sin(X*.006)+30.*FMath::Sin(X*.017);
    const double South=2100.+75.*FMath::Cos(X*.0091)+40.*FMath::Cos(X*.014);
    const double Coast=(X>0. ? 3000.:2880.)+85.*FMath::Cos(Y*.008)+55.*FMath::Sin(Y*.016);
    const double Border=FMath::Min3(Y+North,South-Y,Coast-FMath::Abs(X));
    if(Border<0.)
    {
        const double Channel=FMath::Abs(X+1570.+100.*FMath::Cos(Y*.008));
        const double Mouth=(1.-Ramp(80.,174.,Channel))*Ramp(906.,1070.,Y)*Ramp(2640.,2130.,Y)*14.;
        return FMath::Max(Cays(X,Y),-60.*Ramp(0.,420.,-Border)-Mouth);
    }
    const double Base=Grade*Ramp(0.,77.,Border);
    if(Y<620.) return Base;

    const double H=Y-1220.,L=FMath::Abs(X);
    const double Mask=Ramp(650.,890.,Y)*Ramp(1750.,1570.,Y);
    const double Sculpt=Ramp(755.,510.,L);
    const double Ridge=FMath::Max(0.,1.-(X*X*.0000008+H*H*.0000013));
    const double Fine=FMath::Sin(X*.029+Y*.013)+FMath::Cos(Y*.031-X*.008);
    const double Waves=FMath::Sin(X*.012+Y*.003)*FMath::Cos(Y*.014-.5);
    double Alt=Mask*Sculpt*Ridge*(185.+42.*Waves+10.*Fine);
    // West river and an inland inlet under the southern expressway.
    const double Delta=X+1570.+100.*FMath::Cos(Y*.008);
    const double River=(1.-Ramp(83.,153.,FMath::Abs(Delta)))*Ramp(906.,1070.,Y);
    if(X<-845.) Alt+=Ramp(845.,1040.,L)*Ramp(2550.,2380.,L)*Mask*
                              (1.-Ramp(0.,1.,River))*(35.+28.*Waves+7.*Fine);
    if(X>845.) Alt+=Ramp(845.,1050.,L)*Ramp(2550.,2380.,L)*Mask*(17.+12.*Waves+4.*Fine);
    return Base+Alt-River*16.;
}

void FCity::Landscape()
{
    D.Height.SetNumUninitialized((NX+1)*(NY+1));
    for(int32 J=0;J<=NY;++J)
        for(int32 I=0;I<=NX;++I)
            D.Height[I+J*(NX+1)]=float(NaturalGrade(X0+Grid*I,Y0+Grid*J));
    WorldDetail::Relief(*this);
    CutRoads();
    RallyEarthworks();
    OutlyingTerrain();
    SoundCut();
    AlpinePlan();
    Lumen::Earthworks(*this);
    Whitepine::Earthworks(*this);
    CutSpillway();
    QuarryEarthworks();
    Vale::Earthworks(*this);
    Tandem::Earthworks(*this);
    Tern::Earthworks(*this);
    Starling::Earthworks(*this);
    Mirador::Earthworks(*this);
    Belvedere::Earthworks(*this);
    Sakura::Earthworks(*this);
    // Both southern turns of the beltway skim the foothills. Keep every
    // terrain triangle touching the 32 m road below the asphalt so that
    // individual tyres cannot pick up grass grip halfway through a bend.
    for(int32 J=0;J<=NY;++J)
    {
        const double Dy=Y0+Grid*J-1520.;
        if(Dy< -47.||Dy>327.) continue;
        for(int32 I=0;I<=NX;++I)
        {
            const double Dx=FMath::Abs(X0+Grid*I)-2320.;
            if(Dx< -47.||Dx>327.) continue;
            if(FMath::Abs(FMath::Sqrt(Dx*Dx+Dy*Dy)-280.)>47.) continue;
            float& Height=D.Height[J*(NX+1)+I];
            Height=FMath::Min(Height,float(Grade));
        }
    }
    if(!Owner) return;
    bTerrain=true;

    constexpr int32 Tile=30;
    const FColor Seabed=RGB(0x4B8187);
    FRandomStream SurfaceNoise(6061);
    for(int32 J=0;J<NY;J+=Tile)
        for(int32 I=0;I<NX;I+=Tile)
        {
            bool FlatBottom=true;
            for(int32 V=0;V<=Tile&&FlatBottom;++V)
                for(int32 U=0;U<=Tile;++U)
                    if(D.Height[(V+J)*(NX+1)+I+U]>-59.95f) { FlatBottom=false; break; }
            if(FlatBottom)
            {
                const FVector Origin(X0+I*Grid,Y0+J*Grid,-60.);
                const FVector East(Grid*Tile,0.,0.),South(0.,Grid*Tile,0.);
                Quad(Origin,Origin+East,Origin+East+South,Origin+South,Seabed);
                continue;
            }
            FProcMeshSection& S=Section(FVector(X0+I*Grid,Y0+J*Grid,0.),EMat::Matte);
            const uint32 Start=S.ProcVertexBuffer.Num();
            for(int32 V=0;V<=Tile;++V)
                for(int32 U=0;U<=Tile;++U)
                {
                    const double X=X0+(I+U)*Grid,Y=Y0+(J+V)*Grid;
                    const float Z=D.Height[(V+J)*(NX+1)+(I+U)];
                    const FVector N=FVector(D.Bed(X-Grid,Y)-D.Bed(X+Grid,Y),D.Bed(X,Y-Grid)-D.Bed(X,Y+Grid),Grid*2.).GetSafeNormal();
                    const double F=.5+.22*FMath::Sin(.021*X+.012*Y)+.22*FMath::Cos(.023*Y)+.10*SurfaceNoise.FRand();
                    FColor Turf=Mix(RGB(0x577943),RGB(0x94AC58),F);
                    const bool Bay=(X>3500.&&Y>2200.)||(X>6200.&&Y>1510.);
                    const bool Desert=(X>920.&&Y>700.&&!Bay) || (X>3610. && Y<-1030.);
                    if(Desert) Turf=Mix(RGB(0xBC774D),RGB(0xE5BB7F),F);
                    else if(Bay) Turf=Mix(RGB(0x286343),RGB(0x7FAD66),F);
                    else if(X<-920.&&Y>700.) Turf=Mix(RGB(0x385736),RGB(0x779445),F);
                    const FColor Stone=Desert ? Mix(RGB(0x96452B),RGB(0xD78E5C),F):
                        Mix(RGB(0x63696D),RGB(0xB9ADA0),F);
                    const FColor Sand=Mix(RGB(0xE8D5AE),RGB(0xE9C489),F);
                    FColor Tint=Mix(Turf,Stone,FMath::Max(Ramp(65.,152.,double(Z)),Ramp(.82,.52,N.Z)));
                    const bool Valley=Y< -2720.&&X< -3260.;
                    if(Y>2840.&&X> -1360.&&X<630.&&Z>3.5f)
                    {
                        const double Ash=.5+.32*FMath::Sin(X*.012-Y*.017)+.17*FMath::Sin(Z*.174+F*2.);
                        const FColor Grass=Mix(RGB(0x39593D),RGB(0x91A752),F);
                        const FColor Shale=Mix(RGB(0x343C4B),RGB(0x786B5C),Ash);
                        const double Cliff=FMath::Max(Ramp(.89,.48,N.Z),Ramp(95.,178.,double(Z)));
                        const double Oxide=Ramp(.83,.98,Ash);
                        Tint=Mix(Grass,Mix(Shale,RGB(0x9C5D3E),Oxide),Cliff);
                    }
                    if(X< -3200.&&FMath::Abs(Y)<1190.&&Z>1.f)
                        Tint=Vale::FieldColor(X-Vale::CenterX,Y,F);
                    if(X< -3450.&&Y>1160.&&(Y<1490.||(X< -4390.&&Y<1790.))&&Z>2.4f)
                    {
                        const FColor Meadow=Mix(RGB(0x466346),RGB(0x97B34E),F);
                        const FColor Clay=Mix(RGB(0x934F30),RGB(0xDE9A5F),F);
                        Tint=Mix(Meadow,Clay,Ramp(-4527.,-4472.,X));
                    }
                    if(X> -2960.&&X< -1560.&&Y< -2560.&&Y> -3720.&&Z>3.85f)
                    {
                        const FColor Oxide=Mix(RGB(0x775054),RGB(0xCA8C64),F);
                        const FColor StoneTone=Mix(RGB(0x3F434C),RGB(0x716960),F);
                        Tint=Mix(Oxide,StoneTone,Ramp(.92,.36,N.Z));
                        if(FMath::Sin(Z*.41+.17*F)<-.66) Tint=Shade(Tint,.83);
                    }
                    if((Valley||(Y< -2480.&&FMath::Abs(X-1090.)<815.))&&Z>14.f)
                    {
                        const FColor Fir=Mix(RGB(0x2F5352),RGB(0x81906A),F);
                        const FColor Cliff=Mix(RGB(0x425363),RGB(0x88919B),F);
                        const FColor Snow=Mix(RGB(0xB4D2E2),RGB(0xEFF5F5),F);
                        const double Ice=Ramp(Valley?42.:97.,Valley?109.:169.,Z+F*22.)*Ramp(.22,.69,N.Z);
                        Tint=Mix(Mix(Fir,Cliff,Ramp(.82,.54,N.Z)),Snow,Ice);
                    }
                    if(X>5440.&&Z>1.8f)
                    {
                        const FColor Meadow=Mix(RGB(0x486F39),RGB(0xA4B85C),F);
                        const FColor Chalk=Mix(RGB(0x937B61),RGB(0xE9CEA5),F);
                        Tint=Mix(Meadow,Chalk,Ramp(.87,.54,N.Z));
                    }
                    if(Z<3.9f) Tint=Mix(Sand,Tint,Ramp(2.8,3.95,double(Z)));
                    if(Z< -1.f) Tint=Mix(Tint,Seabed,Ramp(-1.,-54.,double(Z)));
                    Vertex(S,FVector(X,Y,Z),N,Tint);
                    if(U<Tile&&V<Tile)
                    {
                        const uint32 A=Start+V*(Tile+1)+U,B=A+1,C=A+Tile+2,E=C-1;
                        S.ProcIndexBuffer.Append({A,C,B,A,E,C});
                    }
                }
        }

    Flush();
    bTerrain=false;
}
}
