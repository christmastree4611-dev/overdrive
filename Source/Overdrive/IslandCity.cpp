#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Palms(FVector P,double H)
{
    const double Angle=Gen.FRandRange(0.f,2.f*PI);
    if(P.Y>245.&&P.Y<621.&&FMath::Abs(P.X)<477.)
    {
        Loose(P,EProp::Tree,Az(Angle),TEXT(""),FColor::White,H);
        return;
    }
    if(!Owner) return;
    const FVector Bend=Az(Angle)*(.086*H);
    const FVector Top=P+Up(H)+Bend;
    FVector Root=P-Up(.08);
    for(int32 K=0;K<6;++K)
    {
        const double T=(K+1)/6.;
        const FVector Tip=P+Up(H*T)+Bend*T*T;
        Pole(Root,Tip,H*(.023-.0014*K),H*(.020-.0014*K),K%2?RGB(0x957259):RGB(0x87603E),6);
        Root=Tip;
    }
    Pole(Top-Up(.079*H),Top+Up(.016*H),.019*H,.038*H,RGB(0x68613A),6);
    for(int32 I=0;I<12;++I)
    {
        const double U=I/11.;
        const FVector Out=Az(Angle+I*2.39996),Cross=Right(Out);
        const FColor Leaf=Mix(RGB(0x96BF44),RGB(0x357D3E),U);
        const double Length=(.29+.13*U+.037*FMath::Sin(Angle+I*3.))*H;
        const auto Spine=[&](double T)
        {
            return Top+Out*(T*Length)+Up(H*T*(.64-.41*T-.42*U))+Cross*(H*T*T*.038);
        };
        const auto Edge=[&](double T)
        {
            return Cross*(H*(.006+.031*FMath::Sin(T*PI)));
        };
        for(int32 J=0;J<4;++J)
        {
            const double A=J*.25,B=A+.25,M=A+.125;
            const FVector L=Spine(A),R=Spine(B),W=Edge(A),V=Edge(B);
            Quad(L-W,R-V,R+V,L+W,Shade(Leaf,1.05-J*.065));
            for(double S:{-1.,1.})
            {
                const FVector Side=Edge(M)*S;
                const FVector Tip=R+Side*1.94-Up(.048*H);
                const FVector First=L+W*S*.42,Last=R+V*S*.88;
                if(S>0.) Tri(First,Last,Tip,Shade(Leaf,.97));
                else Tri(Last,First,Tip,Shade(Leaf,.92));
            }
        }
    }
}

void FCity::Light(FVector P,FVector Arm,double H)
{
    const FColor Steel=RGB(0x58626B);
    Pole(P,P+Up(H),.135,.076,Steel,5);
    Pole(P+Up(H*.9),P+Up(H)+Arm*2.25,.086,.072,Steel,4);
    Box(P+Up(H)+Arm*2.62,FVector(1.35,.39,.16),Steel,EMat::Matte,Arm,true);
    Box(P+Up(H-.09)+Arm*2.62,FVector(1.20,.34,.04),RGB(0xFFE8B2),EMat::Lamp,Arm,true);
    if(Owner) D.StreetLight(P+Up(H-.26)+Arm*2.62,RGB(0xFFE3B8),float(H*H*5.74),float(H*2.93));
}

void FCity::ShopGlass(FVector Left,FVector End,double H,FColor Tint,int32 Design)
{
    if(!Owner) return;
    Quad(Left,End,End+Up(H),Left+Up(H),Tint,EMat::Glass);
    auto& V=Section(Left,EMat::Glass).ProcVertexBuffer;
    const double U=(Design%4)*2.;
    V.Last(3).UV1=FVector2D(U,2.);
    V.Last(2).UV1=FVector2D(U+1.,2.);
    V.Last(1).UV1=FVector2D(U+1.,3.);
    V.Last(0).UV1=FVector2D(U,3.);
}

void FCity::Building(FVector Base,FVector Size,int32 Style)
{
    const FColor Stucco[]={RGB(0xEBDDC3),RGB(0xD5DCE0),RGB(0xC7B6AA),RGB(0xEBB18C),
        RGB(0x9FB9C7),RGB(0xDED2B6),RGB(0xF1E9D3),RGB(0x98C4BC)};
    const FColor Glaze[]={RGB(0x357484),RGB(0x3A526B),RGB(0x478D97),
        RGB(0x70869A),RGB(0x2B566D),RGB(0x736875)};
    const FColor Accent[]={RGB(0xFA5342),RGB(0x22CDBB),RGB(0xFFA935),RGB(0x3379C0),RGB(0xF1E8BA)};
    const FColor WallColor=Stucco[Gen.RandRange(0,7)];
    const FColor Glass=Glaze[Gen.RandRange(0,5)];
    const FColor Sign=Accent[Gen.RandRange(0,4)];
    if(HighlineLot(Base,Size,Style)) return;
    if(Skyline(Base)) return;
    if(Landmark(Base,Size,Style)) return;
    const FColor Charcoal=RGB(0x28343F);
    static const TCHAR* Shops[]={
        TEXT("ARCO"),TEXT("DRIFT"),TEXT("LUMEN"),TEXT("LINER"),TEXT("BRAVA"),TEXT("ORBIT"),
        TEXT("AMARO"),TEXT("HOTEL"),TEXT("AURORA"),TEXT("MOTOR"),TEXT("KOA"),TEXT("BAY"),
        TEXT("RIVET"),TEXT("SILO"),TEXT("GUSTO"),TEXT("MIRO"),TEXT("NARA"),TEXT("LA MAR")
    };
    FRandomStream Facade(FMath::RoundToInt(Base.X*97.+Base.Y*757.));
    const TCHAR* Brand=Shops[Facade.RandRange(0,UE_ARRAY_COUNT(Shops)-1)];
    const double H=Size.Z;
    const FVector Top=Base+Up(H);
    const bool Tower=H>42.;
    Solid(Base+Up(3.),FVector(Size.X+2.,Size.Y+2.,6.),Charcoal);
    Solid(Base+Up(6.+(H-6.)*.5),FVector(Size.X,Size.Y,H-6.),Tower ? Glass:WallColor,
          Tower ? EMat::Glass : EMat::Matte);
    Box(Base+Up(5.6),FVector(Size.X+3.,Size.Y+3.,.55),Sign,EMat::Matte,FVector::ForwardVector,true);
    Solid(Top+Up(.4),FVector(Size.X+1.,Size.Y+1.,.9),WallColor);
    if(H>32.)
    {
        Solid(Top+Up(2.4),FVector(Size.X*.55,Size.Y*.5,4.),Shade(WallColor,.75));
        if(Style==4)
        {
            Solid(Top+Up(7.),FVector(Size.X*.43,Size.Y*.41,9.),Glass,EMat::Glass);
            Box(Top+Up(11.5),FVector(Size.X*.44,Size.Y*.42,.75),Sign,EMat::Lamp);
            Pole(Top+Up(11.9),Top+Up(20.),8.,1.,RGB(0xA4C1C4),8,EMat::Glass);
        }
        if(Style==3)
        {
            const FVector Hub=Top+Up(4.48);
            Ring(Hub,9.4,.28,RGB(0xEBD993));
            for(double R:{-2.6,2.6})
                Stripe(Hub+FVector(R,-4.,0.),Hub+FVector(R,4.,0.),.8,RGB(0xEBD993));
            Stripe(Hub-FVector(2.6,0.,0.),Hub+FVector(2.6,0.,0.),.8,RGB(0xEBD993));
        }
    }
    if(H>100.)
    {
        Pole(Top+Up(3.),Top+Up(19.),.55,.19,Charcoal);
        Box(Top+Up(19.),FVector(.8,.8,.8),RGB(0xFF4822),EMat::Neon);
    }
    Roof(Top+Up(.86),Size,Style);
    LeisureRoof(Top,Size,Style);
    const int32 LotX=FMath::RoundToInt(Base.X),LotY=FMath::RoundToInt(Base.Y);
    const bool Dining=(LotY==-459&&(LotX==-141||LotX==-341))||
                      (LotY==-341&&(LotX==141||LotX==341))||
                      (LotY==-259&&(LotX==-341||LotX==141));
    if(Dining)
    {
        const FVector Out=FVector::RightVector*(LotY==-341?-1.:1.);
        const FColor Canopy=LotY==-259?RGB(0x328E81):LotX==-141?RGB(0xE99A38):RGB(0xE45C42);
        Bistro(Base,Out,Base+Out*(Size.Y*.5+1.1),Canopy);
    }
    for(int32 I=0;I<4;++I)
    {
        const FVector Out=Az(I*PI*.5),Along=Right(Out);
        const double Half=(I%2 ? Size.X:Size.Y)*.5;
        const FVector Front=Base+Out*((I%2 ? Size.Y:Size.X)*.5+.02);
        const auto Face=[&](FVector C,double W,double Ht,FColor Hue,EMat M)
        {
            Quad(C-Along*(W*.5),C+Along*(W*.5),C+Along*(W*.5)+Up(Ht),C-Along*(W*.5)+Up(Ht),Hue,M);
        };
        const int32 Floors=FMath::FloorToInt((H-6.)/4.);
        const int32 Bays=FMath::RoundToInt(Half/3.8);
        const double Bay=2.*Half/Bays;
        const double Pitch=(H-6.)/FMath::Max(1,Floors);
        for(int32 J=0;J<Floors;++J)
        {
            const FVector Floor=Front+Up(6.3+Pitch*J);
            if(Tower)
            {
                const bool Major=(J%4)==0;
                Face(Floor,Half*2.,Major?.72:.24,Major ? WallColor:Charcoal,EMat::Matte);
                if(Style==1 && Major)
                    Box(Floor+Up(.65),FVector(2.*Half+1.5,2.,.5),WallColor,EMat::Matte,Along,true);
            }
            else
                Face(Floor+Up(.5),Half*2.-2.,Pitch*.58,Glass,EMat::Glass);
            const double LitChance=Facade.FRandRange(.08f,.72f);
            for(int32 Pane=0;Pane<Bays;++Pane)
            {
                const FVector Center=Floor+Along*(-Half+(Pane+.5)*Bay)+Out*.027+Up(.77);
                const double Light=Facade.FRand();
                if(Light<LitChance)
                {
                    Detail=3;
                    const FColor Hue=Facade.FRand()<.76f ? RGB(0xEBC48E) : RGB(0xA5CED4);
                    Face(Center,Bay*.70,Pitch*.47,Shade(Hue,Facade.FRandRange(.37f,.88f)),EMat::Lamp);
                }
                if(Light>.84)
                {
                    Detail=1;
                    Face(Center,Bay*.74,Pitch*.47,Shade(Glass,1.32),EMat::Glass);
                }
                Detail=0;
            }
        }
        for(int32 J=0;J<=Bays;++J)
        {
            const FVector Column=Front+Along*(-Half+J*Bay);
            Face(Column+Out*.04+Up(6.),Tower ? (Style==2?1.7:.34):1.24,H-6.,WallColor,EMat::Matte);
            if(Tower&&Style==2) Box(Column+Up(H*.5+3.),FVector(1.4,1.35,H-6.),WallColor,EMat::Matte,Along);
            if(J<Bays)
            {
                Detail=1;
                const FVector Window=Column+Out*1.05+Up(.55);
                ShopGlass(Window+Along*.23,Window+Along*(Bay-.23),3.8,Shade(Glass,.86),Style+I+J/3);
                Face(Column+Along*(Bay*.5)+Out*1.08+Up(4.45),Bay-.5,.48,J%2?Sign:WallColor,EMat::Matte);
                Face(Column+Along*(Bay*.5)+Out*1.10+Up(.35),.17,4.,Shade(WallColor,.75),EMat::Matte);
                if((J+I*2+Style)%4!=0)
                {
                    Detail=3;
                    const FVector Display=Column+Along*(Bay*.5)+Out*1.09;
                    const FColor Tint=Mix(Sign,RGB(0xFFE4C2),.68);
                    Face(Display+Up(3.5)+Out*.01,Bay-.86,.15,Shade(Tint,.79),EMat::Lamp);
                    Detail=1;
                }
                if(Style==1 || Style==3)
                {
                    const FVector E=Column+Out*1.14+Up(4.6),F=E+Along*(Bay-.24);
                    const FVector Offset=Out*2.4-Up(1.);
                    Quad(E,F,F+Offset,E+Offset,J%2 ? Sign:WallColor);
                    Quad(E+Offset,F+Offset,F+Offset-Up(.32),E+Offset-Up(.32),J%2 ? Sign:WallColor);
                }
                Detail=0;
            }
        }
        if(Tower) Face(Front+Along*(-Half+.9)+Out*.12+Up(6.),1.3,H-6.,Sign,EMat::Matte);
        if(I==Style%4 || (Style+2)%4==I)
        {
            Detail=1;
            Board(Front+Out*1.7+Up(6.15),Out,Half*1.23,2.2,Brand,Charcoal,Shade(Sign,.86));
            D.StreetLight(Front+Out*3.4+Up(4.15),Mix(Sign,RGB(0xFFE9DE),.53),68.f,13.f);
            Detail=0;
        }
        if(Tower && Style==3 && I%2==1)
            Board(Front+Out*.37+Up(H-5.),Out,Half*1.57,7.2,Brand,Charcoal,Shade(Sign,.9));
    }
}

void FCity::Downtown()
{
    FRandomStream Layout(601938);
    for(int32 Y=-500;Y<=500;Y+=200)
        for(int32 X=-700;X<=700;X+=200)
        {
            const FVector Block(X,Y,4.02);
            Slab(Block,FVector(176.,176.,.23),RGB(0xB7B8B4));
            const bool Park=(X==300&&Y==300)||(X==-500&&Y==-300)||(X==700&&Y==-100);
            const bool Parking=X==500&&Y==300;
            if(Park)
            {
                Slab(Block+Up(.12),FVector(151.,151.,.12),RGB(0x7AA252),EMat::Matte,ESurface::Grass);
                Ring(Block+Up(.19),28.,8.,RGB(0xE7D6BD));
                for(int32 K=0;K<12;++K)
                    Palms(Block+Az(K*PI/6.)*39.,Layout.FRandRange(9.f,15.f));
                ParkFeatures(Block);
            }
            else
            {
                const double Scale=FMath::Clamp(1.-Block.Size2D()/800.,0.,1.);
                for(double U:{-1.,1.})
                    for(double V:{-1.,1.})
                    {
                        const FVector Lot=Block+FVector(U*41.,V*41.,.11);
                        const double Height=Layout.FRandRange(16.f,44.f)+Scale*Scale*Layout.FRandRange(32.f,182.f);
                        const FVector Size(Layout.FRandRange(46.f,67.f),Layout.FRandRange(47.f,65.f),Height);
                        const int32 Type=Layout.RandRange(0,4);
                        if(!Parking) Building(Lot,Size,Type);
                    }
                if(Parking) Garage(Block+Up(.115));
            }
            Detail=1;
            for(int32 K=0;K<4;++K)
            {
                const FVector Out=Az(.5*PI*K),Along=Right(Out);
                const FVector Border=Block+Out*87.7+Up(.12);
                const int32 Style=(X+700)/200+11*(Y+500)/200+K*23;
                Curb(Block+Out*88.+Up(.115),Out,Style);
                for(double Offset:{-61.,-20.,21.,62.})
                {
                    const bool Rail=FMath::Abs(Border.Y-200.)<15.&&
                        (X==-700||X==-300||X==100||X==500||X==700);
                    const double At=Rail&&Along.X*Offset< -60.?-82.*Along.X:Offset;
                    const FVector P=Border+Along*At-Out*2.35;
                    Stripe(P-Along*1.16,P+Along*1.16,2.32,RGB(0x676A62));
                    Stripe(P-Along*1.03+Up(.01),P+Along*1.03+Up(.01),2.06,RGB(0x735944));
                    Palms(P,Layout.FRandRange(7.5f,13.f));
                }
                // Keep both gallery driveway centrelines clear.
                const bool GalleryBlock=X==-100&&Y==-300;
                Loose(Border-Along*(GalleryBlock&&K==0?53.:40.)-Out*1.,EProp::Lamp,Out);
                const FVector Lantern=Border+Along*(GalleryBlock&&K==3?55.:41.)-Out*1.;
                Light(Lantern,Out,8.8);
                if(Style%3!=0) Banner(Lantern,Out,Style);
                Sidewalk(Border,Out,Style,!Parking||K%2!=0);
                if((X==-100 || X==100) && (Y==-500 || Y==100) && K%2==1)
                    Loose(Border-Out*2.+Along*6.,EProp::Sign,Along,K==1?TEXT("EAST"):TEXT("WEST"));
            }
            Detail=0;
        }
    Detail=1;
    for(int32 Y=-400;Y<=400;Y+=400)
        for(int32 X=-600;X<=600;X+=400)
            for(int32 K=0;K<4;++K)
                Signal(Flat(X,Y),Az(K*.5*PI));
    Detail=0;
}
}
