#include "Session.h"
#include "Geo.h"

namespace OD {
namespace Fixtures {
int Wrap(int Number,int Count) {return Count>0?(Number%Count+Count)%Count:0;}
void Initial(FTrackProp& P,const FPiece& Section) {
    P.Side=0;P.Color=0;
    switch(P.Kind) {
        case EProp::Beacon:case EProp::Flags:P.Side=-Section.Width*.5f-.7f;break;
        case EProp::Arrow:P.Side=-Section.Width*.5f-1;P.Color=1;break;
        case EProp::Box:case EProp::Divider:P.Side=Section.Width*.2f;P.Color=3;break;
        case EProp::Pendulum:case EProp::Rotor:case EProp::Brake:P.Color=2;break;
        case EProp::Jet:P.Color=6;break;
        case EProp::Refill:P.Color=3;break;
        case EProp::Repair:P.Color=1;break;
        case EProp::Bounce:P.Color=5;break;
        default:break;
    }
}
}
void FSession::OpenObjects() {
    WorkshopPage=2;SelectAnchor=-1;ObjectIndex=0;
    Cursor=Draft.Parts[Edit].Objects.IsEmpty()?0:2;
    WorkshopPreview(false);Refresh();
}
void FSession::ObjectRows() {
    auto& Items=Draft.Parts[Edit].Objects;
    const int ItemTotal=Items.Num();
    ObjectIndex=FMath::Clamp(ObjectIndex,0,FMath::Max(0,ItemTotal-1));
    auto Add=[&](FString K,FString Value={}) {Rows.Add(K);Values.Add(Value);};
    auto Metres=[](float V){return FString::Printf(TEXT("%+.2f m"),V);};
    auto Angle=[](float A){return FString::Printf(TEXT("%.0f deg"),A);};
    Add(TEXT("Add object"),FString::Printf(TEXT("%d / 32"),ItemTotal));
    if(!ItemTotal) {Add(TEXT("Paste object"),ObjectBuffer.IsSet()?FTrackProp::Type(ObjectBuffer->Kind):TEXT("Empty"));Add(TEXT("Back to section"));return;}
    const auto& P=Items[ObjectIndex];
    Add(TEXT("Object"),FString::Printf(TEXT("%d / %d"),ObjectIndex+1,ItemTotal));
    Add(TEXT("Type"),FTrackProp::Type(P.Kind));
    Add(TEXT("Along section"),FString::Printf(TEXT("%.1f%%"),100.f*P.Along));
    Add(TEXT("Right offset"),Metres(P.Side));Add(TEXT("Height"),Metres(P.Up));
    Add(TEXT("Scale"),FString::Printf(TEXT("%.2f x"),P.Scale));
    Add(TEXT("Yaw"),Angle(P.Yaw));Add(TEXT("Pitch"),Angle(P.Pitch));Add(TEXT("Roll"),Angle(P.Roll));
    Add(TEXT("Color"),FTrackProp::Tone(P.Color));
    Add(P.Kind>=EProp::Jet?TEXT("Strength"):TEXT("Motion"),FString::Printf(TEXT("%.2f x"),P.Rate));
    Add(TEXT("Phase"),Angle(P.Phase));
    Add(TEXT("Duplicate"));Add(TEXT("Mirror copy"));Add(TEXT("Delete object"));
    Add(TEXT("Copy object"));Add(TEXT("Paste object"),ObjectBuffer.IsSet()?FTrackProp::Type(ObjectBuffer->Kind):TEXT("Empty"));
    Add(TEXT("Precision"),Snap==2?TEXT("Fine"):TEXT("Grid"));
    Add(TEXT("Back to section"));
}
void FSession::ObjectAction(int C,int D,bool Accept) {
    using namespace Fixtures;
    auto& Section=Draft.Parts[Edit];
    auto& Items=Section.Objects;
    auto Remember=[&](){Undo.Add(Draft);if(Undo.Num()>64)Undo.RemoveAt(0);Redo.Reset();};
    if(Items.IsEmpty()) {
        if(C==1)C=17;else if(C==2)C=19;
        if(C!=0&&C!=17&&C!=19)return;
    }
    if((C==0||(C>=13&&C!=18))&&!Accept)return;
    if(C==19) {WorkshopPage=0;Cursor=31;WorkshopPreview(false);Refresh();return;}
    if(C==1){ObjectIndex=Wrap(ObjectIndex+D,Items.Num());WorkshopPreview(false);Refresh();return;}
    if(C==18){Snap=Snap==2?1:2;Refresh();return;}
    if(C==16){ObjectBuffer=Items[ObjectIndex];Notify(TEXT("Object copied"));Refresh();return;}
    if(C==0||C==13||C==14||C==17) {
        if(Items.Num()>=32||Draft.ObjectCount()>=256){Notify(TEXT("Maximum 32 per section and 256 per track"));return;}
        if(C==17&&!ObjectBuffer.IsSet()){Notify(TEXT("Copy an object first"));return;}
        Remember();
        FTrackProp P;
        if(C==17)P=*ObjectBuffer;
        else if(C!=0)P=Items[ObjectIndex];
        if(C==0&&!Items.IsEmpty())P.Along=FMath::Fmod(Items.Last().Along+.19f,1.f);
        if(C==13)P.Along=FMath::Fmod(P.Along+.1f,1.f);
        if(C==14) {
            P.Side=-P.Side;P.Yaw=-P.Yaw;P.Roll=-P.Roll;
            if(P.Kind==EProp::Jet||P.Kind==EProp::Rotor||P.Kind==EProp::Pendulum)P.Rate=-P.Rate;
        }
        ObjectIndex=Items.Add(P);Cursor=2;
    } else if(C==15) {
        Remember();Items.RemoveAt(ObjectIndex);
        ObjectIndex=FMath::Max(0,ObjectIndex-1);Cursor=Items.IsEmpty()?0:2;
    } else {
        Remember();
        auto& P=Items[ObjectIndex];
        const bool Fine=Snap==2;
        const float Move=D*(Fine?.1f:.5f),Angle=D*(Fine?1.f:15.f);
        switch(C) {
            case 2:{
                const float Old=P.Along;
                const auto Type=EProp(Wrap(int(P.Kind)+D,int(EProp::Count)));
                P=FTrackProp();P.Kind=Type;P.Along=Old;Initial(P,Section);break;
            }
            case 3:P.Along=FMath::Clamp(P.Along+D*(Fine?.005f:.05f),0.f,1.f);break;
            case 4:P.Side=FMath::Clamp(P.Side+Move,-200.f,200.f);break;
            case 5:P.Up=FMath::Clamp(P.Up+Move,-200.f,200.f);break;
            case 6:P.Scale=FMath::Clamp(P.Scale+D*(Fine?.05f:.25f),.2f,5.f);break;
            case 7:P.Yaw=FMath::UnwindDegrees(P.Yaw+Angle);break;
            case 8:P.Pitch=FMath::UnwindDegrees(P.Pitch+Angle);break;
            case 9:P.Roll=FMath::UnwindDegrees(P.Roll+Angle);break;
            case 10:P.Color=Wrap(int(P.Color)+D,FTrackProp::Paints);break;
            case 11:P.Rate=FMath::Clamp(P.Rate+D*(Fine?.05f:.25f),-4.f,4.f);break;
            case 12:P.Phase=FMath::UnwindDegrees(P.Phase+Angle);break;
            default:break;
        }
    }
    WorkshopPreview();Refresh();
}
void FSession::FrameObject(FGeo& Trim) {
    int Seen=0;
    auto& Items=Draft.Parts[Edit].Objects;
    if(Items.IsEmpty())return;
    ObjectIndex=FMath::Clamp(ObjectIndex,0,Items.Num()-1);
    auto& Tiles=Study.Tiles;
    const auto& Item=Items[ObjectIndex];
    // The runtime stores objects in tile order. Locate the edited item by its
    // fraction along this piece, including ties on the same tile.
    int Start=0,End=0;
    while(Start<Tiles.Num()&&Tiles[Start].Piece!=Edit)++Start;
    End=Start;
    while(End<Tiles.Num()&&Tiles[End].Piece==Edit)++End;
    if(Start>=End)return;
    const int N=End-Start;
    const int Offset=FMath::Min(FMath::FloorToInt(Item.Along*N),N-1);
    const int At=Start+Offset;
    for(int I=0;I<ObjectIndex;++I)Seen+=FMath::Min(FMath::FloorToInt(Items[I].Along*N),N-1)==Offset;
    if(!Tiles.IsValidIndex(At+1)||!Tiles[At].Objects.IsValidIndex(Seen))return;
    const auto Pose=FTrack::ObjectPose(Tiles[At].Objects[Seen],Tiles[At],Tiles[At+1]);
    const FVector P=Pose.GetLocation();
    PreviewPivot=P+Pose.GetRotation().GetUpVector()*(1.4*Item.Scale);
    PreviewRadius=FMath::Clamp(double(Tiles[At].Half)*1.75+Item.Scale*4.5,16.,79.);
    const auto Color=FColor(249,252,83);
    for(int Side:{-1,1})for(int EndCap:{-1,1}) {
        const FVector Base(Side*2.15,EndCap*2.15,.23);
        const FVector A=Pose.TransformPosition(Base);
        Trim.Beam(A,Pose.TransformPosition(Base-FVector(Side*.78,0,0)),.061,Color);
        Trim.Beam(A,Pose.TransformPosition(Base-FVector(0,EndCap*.78,0)),.061,Color);
    }
}
}
