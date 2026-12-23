#include "IslandPrivate.h"

namespace OD::Aurora
{
// A changing crossfall is not planar. Two triangles are useful for broad
// phase, but their diagonal makes a false ridge under the tyres. Refine the
// intersection on the ruled surface between the actual two cross sections.
void FBankPatch::Refine(FGround& Hit,FVector Ray) const
{
    if(FMath::Abs(Ray.Z)<.25) return;
    const auto Project=[&](FVector V)
    {
        return FVector2D(V.X*Ray.Z-V.Z*Ray.X,V.Y*Ray.Z-V.Z*Ray.Y);
    };
    const FVector2D Long=Project(Forward),Cross=Project(Side),Warp=Project(Twist);
    const FVector2D Delta=Project(Hit.Point-Base);
    // On a curved banking strip the chord overstates height. Its exact
    // correction is k*V*(V-1), zero on both shared edges. Different values
    // at the two stations keep vertical tyre velocity continuous on entry.
    const FVector2D Lift(-Ray.X,-Ray.Y);
    const double Change=double(EndCurve)-StartCurve;
    double U=.5,V=.5;
    for(int32 I=0;I<3;++I)
    {
        const double Curve=StartCurve+Change*U,Profile=V*(V-1.);
        const FVector2D F=Long+Warp*V+Lift*(Change*Profile);
        const FVector2D R=Cross+Warp*U+Lift*(Curve*(2.*V-1.));
        const FVector2D Residual=Delta-Long*U-Cross*V-Warp*(U*V)-Lift*(Curve*Profile);
        const double Area=F.X*R.Y-R.X*F.Y;
        if(FMath::Abs(Area)<.0001) return;
        U+=(Residual.X*R.Y-Residual.Y*R.X)/Area;
        V+=(F.X*Residual.Y-F.Y*Residual.X)/Area;
    }
    if(U<-.025 || U>1.025 || V<-.025 || V>1.025) return;
    const double Camber=StartCurve+Change*U,Scale=V*(V-1.);
    Hit.Point=Base+Forward*U+Side*V+Twist*(U*V)+Up(Camber*Scale);
    Hit.Tangent=(Forward+Twist*V+Up(Change*Scale)).GetSafeNormal();
    Hit.Normal=(Hit.Tangent^(Side+Twist*U+Up(Camber*(2.*V-1.)))).GetSafeNormal();
}

namespace
{
constexpr double HalfWidth=12.;
constexpr double LinkWidth=10.;
constexpr double LandingWidth=11.5;

// Seventeen rooftop supports. The long west and east spans spring from
// freestanding bowstring arches, so no new foundations block the streets.
bool SkyHost(int32 X,int32 Y)
{
    if(Y==-541) return X==-341 || X==-59 || X==259;
    if(Y==541) return X==-459 || X==-259 || X==-59 || X==59 || X==259 || X==459;
    return (X==-659 && (Y==-459 || Y==-259 || Y==141)) || (X==-541&&Y==-59) ||
           (X==659 && (Y==-341 || Y==141 || Y==341)) || (X==541&&Y==-459);
}

FVector NearestRoof(const TArray<FVector>& Path,FVector P,double& Best)
{
    FVector Hit=FVector::ZeroVector;
    for(const FVector& C:Path)
    {
        const double Sq=FVector::DistSquared2D(C,P);
        if(Sq<Best)
        {
            Best=Sq;
            Hit=C;
        }
    }
    return Hit;
}

double Proximity(const TArray<FVector>& Path,FVector P,int32 First=0,int32 Last=MAX_int32)
{
    double Best=1.e10;
    const int32 N=FMath::Min(Last,Path.Num());
    for(int32 I=First;I<N;++I)
        Best=FMath::Min(Best,FVector::DistSquared2D(Path[I],P));
    return FMath::Sqrt(Best);
}
}

void FCity::PlanHighline()
{
    // Omitting points along a bend makes a much harder version of the lap.
    // This centreline stays continuous even when the jump is ignored.
    HighPath=Ribbon({
        {-341.,-541.,73.},
        {-141.,-541.,77.},
        {60.,-541.,86.},
        {276.,-541.,91.},
        {417.,-533.,91.},
        {543.,-480.,85.},
        {652.,-371.,78.},
        {726.,-224.,78.},
        {737.,-74.,84.},
        {690.,90.,93.},
        {666.,231.,99.},
        {640.,377.,99.},
        {559.,492.,95.},
        {445.,541.,94.},
        {330.,541.,94.},
        {245.,541.,94.},
        {145.,586.,94.},
        {36.,677.,97.},
        {-82.,678.,98.},
        {-182.,599.,95.},
        {-262.,541.,94.},
        {-367.,541.,94.},
        {-479.,528.,92.},
        {-610.,472.,83.},
        {-703.,350.,74.},
        {-712.,226.,72.},
        {-656.,114.,78.},
        {-565.,26.,85.},
        {-566.,-93.,88.},
        {-662.,-208.,82.},
        {-700.,-337.,75.},
        {-642.,-450.,70.},
        {-521.,-526.,69.}
    },true,6.);
    const int32 Count=HighPath.Num()-1;
    for(int32 Pass=0;Pass<2;++Pass)
    {
        const TArray<FVector> Last=HighPath;
        for(int32 I=0;I<Count;++I)
        {
            FVector Sum=FVector::ZeroVector;
            for(int32 J=-7;J<=7;++J) Sum+=Last[(I+Count+J)%Count];
            HighPath[I]=Sum/15.;
        }
        HighPath.Last()=HighPath[0];
    }

    HighAccess=Ribbon({
        {1910.,600.,4.},
        {1838.,627.,4.},
        {1720.,658.,10.},
        {1520.,666.,25.},
        {1320.,668.,44.},
        {1120.,667.,63.},
        {920.,660.,81.},
        {772.,632.,90.},
        {639.,578.,94.},
        {544.,549.,94.},
        {448.,541.,94.},
        {330.,541.,94.}
    },false,6.);
    // Start level at the edge of the road. Keep the last section planar
    // where it interleaves with the southbound roof lane.
    for(FVector& P:HighAccess)
    {
        P.Z=FMath::Lerp(4.056,93.94,Ramp(1859.,670.,P.X));
    }
    for(FVector& P:HighPath)
        if(P.Y>413. && P.X<615. && P.X>-489.)
        {
            const double FlatEnd=Ramp(413.,491.,P.Y)*Ramp(615.,552.,P.X)*Ramp(-489.,-379.,P.X)*
                Ramp(639.,574.,P.Y);
            P.Z=FMath::Lerp(P.Z,94.,FlatEnd);
        }
}

double HighCrossfall(const TArray<FVector>& Path,int32 I)
{
    const int32 N=Path.Num()-1;
    const FVector A=Path[(N+I-12)%N],B=Path[I%N],C=Path[(I+12)%N];
    const double Rate=2.*((B-A).GetSafeNormal2D()^(C-B).GetSafeNormal2D()).Z/FVector::Dist2D(A,C);
    double Slope=-.237*FMath::Clamp(Rate*149.,-1.,1.);
    if(B.Y>416.&&B.X>-553.&&B.X<663.)
        Slope*=1.-Ramp(416.,508.,B.Y)*Ramp(663.,572.,B.X)*Ramp(-553.,-371.,B.X)*Ramp(664.,579.,B.Y);
    return Slope;
}

bool FCity::HighlineLot(FVector Base,FVector& Size,int32 Style)
{
    const int32 X=FMath::RoundToInt(Base.X),Y=FMath::RoundToInt(Base.Y);
    double Span=1.e10;
    FVector Deck=NearestRoof(HighPath,Base,Span);
    const FVector Link=NearestRoof(HighAccess,Base,Span);
    if(Link.Z>0.) Deck=Link;
    if(Y==541 && FMath::Abs(X)<251)
    {
        Span=0.;
        Deck=FVector(Base.X,541.,94.);
    }
    if(Span>63.*63.) return false;
    if(!SkyHost(X,Y))
    {
        // Leave all existing ground-floor shops intact. Cap antennas and
        // mechanical penthouses where an elevated lane passes directly above.
        const bool Halo=FMath::Abs(X)==659&&Y==459;
        const double Limit=Halo?(Deck.Z-Base.Z-35.)/1.18:Deck.Z-Base.Z-29.;
        Size.Z=FMath::Min(Size.Z,FMath::Max(19.,Limit));
        return false;
    }

    const FVector East=FVector::ForwardVector;
    const FColor Ink=RGB(0x253347),White=RGB(0xE9E5D8),Chrome=RGB(0x9EAAB4);
    const FColor Glasses[]={RGB(0x306781),RGB(0x5A587B),RGB(0x266978),RGB(0x375377),RGB(0x59496B)};
    const FColor Glass=Glasses[Style];
    const FColor Hue=X<0?RGB(0xF88A40):RGB(0x38DFC4);
    const FColor Trim=Y< -520?RGB(0xE9D7B6):Chrome;
    const bool Pad=Y==541&&FMath::Abs(X)<=259;
    const double H=Deck.Z-Base.Z-(Pad?2.2:9.2);
    const FVector Top=Base+Up(H);
    const double Across=Size.X,Deep=Size.Y;
    Solid(Base+Up(H*.5),FVector(Across,Deep,H),Glass,EMat::Glass);
    Box(Top-Up(.66),FVector(Across+2.,Deep+2.,1.32),Ink,EMat::Metal,East,true);
    Box(Top-Up(1.66),FVector(Across+1.63,Deep+1.63,.31),Hue,EMat::Lamp);
    const int32 Floors=FMath::FloorToInt((H-7.2)/4.52);
    const double Pitch=(H-7.2)/Floors;
    for(int32 J=0;J<Floors;++J)
    {
        const bool Belt=J%3==0;
        const double W=Belt?1.21:.19;
        Box(Base+Up(7.2+J*Pitch),FVector(Across+W,Deep+W,Belt?.66:.18),
            Belt?Trim:Ink,EMat::Matte,East,true);
    }
    FRandomStream Rooms(X*731+Y);
    for(int32 I=0;I<4;++I)
    {
        const FVector Out=Az(.5*PI*I),Along=Right(Out);
        const double Depth=.5*(I%2?Deep:Across),Width=I%2?Across:Deep;
        const FVector Front=Base+Out*(Depth+.12);
        const bool Street=((FVector(200.*FMath::RoundToInt(Base.X/200.),200.*FMath::RoundToInt(Base.Y/200.),0.)-Base)|Out)>0.;
        const int32 Bays=FMath::Max(5,FMath::RoundToInt(Width/7.06));
        const double Step=Width/Bays;
        Box(Front+Up(6.41)+Out*.82,FVector(Width+2.44,2.76,1.26),Ink,EMat::Metal,Along,true);
        Box(Front+Up(5.84)+Out*2.18,FVector(Width+2.5,.14,.22),Hue,EMat::Lamp,Along,true);
        for(int32 K=0;K<=Bays;++K)
        {
            const FVector A=Front+Along*(K*Step-Width*.5);
            Box(A+Up(H*.5)+Out*.32,FVector(.82,1.17,H),K%3==0?Trim:Ink,EMat::Matte,Along);
            if(K==Bays) continue;
            const FVector L=A+Along*.47,R=A+Along*(Step-.47);
            if(Street) ShopGlass(L+Up(.26),R+Up(.26),5.39,Glass,K+Style);
            if(!Owner) continue;
            Detail=3;
            for(int32 J=0;J<Floors;++J)
            {
                if(Rooms.FRand()>.31f) continue;
                const FVector T=Up(8.3+J*Pitch),U=T+Up(2.38);
                Quad(L+T,R+T,R+U,L+U,Shade(J%3?RGB(0xFFC97D):RGB(0x9BD8E7),
                     Rooms.FRandRange(.37f,.89f)),EMat::Lamp);
            }
            Detail=0;
        }
        if(Street)
        {
            Board(Front+Up(6.56)+Out*2.31,Out,21.,1.83,Y<0?TEXT("PACIFICA"):TEXT("SKY / HUB"),Ink,White);
            D.StreetLight(Front+Up(5.)+Out*3.25,Hue,124.f,16.f);
        }
    }
    if(Pad)
    {
        Box(Top+Up(.94),FVector(Across-2.5,Deep-1.8,1.85),Chrome,EMat::Metal,East,true);
        D.Wall(Top+Up(.94),FVector(Across-2.5,Deep-1.8,1.8));
    }
    else
    {
        // A structural cradle reaches the bank without projecting above it.
        const FVector Crown=Deck-Up(2.43);
        Solid(Top+Up(1.07),FVector(Across*.63,Deep*.64,2.14),Chrome);
        for(double U:{-1.,1.})
            for(double V:{-1.,1.})
            {
                const FVector A=Top+FVector(Across*.27*U,Deep*.27*V,1.23);
                const FVector B=Crown+FVector(U*2.31,V*2.31,0.);
                Pole(A,B,1.46,1.12,Trim,7);
            }
        Box(Crown,FVector(7.2,7.2,2.54),Ink,EMat::Metal,East,true);
    }
    return true;
}

void FCity::Highline()
{
    const FColor Slate=RGB(0x24364B),Silver=RGB(0xB2C4C9),Asphalt=RGB(0x454956);
    const FColor White=RGB(0xE7EADC),Honey=RGB(0xFFB230),Violet=RGB(0x9465FF);
    const FColor Rose=RGB(0xFF466B),Mint=RGB(0x20D5C0),Copper=RGB(0xD4623C);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FVector Start=HighPath[0];
    Map.Roads.Add(HighPath);
    Map.RoadWidths.Add(float(HalfWidth*2.));
    Map.Roads.Add(HighAccess);
    Map.RoadWidths.Add(float(LinkWidth*2.));
    // The main line swings south over the hills. Its high-speed alternative
    // stays on the middle roofs and jumps a full street with no invisible
    // catch surface. A 14.5 percent lip clears the gap from 111 km/h.
    TArray<FVector> Takeoff,Landing;
    for(int32 I=0;I<=76;++I)
    {
        const double X=332.-I*4.;
        const double Run=FMath::Clamp(70.-X,0.,42.);
        const double Rise=Run<28. ? .145*Run*Run/56. : .145*(Run-14.);
        Takeoff.Add(FVector(X,541.,93.926+Rise));
    }
    for(int32 I=0;I<=82;++I)
        Landing.Add(FVector(-16.-I*4.,541.,93.926));

    // Road 65 is a second racing line on the same geometry. Its shifted
    // grid distinguishes it from 63 in Pilot and places the nearest two
    // auto-generated checkpoint centres on solid ground at X=52 and -32.
    // Never add an interpolated floor across the empty 44 m.
    constexpr int32 StartIndex=22,Diverge=375,Rejoin=505;
    TArray<FVector> JumpLine;
    JumpLine.Reserve(HighPath.Num()+40);
    for(int32 I=StartIndex;I<=Diverge;++I)
    {
        FVector P=HighPath[I];
        if(I>Diverge-15)
        {
            const double T=Ramp(410.,330.,P.X);
            P.Y=FMath::Lerp(P.Y,Takeoff[0].Y,T);
            P.Z=FMath::Lerp(P.Z,Takeoff[0].Z,T);
        }
        JumpLine.Add(P);
    }
    for(int32 I=2;I<Takeoff.Num();++I) JumpLine.Add(Takeoff[I]);
    for(int32 I=0;I<Landing.Num()-3;++I)
    {
        FVector P=Landing[I];
        const double T=Ramp(-224.,-332.,P.X);
        P.Y=FMath::Lerp(P.Y,HighPath[Rejoin].Y,T);
        P.Z=FMath::Lerp(P.Z,HighPath[Rejoin].Z,T);
        JumpLine.Add(P);
    }
    for(int32 I=Rejoin;I<HighPath.Num()-1;++I) JumpLine.Add(HighPath[I]);
    for(int32 I=0;I<=StartIndex;++I) JumpLine.Add(HighPath[I]);
    Map.Roads.Add(MoveTemp(JumpLine));
    Map.RoadWidths.Add(float(LandingWidth*2.));

    const auto Deck=[&](const TArray<FVector>& Path,double W,FColor Theme,int32 Mode)
    {
        const int32 Last=Path.Num()-1;
        const bool Main=Mode==0,Link=Mode==1;
        const auto SideAt=[&](int32 I)
        {
            const FVector A=I?Path[I-1]:(Main?Path[Last-1]:Path[0]*2.-Path[1]);
            const FVector B=I<Last?Path[I+1]:(Main?Path[1]:Path[Last]*2.-Path[Last-1]);
            return Right((B-A).GetSafeNormal2D())+Up(Main?HighCrossfall(Path,I):0.);
        };
        FVector U=SideAt(0);
        for(int32 I=1;I<=Last;++I)
        {
            const FVector A=Path[I-1],B=Path[I],V=SideAt(I);
            const FVector L=A-U*W,M=B-V*W,R=A+U*W,T=B+V*W;
            const FVector F=(B-A).GetSafeNormal2D(),Center=(A+B)*.5;
            const bool SouthCurve=Center.Y>466.&&FMath::Abs(Center.X)>362.;
            const FColor Hue=Main?(Center.X< -418.?Rose:SouthCurve?Violet:Mint):Theme;
            const bool Rising=Link && Center.Z<6.2;
            const double Length=FVector::Dist2D(A,B);
            const bool Banked=Main&&(FMath::Abs(U.Z-V.Z)>.0001||FMath::Abs(U.Z)>.001);
            if(Banked) D.BankedFloor(L,M,T,R);
            else D.Floor(L,M,T,R);
            // The additional visual strips keep the paint on the ruled
            // surface without inserting extra collision faces in the hash.
            const int32 Count=Banked?4:1;
            if(Owner)
                for(int32 K=0;K<Count;++K)
                {
                    const double S0=double(K)/Count,S1=double(K+1)/Count;
                    const FVector P=FMath::Lerp(L,R,S0),Q=FMath::Lerp(M,T,S0);
                    Quad(P,Q,FMath::Lerp(M,T,S1),FMath::Lerp(L,R,S1),Asphalt,EMat::Road);
                    auto& Vertices=Section(P,EMat::Road).ProcVertexBuffer;
                    Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(S0*2.2-1.1,1.);
                    Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(S1*2.2-1.1,1.);
                }
            if(!Rising)
            {
                Quad(L-Up(1.27),R-Up(1.27),T-Up(1.27),M-Up(1.27),Slate,EMat::Metal);
                const double Lowest=FMath::Min(FMath::Min(L.Z,R.Z),FMath::Min(M.Z,T.Z));
                D.Wall(FVector(Center.X,Center.Y,Lowest-.93),FVector(Length+.1,W*1.96,.52),F,false);
            }
            for(double Sign:{-1.,1.})
            {
                const FVector VA=U*Sign,VB=V*Sign;
                const FVector P=A+VA*W,Q=B+VB*W,C=(P+Q)*.5;
                // Omit the inside barriers at the merge, diverge and
                // shortcut. The full width stays open between the lanes.
                bool OpenEdge=Link&&C.X>1820.;
                if(!Main && C.Y>415. && C.X<820.)
                    OpenEdge|=Proximity(HighPath,C)<HalfWidth-.31;
                if(Main && C.Y>451.)
                {
                    if(C.X>302.) OpenEdge|=Proximity(HighAccess,C)<LinkWidth-.31;
                    if(C.X>=Landing.Last().X&&C.X<=Takeoff[0].X&&FMath::Abs(C.Y-541.)<LandingWidth-.35)
                        OpenEdge=true;
                }
                if(!Rising && !OpenEdge)
                {
                    Quad(P,Q,Q-Up(1.31),P-Up(1.31),Slate,EMat::Metal);
                    Quad(P+VA*.022-Up(.52),Q+VB*.022-Up(.52),Q+VB*.022-Up(.87),P+VA*.022-Up(.87),Hue,EMat::Lamp);
                }
                if(OpenEdge) continue;
                const double Upstand=Main?1.28:1.06;
                const FColor Panel=I%4<2?Slate:Silver;
                const double Strip=W-.96;
                Quad(A+VA*Strip+Up(.057),B+VB*Strip+Up(.057),Q+Up(.057),P+Up(.057),I%2?Hue:White);
                Quad(A+VA*(Strip-.41)+Up(.058),B+VB*(Strip-.41)+Up(.058),
                     B+VB*(Strip-.16)+Up(.058),A+VA*(Strip-.16)+Up(.058),White);
                // A low parapet, steel rail and wire leave a sightline
                // below the eye height of an open-wheel driver.
                Quad(P,Q,Q+Up(.46),P+Up(.46),Panel);
                Quad(P+Up(.46),Q+Up(.46),Q+VB*.27+Up(.46),P+VA*.27+Up(.46),White);
                Quad(P+Up(.74),Q+Up(.74),Q+Up(.81),P+Up(.81),Silver,EMat::Metal);
                Quad(P+Up(.43),P+F*.19+Up(.43),P+F*.19+Up(Upstand+.09),P+Up(Upstand+.09),Slate,EMat::Metal);
                Quad(P+Up(Upstand),Q+Up(Upstand),Q+Up(Upstand+.21),P+Up(Upstand+.21),Hue,EMat::Lamp);
                Quad(P+Up(Upstand+.21),Q+Up(Upstand+.21),Q+VB*.32+Up(Upstand+.21),P+VA*.32+Up(Upstand+.21),White);
                D.Wall(C+Up(Upstand*.45),FVector(FVector::Dist2D(P,Q)+.11,.41,Upstand+.36),(Q-P).GetSafeNormal2D(),false);
                if((Main||Link) && I%9==0 && ((I%18==0)==(Sign>0.)))
                {
                    const FVector Arm=-Right(F)*Sign;
                    const FVector Foot=C-Arm*.21,Top=Foot+Up(8.73)+Arm*4.13;
                    Pole(Foot,Foot+Up(7.54),.18,.12,Slate,6);
                    Pole(Foot+Up(7.54),Top,.14,.13,Silver,6);
                    Box(Top,FVector(2.73,.88,.26),Slate,EMat::Metal,Arm,true);
                    Box(Top-Up(.14),FVector(2.38,.74,.09),White,EMat::Lamp,Arm,true);
                    Box(Foot+Up(7.56),FVector(.36,.37,.74),Hue,EMat::Lamp,F,true);
                    if(Owner) D.StreetLight(Top-Up(.25),Mix(White,Hue,.26),524.f,31.f);
                }
                if(Main && I%3==0 && FMath::Abs(U.Z)>.128 && U.Z*Sign>0.)
                {
                    const FVector Hub=C+Up(2.84),Tip=Hub+F*1.01;
                    Box(Hub,FVector(3.19,.16,2.76),Slate,EMat::Metal,F,true);
                    Pole(Hub-Up(1.53),C+Up(.48),.12,.12,Slate,5);
                    for(double Z:{-1.,1.})
                        Pole(Hub-F*.94+Up(Z)-VA*.21,Tip-VA*.21,.15,.15,Honey,4,EMat::Lamp);
                }
            }
            if(Link&&Center.X>=704.&&Center.X<=1736.&&I%18==0&&Open(Center,5.,0,62))
            {
                const double FloorZ=D.Bed(Center.X,Center.Y);
                const FVector Base(Center.X,Center.Y,FloorZ);
                const double H=Center.Z-FloorZ-1.31;
                if(H>2.5)
                {
                    Solid(Base+Up(H*.5),FVector(4.85,5.12,H+.36),Silver,EMat::Matte,F,false);
                    Box(Base+Up(H-.7),FVector(5.22,19.56,1.25),Silver,EMat::Matte,F,true);
                    Box(Base+Up(H*.72),FVector(4.98,5.27,1.48),Theme,EMat::Lamp,F);
                    for(double S:{-1.,1.})
                        Pole(Base+Up(H*.59),Center+Right(F)*(S*8.)-Up(2.13),1.4,1.17,Silver,6);
                }
            }
            U=V;
        }
    };
    Deck(HighPath,HalfWidth,Mint,0);
    Deck(HighAccess,LinkWidth,Honey,1);
    Deck(Takeoff,LandingWidth,Copper,2);
    Deck(Landing,LandingWidth,Copper,3);

    for(int32 I=35;I<=66;I+=6)
    {
        const FVector P=Takeoff[I],Q=Takeoff[I+2];
        for(double S:{-1.,1.})
            Stripe(P+South*(S*5.5)+Up(.15),Q+Up(.15),1.38,Honey,EMat::Lamp);
    }
    // Opposing paint arrows divide the lanes before the roads diverge.
    // The inner mint lane follows the regular course. The copper lane
    // continues west towards the crest of the jump approach.
    for(int32 I=382;I<=416;I+=4)
    {
        const FVector A=HighPath[I],B=HighPath[I+1];
        const FVector U=Right((HighPath[I+1]-HighPath[I-1]).GetSafeNormal2D())+Up(HighCrossfall(HighPath,I));
        const FVector V=Right((HighPath[I+2]-HighPath[I]).GetSafeNormal2D())+Up(HighCrossfall(HighPath,I+1));
        const double Shift=-5.4*Ramp(400.,380.,double(I));
        for(double S:{-1.,1.})
        {
            Stripe(A+U*(Shift+S*2.57)+Up(.145),B+V*Shift+Up(.145),.93,Mint,EMat::Lamp);
            if(I<399)
            {
                const double X=293.-(I-382)*5.53;
                Stripe(FVector(X,535.7+S*2.57,94.146),FVector(X-5.62,535.7,94.146),.93,Honey,EMat::Lamp);
            }
        }
    }
    const FVector Split(314.,541.,94.);
    Box(Split+Up(10.42),FVector(1.26,27.9,1.39),Slate,EMat::Metal,East,true);
    for(double S:{-1.,1.})
    {
        const FVector Foot=Split+South*(S*13.66);
        Box(Foot+Up(4.87),FVector(.74,.74,11.41),Slate,EMat::Metal,East,true);
        Pole(Foot+Up(7.16),Foot-South*(S*4.)+Up(10.03),.23,.21,Silver,5,EMat::Metal);
        const FVector Panel=Split+South*(S*6.29)+East*.82+Up(10.42);
        const FColor Tone=S<0.?Honey:Mint;
        Board(Panel,East,12.28,3.34,S<0.?TEXT("JUMP"):TEXT("BEND"),Slate,Tone);
        Box(Panel+East*.23-Up(1.57),FVector(.19,12.31,.32),Tone,EMat::Lamp,East,true);
        Box(Foot+Up(4.38)+East*.39,FVector(.13,.52,8.49),Tone,EMat::Lamp,East,true);
    }
    for(double S:{-1.,1.})
    {
        const FVector Base=Start+South*(S*13.04);
        Solid(Base+Up(5.49),FVector(1.44,1.69,13.32),Slate,EMat::Metal,East,false);
        Box(Base+Up(5.4)-East*.79,FVector(.25,.48,10.7),Mint,EMat::Lamp,East,true);
        for(int32 J=0;J<12;++J)
        {
            const FVector P=Start+South*(S*(J+.5))+Up(.099);
            Stripe(P-East,P,1.,J%2?White:Slate);
            Stripe(P,P+East,1.,J%2?Slate:White);
        }
    }
    Box(Start+Up(11.78),FVector(1.6,27.8,2.53),Slate,EMat::Metal,East,true);
    D.Wall(Start+Up(11.78),FVector(1.6,27.8,2.53),East,false);
    Board(Start+Up(11.78)-East*.95,-East,27.77,3.58,TEXT("AURORA HIGHLINE"),Slate,White);
    Board(Start+Up(11.78)+East*.95,East,27.77,3.58,TEXT("AURORA HIGHLINE"),Slate,Mint);

    // A pair of shallow cable arches carries the lanes across the public
    // parks without dropping a pier into any road or landing pad.
    for(int32 First:{182,615})
    {
        // The eastern crest ends before the low Rotor Rush flight path.
        const int32 Last=First<500?232:656;
        for(double S:{-1.,1.})
        {
            FVector Previous=FVector::ZeroVector;
            for(int32 I=First;I<=Last;++I)
            {
                const FVector P=HighPath[I];
                const FVector Out=Right(HighPath[I+1]-HighPath[I-1]).GetSafeNormal2D()*S;
                const FVector Base=P+Out*13.92;
                const double Fraction=double(I-First)/(Last-First);
                const double H=4.*Fraction*(1.-Fraction)*(First<500?29.:25.);
                const FVector Top=Base+Up(H);
                if(I>First) Pole(Previous,Top,1.06,1.06,First<500?Silver:Copper,7,EMat::Metal);
                if((I-First)%3==0)
                {
                    Pole(Base-Up(1.),Top,.105,.105,Silver,5);
                    Pole(Base-Out*3.-Up(.96),Base-Up(.96),.5,.5,Silver,5);
                    Box(Top+Up(1.),FVector(.53,.53,.42),Rose,EMat::Lamp);
                }
                Previous=Top;
            }
        }
    }

    for(double S:{-1.,1.})
    {
        FVector LastTop=FVector::ZeroVector,LastBottom=FVector::ZeroVector;
        for(int32 I=232;I<=270;I+=2)
        {
            const FVector Out=Right(HighPath[I+1]-HighPath[I-1]).GetSafeNormal2D()*S;
            const FVector P=HighPath[I]+Out*11.6-Up(1.5);
            const FVector Q=P-Up(9.1*FMath::Sin(PI*(I-232)/38.)+.51);
            if(I>232)
            {
                Pole(LastBottom,Q,.57,.57,Silver,6,EMat::Metal);
                Pole(LastTop,P,.42,.42,Slate,5,EMat::Metal);
                Pole(I%4?Q:P,I%4?LastTop:LastBottom,.31,.31,Copper,5,EMat::Metal);
                Pole(P,Q,.21,.21,White,5);
            }
            LastTop=P;
            LastBottom=Q;
        }
    }

    const auto Sign=[&](FVector Foot,FVector Out,const TCHAR* Word,double Width,FColor Hue)
    {
        Pole(Foot-Up(.75),Foot+Up(4.72),.19,.16,Slate,6);
        Board(Foot+Up(4.21),Out,Width,1.69,Word,Slate,Hue);
    };
    Sign(FVector(1842.,635.,4.08),East,TEXT("HIGHLINE"),11.8,Honey);
    for(double S:{-1.,1.})
    {
        const FVector P(84.,541.+S*11.63,93.93),Q(-22.,541.+S*11.63,93.93);
        for(FVector Foot:{P,Q})
        {
            Pole(Foot,Foot+Up(6.27),.19,.14,Slate,6);
            for(int32 I=0;I<5;++I)
                Box(Foot+Up(2.6+I*.74),FVector(.37,.45,.36),Foot.X<0.?Mint:Honey,EMat::Lamp);
            if(Owner) D.StreetLight(Foot+Up(6.52),Foot.X<0.?Mint:Honey,325.f,22.f);
        }
        Sign(P,East,TEXT("110  MIN"),8.9,Honey);
    }
    Sign(FVector(175.,554.,94.),East,TEXT("JUMP"),9.65,Honey);
    Sign(FVector(164.,584.,94.),East,TEXT("BEND"),8.12,Mint);
    Paint(FVector(153.,541.,94.064),-East,TEXT("JUMP"),3.6,Honey);
    Paint(FVector(-120.,541.,94.064),-East,TEXT("LAND"),3.6,Honey);
    for(int32 I:{74,142,297,460,533,634,715})
    {
        const FVector P=HighPath[I],F=(HighPath[I+1]-HighPath[I-1]).GetSafeNormal2D();
        const FVector R=Right(F)+Up(HighCrossfall(HighPath,I));
        const double Side=R.Z>0.?1.:-1.;
        const FVector Foot=P+R*(12.64*Side);
        const TCHAR* Sector=I<160?TEXT("PACIFICA"):I<400?TEXT("NEON"):I<530?TEXT("GARDEN"):TEXT("FOUNDRY");
        Sign(Foot,-F,Sector,10.6,I<530?Mint:Rose);
    }
}
}
