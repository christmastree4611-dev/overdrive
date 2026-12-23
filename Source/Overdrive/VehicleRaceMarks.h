#pragma once

#include "VehicleGeometry.h"

// Painted racing numerals. The same strokes can follow a curved body, an
// enamel number plate, a wing end fence, or the top of an engine cover.
namespace OD::Coachwork::RaceMark {
using V2=FVector2D;
template<class FProject>
void Paint(FMesh& M,P Facing,FFinish Ink,int Value,FProject Point)
{
    if (M.Entry>0) Value=M.Entry;
    M.Printed=Value;
    const bool Pair=Value>=10;
    for (int I=0;I<=(Pair?1:0);I++)
    {
        const int N=Pair&&!I?(Value/10)%10:Value%10;
        const double Mid=Pair?(I?.307:-.307):0.;
        auto Map=[&](V2 T){return Point(Mid+(T.X+.101*T.Y)*(Pair?1.:1.32),T.Y,.0037);};
        auto Draw=[&](std::initializer_list<V2> Path,bool Closed=false){
            const V2* Nodes=Path.begin();
            const int Count=int(Path.size());
            auto Normal=[&](int K){
                if (K<0) K=Closed?Count-1:0;
                if (K==Count-1&&!Closed) K=Count-2;
                V2 T=Nodes[(K+1)%Count]-Nodes[K];
                return V2(-T.Y,T.X).GetSafeNormal();};
            auto Join=[&](int K){
                const V2 A0=Normal(K-1),B0=Normal(K);
                return (A0+B0)*(.083/FMath::Max(.84,1.+(A0|B0)));};
            P Left=Map(Nodes[0]+Join(0)),Right=Map(Nodes[0]-Join(0));
            for (int J=1;J<Count+int(Closed);J++)
            {
                const int K=J%Count;
                const P L=Map(Nodes[K]+Join(K)),R=Map(Nodes[K]-Join(K));
                M.Quad(Ink,Left,Right,R,L,Facing);
                Left=L; Right=R;
            }
        };
        switch (N)
        {
            case 0: Draw({{-.184,-.337},{-.184,.337},{-.147,.418},{-.08,.459},{.08,.459},
                {.147,.418},{.184,.337},{.184,-.337},{.147,-.418},{.08,-.459},{-.08,-.459},{-.147,-.418}},true);break;
            case 1:
                Draw({{-.147,.313},{.039,.459},{.039,-.487}});
                Draw({{-.149,-.456},{.219,-.456}});break;
            case 2: Draw({{-.184,.239},{-.184,.364},{-.109,.459},{.106,.459},{.184,.364},{.184,.173},
                {.13,.064},{-.129,-.177},{-.184,-.279},{-.184,-.456},{.253,-.456}});break;
            case 3:
                Draw({{-.191,.274},{-.172,.374},{-.101,.456},{.116,.456},{.184,.366},{.184,.131},
                    {.083,.021},{.184,-.087},{.184,-.353},{.111,-.456},{-.107,-.456},{-.176,-.363},{-.191,-.239}});
                Draw({{-.061,.021},{.111,.021}});break;
            case 4:
                Draw({{.151,.511},{-.174,.011},{-.174,-.149},{.263,-.149}});
                Draw({{.099,.467},{.099,-.531}});break;
            case 5: Draw({{.233,.456},{-.174,.456},{-.174,.054},{.106,.054},{.184,-.047},
                {.184,-.355},{.103,-.456},{-.101,-.456},{-.184,-.358},{-.184,-.217}});break;
            case 6:
                Draw({{.183,.307},{.136,.397},{.063,.456},{-.081,.456},{-.184,.347},
                    {-.184,-.342},{-.087,-.456},{.103,-.456},{.184,-.354},{.184,-.094},
                    {.103,.031},{-.166,.031}});break;
            case 7:
                Draw({{-.229,.456},{.183,.456},{.183,.279},{-.074,-.217},{-.103,-.531}});break;
            case 8:
                for (double S:{-1.,1.})
                    Draw({{-.094,0.},{-.184,S*.113},{-.184,S*.351},{-.096,S*.456},{.096,S*.456},
                        {.184,S*.351},{.184,S*.113},{.094,0.}},true);
                break;
            case 9:
                Draw({{-.183,-.307},{-.136,-.397},{-.063,-.456},{.081,-.456},{.184,-.347},
                    {.184,.342},{.087,.456},{-.103,.456},{-.184,.354},{-.184,.094},
                    {-.103,-.031},{.166,-.031}});break;
        }
    }
}
template<class FProject>
void Roundel(FMesh& M,P Facing,FFinish Ink,int Value,FProject Point)
{
    auto Ring=[&](FFinish Color,int U,double Inner,double Outer,double Offset){
        M.Surface(Color,U,32,[&](double T,double V){
            const double Rad=Lerp(Inner,Outer,T);
            return Point(Rad*FMath::Cos(V*Tau),Rad*FMath::Sin(V*Tau),Offset);
        },[&](double,double){return Facing;},true);};
    Ring(White,7,0.,1.,0.);
    Ring(Ink,1,.921,.959,.0026);
    Paint(M,Facing,Ink,Value,Point);
}

// The roundel sits on the outer skin of a canted or swept tail. Interpolate
// over the same two triangles as FMesh::Foil, including across the diagonal.
inline void Fin(FMesh& M,int Value,P Rear,P Front,P Peak,P Top,double Sign,double Thickness)
{
    if (!Value) return;
    const double Span=FMath::Max(.01,FMath::Abs(Front.X-Rear.X));
    const double Rise=FMath::Max(.01,(Top-Rear).Size());
    const double Radius=FMath::Min(Span*.164,Rise*.199);
    Roundel(M,Y*Sign,Carbon,Value,[&](double U,double V,double Lift)
    {
        const double High=.516+V*Radius/Rise;
        const P Seam=Rear+(Peak-Rear)*High;
        const double Mid=.25*(Rear.X+Front.X+Peak.X+Top.X);
        const double Target=Mid+U*Sign*Radius;
        const P Along=Target>Seam.X?Front-Rear:Peak-Top;
        const P Base=Seam+Along*((Target-Seam.X)/FMath::Max(.01,Along.X));
        return Base+Y*(Sign*(Thickness*.5+.011+Lift));
    });
}
}
