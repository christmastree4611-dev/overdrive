#include "IslandPrivate.h"
#include "IslandGale.h"

namespace OD::Aurora
{
void FCity::RallyEarthworks()
{
    const auto Route=[&](FVector Center,const TArray<FVector>& Control,double Width,ESurface Ground,bool Loop)
    {
        FPass& R=Passes.AddDefaulted_GetRef();
        R.Path=Ribbon(Control,Loop,6.);
        R.Half=Width*.5;
        R.Material=Ground;
        for(FVector& P:R.Path) P+=Center;
        const int32 N=R.Path.Num()-1;
        const FVector Landing(-3820.,2840.,15.);
        if(Passes.Num()==2)
            for(FVector& P:R.Path) P.Z=FMath::Lerp(Landing.Z,P.Z,Ramp(18.,62.,FVector::Dist2D(P,Landing)));
        if(!Loop)
        {
            const FVector Start=R.Path[0],End=R.Path.Last();
            for(FVector& P:R.Path)
            {
                const double BlendIn=Ramp(17.,64.,FVector::Dist2D(Start,P));
                P.Z=FMath::Lerp(Start.Z,P.Z,BlendIn);
                if(End.Z<5.)
                    P.Z=FMath::Lerp(End.Z,P.Z,Ramp(17.,64.,FVector::Dist2D(End,P)));
            }
        }
        const auto At=[&](int32 I)
        {
            return Loop ? (I+N)%N : FMath::Clamp(I,0,N);
        };

        // Banking is stored as a slope across the road. Follow the signed
        // curvature several metres ahead and taper to grade at both approaches.
        TArray<double> Camber;
        for(int32 I=0;I<=N;++I)
        {
            const FVector A=R.Path[I]-R.Path[At(I-2)],B=R.Path[At(I+2)]-R.Path[I];
            const double Yaw=FMath::Atan2((A^B).Z,A.X*B.X+A.Y*B.Y);
            const double Rate=2.*Yaw/FMath::Max(1.,A.Size2D()+B.Size2D());
            Camber.Add(FMath::Clamp(-Rate*16.,-.182,.182));
        }
        for(int32 I=0;I<=N;++I)
        {
            double Slope=0.;
            for(int32 J=-5;J<=5;++J)
                Slope+=Camber[At(I+J)]*(6.-FMath::Abs(J))/36.;
            if(!Loop) Slope*=Ramp(0.,12.,I)*Ramp(N,N-12.,I);
            if(Passes.Num()==2) Slope*=Ramp(18.,62.,FVector::Dist2D(R.Path[I],Landing));
            const FVector Tangent=R.Path[At(I+1)]-R.Path[At(I-1)];
            R.RightEdge.Add(Right(Tangent).GetSafeNormal()+Up(Slope));
        }
    };

    // 49. Cedar Headwall rises through the trees east of the river.
    Route(FVector::ZeroVector,{
        {-980.,600.,4.},{-980.,720.,6.},{-1080.,815.,19.},{-1240.,854.,29.},
        {-1280.,960.,34.},{-1160.,1020.,42.},{-990.,937.,50.},{-907.,1005.,41.},
        {-970.,1155.,28.},{-1190.,1190.,39.},{-1260.,1280.,46.},{-1150.,1370.,41.},
        {-970.,1320.,26.},{-926.,1450.,17.},{-1090.,1510.,31.},{-1220.,1580.,21.},
        {-1170.,1675.,14.},{-970.,1712.,8.},{-930.,1800.,4.}
    },16.5,ESurface::Dirt,false);

    // 50. Kestrel Crossing. A timber trestle from the beltway gradually climbs
    // to clear Windward before twisting almost twice around the island summit.
    Route(FVector::ZeroVector,{
        {-2600.,1380.,4.},{-2680.,1382.,8.},{-2780.,1400.,16.5},{-2950.,1450.,23.},
        {-3230.,1560.,23.},{-3400.,1710.,17.},{-3480.,1880.,12.},{-3400.,2090.,15.},
        {-3410.,2420.,23.},{-3550.,2670.,25.},{-3820.,2840.,15.},{-4190.,2750.,27.},
        {-4370.,2480.,34.},{-4370.,2180.,52.},{-4210.,1900.,64.},{-3990.,1810.,58.},
        {-3740.,1900.,73.},{-3620.,2080.,98.},{-3650.,2350.,116.},{-3830.,2520.,143.},
        {-4020.,2510.,139.},{-4160.,2320.,138.},{-4070.,2090.,160.},{-3890.,2040.,176.},
        {-3790.,2160.,186.},{-3870.,2280.,194.},{-4000.,2300.,192.}
    },19.,ESurface::Gravel,false);

    // 51. Gale Caldera. Long open sweepers fold into a high central hairpin.
    Route(FVector(-380.,3430.,0.),{
        {-520.,-310.,20.},{-230.,-395.,34.},{120.,-371.,42.},{404.,-323.,41.},
        {654.,-153.,24.},{666.,58.,32.},{512.,243.,46.},{204.,318.,68.},
        {-100.,270.,94.},{-187.,121.,107.},{24.,74.,122.},{231.,137.,139.},
        {394.,61.,151.},{295.,-86.,143.},{-133.,-102.,115.},{-334.,-21.,91.},
        {-362.,152.,80.},{-457.,275.,55.},{-649.,172.,34.},{-677.,-81.,28.}
    },17.2,ESurface::Gravel,true);

    // 52. Sunstone descends through a red-rock cut to a fast ocean bend.
    Route(FVector(4400.,-1880.,0.),{
        {0.,-366.,25.},{263.,-306.,18.},{437.,-170.,27.},{373.,0.,48.},
        {420.,169.,37.},{278.,306.,27.},{0.,371.,20.},{-301.,309.,17.},
        {-447.,120.,32.},{-343.,4.,60.},{-98.,125.,79.},{173.,122.,96.},
        {204.,-59.,99.},{86.,-150.,86.},{-123.,-118.,73.},{-349.,-160.,48.},
        {-335.,-266.,34.}
    },18.,ESurface::Dirt,true);

    // 53. Baywater follows the ocean rim on a faster low-elevation route.
    Route(FVector(-4290.,-2230.,0.),{
        {-260.,-321.,7.},{20.,-384.,11.},{295.,-321.,9.},{476.,-171.,12.},
        {523.,38.,9.},{395.,194.,18.},{210.,214.,38.},{81.,322.,23.},
        {-189.,356.,11.},{-388.,241.,15.},{-500.,40.,12.},{-459.,-134.,19.}
    },20.,ESurface::Dirt,true);

    // Grade and crossfall flatten where the two island trails meet the
    // expressway. Preserve the original profile beyond the short merges.
    for(int32 K:{3,4})
    {
        FPass& Road=Passes[K];
        const FVector Anchor=K==3?FVector(4400.,-2246.,25.):FVector(-3814.,-2401.,12.);
        // Sunstone starts at its junction. Measure along the trail so the
        // blend cannot pull down the inland pass behind the ridge. Baywater
        // joins midway through its lap in an isolated, short coastal bend.
        double Length=0.,Along=0.;
        for(int32 I=1;I<Road.Path.Num();++I)
            Length+=FVector::Dist2D(Road.Path[I-1],Road.Path[I]);
        for(int32 I=0;I<Road.Path.Num();++I)
        {
            FVector& P=Road.Path[I];
            if(I) Along+=FVector::Dist2D(Road.Path[I-1],P);
            const double Distance=K==3?FMath::Min(Along,Length-Along):FVector::Dist2D(P,Anchor);
            const bool Merge=K==3&&Along>Length*.5;
            const double T=Merge?Ramp(188.,274.,Distance):Ramp(39.,99.,Distance);
            P.Z=FMath::Lerp(Anchor.Z,P.Z,T);
            Road.RightEdge[I].Z*=T;
        }
    }

    // Cut and fill the render/collision height field from the nearest section.
    // The signed lateral offset preserves the camber at both shoulders.
    TArray<float> Best,Cut;
    Best.Init(1.e6f,D.Height.Num());
    Cut.Init(0.f,D.Height.Num());
    for(int32 K=0;K<Passes.Num();++K)
    {
        const auto& R=Passes[K];
        for(int32 I=1;I<R.Path.Num();++I)
        {
            const FVector A=R.Path[I-1],V=R.Path[I]-A;
            if(K==1 && A.X>-3550. && A.Y<1815.) continue;
            const double Inv=1./FMath::Max(.0001,V.SizeSquared2D());
            const int32 BX=FMath::RoundToInt((A.X-X0)/Grid),BY=FMath::RoundToInt((A.Y-Y0)/Grid);
            for(int32 U=FMath::Max(0,BX-6);U<=FMath::Min(NX,BX+6);++U)
                for(int32 J=FMath::Max(0,BY-6);J<=FMath::Min(NY,BY+6);++J)
                {
                    const FVector Q(X0+Grid*U,Y0+Grid*J,0.);
                    const double T=FMath::Clamp(((Q.X-A.X)*V.X+(Q.Y-A.Y)*V.Y)*Inv,0.,1.);
                    const FVector Center=A+V*T;
                    const double Dist=FVector::Dist2D(Q,Center);
                    const int32 ID=U+J*(NX+1);
                    if(Dist>=Best[ID] || Dist>119.) continue;
                    const FVector Edge=FMath::Lerp(R.RightEdge[I-1],R.RightEdge[I],T);
                    const double Offset=(Q.X-Center.X)*Edge.X+(Q.Y-Center.Y)*Edge.Y;
                    const double Camber=Edge.Z*FMath::Clamp(Offset,-18.,18.);
                    const double Blend=Ramp(42.,119.,Dist);
                    Best[ID]=float(Dist);
                    Cut[ID]=float(FMath::Lerp(Center.Z+Camber-1.32,double(D.Height[ID]),Blend));
                }
        }
    }
    for(int32 I=0;I<Cut.Num();++I) if(Best[I]<120.f) D.Height[I]=Cut[I];

    // Keep the perimeter roads at the original grade. The outer edge of an
    // embankment can otherwise cover the low motorway nearest the forest pass.
    for(int32 I=0;I<=NX;++I)
    {
        const double X=X0+I*Grid;
        if(X<-1450.||X>-700.) continue;
        for(int32 J=0;J<=NY;++J)
        {
            const double Y=Y0+J*Grid;
            if(Y<535.||Y>1900.) continue;
            const double Keep=FMath::Min3(Ramp(34.,87.,FMath::Abs(X+800.)),
                Ramp(34.,85.,FMath::Abs(Y-600.)),Ramp(34.,85.,FMath::Abs(Y-1800.)));
            float& H=D.Height[I+J*(NX+1)];
            if(H>Grade) H=float(FMath::Lerp(Grade,double(H),Keep));
        }
    }

    // Cull small protrusions at tightly banked transitions where an unmodified
    // terrain triangle might otherwise clip through the road at its lowest edge.
    const auto Lower=[&](FVector Point)
    {
        const double Excess=D.Bed(Point.X,Point.Y)-Point.Z+.29;
        if(Excess<=0.) return;
        const int32 I=FMath::FloorToInt((Point.X-X0)/Grid),J=FMath::FloorToInt((Point.Y-Y0)/Grid);
        if(I<0||J<0||I>=NX||J>=NY) return;
        const int32 A=I+J*(NX+1);
        for(int32 Offset:{0,1,NX+1,NX+2}) D.Height[A+Offset]-=float(Excess);
    };
    for(int32 K=0;K<Passes.Num();++K)
    {
        const auto& R=Passes[K];
        for(int32 I=0;I<R.Path.Num();++I)
        {
            if(K==1 && R.Path[I].X>-3550. && R.Path[I].Y<1815.) continue;
            for(double S:{-1.,-.5,0.,.5,1.})
                Lower(R.Path[I]+R.RightEdge[I]*(R.Half*S));
        }
    }
    Gale::Sculpt(*this,Best,Cut);
}

void FCity::RallyScenery()
{
    const FColor Colors[]={RGB(0x976B49),RGB(0x98948A),RGB(0x716C69),RGB(0xB97644),RGB(0xCAB186)};
    const FColor Posts[]={RGB(0x29CBC1),RGB(0xFF9A37),RGB(0xEC5251),RGB(0xF1D564),RGB(0x1FABB7)};
    const FColor White=RGB(0xEAE6D3),Charcoal=RGB(0x354054),Wood=RGB(0xA67A4D);
    static const TCHAR* Names[]={TEXT("CEDAR"),TEXT("KESTREL"),TEXT("GALE"),TEXT("SUNSTONE"),TEXT("BAYWATER")};
    for(int32 K=0;K<Passes.Num();++K)
    {
        const auto& R=Passes[K];
        Map.Roads.Add(R.Path);
        Map.RoadWidths.Add(float(R.Half*2.));
        double LastSupport=0.;
        for(int32 I=1;I<R.Path.Num();++I)
        {
            const FVector A=R.Path[I-1],B=R.Path[I],U=R.RightEdge[I-1],V=R.RightEdge[I];
            const FVector L=A-U*R.Half,M=B-V*R.Half,Q=B+V*R.Half,Z=A+U*R.Half;
            const FVector F=(B-A).GetSafeNormal2D();
            const bool Bridge=K==1 && A.X>-3550. && A.Y<1815.;
            const FColor RoadColor=Bridge ? Wood : Colors[K];
            Quad(L,M,Q,Z,RoadColor,EMat::Road);
            if(!Bridge) RoadMask(L,R.Half,-1.,-1.);
            D.Floor(L,M,Q,Z,R.Material);
            if(Bridge)
            {
                const FVector Mid=(A+B)*.5;
                Quad(L-Up(.84),Z-Up(.84),Q-Up(.84),M-Up(.84),Charcoal);
                Stripe(L+Up(.025),Z+Up(.025),.14,Shade(Wood,.62));
                LastSupport+=FVector::Dist2D(A,B);
                if(LastSupport>81. && A.X<-2850.)
                {
                    LastSupport=0.;
                    const double Floor=D.Bed(A.X,A.Y);
                    const double H=FMath::Max(1.,A.Z-Floor-1.);
                    Solid(A-Up(H*.5+1.),FVector(3.4,8.5,H),White,EMat::Matte,F);
                    Box(A-Up(1.5),FVector(4.,19.,1.46),Charcoal,EMat::Matte,F,true);
                }
                if(Mid.Z>10.) D.Wall(Mid-Up(1.16),FVector(FVector::Dist2D(A,B),2.*R.Half,.91),F,false);
            }
            for(double S:{-1.,1.})
            {
                const FVector Start=A+U*(S*R.Half),End=B+V*(S*R.Half);
                if(Bridge)
                {
                    Quad(Start,End,End-Up(.85),Start-Up(.85),Wood);
                    if(A.X<-2640.)
                    {
                        Pole(Start+Up(.75),End+Up(.75),.12,.12,Charcoal,4);
                        Pole(Start,Start+Up(1.),.13,.12,White,4);
                        D.Wall((Start+End)*.5+Up(.43),FVector(FVector::Dist2D(Start,End)+.1,.22,.87),F,false);
                    }
                }
                else
                {
                    FVector Left=Start+U*(S*6.3),RightPoint=End+V*(S*6.3);
                    Left.Z=D.Bed(Left.X,Left.Y)-.06;
                    RightPoint.Z=D.Bed(RightPoint.X,RightPoint.Y)-.06;
                    Quad(Start,End,RightPoint,Left,Shade(RoadColor,.88));
                    D.Floor(Start,End,RightPoint,Left,ESurface::Gravel);
                }

                if((I%9)==1)
                {
                    const FVector P=End+V*(S*.49);
                    Loose(P-Up(.16),EProp::Guide,F,TEXT(""),Posts[K]);
                }
                if(I%22==1&&I>10&&V.Z*S>.115)
                {
                    const FVector Post=End+V*(S*2.3);
                    Pole(Post-Up(.85),Post+Up(2.76),.10,.09,Charcoal,5);
                    Board(Post+Up(2.24),-F,3.65,1.39,S<0.?TEXT(">>"):TEXT("<<"),Charcoal,Posts[K]);
                }
            }
        }
        const FVector Origin=R.Path[3],Forward=(R.Path[4]-R.Path[2]).GetSafeNormal2D();
        for(double S:{-1.,1.})
        {
            const FVector Flag=Origin+R.RightEdge[3]*(S*(R.Half+1.8));
            Pole(Flag-Up(1.),Flag+Up(6.2),.16,.14,Charcoal);
            Board(Flag+Up(5.5),-Forward,5.3,1.32,Names[K],Charcoal,Posts[K]);
        }

        if(K==1)
        {
            // Give the point-to-point climb real braking distance past the
            // timing gate. The exposed western end overlooks the switchbacks.
            const FVector Tip=R.Path.Last(),F=(Tip-R.Path.Last(1)).GetSafeNormal2D(),U=Right(F);
            const FVector C=Tip+F*47.;
            Box(C-Up(.75),FVector(94.,52.,1.5),RGB(0x80898D),EMat::Road,F,true);
            D.Floor(Tip-U*26.,Tip+F*94.-U*26.,Tip+F*94.+U*26.,Tip+U*26.,ESurface::Gravel);
            for(double S:{-1.,1.})
            {
                Solid(C+U*(25.7*S)+Up(.54),FVector(94.,.61,1.08),White,EMat::Matte,F,false);
                Solid(Tip+U*(18.5*S)+Up(.54),FVector(.56,14.95,1.08),White,EMat::Matte,F,false);
                for(double T:{69.,89.})
                {
                    const FVector Support=Tip+F*T+U*(19.*S);
                    const double H=FMath::Max(1.,Support.Z-D.Bed(Support.X,Support.Y));
                    Solid(Support-Up(H*.5+1.5),FVector(3.8,4.8,H),Charcoal,EMat::Matte,F,false);
                }
                for(int32 J=0;J<9;++J)
                {
                    const FVector P=Tip+F*(5.+J*10.)+U*(25.7*S);
                    Box(P+Up(1.1),FVector(2.7,.63,.14),Posts[K],EMat::Lamp,F);
                }
                for(int32 J=1;J<=5;++J)
                {
                    const FVector P=Tip+F*(J*5.)+U*(17.*S)+Up(.04);
                    Stripe(P-U*4.,P+U*4.,.19,White);
                }
            }
            Solid(Tip+F*93.68+Up(.54),FVector(.64,52.,1.08),White,EMat::Matte,F,false);
            Board(Tip+F*93.68+Up(2.1),-F,16.,2.2,TEXT("KESTREL / 192 M"),Charcoal,Posts[K]);
            const FVector Pad=Tip+F*66.+Up(.045);
            Ring(Pad,14.8,.75,Posts[K]);
            Paint(Pad+Up(.025),F,TEXT("H"),11.,White);
            for(int32 J=0;J<16;++J)
                Box(Pad+Az(J*PI/8.)*16.6,FVector(.32,.32,.13),White,EMat::Lamp);
        }
    }

    // Small scene clusters give the islands individual silhouettes without
    // placing solids close to the rally line or sea approaches.
    FRandomStream Scatter(482109);
    const FVector Hubs[]={FVector(-3900.,2270.,0.),FVector(-380.,3430.,0.),
                          FVector(4400.,-1880.,0.),FVector(-4290.,-2230.,0.)};
    for(int32 K=0;K<4;++K)
    {
        for(int32 I=0;I<188;++I)
        {
            FVector P=Hubs[K]+Az(Scatter.FRandRange(-3.14f,3.14f))*Scatter.FRandRange(92.f,708.f);
            if(K==0 && P.Y>2830. && FMath::Abs(P.X+3820.)<24.) continue;
            if(K==1 && P.Y>3710. && P.X> -220.&&P.X<340.) continue;
            if(K==1 && FVector::DistSquared2D(P,FVector(-180.,3440.,0.))<100.*100.) continue;
            if(K==0 && P.X<-3985. && P.X>-4120. && FMath::Abs(P.Y-2308.)<55.) continue;
            if(K==3&&(P.Y< -2670.||(P.X> -3860.&&P.Y< -2380.))) continue;
            FVector N;
            P.Z=D.Bed(P.X,P.Y,&N);
            if(P.Z<3.2|| N.Z<.65||!Open(P,16.,49)) continue;
            if(K==4&&P.X> -3840.&&FMath::Abs(P.Y+2401.)<35.) continue;
            if(K==3&&P.X>4010.&&P.Y< -2208.) continue;
            if(K==0 || (K==1 && P.Z<74.)) Pine(P,Scatter.FRandRange(9.f,20.f));
            else if(K==3 && P.Z<65.) Palms(P,Scatter.FRandRange(7.f,15.f));
            else if(I%2==0) Boulder(P,Scatter.FRandRange(3.5f,11.f),K==2);
        }
    }
}
}
