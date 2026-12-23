#pragma once

#include "VehicleGeometry.h"

namespace OD::Coachwork::CrashBay {
// Deck is a sample of the vehicle's original sheet, expressed from rear
// to front in [0,1] and across the width in [-1,1]. Separate the moving
// lid from its painted shoulders so the shut lines share exact vertices.
constexpr double Limit=.56;
template<class FDeck>
void Build(FMesh& M,FMesh& LidMesh,FFinish Paint,int Steps,bool Front,bool Electric,FDeck Deck)
{
    auto Up=[](double,double){return Z;};
    auto Bodywork=[&](double U,double V){return Deck(U,Limit*(V*2.-1.));};
    for (double Sign:{-1.,1.})
    {
        M.Surface(Paint,Steps,6,[&](double U,double V){
            return Deck(U,Sign*Lerp(Limit,1.,V));},Up);
        M.Surface(Black,Steps,1,[&](double U,double V){
            return Deck(U,Sign*Limit)-Z*Lerp(.003,.176,V);},
            [&](double,double){return -Sign*Y;});
        LidMesh.Surface(Gun,Steps,1,[&](double U,double V){
            return Deck(U,Sign*Limit)-Z*V*.015;},
            [&](double,double){return Sign*Y;});
        const double Edge=Sign>0?1.:0.;
        M.Surface(Shadow,1,10,[&](double U,double V){
            return Bodywork(Edge,V)-Z*Lerp(.003,.176,U);},
            [&](double,double){return -Sign*X;});
        LidMesh.Surface(Carbon,1,10,[&](double U,double V){
            return Bodywork(Edge,V)-Z*.015*U;},[&](double,double){return Sign*X;});
    }
    LidMesh.Surface(Carbon,Steps,12,[&](double U,double V){
        return Bodywork(U,V)-Z*.015;},[](double,double){return -Z;});
    M.Surface(Shadow,Steps,12,[&](double U,double V){
        return Bodywork(U,V)-Z*.176;},Up);
    for (int I=1;I<=7;I++)
    {
        const double U=double(I)/8.;
        M.Bar(Front?Gun:Black,Bodywork(U,.238)-Z*.112,Bodywork(U,.762)-Z*.112,.034,.092);
        if (I%3==1) for (int J=0;J<6;J++)
            LidMesh.Bar(Gun,Bodywork(U,.08+J*.14)-Z*.019,Bodywork(U,.22+J*.14)-Z*.019,.024,.016);
    }
    if (Front) for (double V:{.194,.806}) for (int I=1;I<7;I++)
        M.Rod(Electric?FFinish(213,98,18,EMat::Matte):Alloy,Bodywork(I*.125,V)-Z*.087,Bodywork((I+1)*.125,V)-Z*.087,.029,8);
}
}
