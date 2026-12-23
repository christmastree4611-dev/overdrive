#include "DashShared.h"
#include "AbilityGuide.h"

namespace OD {
void FSession::FieldHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    using Plot=FHarvestField;
    FPage D(H,Canvas);
    const auto& S=Me().S;
    const float Mid=.5*D.W;
    const bool Flying=FieldAerial;
    const bool Delivery=Race&&Me().Next>1;
    const int Counted=Island.HarvestCount(),Goal=Race?FieldTarget():Plot::Count;
    const bool Full=Counted>=Goal;
    const bool NeedDock=Race&&!Flying&&Full;
    const FVector Center(Plot::FirstX+80,Plot::FirstY+33,Plot::Level);
    if(!Race&&FVector::Dist2D(S.Pos,Center)>255)return;
    const auto Fresh=Flying?FLinearColor(.33,1,.69):Mint;
    if(Race){
        const float X=45;
        D.Box(X,39,337,89,Panel);D.Box(X,39,6,89,Fresh);
        D.Text(Flying?TEXT("FIELD COVERAGE"):Delivery?TEXT("GRAIN DELIVERY"):TEXT("HARVEST"),X+18,49,19,White);
        D.Text(Num(FMath::Min(Counted,Goal))+TEXT(" / ")+Num(Goal),X+17,73,34,Fresh,0,170);
        D.Text(TEXT("GOLD    ")+Time(WorkGold()),X+319,85,16,Ash,1,135);
        D.Bar(X,128,337,4,Delivery?Unloaded:float(Counted)/Goal,Fresh);
    }
    const float Height=S.Pos.Z-Plot::Level;
    const bool Hit=SimTime-LastCut<.4f;
    if(!Delivery) {
        // Fully replace the street radar without covering its resource bars.
        const float X=24,Y=D.Ht-191;
        D.Box(X,Y,232,164,Ink);
        D.Text(Full&&Race&&!Flying?TEXT("HOPPER FULL"):TEXT("WHOLE FIELD"),X+12,Y+6,17,White);
        D.Text(Num(int(100.f*Counted/Plot::Count))+TEXT("%"),X+220,Y+6,17,Fresh,1);
        constexpr float TileX=5.75f,TileY=7.5f;
        const float L=X+34,T=Y+35;
        D.Box(L-4,T-5,Plot::Cols*TileX+8,Plot::Rows*TileY+10,Dim(Ash,.14f));
        for(int Row=0;Row<Plot::Rows;++Row){
            uint32 Mask=Island.HarvestMask(Row);
            // Batch each run of identical adjacent tiles into one HUD quad.
            for(int J=0;J<Plot::Cols;) {
                bool Done=Mask&(1u<<J);
                int End=J+1;
                while(End<Plot::Cols&&bool(Mask&(1u<<End))==Done)++End;
                D.Box(L+J*TileX,T+Row*TileY,(End-J)*TileX,TileY-1.4f,
                    Done?Dim(Fresh,.62):FLinearColor(.74,.46,.075));
                J=End;
            }
        }
        if(!Flying)D.Box(L-27,T+25,15,15,Full?Mint:Dim(Ash,.41f));
        const FVector P=S.Pos;
        const float U=FMath::Clamp(float(L+(P.X-Plot::FirstX)/Plot::Length*TileX),X+13,X+219);
        const float V=FMath::Clamp(float(T+(P.Y-Plot::FirstY)/Plot::Width*TileY),Y+35,Y+125);
        const FVector F=S.Rot.GetForwardVector().GetSafeNormal2D();
        const FVector2D Direction(F.X,F.Y),Side(-F.Y,F.X),Dot(U,V);
        const auto Tip=Dot+Direction*8;
        for(int Sign:{-1,1}){
            auto Tail=Dot-Direction*5+Side*(6*Sign);
            D.Line(Tip.X,Tip.Y,Tail.X,Tail.Y,Ink,7);
            D.Line(Tip.X,Tip.Y,Tail.X,Tail.Y,White,3);
        }
        D.Text(Flying?FString::Printf(TEXT("FIELD HEIGHT    %+.0f m"),Height):
            FString::Printf(TEXT("HEADER    %d%%"),FMath::RoundToInt(S.Deployed*100)),X+12,Y+139,16,White,0,185);
        if(Hit)D.Text(TEXT("+"),X+211,Y+134,25,Mint,.5);
    }
    if(Count>0||Go>0)return;
    const FString Key=SpecialKey(*this);
    FString Title,Hint;
    bool Warn=false;
    FVector Aim=Center;
    if(Flying){
        Title=TEXT("COVER THE GOLDEN ROWS");
        if(!S.Engaged){Hint=Key+TEXT("   Start spray");Warn=true;}
        else if(Height<4||Height>27){Hint=Height<4?TEXT("Pull up    /    Fly 4 to 27 m above the field"):TEXT("Descend    /    Fly 4 to 27 m above the field");Warn=true;}
        else if(S.Speed<=17){Hint=TEXT("Accelerate to 62 km/h");Warn=true;}
        else if(S.Rot.GetUpVector().Z<.79){Hint=TEXT("Level the wings over the field");Warn=true;}
        else if(Hit)Hint=TEXT("Spraying    /    Hold the pass");
        else if(((Center-S.Pos).GetSafeNormal2D()|S.Rot.GetForwardVector())>0.)Hint=TEXT("Spraying    /    Approach the golden rows");
        else Hint=TEXT("Turn back for the next strip");
        int Best=-1;
        for(int Row=1;Row+1<Plot::Rows;++Row){
            int Left=0;
            for(int J=Row-1;J<=Row+1;++J)Left+=32-int(FPlatformMath::CountBits(Island.HarvestMask(J)));
            if(Left>Best){Best=Left;Aim.Y=Plot::Cell(Row*Plot::Cols).Y;}
        }
        Aim.Z+=15;
    }else if(NeedDock) {
        Aim=Delivery?Route.Gates.Last().P:Route.Gates[1].P;
        double Range=FVector::Dist(S.Pos,Aim);
        Title=FString(Delivery?TEXT("YELLOW GRATE"):TEXT("MINT LOADING BAY"))+FString::Printf(TEXT("    /    %.0f m"),Range);
        if(!Delivery&&(S.Deployed>.16||S.Engaged))Hint=Key+TEXT("   Raise the header");
        else if(Range>(Delivery?7.5:8.))Hint=Delivery?TEXT("Stop on the yellow grate"):TEXT("Stop in the circle to transfer the grain");
        else if(S.Speed>1.35){Warn=true;Hint=TEXT("Come to a stop");}
        else if(!Delivery)Hint=TEXT("Transferring grain");
        else if(!S.Engaged)Hint=Key+TEXT("   Tip the bed");
        else Hint=FString::Printf(TEXT("Unloading    %d%%"),int(Unloaded*100));
    }else{
        Title=Race?TEXT("CUT TWO ROWS OF GRAIN"):TEXT("HARVEST THE FIELD");
        if(!S.Engaged)Hint=Key+TEXT("   Lower the header and start cutting");
        else if(S.Deployed<.85f)Hint=TEXT("Lowering the header");
        else Hint=Hit?TEXT("Cutting    /    Stay between the rows"):TEXT("Drive forward along a golden row");
    }
    D.Box(Mid-235,47,470,75,Panel);
    D.Text(Title,Mid,56,20,Warn?Lemon:Mint,.5,440);
    D.Text(Hint,Mid,88,18,White,.5,446);
    if(NeedDock||Flying){
        auto Local=CamRot.UnrotateVector(Aim-S.Pos);
        if((NeedDock&&Local.Size()>7.)||(Flying&&FMath::Abs(S.Pos.X-Center.X)>115.)) {
            const float A=FMath::Atan2(Local.Y,Local.X);
            FVector2D Arrow(Mid+FMath::Clamp(A*139,-294.f,294.f),148);
            const FVector2D Dir(FMath::Sin(A),-FMath::Cos(A)),Right(-Dir.Y,Dir.X);
            auto Tip=Arrow+Dir*10.;
            for(int K:{-1,1}){
                const auto End=Arrow-Dir*7+Right*(K*11);
                D.Line(Tip.X,Tip.Y,End.X,End.Y,Delivery?Lemon:Mint,5);
            }
        }
    }
}
}
