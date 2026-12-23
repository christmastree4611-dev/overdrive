#pragma once
namespace OD {
struct FSession;
struct FRacer;
namespace Dash {
struct FPage;
void RoadMeters(FPage& D,const FSession& G,const FRacer& R);
void RaceDisplay(FPage& D,FSession& G,const FRacer& R);
}
}
