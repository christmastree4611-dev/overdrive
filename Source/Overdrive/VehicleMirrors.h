#pragma once

#include "VehicleDesign.h"

namespace OD::Coachwork::WingMirror {
// Choose a mount on the near side of the front pillar or on the fender.
// Scoring the projected glass corners avoids clipping through the pillar on
// short-wheelbase cars and through the camera edge in wide truck cabs. The
// two supports are symmetric. This runs once, while building the vehicle.
inline P Station(P Center,P Eye,P Foot,P Top,P Size,double Post)
{
    const bool Tall=Size.Z>Size.Y;
    const double Side=Center.Y<0.?-1.:1.;
    const double Reach=Tall?.448:.397;
    if (!Tall)
    {
        Center.X=FMath::Max(Center.X,Foot.X-.196);
        Center.Z=FMath::Max3(Center.Z,Eye.Z-.201,Foot.Z+Size.Z*.712);
    }
    auto Local=[&](P V){
        return P(V.X-Eye.X,-FMath::Abs(V.Y)+FMath::Abs(Eye.Y),V.Z-Eye.Z);};
    auto Project=[](P V)
    {
        const double Forward=FMath::Max(.041,V.X);
        return P(-V.Y/Forward,V.Z/Forward,0.);
    };
    const P Base=Local(Foot),Peak=Local(Top);
    const P A=Project(Base),D=Project(Peak)-A;
    const double Div=FMath::Max(.001,D.SizeSquared());
    const double Near=1./FMath::Max(.041,Base.X),Far=1./FMath::Max(.041,Peak.X);
    const P Face=Local(Center)+P(-.372,.149,Tall?.009:.043)*Size.X;
    const P Across=P(.377,.925,0.)*(Size.Y*.407);
    const P Up=Z*(Size.Z*.391);
    double Best=1.e6;
    P Shift=O;
    for (int I=-6;I<=9;I++)
    for (int J=-1;J<=1;J++)
    for (int K=-3;K<=3;K++)
    {
        const P Move(Reach*I/9.,J*.051,K*(Tall?.059:.029));
        const P At=Face+Move;
        if (At.X<=.194||Center.Z+Move.Z<Foot.Z+Size.Z*.514) continue;
        const P Aim=Project(At);
        if (Aim.X<.436||Aim.X>1.343||Aim.Y<-.329||Aim.Y>.341) continue;
        double Loss=.057*I*I+.57*J*J+.127*K*K+3.*FMath::Abs(1.031-Aim.X);
        if (Loss>=Best) continue;
        for (int U=-1;U<=1;U++) for (int V=-1;V<=1;V++)
        {
            const P Q=Project(At+Across*U+Up*V);
            const double Along=Sat(((Q-A)|D)/Div);
            const double Radius=Post*Lerp(Near,Far,Along)*1.392;
            const double Margin=(Q-A-D*Along).Size()-Radius;
            const double Clip=FMath::Min3(1.246-Q.X,.642+Q.Y,.431-Q.Y);
            const double Cut=FMath::Min(Margin,Clip);
            Loss+=(Cut<0.?2.717:0.)+Sat((.04-Cut)*18.);
            Loss+=Sat((.592-Q.X)*10.)*2.617+Sat((-.244-Q.Y)*8.)*1.81;
        }
        if (Loss<Best) {Best=Loss; Shift=Move;}
    }
    return Center+P(Shift.X,-Side*Shift.Y,Shift.Z);
}

// The pocket, rubber seal and glass share a canted plane. A service vehicle
// has a second, wide-angle lower lens to cover the road beside the truck.
inline void Fit(FDesign& D,FMesh& Shell,P Center,P Size,FFinish Cover,bool Classic=false,bool Marker=false,bool PairOnly=false)
{
    const bool Tall=Size.Z>Size.Y;
    const double Side=Center.Y<0.?-1.:1.;
    const double Yaw=Side*(Tall?.337:Classic?.304:.399);
    const P Right(-FMath::Sin(Yaw),FMath::Cos(Yaw),0.);
    const P Face=((Z^Right)+Z*(Tall?.019:.107)).GetSafeNormal();
    const P Up=Right^Face;
    const P Front=Center+Face*(Size.X*.392);
    const double W=Size.Y*.5,H=Size.Z*.5;
    const double Round=Classic?.883:Tall?.346:.597;
    const double Edge=Tall?.012:.006;
    auto Arc=[&](double T,double Wide,double High,double Radius)
    {
        const double Across=Super(FMath::Cos(T*Tau),Radius);
        const double Rise=Super(FMath::Sin(T*Tau),Radius);
        return Right*(Across*Wide)+Up*(Rise*High);
    };
    auto Contour=[&](double T){return Arc(T,W,H,Round);};
    const double Stations[]={0.,.146,.438,.783,1.};
    const double Profile[]={.931,1.,.967,.758,.337};
    Shell.Surface(Cover,4,20,[&](double U,double V){
        const int At=FMath::RoundToInt(U*4.);
        return Front-Face*(Size.X*Stations[At])+Contour(V)*Profile[At];
    },[&](double U,double V){return Contour(V)-Face*(U*U*Size.X);},true);
    Shell.Cap(Cover,Front-Face*Size.X,Right,Up,W*.337,H*.337,20,-Face,Round);
    const FFinish Band=Classic?Alloy:Charcoal;
    Shell.Surface(Band,1,20,[&](double U,double V){
        return Front+Face*(Edge*(U-.367))+Contour(V)*(.967-.032*U);
    },[&](double,double V){return Contour(V);},true);
    Shell.Cap(Band,Front+Face*(Edge*.618),Right,Up,W*.94,H*.94,20,Face,Round);
    Shell.Cap(Black,Front+Face*(Edge*.823),Right,Up,W*.913,H*.903,20,Face,Round);
    if (Marker)
    {
        const P Mid=Front-Face*(Size.X*.609)+Right*(Side*W*.764)-Up*(H*.137);
        Shell.Rod(Ice,Mid+Right*Side*W*.124,Mid-Face*(Size.X*.283)-Right*Side*W*.246,.0056,7);
    }

    // Rear capture faces -X, so +Y in vehicle space is the left of the source.
    // The outer crop is reversed once at the mesh, exactly like the main lens.
    FMesh& Lenses=D.Add(DoorLens);
    auto Lens=[&](double Offset,double HalfHeight,double CropCenterU,double CropCenterV,double Width,double Height)
    {
        const P At=Front+Face*(Edge*1.049)+Up*(H*Offset);
        const double Wide=W*.873,High=H*HalfHeight;
        auto& S=Lenses.Sections.FindOrAdd(EMat::Glass);
        const auto Tone=FFinish(77,107,124,EMat::Glass).Color;
        auto Vertex=[&](double X0,double Z0)
        {
            const P Q=At+Right*(X0*Wide)+Up*(Z0*High);
            const int Index=FMesh::Point(S,Q,Face,Tone);
            auto& V=S.ProcVertexBuffer[Index];
            V.UV0=FVector2D(.5-Side*CropCenterU-X0*.5*Width,CropCenterV-Z0*.5*Height);
            V.Tangent.TangentX=-Right;
            return Index;
        };
        const int Mid=Vertex(0.,0.);
        for (int I=0;I<=20;I++)
        {
            const double Angle=Tau*I/20.;
            const int Id=Vertex(Super(FMath::Cos(Angle),Round),Super(FMath::Sin(Angle),Round));
            if (I>0) FMesh::Indices(S,Mid,Id-1,Id,Face);
        }
    };
    if (Tall)
    {
        Lens(.243,.614,.223,.5,.241,.976);
        Lens(-.651,.218,.261,.692,.439,.564);
    }
    else if (PairOnly)
    {
        // A car without an overhead mirror needs a little overlap at the
        // centreline to keep a close drafter visible in both side mirrors.
        Lens(0.,.837,.216,.509,.559,FMath::Clamp(1.417*H/W,.529,.944));
    }
    else Lens(0.,.837,.251,.511,.462,FMath::Clamp(1.122*H/W,.438,.868));
}

inline void Race(FDesign& D,FMesh& Shell,P Root,P Center,P Eye,P Size,FFinish Cover,bool Classic=false,double Reach=1.043)
{
    const double Span=FMath::Abs(Center.Y)-FMath::Abs(Eye.Y);
    Center.X=FMath::Max(Center.X,Eye.X+FMath::Max(.453,Reach*Span+.32*Size.Y));
    const double Depth=Center.X-Eye.X;
    Center.Z=FMath::Clamp(Center.Z,Eye.Z-.259*Depth,Eye.Z+.041*Depth);
    const auto Metal=Classic?Alloy:Gun;
    const P Foot=Center-Z*(.23*Size.Z);
    const P Elbow=FMath::Lerp(Root,Foot,.62)+P(.004,0,.021);
    Shell.Rod(Metal,Root,Elbow,.014,8);
    Shell.Rod(Metal,Elbow,Foot,.014,8);
    Shell.Rod(Classic?Bright:Carbon,Root,FMath::Lerp(Root,Elbow,.326),.023,9);
    Fit(D,Shell,Center,Size,Cover,Classic,false,true);
}
}
