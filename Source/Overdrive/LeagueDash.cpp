#include "DashShared.h"
namespace OD {
void FClubLeague::Draw(Dash::FPage& D,FSession& G,float X,float Y)const {
    using namespace Dash;
    const auto Order=Standing();
    D.Box(X,Y,478,108+Order.Num()*32,Panel);
    D.Box(X,Y,478,4,Mint);
    D.Text(G.Career.Cups[Table.Series-1].Title.ToUpper(),X+18,Y+14,24,White,0,294);
    D.Text(Final(G)?FString(TEXT("FINAL")):FString::Printf(TEXT("ROUND   %d"),Table.Round),X+457,Y+17,18,Lemon,1);
    D.Text(TEXT("OVERALL"),X+20,Y+55,15,Mint);
    D.Text(TEXT("WINS"),X+278,Y+55,15,Mint,1);
    D.Text(TEXT("ROUND"),X+364,Y+55,15,Mint,1);
    D.Text(TEXT("PTS"),X+454,Y+55,15,Mint,1);
    for(int I=0;I<Order.Num();++I) {
        const int K=Order[I];
        const float At=Y+80+I*32;
        const bool Self=K==Seat(G,0);
        const auto Tint=Self?Lemon:I?Ash:White;
        if(Self)D.Box(X+8,At-3,462,30,Dim(Lemon,.08f));
        D.Text(Num(I+1),X+19,At,18,Tint);
        D.Text(Name(G,K),X+59,At,18,Tint,0,164);
        D.Text(Num(Table.Wins[K]),X+278,At,18,Tint,1);
        D.Text(TEXT("+")+Num(Table.Gain[K]),X+364,At,18,Tint,1);
        D.Text(Num(Table.Points[K]),X+454,At-1,20,Tint,1);
    }
}
}
