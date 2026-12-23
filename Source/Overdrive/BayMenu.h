#pragma once
namespace OD {struct FSession;}
namespace OD::Dash {
struct FPage;
void RoomPanel(FPage& D,FSession& G,float X,float Y);
float BayMenuHeader(FPage& D,FSession& G,float L,float Top,float Width);
void BayMenuRows(FPage& D,FSession& G,float L,float Y,float Width);
}
