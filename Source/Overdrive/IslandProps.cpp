#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Loose(FVector P,EProp Type,FVector Axis,const TCHAR* Word,FColor Hue,double Scale)
{
    const int32 ID=D.Loose.AddDefaulted();
    FLooseProp& Item=D.Loose[ID];
    Item.Axis=Axis;
    switch(Type)
    {
        case EProp::Cone:  Item.Half=.78; Item.Radius=.47; Item.Drag=.007; break;
        case EProp::Drum:  Item.Half=.67; Item.Radius=.53; Item.Drag=.029; break;
        case EProp::Post:  Item.Half=.58; Item.Radius=.16; Item.Drag=.018; break;
        case EProp::Fence: Item.Half=.78; Item.Radius=.15; Item.Drag=.043; Item.HalfSpan=1.91; break;
        case EProp::Sign:  Item.Half=1.48; Item.Radius=.18; Item.Drag=.036; Item.HalfSpan=1.34; break;
        case EProp::Bench: Item.Half=.52; Item.Radius=.35; Item.Drag=.029; Item.HalfSpan=1.20; break;
        case EProp::Waste: Item.Half=.56; Item.Radius=.41; Item.Drag=.017; break;
        case EProp::Hydrant: Item.Half=.47; Item.Radius=.21; Item.Drag=.045; break;
        case EProp::Lamp:  Item.Half=4.4; Item.Radius=.14; Item.Drag=.052; break;
        case EProp::Guide: Item.Half=.73; Item.Radius=.14; Item.Drag=.008; break;
        case EProp::Crate: Item.Half=.71; Item.Radius=.78; Item.Drag=.036; break;
        case EProp::Cafe:  Item.Half=.53; Item.Radius=.57; Item.HalfSpan=1.17; Item.Drag=.018; break;
        case EProp::Menu:  Item.Half=.76; Item.Radius=.38; Item.HalfSpan=.41; Item.Drag=.008; break;
        case EProp::Urn:   Item.Half=.68; Item.Radius=.55; Item.Drag=.023; break;
        case EProp::Barrow:Item.Half=.74; Item.Radius=.66; Item.HalfSpan=1.42; Item.Drag=.034; break;
        case EProp::Paddock:Item.Half=.65; Item.Radius=.13; Item.Drag=.016; Item.HalfSpan=2.14; break;
        case EProp::Hay: Item.Half=.91; Item.Radius=.89; Item.Drag=.025; break;
        case EProp::Orchard:
            Item.Half=Scale*.41; Item.Radius=Scale*.042; Item.Drag=.039; Item.BreakSpeedSq=12.;
            break;
        case EProp::Tree:
            Item.Half=Scale*.36; Item.Radius=Scale*.028; Item.Drag=.085; Item.BreakSpeedSq=38.;
            break;
    }
    Item.P=Item.Home=P+Up(Item.Half);
    const FIntPoint Min=Bucket(P.X-6.,P.Y-6.),Max=Bucket(P.X+6.,P.Y+6.);
    for(int32 Y=Min.Y;Y<=Max.Y;++Y)
        for(int32 X=Min.X;X<=Max.X;++X)
            D.Index.FindOrAdd(FIntPoint(X,Y)).Props.Add(ID);
    if(!Owner) return;
    if(Type==EProp::Lamp) D.StreetLight(P+Axis*2.62+Up(8.55),RGB(0xFFDEAB),448.f,26.f,ID);

    const FIntPoint Cell(FMath::FloorToInt(P.X/135.),FMath::FloorToInt(P.Y/135.));
    int32& BatchID=PropCells.FindOrAdd(Cell,INDEX_NONE);
    if(BatchID==INDEX_NONE) BatchID=D.Batches.AddDefaulted();
    Item.Batch=BatchID;
    // Poses use metres, rest geometry uses local centimetres. Build neighbouring
    // props into one material section and keep their vertex ranges for impacts.
    const int32 Saved=Detail;
    Detail=4;
    PropKey=BatchID;
    FProcMeshSection& MeshData=Section(P,EMat::Matte);
    Item.First=MeshData.ProcVertexBuffer.Num();
    TArray<FLooseProp,TInlineAllocator<5>> Parts;
    const auto Split=[&](FVector Center,double Half,double Radius,double Span=0.)
    {
        FLooseProp& Piece=Parts.AddDefaulted_GetRef();
        Piece.Batch=BatchID;
        Piece.First=MeshData.ProcVertexBuffer.Num();
        Piece.P=Piece.Home=Item.Home+Center;
        Piece.Half=Half;
        Piece.Radius=Radius;
        Piece.HalfSpan=Span;
        Piece.Axis=Axis;
    };
    const FColor Hot=RGB(0xF75122),White=RGB(0xEDE9CE),Iron=RGB(0x33434D),Yellow=RGB(0xFDBF28);
    const FColor Timber=RGB(0xBD7743),Red=RGB(0xE63D23),Turquoise=RGB(0x29B39E);
    const FVector Foot=-Up(Item.Half),Head=Up(Item.Half);
    if(Type==EProp::Cone)
    {
        Box(Foot+Up(.058),FVector(1.1,1.1,.116),Iron,EMat::Matte,Axis,true);
        Pole(Foot+Up(.10),Head,.51,.12,Hot,9);
        Pole(Foot+Up(.82),Foot+Up(1.06),.332,.262,White,9);
        Pole(Foot+Up(.34),Foot+Up(.49),.46,.42,White,9);
    }
    else if(Type==EProp::Drum)
    {
        Pole(Foot,Head,.53,.53,Hot,10);
        Pole(Foot,Foot+Up(.14),.58,.58,Iron,10);
        Pole(Head,Head+Up(.04),.53,.015,Iron,10);
        for(double Z:{.33,.89})
            Pole(Foot+Up(Z),Foot+Up(Z+.19),.545,.545,White,10);
    }
    else if(Type==EProp::Post)
    {
        Pole(Foot,Head,.15,.14,Iron,7);
        Pole(Head-Up(.28),Head-Up(.12),.157,.157,Yellow,7);
        Pole(Head,Head+Up(.08),.14,.01,Iron,7);
    }
    else if(Type==EProp::Paddock)
    {
        Box(-Axis*2.08-Up(.23),FVector(.17,.22,1.97),Hue,EMat::Matte,Axis,true);
        for(double Z:{-.16,.49})
        {
            Split(Up(Z),.097,.085,2.14);
            Box(Up(Z),FVector(4.27,.13,.21),Shade(Hue,1.08),EMat::Matte,Axis,true);
        }
    }
    else if(Type==EProp::Hay)
    {
        Pole(-Axis*.89,Axis*.89,.93,.93,Hue,10);
        for(double S:{-1.,1.})
        {
            Pole(Axis*(.89*S),Axis*(.91*S),.94,.01,Shade(Hue,.72),10);
            Pole(Axis*(.53*S),Axis*(.59*S),.948,.948,White,10);
        }
    }
    else if(Type==EProp::Orchard)
    {
        const FVector Hub=Foot+Up(.63*Scale);
        Pole(Foot-Up(.25),Hub,Scale*.047,Scale*.034,RGB(0x774732),4);
        Split(Hub,Scale*.29,Scale*.43);
        const FColor Leaf=RGB(0x497739),Tip=RGB(0x84963D);
        for(int32 K=0;K<6;++K)
        {
            const auto Edge=[&](double T)
            {
                return (Axis*FMath::Cos(T)+Right(Axis)*FMath::Sin(T))*Scale;
            };
            const FVector U=Edge(K*PI/3.),V=Edge((K+1)*PI/3.);
            const FVector A=Hub+U*.43,B=Hub+V*.43;
            const FVector C=Hub+V*.31+Up(.26*Scale),E=Hub+U*.31+Up(.26*Scale);
            Tri(B,A,Hub-Up(.32*Scale),Shade(Leaf,.71));
            Quad(A,B,C,E,K%2?Leaf:Shade(Leaf,.88));
            Tri(E,C,Hub+Up(.37*Scale),K%2?Tip:Shade(Tip,.86));
            if(K%2==0)
            {
                const FVector Fruit=A+U*.023;
                const FVector W=Right(U)*.047;
                Tri(Fruit-W,Fruit+W,Fruit+Up(Scale*.092),Hue);
                Tri(Fruit+W,Fruit-W,Fruit-Up(Scale*.057),Hue);
            }
        }
    }
    else if(Type==EProp::Fence)
    {
        for(double S:{-1.,1.})
        {
            const FVector Q=Axis*S*1.67;
            Box(Q,FVector(.19,.22,1.56),Iron,EMat::Matte,Axis,true);
            Box(Q+Foot+Up(.075),FVector(.38,.83,.15),Iron,EMat::Matte,Axis,true);
        }
        for(double S:{-1.,1.})
        {
            Split(Up(.08+.31*S),.155,.095,1.96);
            Box(Up(.08+.31*S),FVector(3.92,.18,.31),White,EMat::Matte,Axis,true);
            for(int32 K=-2;K<=2;++K)
                Box(Axis*(K*.78)+Up(.08+.31*S),FVector(.41,.19,.31),Hot,EMat::Matte,Axis,true);
        }
    }
    else if(Type==EProp::Guide)
    {
        Box(FVector::ZeroVector,FVector(.24,.25,1.46),White,EMat::Matte,Axis,true);
        Box(Up(.49),FVector(.28,.29,.35),Hue,EMat::Matte,Axis);
        Box(Up(.23),FVector(.28,.29,.09),Iron,EMat::Matte,Axis);
    }
    else if(Type==EProp::Hydrant)
    {
        Pole(Foot,Foot+Up(.71),.16,.15,Red,7);
        Pole(Foot+Up(.47)-Axis*.25,Foot+Up(.47)+Axis*.25,.11,.11,Red,6);
        Pole(Foot,Foot+Up(.10),.23,.21,Iron,8);
        Split(Up(.34),.12,.21);
        Pole(Foot+Up(.68),Foot+Up(.92),.20,.016,Red,7);
        Pole(Foot+Up(.67),Foot+Up(.74),.22,.22,Yellow,7);
    }
    else if(Type==EProp::Bench)
    {
        const FVector Out=Right(Axis);
        for(double S:{-1.,1.})
        {
            const FVector Base=Axis*S+Foot;
            Box(Base+Up(.2),FVector(.14,.46,.4),Iron,EMat::Matte,Axis,true);
            Box(Base+Out*.29+Up(.56),FVector(.11,.12,.91),Iron,EMat::Matte,Axis,true);
        }
        for(int32 K=0;K<4;++K)
        {
            const FVector C=K==3 ? Out*.34+Up(.31):Out*((K-1)*.19)-Up(.06);
            const double H=K==3?.33:.09,W=K==3?.11:.17;
            Split(C,H*.5,W*.5,1.30);
            Box(C,FVector(2.60,W,H),Shade(Timber,.89+K*.045),EMat::Matte,Axis,true);
        }
    }
    else if(Type==EProp::Barrow)
    {
        const FVector Face=Right(Axis),Deck=Foot+Up(.94);
        Box(Deck-Up(.38),FVector(3.45,1.29,.76),Timber,EMat::Matte,Axis,true);
        Box(Deck-Up(.39),FVector(3.34,1.33,.62),Hue,EMat::Matte,Axis,true);
        Box(Deck,FVector(3.76,1.48,.14),White,EMat::Matte,Axis,true);
        Text(Deck+Face*.70-Up(.34),Face,Word,.35,White,EMat::Matte);
        for(double S:{-1.,1.})
        {
            const FVector Hub=Foot+Axis*(S*1.36)+Up(.31);
            Pole(Hub-Face*.76,Hub+Face*.76,.31,.31,Iron,9);
            Pole(Hub+Face*.76,Hub+Face*.79,.31,.01,Iron,9);
            Pole(Hub+Face*.79,Hub+Face*.82,.14,.13,White,7);
            Box(Deck+Axis*(S*1.61)+Up(.94),FVector(.11,.13,1.89),Iron,EMat::Matte,Axis,true);
        }
        const FColor Fruit[]={RGB(0xEE6725),RGB(0xEFB234),RGB(0x9ABB38)};
        for(int32 J=0;J<3;++J)
        {
            const FVector Center=Deck+Axis*((J-1)*1.02)+Up(.19);
            Split(Center,.18,.42);
            Box(Center,FVector(.97,.91,.21),Timber,EMat::Matte,Axis,true);
            for(int32 I=-1;I<=1;++I)
                for(double S:{-1.,1.})
                {
                    const FVector Q=Center+Axis*(I*.296)+Face*(S*.21)+Up(.069);
                    Pole(Q,Q+Up(.19),.164,.122,Fruit[J],5);
                    Pole(Q+Up(.19),Q+Up(.24),.122,.016,Fruit[J],5);
                }
        }
        const FVector Ridge=Foot+Up(3.09);
        Split(Ridge-Up(.23),.28,1.02,1.87);
        for(int32 J=-5;J<5;++J)
        {
            const FVector A=Ridge+Axis*(J*.397),B=A+Axis*.397;
            const FColor Cloth=J%2?Hue:White;
            for(double S:{-1.,1.})
            {
                const FVector Edge=Face*(S*1.16)-Up(.41);
                Quad(A,B,B+Edge,A+Edge,Cloth);
                Quad(A+Edge,B+Edge,B+Edge-Up(.25),A+Edge-Up(.25),Cloth);
            }
        }
        for(double S:{-1.,1.})
            Box(Ridge+Axis*(S*1.62)-Up(.29),FVector(.1,.12,.63),Iron,EMat::Matte,Axis,true);
    }
    else if(Type==EProp::Cafe)
    {
        // One collision capsule at rest. A strike separates the pedestal,
        // chairs, tablecloth, and canopy into freely tumbling pieces.
        Box(Foot+Up(.063),FVector(.51,.51,.13),Iron,EMat::Matte,Axis,true);
        Pole(Foot+Up(.08),Foot+Up(.92),.091,.083,Iron,5);
        const FVector Out=Right(Axis),Top=Foot+Up(.91);
        Split(Top,.071,.57);
        Box(Top,FVector(1.38,1.16,.15),Timber,EMat::Matte,Axis,true);
        Box(Top+Up(.081),FVector(1.44,1.21,.035),White,EMat::Matte,Axis,true);
        Box(Top+Up(.109),FVector(.47,1.23,.024),Hue,EMat::Matte,Axis,true);
        for(double S:{-1.,1.})
        {
            const FVector Q=Foot+Axis*(S*1.13);
            Split(Q+Up(.48),.48,.32);
            for(double Side:{-1.,1.})
            {
                const FVector Root=Q+Out*(Side*.217);
                Box(Root+Up(.21),FVector(.41,.083,.44),Iron,EMat::Matte,Axis,true);
                Box(Root+Axis*(S*.259)+Up(.64),FVector(.08,.08,.77),Iron,EMat::Matte,Axis,true);
            }
            Box(Q+Up(.46),FVector(.62,.61,.098),Hue,EMat::Matte,Axis,true);
            Box(Q+Axis*(S*.27)+Up(.91),FVector(.117,.62,.28),Timber,EMat::Matte,Axis,true);
        }
        const FVector Cup=Top+Out*.36;
        Split(Cup+Up(.25),.17,.112);
        Pole(Cup+Up(.11),Cup+Up(.34),.082,.079,White,6);
        Pole(Cup+Up(.34),Cup+Up(.37),.094,.088,Hue,6);
        if(Scale>.5)
        {
            Split(Top+Up(1.16),.73,1.01);
            Parasol(Top,1.95,Hue);
        }
    }
    else if(Type==EProp::Menu)
    {
        const FVector Out=Right(Axis);
        for(double S:{-1.,1.})
        {
            const FVector Q=Foot+Axis*(S*.55);
            for(double K:{-1.,1.})
                Pole(Q+Out*(K*.38),Q+Up(1.48),.068,.061,Timber,4);
        }
        Split(Up(.061),.61,.141,.57);
        Box(Up(.061),FVector(1.19,.2,1.28),Timber,EMat::Matte,Axis,true);
        for(double S:{-1.,1.})
        {
            const FVector Face=Out*S;
            Box(Up(.061)+Face*.118,FVector(1.07,.05,1.14),Iron,EMat::Matte,Axis,true);
            Text(Up(.43)+Face*.16,Face,TEXT("MENU"),.192,White,EMat::Matte);
            for(int32 J=0;J<4;++J)
                Box(Up(.21-.16*J)+Face*.163,FVector(.78-.094*(J%3),.04,.043),J%2?White:Hue,EMat::Matte,Axis);
        }
    }
    else if(Type==EProp::Urn)
    {
        const FVector Rim=Foot+Up(.74);
        Pole(Foot,Rim,.32,.51,RGB(0xB96847),9);
        Pole(Rim-Up(.092),Rim+Up(.075),.55,.55,Timber,9);
        Pole(Rim+Up(.071),Rim+Up(.091),.51,0.,RGB(0x604335),9);
        Split(Rim+Up(.47),.44,.42);
        for(int32 I=0;I<11;++I)
        {
            const FVector Radial=Az(I*2.399),W=Right(Radial)*.15;
            const FVector Tip=Rim+Radial*(.29+.16*(I%3))+Up(1.12-.073*I);
            const FVector Fold=FMath::Lerp(Rim,Tip,.59)+Up(.119);
            Quad(Rim,Fold+W,Tip,Fold-W,I%2?RGB(0x57934A):RGB(0x456F33));
            if(I%2==0) Box(Tip-Up(.126),FVector(.18,.21,.14),Hue,EMat::Matte,Radial,true);
        }
    }
    else if(Type==EProp::Tree)
    {
        const FVector Fork=Foot+Up(Scale*.48);
        const FColor Wood=RGB(0x79553A);
        const double Angle=FMath::Atan2(Axis.Y,Axis.X)+2.*PI;
        Pole(Foot-Up(.12),Fork,.031*Scale,.022*Scale,Wood,6);
        for(int32 K=0;K<3;++K)
        {
            const FVector Branch=Az(Angle+K*2.0944);
            Pole(Fork-Up(.06*Scale),Fork+Branch*(Scale*.18)+Up(Scale*.24),.021*Scale,.012*Scale,Wood,5);
        }
        Split(Foot+Up(Scale*.75),Scale*.22,Scale*.28);
        ShadeTree(Foot,Scale,Angle);
    }
    else if(Type==EProp::Lamp)
    {
        const FColor Steel=RGB(0x58626B);
        Pole(Foot,Head,.135,.076,Steel,5);
        Pole(Foot,Foot+Up(.81),.21,.19,Iron,6);
        Pole(Foot+Up(.57),Foot+Up(.73),.22,.22,Yellow,6);
        Split(Head+Axis*1.61-Up(.15),.34,.21,1.69);
        Pole(Head-Up(.88),Head+Axis*2.25,.086,.072,Steel,4);
        Box(Head+Axis*2.62,FVector(1.35,.39,.16),Steel,EMat::Matte,Axis,true);
        Box(Head+Axis*2.62-Up(.09),FVector(1.20,.34,.04),RGB(0xFFF8E2),EMat::Matte,Axis,true);
    }
    else if(Type==EProp::Waste)
    {
        Pole(Foot,Foot+Up(.96),.37,.42,Iron,7);
        Pole(Foot+Up(.81),Foot+Up(.95),.42,.43,Turquoise,7);
        Split(Up(.47),.09,.45);
        Pole(Foot+Up(.92),Foot+Up(1.06),.45,.45,Turquoise,7);
        Pole(Foot+Up(1.06),Foot+Up(1.12),.45,.001,White,7);
        Split(Up(.4),.19,.13);
        Box(Up(.4),FVector(.25,.29,.36),White,EMat::Matte,Axis,true);
    }
    else if(Type==EProp::Crate)
    {
        Box(FVector::ZeroVector,FVector(1.33,1.33,1.24),Shade(Timber,.76),EMat::Matte,Axis,true);
        for(double S:{-1.,1.})
            Box(Up(S*.61),FVector(1.48,1.48,.18),Timber,EMat::Matte,Axis,true);
        for(int32 I=0;I<4;++I)
        {
            const FVector Along=Az(.5*PI*I),Face=Right(Along);
            const FVector C=Face*.696;
            Split(C,.52,.069,.71);
            Parts.Last().Axis=Along;
            for(int32 J=-2;J<=2;++J)
                Box(C+Along*(.28*J),FVector(.26,.063,1.06),Shade(Timber,.94+.055*J),EMat::Matte,Along,true);
            Box(C+Face*.041,FVector(.59,.055,.38),White,EMat::Matte,Along,true);
        }
    }
    else
    {
        for(double S:{-1.,1.})
            Box(Axis*S*.98-Up(.38),FVector(.118,.118,2.2),Iron);
        const FVector Face=Right(Axis);
        Split(Up(.86),.60,.15,1.44);
        Board(Up(.86),Face,2.87,1.19,Word,Iron,Yellow);
        Text(Up(.86)-Face*.18,-Face,Word,.41,Yellow);
    }
    Detail=Saved;
    Item.FirstPiece=D.Loose.Num();
    Item.Pieces=Parts.Num();
    const int32 End=MeshData.ProcVertexBuffer.Num();
    FPropBatch& Batch=D.Batches[BatchID];
    for(int32 J=-1;J<Parts.Num();++J)
    {
        FLooseProp& Part=J<0?Item:Parts[J];
        Part.Last=Parts.IsValidIndex(J+1)?Parts[J+1].First:End;
        const FVector Pivot=(Part.Home-Item.Home)*100.;
        for(int32 K=Part.First;K<Part.Last;++K)
        {
            FProcMeshVertex& V=MeshData.ProcVertexBuffer[K];
            Batch.Rest.Add({FVector3f(V.Position-Pivot),FVector3f(V.Normal)});
            V.Position+=Item.Home*100.;
            Batch.Positions.Add(V.Position);
            Batch.Normals.Add(V.Normal);
        }
    }
    for(const FLooseProp& Part:Parts) D.Loose.Add(Part);
}
}
