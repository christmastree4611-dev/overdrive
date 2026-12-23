#include "VehicleDesign.h"
#include "VehicleCrashBay.h"
#include "VehicleMirrors.h"
#include "VehicleRegistration.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
// Pull the nose and tail around the wheel arches. The same deformation is
// applied to body panels, lamps and badges. Long trim strips get split only
// where their straight chords would cut back through a curved panel.
struct FEndShape
{
    double Start,End,Extent,Belly,Height,Round,Slope,Cut,Sign;
    double Offset(const P& Q) const
    {
        double T=Sat((Q.X*Sign-Start)/(End-Start));
        if (T==0.) return 0.;
        double S=FMath::Square(FMath::Min(1.05,FMath::Abs(Q.Y)/Extent));
        double V=Sat((Q.Z-Belly)/Height);
        return -Sign*Ease(T)*(Round*S*(.36+.64*S)+Slope*V*V+Cut*(1.-Ease(V*2.27)));
    }
    void Apply(FMesh& M) const
    {
        for (auto& Item:M.Sections)
        {
            auto& Section=Item.Value;
            auto& Points=Section.ProcVertexBuffer;
            auto& Indices=Section.ProcIndexBuffer;
            FBox Bounds=Section.SectionLocalBox;
            if ((Sign>0?Bounds.Max.X:-Bounds.Min.X)<Start*100.) continue;
            TArray<uint32> Source=MoveTemp(Indices);
            Indices.Reserve(Source.Num()+Source.Num()/4);
            auto Split=[&](auto&& Self,uint32 A,uint32 B,uint32 C,int Depth)->void
            {
                const uint32 Ring[5]={A,B,C,A,B};
                int Edge=-1;
                double Error=.0035;
                if (Depth<9)
                {
                    for (int I=0;I<3;I++)
                    {
                        const P& Q=Points[Ring[I]].Position;
                        const P& T=Points[Ring[I+1]].Position;
                        if (FMath::Max(Q.X*Sign,T.X*Sign)<Start*100. || (Q-T).SizeSquared()<124.) continue;
                        double Bend=FMath::Abs(Offset((Q+T)*.005)-.5*(Offset(Q*.01)+Offset(T*.01)));
                        if (Bend>Error) { Error=Bend; Edge=I; }
                    }
                }
                if (Edge<0) { Indices.Add(A); Indices.Add(B); Indices.Add(C); return; }
                const auto& U=Points[Ring[Edge]];
                const auto& V=Points[Ring[Edge+1]];
                auto NewPoint=U;
                NewPoint.Position=(U.Position+V.Position)*.5;
                NewPoint.Normal=(U.Normal+V.Normal).GetSafeNormal();
                NewPoint.UV0=(U.UV0+V.UV0)*.5;
                const uint32 J=Points.Add(NewPoint);
                Self(Self,Ring[Edge],J,Ring[Edge+2],Depth+1);
                Self(Self,J,Ring[Edge+1],Ring[Edge+2],Depth+1);
            };
            for (int I=0;I+2<Source.Num();I+=3) Split(Split,Source[I],Source[I+1],Source[I+2],0);
            for (auto& V:Points)
            {
                const P Q=V.Position*.01;
                if (Q.X*Sign<=Start) continue;
                const double E=.0001,S=Offset(Q);
                const double Nx=V.Normal.X/FMath::Max(.31,1.+(Offset(Q+X*E)-S)/E);
                V.Normal=P(Nx,V.Normal.Y-Nx*(Offset(Q+Y*E)-S)/E,V.Normal.Z-Nx*(Offset(Q+Z*E)-S)/E).GetSafeNormal();
                V.Tangent.TangentX=((FMath::Abs(V.Normal.Z)>.98?Y:Z)^V.Normal).GetSafeNormal();
                V.Position.X+=100.*S;
            }
        }
    }
};
namespace Pinstripe {
// All painted bands share the panel's actual triangles. A vertex on a paint
// boundary can have a second colour, but the surface and its normal agree
// exactly on both sides of the line, including after collision deformation.
using FCuts=TArray<double,TInlineAllocator<100>>;
static void FinishCuts(FCuts& List)
{
    List.Sort();
    for (int I=List.Num()-1;I>0;--I)
        if (FMath::Abs(List[I]-List[I-1])<.00001)
            List.RemoveAt(I,1,EAllowShrinking::No);
}
static FCuts Even(int Count)
{
    FCuts List;
    for (int I=0;I<=Count;I++) List.Add(double(I)/Count);
    return List;
}
template<class FPanel,class FPattern>
static void Coat(FMesh& M,const FCuts& Rows,const FCuts& Columns,P Out,
    FFinish Base,FFinish Band,FFinish Detail,FPanel Panel,FPattern Pattern)
{
    struct FPoint
    {
        P At=O,Normal=O;
        int32 Index[3]={-1,-1,-1};
    };
    const FFinish Ink[]={Base,Band,Detail};
    const int H=Rows.Num(),W=Columns.Num();
    TArray<FPoint> Grid;
    Grid.SetNum(H*W);
    for (int I=0;I<H;I++) for (int J=0;J<W;J++)
        Grid[I*W+J].At=Panel(Rows[I],Columns[J]);
    for (int I=0;I<H;I++) for (int J=0;J<W;J++)
    {
        const int K=I*W+J;
        const P Du=Grid[I+1==H?K:K+W].At-Grid[I?K-W:K].At;
        const P Dv=Grid[J+1==W?K:K+1].At-Grid[J?K-1:K].At;
        P Normal=(Du^Dv).GetSafeNormal();
        if (Normal.IsNearlyZero()) Normal=Out;
        if ((Normal|Out)<0.) Normal=-Normal;
        Grid[K].Normal=Normal;
        if (!I||!J) continue;
        const int Color=Pattern((Rows[I]+Rows[I-1])*.5,(Columns[J]+Columns[J-1])*.5);
        auto& Section=M.Sections.FindOrAdd(Ink[Color].Mat);
        auto Point=[&](int N)
        {
            FPoint& Sample=Grid[N];
            int32& Id=Sample.Index[Color];
            if (Id<0) Id=FMesh::Point(Section,Sample.At,Sample.Normal,Ink[Color].Color);
            return Id;
        };
        const int32 A=Point(K-W-1),B=Point(K-1),C=Point(K),D=Point(K-W);
        FMesh::Indices(Section,A,B,C,Normal);
        FMesh::Indices(Section,A,C,D,Normal);
    }
}
}


void FDesign::Automobile()
{
    FMesh& M=Add();
    FMesh& Glasswork=Add(Outside);
    bool Utility=Is(TEXT("pickup"))||Is(TEXT("suv"))||Is(TEXT("monster"))||Is(TEXT("truck"));
    bool Bed=Utility&&!Is(TEXT("suv"));
    bool Truck=Is(TEXT("truck"));
    bool Monster=Is(TEXT("monster"));
    bool Hatch=Is(TEXT("hatch"))||Is(TEXT("rally"))||Is(TEXT("suv"));
    bool Old=Is(TEXT("muscle"))||Is(TEXT("tuner"))||Is(TEXT("drag"));
    bool Police=Is(TEXT("police"));
    bool Spyder=Is(TEXT("roadster"));
    bool Blade=Is(TEXT("blade"))||Is(TEXT("rocket"))||Is(TEXT("maglev"));
    bool Apex=Is(TEXT("coupe"));
    bool Exotic=Apex||Is(TEXT("wings"))||Blade;
    bool Electric=Is(TEXT("electric"))||Is(TEXT("maglev"))||Is(TEXT("wings"));
    bool Rally=Is(TEXT("rally"));
    bool AeroWing=(Kit!=0&&Kit!=4)||Is(TEXT("tuner"))||Rally||Is(TEXT("blade"));
    double Chassis=B*(Monster?.677:1.);
    double Belly=Monster?1.17:Truck?.64:Utility?.36:Hatch?.182:Apex?.181:.138;
    double Belt=FMath::Max(R*2.02,H*(Exotic?.645:Utility?.614:.616));
    double WheelTop=R*2.03+Spec.Travel*.45;
    double TireCut=R+Spec.Travel*.19+.021;
    double Front=(Truck?.97:Utility?.43:Old?.29:Spyder?.282:Blade?.62:Exotic?.47:.45)*A;
    double Rear=(Truck?.27:Bed?-.265:Hatch?-.904:Spyder?-.472:Blade?-.592:Exotic?-.728:-.766)*A;
    double RoofNose=(Truck?.87:Utility?.246:Old?.011:Spyder?.016:Blade?.185:Exotic?.078:.127)*A;
    double RoofRear=(Truck?.31:Bed?-.218:Hatch?-.748:Blade?-.188:Exotic?-.393:-.473)*A;
    double BaseW=Chassis*(Blade?.732:Exotic?.809:Utility?.921:.872);
    double RoofW=Chassis*(Blade?.492:Exotic?.612:Utility?.816:.689);
    auto Flare=[&](double U){return Bell((FMath::Abs(U)-W)/(R*1.75));};
    auto Width=[&](double U)
    {
        const double End=FMath::Abs(U)/A;
        return Chassis*(.941+Flare(U)*.058-(Utility?.036:Old?.044:.062)*Ease((End-.765)/.269));
    };
    auto Center=[&](double U)
    {
        double T=U/A;
        return Belt-(Belt-Belly)*((Utility?.025:Old?.132:Blade?.394:Exotic?.333:.278)*Ease((T-.374)/.677)+(Bed?.014:Exotic?.035:.113)*Ease((-T-.51)/.56));
    };
    auto Shoulder=[&](double U)
    {
        double T=Center(U);
        return T+Flare(U)*FMath::Max(.018,WheelTop-T)+(Exotic?.086:.034)*Flare(U)-.042;
    };
    auto Deck=[&](double U,double S)
    {
        double T=FMath::Abs(S);
        double V=Ease((T-.37)/.53);
        double Ridge=(Exotic?.031:.017)*Bell((T-.731)/.084)*Ease((U/A+.027)*3.);
        double Hood=Old?.052*Ease((U/A-.21)/.176)*(1.-Ease((T-.194)/.126)):0.;
        return P(U,S*Width(U)*.967,Lerp(Center(U),Shoulder(U),V)-.033*Ease((T-.93)/.07)+Ridge+Hood);
    };
    auto Arch=[&](double U)
    {
        double V=FMath::Abs(FMath::Abs(U)-W);
        return V<TireCut?FMath::Max(Belly,R+FMath::Sqrt(TireCut*TireCut-V*V)):Belly;
    };
    auto Side=[&](double U,double V,double Sign)
    {
        P T=Deck(U,1);
        double Low=Arch(U);
        double High=FMath::Max(T.Z-.047,Low+.016);
        double Sculpt=(Exotic?.055:.036)*Bell((V-.343)/.271)*(1.-Flare(U));
        return P(U,Sign*Width(U)*(1.-.071*Ease((.63-V)/.61)+.013*Flare(U)*(1.-V)-Sculpt),Lerp(Low,High,V));
    };
    auto AtX=[&](double U){return Lerp(-A,A,U);};
    auto Up=[](double,double){return Z;};
    M.Block(Black,P(0,0,Belly+.05),P(A*1.932,Chassis*1.179,.113));
    // Keep the deck under the glass separate. It seals the exterior shell
    // in chase view and gives way to the instrument panel in the cockpit.
    const double Spans[]={-A,Rear,Front,A};
    FMesh* Bonnet=&M;
    FMesh* Boot=&M;
    for (int Panel=0;Panel<3;Panel++)
    {
        FMesh& PanelMesh=Panel==1?Glasswork:M;
        const double Begin=Spans[Panel],End=Spans[Panel+1];
        const int Steps=FMath::Max(4,FMath::RoundToInt((End-Begin)*27./A));
        auto Along=[&](double U){return Lerp(Begin,End,U);};
        if (Panel==1)
        {
            const double Edge=FMath::Clamp(BaseW/Chassis-.061,.533,.884);
            auto InteriorDeck=[&](double U,double V){
                const double Depth=Ease(FMath::Min(U,1.-U)*13.)*Ease((1.-FMath::Abs(V))*8.);
                return Deck(Along(U),V*Edge)-Z*(Depth*.301);};
            PanelMesh.Surface(Leather,Steps,24,[&](double U,double V){return InteriorDeck(U,V*2.-1.);},Up);
            for (double Sign:{-1.,1.}) PanelMesh.Surface(Paint,Steps,5,[&](double U,double V){
                return Deck(Along(U),Sign*Lerp(Edge,1.,V));},Up);
            continue;
        }
        // Cut the painted sheet at the actual shut lines. A released latch
        // exposes a recessed bay and the stiffeners on the underside.
        // Body-mounted rally lamps, luggage and aftermarket wings need a
        // fixed deck so their brackets never swing through the accessories.
        const bool Hinged=!Truck&&!Monster&&End-Begin>.34&&
            (Panel==2?Options.Addons!=2:!Bed&&!Hatch&&!AeroWing&&!Options.Wing&&Options.Addons<3);
        const double Limit=Hinged?CrashBay::Limit:1.;
        FMesh& LidMesh=Hinged?Add(Panel==0?BootLid:HoodLid):PanelMesh;
        (Panel==0?Boot:Bonnet)=&LidMesh;
        auto Bodywork=[&](double U,double V){return Deck(Along(U),Limit*(V*2.-1.));};
        if (Hinged) CrashBay::Build(M,LidMesh,Paint,Steps,Panel==2,Electric,
            [&](double U,double V){return Deck(Along(U),V);});
        if (!Livery) LidMesh.Surface(Paint,Steps,18,Bodywork,Up);
        else
        {
            const double L0=Livery==2?.18:.023,L1=Livery==2?.25:.161;
            auto Cuts=Pinstripe::Even(18);
            for (double S:{-.5,.5})
                for (double Line:{L0,L1,L1+.015,L1+.033}) Cuts.Add(.5+S*Line/Limit);
            Pinstripe::FinishCuts(Cuts);
            Pinstripe::Coat(LidMesh,Pinstripe::Even(Steps),Cuts,Z,Paint,Accent,Trim,Bodywork,
                [&](double,double V)
                {
                    const double T=Limit*FMath::Abs(V*2.-1.);
                    return T>=L0&&T<=L1?1:T>=L1+.015&&T<=L1+.033?2:0;
                });
        }
    }
    for (double D:{-1.,1.})
    {
        // Non-uniform surface sampling locks both arches onto the tyre cuts.
        TArray<double,TInlineAllocator<100>> Samples;
        for (int I=0;I<=52;I++) Samples.Add(AtX(double(I)/52.));
        for (double Axle:{-W,W})
        {
            for (int J=0;J<=18;J++)
            {
                double X0=Axle+FMath::Cos(Half*J/18.)*TireCut;
                if (FMath::Abs(X0)<A) Samples.Add(X0);
            }
        }
        const double Skirt=W-TireCut;
        const bool Graphics=(Livery||Police||Rally)&&Skirt>.13;
        if (Graphics)
        {
            Samples.Add(-Skirt);Samples.Add(Skirt);
            for (int J=0;J<3;J++)
            {
                Samples.Add(Skirt*(.05+.189*J));
                Samples.Add(Skirt*(.162+.189*J));
            }
        }
        Pinstripe::FinishCuts(Samples);
        int N=Samples.Num()-1;
        auto Longitudinal=[&](double U){return Samples[FMath::RoundToInt(U*N)];};
        auto Out=[&](double,double){return Y*D;};
        if (!Graphics) M.Surface(Paint,N,8,[&](double U,double V){return Side(Longitudinal(U),V,D);},Out);
        else
        {
            const double Lower=Police?.07:.193,Upper=Police?.93:.395;
            auto Levels=Pinstripe::Even(8);
            for (double T:{Lower,Upper,.211,.569}) Levels.Add(T);
            Pinstripe::FinishCuts(Levels);
            // Skew the interior sample lines for the slashes. Fade to the
            // regular grid at the arches and roof to keep every seam closed.
            auto Door=[&](double U,double V)
            {
                const double X0=U/Skirt;
                const double Weight=Sat((X0+1.)/.786)*Sat((1.-X0)/.369);
                const double Diagonal=Sat((V-.211)/.358)*Sat((1.-V)/.431);
                return Side(U-.178*Skirt*Weight*Diagonal,V,D);
            };
            auto Pattern=[&](double U,double V)
            {
                if (FMath::Abs(U)>Skirt) return 0;
                if (V>=.211&&V<=.569) for (int J=0;J<3;J++)
                {
                    const double T=U/Skirt-.05-.189*J;
                    if (T>=0.&&T<=.112) return 2;
                }
                return V>=Lower&&V<=Upper?1:0;
            };
            Pinstripe::Coat(M,Samples,Levels,Y*D,Paint,Police?White:Rally?Carbon:Accent,
                Police?Carbon:Rally?Red:Trim,Door,Pattern);
        }
        M.Surface(Paint,N,2,[&](double U,double V)
        {
            double X0=Longitudinal(U);
            return FMath::Lerp(Side(X0,1,D),Deck(X0,D),V);
        },[&](double,double){return Z+Y*D;});
        M.Surface(Black,N,1,[&](double U,double V)
        {
            P Q=Side(Longitudinal(U),0,D);
            return P(Q.X,Lerp(Q.Y,Chassis*.56*D,V),Q.Z);
        },[](double,double){return -Z;});
        for (double Axle:{-W,W})
        {
            if (!Monster)
            {
                M.Surface(Shadow,20,1,[&](double U,double V)
                {
                    double Radius=TireCut*V;
                    return P(Axle+Radius*FMath::Cos(Half*U),D*Chassis*.582,R+Radius*FMath::Sin(Half*U));
                },Out);
            }
            M.Surface(Utility?Rubber:Paint,24,2,[&](double U,double V)
            {
                double T=U*Half;
                double X0=Axle+TireCut*FMath::Cos(T);
                P Q=Side(X0,0,D);
                Q.Z=FMath::Max(Belly,R+TireCut*FMath::Sin(T));
                return Q+P(FMath::Cos(T)*V*.038,D*.012,FMath::Sin(T)*V*.038);
            },Out);
        }
        M.Block(Trim,P(0,D*Chassis*.902,Belly+.018),P(Skirt*2.,Chassis*.108,.073));
        M.Block(Kit==2?Ice:Paint,P(0,D*Chassis*.957,Belly+.048),P(Skirt*1.96,.017,.024));
        if (M.Entry)
        {
            const double Station=Skirt*(Exotic?.357:Utility?.087:.141);
            const double Depth=Side(Station,1.,D).Z-Belly;
            const double Radius=FMath::Min3(Depth*.326,Skirt*.281,Utility?.331:.267);
            RaceMark::Roundel(M,Y*D,Carbon,M.Entry,[&](double U,double V,double Layer){
                const double Ax=Station+U*D*Radius;
                return Side(Ax,.516+V*Radius/Depth,D)+Y*(D*(.016+Layer));});
        }
        if (Utility)
        {
            M.Rod(Gun,P(-Skirt,D*Chassis*.998,Belly),P(Skirt,D*Chassis*.998,Belly),.058,10);
            M.Block(Grey,P(0,D*Chassis*.99,Belly+.053),P(Skirt*1.469,.129,.021));
        }
        if (Exotic)
        {
            auto Duct=[&](double U,double V)
            {
                return Side(Lerp(-Skirt+.061,-Skirt+.321+.36*V,U),Lerp(.196,.839,V),D)+Y*D*.012;
            };
            M.Surface(Carbon,6,6,Duct,Out);
            M.Surface(Shadow,4,3,[&](double U,double V){return Duct(.21+.71*U,.125+.75*V)+Y*D*.006;},Out);
            for (int J=0;J<3;++J)
                M.Bar(Gun,Duct(.16,.266+.205*J)+Y*D*.014,Duct(.79,.32+.205*J)+Y*D*.014,.016,.015);
        }
        if (!Truck)
        {
            for (double Seam:{Exotic?-.1*Skirt:-.43*Skirt,.787*Skirt})
            {
                M.Surface(Carbon,1,10,[&](double U,double V){return Side(Seam+.009*U+.092*V,.081+.896*V,D)+Y*D*.011;},Out);
            }
            M.Block(Old?Alloy:Carbon,Side(Exotic?.029*Skirt:-.267*Skirt,.838,D)+Y*D*.019,P(.161,.023,.032));
            if (Hatch || Police || Utility || Is(TEXT("electric")))
            {
                M.Surface(Carbon,1,10,[&](double U,double V){return Side(-Skirt*.942+.011*U+.024*V,.081+.896*V,D)+Y*D*.011;},Out);
                M.Block(Carbon,Side(-.792*Skirt,.819,D)+Y*D*.022,P(.153,.037,.03));
            }
        }
    }
    // Roof, windscreen, sail panels and frames. Glass disappears for the in-cabin camera.
    auto Roof=[&](double U,double V)
    {
        double T=V*2.-1.;
        return P(Lerp(RoofRear,RoofNose,U),T*RoofW*(1.-.058*FMath::Square(2.*U-1.)),H-.058*T*T-.036*FMath::Square(2.*U-1.));
    };
    auto CabinBase=[&](double U,double D)
    {
        double X0=Lerp(Rear,Front,U);
        return P(X0,D*BaseW*(1.-.052*FMath::Square(2.*U-1.)),Deck(X0,.7).Z-.033);
    };
    auto Wrap=[&](double T,double D)
    {
        P Q=CabinBase(T,D);
        Q.Z=Deck(Q.X,.7*D).Z-.038;
        return Q;
    };
    bool HardTop=!Spyder || Kit==2;
    if (HardTop)
    {
        const FFinish TopCoat=Electric?Glass:Exotic?Carbon:Paint;
        if (!Livery) M.Surface(TopCoat,12,12,Roof,Up);
        else
        {
            auto Cuts=Pinstripe::Even(12);
            for (double S:{-.132,-.018,.018,.132}) Cuts.Add(.5+S);
            Pinstripe::FinishCuts(Cuts);
            Pinstripe::Coat(M,Pinstripe::Even(12),Cuts,Z,TopCoat,Accent,Trim,Roof,[](double,double V)
            {
                const double T=FMath::Abs(V-.5);
                return T>=.018&&T<=.132?1:0;
            });
        }
        Add(Interior).Surface(Leather,12,12,[&](double U,double V){return Roof(U,V)-Z*.009;},
            [](double,double){return -Z;});
    }
    for (double End:{0.,1.})
    {
        if (!HardTop && End==0.) continue;
        P Face=X*(2.*End-1.);
        auto Screen=[&](double U,double V)
        {
            double T=2.*V-1.;
            P Foot=Wrap(End,T);
            Foot+=Face*(1.-T*T)*(Truck?.037:.112);
            auto Q=FMath::Lerp(Foot,Roof(End,V),U);
            return Q+Face*(FMath::Sin(Half*U)*.029);
        };
        Glasswork.Surface(Glass,7,14,Screen,[&](double,double){return Z+Face;});
        if (End>0.&&HardTop) WindshieldTrim(Glasswork,Screen);
        else if (End>0.) Windshield.Capture(Screen);
        for (double SideN:{0.,1.})
        {
            M.Bar(Paint,Screen(0,SideN),Screen(1,SideN),.058,.049);
        }
        for (int I=0; I<8; ++I)
        {
            M.Rod(Trim,Screen(1,double(I)/8.),Screen(1,(I+1.)/8.),.023,6);
            M.Rod(Black,Screen(0,double(I)/8.),Screen(0,(I+1.)/8.),.019,6);
        }
        if (Exotic && End==0.)
        {
            for (int J=1; J<=4; J++)
            {
                double V=J/7.;
                M.Bar(Gun,Screen(V,.102)+P(-.012,0,.025),Screen(V,.898)+P(-.012,0,.025),.046,.019);
            }
        }
    }
    // Keep the top of the windscreen a consistent angle above eye level.
    const double Headroom=Utility?.179*H:.18;
    const double Seat=RoofNose-FMath::Clamp((Headroom-.071)*1.647,.163,.47);
    for (double D:{-1.,1.})
    {
        double Sign=(D+1.)*.5;
        auto SidePane=[&](double U,double V){return FMath::Lerp(CabinBase(U,D),Roof(U,Sign),V)+Y*D*(.032*FMath::Sin(V*Half)*FMath::Sin(U*Half));};
        if (HardTop)
        {
            Glasswork.Surface(Glass,14,4,SidePane,[&](double,double){return Y*D;});
            double Pillar=Exotic?.102:Hatch?.46:.402;
            M.Bar(Black,SidePane(Pillar,0),SidePane(Pillar,1),.048,.048);
            M.Surface(Carbon,2,8,[&](double U,double V){return SidePane(Pillar-.012+.024*U,V)+Y*D*.009;},[&](double,double){return Y*D;});
            if (Hatch && Utility)
                M.Surface(Carbon,2,8,[&](double U,double V){return SidePane(.221+.029*U,V)+Y*D*.009;},[&](double,double){return Y*D;});
            M.Surface(Paint,3,6,[&](double U,double V){return SidePane(U*(Exotic?.161:Utility?.099:.116),V)+Y*D*.009;},
                [&](double,double){return Y*D;});
            for (int I=0;I<8;I++) M.Rod(Paint,Roof(I/8.,Sign),Roof((I+1)/8.,Sign),.036,7);
        }
        for (int I=0;I<8;I++) M.Rod(Old?Alloy:Carbon,SidePane(I/8.,0),SidePane((I+1)/8.,0),.021,6);
        const P Size=Utility?P(.137,.247,.161):P(.133,.223,.114);
        const P Mir=WingMirror::Station(CabinBase(.84,D)+P(.087,Chassis*D*.222,.174),
            P(Seat,-BaseW*.4,H-Headroom),Wrap(1.,D),Roof(1.,Sign),Size,.037);
        const double Near=FMath::Clamp((Mir.X-Rear-.056)/(Front-Rear),.833,.976);
        const P Mount=CabinBase(Near,D);
        M.Rod(Old?Alloy:Carbon,Mount,Mir+X*.041,.024);
        M.Sphere(Carbon,Mount,P(.062,.042,.039),8);
        WingMirror::Fit(*this,M,Mir,Size,Kit?Carbon:Paint,Old,!Old&&!Exotic);
    }
    if (Spyder && !HardTop)
    {
        Glasswork.Press(Leather,P(Rear+.159,0,Belt+.008),P(.347,Chassis*1.61,.137),.054);
        for (double D:{-1.,1.})
        {
            const P Hoop(Rear+.22,D*BaseW*.4,Belt+.191);
            M.Ring(Bright,Hoop,X,.163,.027,20,6);
            M.Bar(Carbon,Hoop-Z*.138,Hoop-Z*.29,.297,.091);
            Glasswork.Bar(Rubber,P(Rear+.152,D*BaseW*.936,Belt-.207),
                P(Front-.092,D*BaseW*.937,Belt-.201),.079,.319);
        }
    }
    Cabin(BaseW,Center(Front),H-Headroom,Seat,Front-.082);
    GlazedCabin(BaseW,Belt,RoofRear);
    for (double End:{-1.,1.})
    {
        bool Nose=End>0;
        P N=X*End;
        double U=End*A;
        double HalfWidth=Width(U);
        double Height=Center(U)-Belly;
        auto Face=[&](double Y0,double Z0,double Out=.0){return P(U+End*Out,Y0*HalfWidth,Belly+Height*Z0);};
        M.Surface(Paint,32,9,[&](double T,double V)
        {
            double S=T*2.-1.;
            double D=S>0?1.:-1.;
            P Q=FMath::Lerp(Face(S*.95,0),Deck(U,S),V);
            // Continue the side profile through the corners, including the shoulder bevel.
            P Edge=V==1.?Deck(U,D):Side(U,V*9./8.,D);
            return FMath::Lerp(Q,Edge,Ease((FMath::Abs(S)-.903)/.097));
        },[&](double,double){return N;});
        FFinish Lower=Utility?Rubber:Carbon;
        M.Block(Lower,Face(0,.085,.012),P(.102,HalfWidth*1.931,Height*.194));
        M.Block(Kit?Accent:Trim,Face(0,.008,.033),P(.162,HalfWidth*1.976,.034));
        if (Nose)
        {
            if (Apex)
            {
                // Twin radiators meet at a painted spine. The dark recess is
                // framed by a narrower brushed insert and three stepped vanes.
                for (double D:{-1.,1.})
                {
                    M.Quad(Shadow,Face(.031*D,.144,.029),Face(.486*D,.144,.029),Face(.347*D,.57,.029),Face(.031*D,.494,.029),X);
                    M.Bar(Gun,Face(.486*D,.144,.034),Face(.347*D,.573,.034),.023,.027);
                    M.Bar(Grey,Face(.347*D,.573,.034),Face(.031*D,.494,.034),.018,.013);
                    for (int I=0;I<3;I++)
                    {
                        double V=.225+.101*I;
                        M.Bar(Gun,Face(.055*D,V,.053),Face((.428-.031*I)*D,V+.036,.053),.024,.013);
                    }
                    M.Rod(Bright,Face(0,.733,.042),Face(.057*D,.849,.042),.009,8);
                    M.Rod(Alloy,Face(.021*D,.733,.041),Face(.083*D,.849,.041),.005,6);
                }
                M.Block(Carbon,Face(0,.328,.042),P(.043,.024,Height*.371));
            }
            else if (Electric)
            {
                M.Bar(Ice,Face(-.882,.741,.042),Face(.882,.741,.042),.024,.021);
                M.Block(Gun,Face(0,.287,.026),P(.043,HalfWidth*1.183,Height*.184));
                for (int I=-5;I<=5;I++) M.Block(Shadow,Face(.094*I,.287,.051),P(.012,.052,Height*.158));
            }
            else if (Utility||Old)
            {
                M.Block(Rubber,Face(0,.574,.025),P(.067,HalfWidth*.978,Height*.485));
                for (int I=-4;I<=4;I++)
                {
                    M.Block(Old?Alloy:Gun,Face(I*.097,.585,.067),P(.014,.023,Height*.419));
                }
            }
            else
            {
                M.Quad(Shadow,Face(-.509,.147,.03),Face(.509,.147,.03),Face(.34,.535,.03),Face(-.34,.535,.03),X);
                for (int J=0;J<=2;J++) M.Bar(Gun,Face(-.423+.049*J,.23+.114*J,.037),Face(.423-.049*J,.23+.114*J,.037),.018,.012);
            }
            for (double D:{-1.,1.})
            {
                if (Apex)
                {
                    auto Lens=[&](double T,double V,double Lift)
                    {
                        const double L=Lerp(A-.612,A-.047,T);
                        const double S=Lerp(.883,.522,T)+(.052+.298*T)*V;
                        return Deck(L,D*S)+Z*Lift;
                    };
                    M.Surface(Glass,15,7,[&](double T,double V){return Lens(T,V,.008);},Up);
                    for (int I=0;I<2;I++)
                    {
                        M.Surface(Ice,12,2,[&](double T,double V)
                        {
                            return Lens(.144+.818*T,.138+.446*I+.079*V,.017);
                        },Up);
                    }
                    M.Surface(Ice,2,5,[&](double T,double V){return Lens(.926+.052*T,.114+.559*V,.019);},Up);
                    M.Quad(Glass,Face(.479*D,.606,.024),Face(.868*D,.548,.024),Face(.88*D,.811,.024),Face(.51*D,.846,.024),N);
                    M.Quad(Ice,Face(.466*D,.723,.053),Face(.859*D,.749,.053),Face(.864*D,.809,.053),Face(.487*D,.796,.053),N);
                    M.Rod(Ice,Face(.479*D,.749,.054),Face(.571*D,.644,.054),.012,8);
                    M.Quad(Shadow,Face(.51*D,.148,.032),Face(.89*D,.188,.032),Face(.878*D,.519,.032),Face(.629*D,.485,.032),N);
                    M.Bar(Carbon,Face(.524*D,.141,.039),Face(.625*D,.517,.039),.037,.035);
                    for (int I=0;I<3;I++)
                    {
                        M.Bar(Gun,Face((.597+I*.019)*D,.226+I*.085,.051),Face(.856*D,.253+I*.094,.051),.031,.015);
                    }
                    M.Block(Carbon,Face(.937*D,.161,.029),P(.112,.031,.126),FRotator(-12,0,0));
                    M.Bar(Gun,Face(.562*D,.12,.091),Face(.931*D,.115,.084),.033,.021);
                }
                else if (Electric)
                {
                    M.Bar(Ice,Face(.862*D,.741,.042),Face(.692*D,.43,.042),.031,.029);
                    M.Bar(Carbon,Face(.862*D,.406,.042),Face(.787*D,.568,.042),.096,.073);
                }
                else if (Utility||Old)
                {
                    for (double I:{.603,.785})
                    {
                        double LampRadius=FMath::Min(.084,.083*HalfWidth);
                        P L=Face(I*D,.614,.018);
                        M.Rod(Carbon,L,L+X*.066,LampRadius,16);
                        M.Rod(Ice,L+X*.063,L+X*.078,LampRadius*.791,16);
                        M.Ring(Bright,L+X*.073,X,LampRadius*.935,.006,18,5);
                    }
                }
                else if (Blade || Spyder)
                {
                    if (Spyder)
                    {
                        P Lamp=Face(.711*D,.676,.02);
                        M.Rod(Carbon,Lamp,Lamp+X*.067,.092,18);
                        M.Ring(Ice,Lamp+X*.068,X,.073,.013,18,6);
                        M.Rod(Ice,Lamp+X*.061,Lamp+X*.078,.034,12);
                    }
                    else
                    {
                        M.Quad(Carbon,Face(.478*D,.597,.029),Face(.91*D,.332,.029),Face(.887*D,.882,.029),Face(.396*D,.819,.029),N);
                        for (int I=0;I<3;I++)
                        {
                            double T=.594+.103*I;
                            M.Bar(Ice,Face(T*D,.621-.047*I,.071),Face((T+.081)*D,.798,.072),.029,.036);
                        }
                    }
                    M.Quad(Black,Face(.526*D,.128,.028),Face(.898*D,.129,.028),Face(.887*D,.311,.028),Face(.568*D,.426,.028),N);
                }
                else
                {
                    M.Quad(Black,Face(.408*D,.534,.026),Face(.858*D,.626,.026),Face(.874*D,.826,.026),Face(.491*D,.774,.026),N);
                    M.Quad(Ice,Face(.429*D,.661,.029),Face(.878*D,.757,.029),Face(.858*D,.838,.029),Face(.463*D,.74,.029),N);
                    M.Rod(Ice,Face(.458*D,.696,.029),Face(.572*D,.571,.029),.012,6);
                    M.Quad(Shadow,Face(.528*D,.168,.026),Face(.868*D,.168,.026),Face(.878*D,.483,.026),Face(.581*D,.446,.026),N);
                    for (int I=0;I<3;I++) M.Bar(Gun,Face(.578*D,.236+I*.076,.031),Face(.832*D,.252+I*.085,.031),.012,.011);
                }
                M.Block(Orange,Face(.887*D,.58,.029),P(.039,.039,.042));
                if (Exotic)
                {
                    Bonnet->Surface(Carbon,11,4,[&](double I,double J)
                    {
                        return Deck(Lerp(Front+.189,A-.276,I),D*(.235+.082*I+(.17-.11*I)*J))+Z*.008;
                    },Up);
                    if (Apex)
                    {
                        for (int I=0;I<4;I++)
                        {
                            Bonnet->Surface(Grey,2,3,[&](double T,double V)
                            {
                                double S=.077+I*.121+T*.019;
                                return Deck(Lerp(Front+.186,A-.276,S),D*(.244+.082*S+(.149-.112*S)*V))+Z*.014;
                            },Up);
                        }
                    }
                    else M.Surface(Ice,8,1,[&](double I,double J){return Deck(Lerp(A-.426,A-.042,I),D*(.711+.038*I+.021*J))+Z*.005;},Up);
                }
            }
            if (Is(TEXT("rally")))
            {
                M.Block(Gun,Face(0,.61,.098),P(.164,1.005,.094));
                for (double T:{-.364,-.12,.12,.364})
                {
                    P L=Face(T,.668,.133);
                    M.Rod(Rubber,L,L+X*.102,.109,16);
                    M.Rod(Ice,L+X*.1,L+X*.12,.094,16);
                    M.Ring(Bright,L+X*.11,X,.103,.008,18,6);
                }
            }
        }
        else
        {
            bool Vintage=Old;
            FMesh& Stop=Add(BrakeLamp);
            M.Block(Carbon,Face(0,.682,.013),P(.045,HalfWidth*1.86,Height*.294));
            M.Block(Shadow,Face(0,.644,.038),P(.011,HalfWidth*1.753,Height*.156));
            if (Exotic || Electric)
            {
                M.Bar(Scarlet,Face(-.853,.727,.051),Face(.853,.727,.051),.019,.019);
                Stop.Bar(RedHot,Face(-.848,.731,.063),Face(.848,.731,.063),.022,.029);
                for (int I=-11;I<=11;I++) M.Block(Gun,Face(I*.064,.609,.05),P(.01,.01,Height*.094),FRotator(0,0,25));
            }
            if (Apex)
            {
                // Integrated ducktail follows the boot's crown, so the rear
                // profile has a distinct lip without obscuring the chase view.
                auto Lip=[&](double T,double V)
                {
                    double S=T*1.842-.921;
                    return Deck(-A+.191*(1.-V),S)+Z*(.009+.043*V*V)-X*(V*.045);
                };
                Boot->Surface(Carbon,28,3,Lip,Up);
                Boot->Surface(Gun,28,1,[&](double T,double V){return Lip(T,1)-Z*V*.051;},[](double,double){return -X;});
                for (double D:{-1.,1.})
                {
                    double T=(1.+D)*.5;
                    Boot->Tri(Carbon,Lip(T,0),Lip(T,1),Lip(T,1)-Z*.054,Y*D);
                    M.Quad(Shadow,Face(.465*D,.139,.04),Face(.84*D,.134,.04),Face(.839*D,.351,.04),Face(.391*D,.346,.04),N);
                    M.Quad(Carbon,Face(.294*D,.132,.05),Face(.419*D,.132,.05),Face(.529*D,.49,.05),Face(.421*D,.49,.05),N);
                    M.Bar(Alloy,Face(.445*D,.169,.047),Face(.551*D,.44,.047),.013,.011);
                    M.Bar(Scarlet,Face(.864*D,.747,.067),Face(.911*D,.739,.067),.022,.017);
                }
            }
            FMesh& Exhaust=Add(Flame,Face(0,.213,.042));
            for (double D:{-1.,1.})
            {
                if (Vintage)
                {
                    for (double I:{.508,.766})
                    {
                        P L=Face(D*I,.683,.045);
                        double LampRadius=FMath::Min(.091,Height*.153);
                        M.Rod(Black,L,L-X*.025,LampRadius,18);
                        M.Ring(Scarlet,L-X*.028,X,LampRadius*.782,.017,22,6);
                        Stop.Rod(RedHot,L-X*.032,L-X*.046,LampRadius*.594,16);
                    }
                }
                else if (Utility || Hatch)
                {
                    M.Block(Carbon,Face(D*.829,.585,.034),P(.044,.184,Height*.61));
                    for (int J=0;J<=3;J++)
                    {
                        P L=Face(D*.829,.397+.136*J,.069);
                        M.Block(J==1?Orange:Scarlet,L,P(.027,.136,Height*.088));
                        Stop.Block(RedHot,L-X*.018,P(.014,.142,Height*.094));
                    }
                }
                else if (Blade||Electric)
                {
                    M.Bar(Scarlet,Face(.857*D,.729,.067),Face(.718*D,.568,.067),.032,.027);
                    for (int I=0;I<3;++I)
                    {
                        double T=.432+.102*I;
                        M.Bar(Scarlet,Face(T*D,.61,.072),Face((T+.076)*D,.723,.072),.022,.024);
                    }
                    Stop.Bar(RedHot,Face(.86*D,.729,.084),Face(.722*D,.563,.084),.041,.043);
                }
                else
                {
                    auto Line=[&](FMesh& Target,FFinish F,double SideY,double Z0,double Side2,double Z1,double Thick,double Off)
                    {
                        Target.Quad(F,Face(D*SideY,Z0,Off),Face(D*Side2,Z1,Off),
                            Face(D*Side2,Z1+Thick,Off),Face(D*SideY,Z0+Thick,Off),-X);
                    };
                    Line(M,Scarlet,.427,.721,.876,.741,.046,.063);
                    Line(M,Scarlet,.739,.596,.876,.741,.041,.063);
                    Line(M,Scarlet,.49,.577,.743,.596,.041,.063);
                    Line(Stop,RedHot,.454,.706,.862,.727,.068,.071);
                    Line(Stop,RedHot,.6,.576,.776,.596,.071,.071);
                    for (int I=0;I<3;I++)
                    {
                        double T=.536+I*.07;
                        Line(M,Scarlet,T,.58,T+.072,.72,.019,.066);
                    }
                    M.Block(Orange,Face(.912*D,.72,.051),P(.021,.027,.041));
                }
                if (!Electric && !Options.Exhaust && !Is(TEXT("rocket")) && !Is(TEXT("amphicar")))
                {
                    for (int I=0;I<(Exotic||Kit?2:1);I++)
                    {
                        P E=Face(D*(.731-I*.147),.213,.044);
                        double Size=Exotic?.059:.068;
                        M.Tube(Alloy,E+X*.092,E-X*.074,Size*.75,Size,16,false);
                        M.Ring(Bright,E-X*.073,X,Size,.006,18,5);
                        M.Rod(Shadow,E-X*.051,E-X*.066,Size*.93,16);
                        P Out=Y*E.Y-X*.064;
                        Exhaust.Tube(Plasma,Out,Out-X*.217,Size*.81,Size*.59,10);
                        Exhaust.Tube(Ice,Out-X*.214,Out-X*(I?.336:.449),Size*.59,.004,10);
                    }
                }
                M.Block(Scarlet,Face(D*.843,.339,.041),P(.016,.106,.018));
            }
            // Recessed diffuser, floating fins and a small two-chevron marque.
            for (int J=-2;J<=2;J++)
            {
                M.Block(Gun,Face(J*.182,.108,.077),P(.204,.019,Height*.213),FRotator(-11,0,0));
            }
            if (Is(TEXT("rocket")))
            {
                P E=Face(0,.462,.064);
                M.Tube(Gun,E+X*.062,E-X*.198,.259,.156,20);
                M.Ring(Alloy,E-X*.206,X,.164,.022,20,6);
                M.Rod(Plasma,E-X*.198,E-X*.211,.144,22);
                FMesh& Jet=Add(Flame,E-X*.211);
                Jet.Tube(Plasma,O,-X*.703,.15,.052,12);
                Jet.Tube(Ice,-X*.701,-X*1.25,.051,.005,12);
            }
            else
            {
                Registration::Fit(*this,M,Face(0,Is(TEXT("suv"))?.302:.412,.046));
                for (double D:{-1.,1.})
                {
                    M.Rod(Bright,Face(0,.792,.069),Face(.061*D,.855,.069),.008,6);
                    M.Rod(Bright,Face(.018*D,.792,.069),Face(.081*D,.855,.069),.005,5);
                }
            }
        }
    }
    if (Bed)
    {
        M.Block(Rubber,P(Lerp(-A,Rear,.5),0,Belt+.015),P(A+Rear,Chassis*1.62,.046));
        for (double D:{-1.,1.}) M.Block(Paint,P(Lerp(-A,Rear,.5),D*Chassis*.774,Belt+.069),P(A+Rear,.066,.137));
        for (int J=-4;J<=4;J++) M.Block(Gun,P(Lerp(-A,Rear,.5),J*Chassis*.152,Belt+.052),P(A+Rear,.036,.028));
        if (Monster || Truck)
        {
            for (double D:{-1.,1.})
            {
                M.Rod(Alloy,P(Rear-.13,D*BaseW,Belly+.39),P(Rear-.13,D*BaseW,H+.078),.059,14);
                M.Rod(Black,P(Rear-.13,D*BaseW,H+.078),P(Rear-.13,D*BaseW,H+.08),.048,14);
            }
        }
        if (Monster)
        {
            for (double Axle:{-W,W})
            {
                M.Rod(Gun,P(Axle,-B*.86,R),P(Axle,B*.86,R),.129,12);
                M.Sphere(Grey,P(Axle,0,R),P(.221,.221,.221),12);
                for (double D:{-1.,1.})
                {
                    M.Rod(Red,P(Axle,D*.754,R),P(Axle,D*.567,Belly+.316),.069);
                    M.Rod(Grey,P(Axle,D*.73,R),P(0,D*.49,Belly),.057);
                }
            }
        }
    }
    if (AeroWing && !Bed && Options.Addons!=3&&!Options.Wing)
    {
        double WingX=Hatch?-.911*A:-.931*A;
        double WingZ=Hatch?H+.036:Belt+(Kit==2?.311:Kit==3?.411:.224);
        FFinish Skin=Kit==1?Paint:Carbon;
        for (double D:{-1.,1.})
        {
            M.Bar(Gun,P(WingX+.147,D*BaseW*.584,Hatch?WingZ-.268:Belt-.083),P(WingX,D*BaseW*.584,WingZ),.037,.073);
            M.Block(Paint,P(WingX,D*Chassis*.945,WingZ),P(.339,.027,.131),FRotator(-6,0,0));
        }
        M.Block(Skin,P(WingX,0,WingZ),P(.244,Chassis*1.891,.045),FRotator(-8,0,0));
        M.Block(Trim,P(WingX-.112,0,WingZ+.036),P(.039,Chassis*1.85,.028));
        if (Kit==3) M.Block(Paint,P(WingX+.031,0,WingZ-.119),P(.214,Chassis*1.891,.037),FRotator(-7,0,0));
    }
    if (Police)
    {
        M.Block(Rubber,P(-.246,0,H+.039),P(.269,1.249,.069));
        for (double D:{-1.,1.})
        {
            P T(-.246,D*.354,H+.099);
            M.Block(Glass,T,P(.219,.532,.071));
            Add(D>0?BeaconRed:BeaconBlue).Block(D>0?RedHot:Plasma,T,P(.235,.546,.081));
        }
        M.Rod(Grey,P(-A*.834,-.474,Belt),P(-A*.906,-.474,H+.347),.008);
    }
    if (Is(TEXT("rally")))
        M.Block(Carbon,P(-.159,0,H+.026),P(.412,.419,.079),FRotator(5,0,0));
    for (double D:{-1.,1.})
    {
        const double Bend=Utility?.109:Old?.136:D>0?(Blade?.192:Exotic?.181:.171):.14;
        const double Rake=Utility?.012:D>0?(Exotic?.051:.039):.017;
        const double Chamfer=Utility?.072:D>0?.025:.082;
        FEndShape Shape{A*.697,A-.054,Width(D*A),Belly,Center(D*A)-Belly,Bend,Rake,Chamfer,D};
        for (auto& Part:Parts)
        {
            if (Part->Channel==Body || Part->Channel==Outside || Part->Channel==BrakeLamp || IsLid(Part->Channel)) Shape.Apply(Part->Mesh);
        }
    }
}
}
