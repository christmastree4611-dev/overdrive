#pragma once
#include "Session.h"
namespace OD {
// Derive the grid only after vehicle choices are resolved. Per-driver row
// lengths can put the third row of a mixed field on top of the second.
struct FGridStart {
    double Width=4.1, Row=9, First=0;
    int32 Columns=2,Seats=0;
    FGridStart(const FSession& Game,const FRacer& Driver) {
        const auto& Line=Game.CourseFor(Driver);
        const bool Deck=!Line.Tiles.IsEmpty();
        if(Deck)Row=7.2;
        for(const auto& Other:Game.Racers) {
            if((Game.Route.Rival||Game.Route.Opposite)&&Driver.Team!=Other.Team)continue;
            ++Seats;
            const FSpec& V=Other.V;
            Row=FMath::Max(Row,FMath::Max(V.Air()?22.:0.,double(V.Length)*1.15));
            Width=FMath::Max(Width,V.Air()?FMath::Max(12.,V.Width*1.3):V.Sea()?FMath::Max(7.,V.Width*1.13):V.Width*1.2);
        }
        if(Line.Tag==TEXT("haul")){Row=FMath::Max(Row,19.5);Width=FMath::Max(Width,4.85);}
        if(!Deck)return;
        if(Line.Tiles[0].Half<Width*.95)Columns=1;
        // Leave the first racing gate ahead of the pole car. Tight curves
        // and full grids use the approach instead of jumping that gate.
        const double Available=FMath::Max(0.,double(Line.Gates[1].Distance)-6.);
        First=FMath::Min(5.+Row*((Seats-1)/Columns),Available);
    }
    double Along(int Slot)const {return First-(Slot/Columns)*Row;}
    double Across(int Slot)const {return Seats<=1||Columns==1?0.:(Slot%Columns-.5)*Width;}
    void Build(FSession& Game) const {
        const auto& Course=Game.Route;
        const double Need=4.-Along(Seats-1);
        if(Need<=0.||Course.Closed) {Game.Track.Build(Game.Scene,Course.Tiles);return;}
        const auto& Start=Course.Tiles[0];
        TArray<FTile> Apron;
        const int N=FMath::CeilToInt(Need/4.);
        Apron.Reserve(Course.Tiles.Num()+N);
        for(int I=N;I>0;--I) {
            FTile& T=Apron.AddDefaulted_GetRef();
            T.P=Start.P-Start.Q.GetForwardVector()*(4.*I);T.Q=Start.Q;
            T.Half=Start.Half;T.Piece=-1;T.Tube=Start.Tube;T.Guide=Start.Guide;
            T.Style=Start.Style;T.Gravity=Start.Gravity;T.Guard=Start.Guard;
        }
        Apron.Append(Course.Tiles);
        Game.Track.Build(Game.Scene,Apron);
    }
    void Place(FState& S,const FCourse& Line,int Slot) const {
        const double D=Along(Slot);
        const auto& Tiles=Line.Tiles;
        if(Tiles.IsEmpty()||(D<=0.&&!Line.Closed))S.Pos+=S.Rot.GetForwardVector()*D;
        else {
            const int Step=D<0?-1:1;
            double Left=FMath::Abs(D);
            for(int I=Step<0?Tiles.Num()-1:0;Tiles.IsValidIndex(I+Step);I+=Step) {
                const auto& A=Tiles[I];const auto& B=Tiles[I+Step];
                const double Len=(B.P-A.P).Size();
                if(Left>Len){Left-=Len;continue;}
                const double U=Left/FMath::Max(Len,.0001);
                S.Pos=FMath::Lerp(A.P,B.P,U);S.Rot=FQuat::Slerp(A.Q,B.Q,U);
                break;
            }
        }
        S.Pos+=S.Rot.GetRightVector()*Across(Slot);
    }
};
}
