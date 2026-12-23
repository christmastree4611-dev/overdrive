#include "Island.h"
#include "IslandPrivate.h"
#include "IslandLumen.h"
#include "IslandWhitepine.h"
#include "IslandVale.h"
#include "IslandTandem.h"
#include "IslandTern.h"
#include "IslandStarlingPrivate.h"
#include "IslandCanopy.h"
#include "IslandSakura.h"
#include "IslandSanFrancisco.h"
#include "IslandLondon.h"
#include "IslandWorldDetail.h"
#include "IslandSurvey.h"
#include "IslandMirador.h"
#include "IslandBelvederePrivate.h"
#include "IslandGale.h"
#include "IslandPads.h"

namespace OD
{
using namespace Aurora;

void FIslandData::Face(FVector A,FVector B,FVector C,ESurface S,float Magnet,float Boost)
{
    const FVector E1=B-A,E2=C-A;
    FVector N=E1^E2;
    if(FMath::Abs(N.Z)<1.e-7) return;
    const double InvArea=1./N.Z;
    if(N.Z<0.) N=-N;
    const int32 ID=Surfaces.Add({A,E1,E2,N.GetSafeNormal(),InvArea,S,Magnet,Boost});
    const FIntPoint Min=Bucket(FMath::Min3(A.X,B.X,C.X)-5.,FMath::Min3(A.Y,B.Y,C.Y)-5.);
    const FIntPoint Max=Bucket(FMath::Max3(A.X,B.X,C.X)+5.,FMath::Max3(A.Y,B.Y,C.Y)+5.);
    for(int32 Y=Min.Y;Y<=Max.Y;++Y)
        for(int32 X=Min.X;X<=Max.X;++X)
            Index.FindOrAdd(FIntPoint(X,Y)).Faces.Add(ID);
}

void FIslandData::Wall(FVector C,FVector Size,FVector X,bool bRoof)
{
    const FVector H=Size*0.5,V=X*H.X,W=Right(X)*H.Y;
    const FVector Bound=V.GetAbs()+W.GetAbs()+FVector(8.);
    const FIntPoint Min=Bucket(C.X-Bound.X,C.Y-Bound.Y),Max=Bucket(C.X+Bound.X,C.Y+Bound.Y);
    const int32 ID=Walls.Add({C,H,X});
    for(int32 J=Min.Y;J<=Max.Y;++J)
        for(int32 I=Min.X;I<=Max.X;++I)
            Index.FindOrAdd(FIntPoint(I,J)).Barriers.Add(ID);
    if(bRoof)
    {
        const FVector Roof=C+Up(H.Z);
        Floor(Roof-V-W,Roof+V-W,Roof+V+W,Roof-V+W);
    }
}

// Exact interpolation on the same diagonal used for the visible ground triangles.
double FIslandData::Bed(double X,double Y,FVector* N) const
{
    if(X< -5500.)return London::Bed(X,Y,N);
    if(Survey::Covers(X,Y))return Survey::Bed(X,Y,N);
    if(X>8000.) return SF::Bed(X,Y,N);
    const double U=(X-X0)/Grid,V=(Y-Y0)/Grid;
    if(U<0||V<0||U>=NX||V>=NY)
    {
        if(N) *N=FVector::UpVector;
        return -60.;
    }
    const int32 I=int32(U),J=int32(V),K=J*(NX+1)+I;
    const double A=Height[K],B=Height[K+1],C=Height[K+NX+2],D=Height[K+NX+1];
    const double S=U-I,T=V-J;
    const double DX=(S>=T ? B-A : C-D), DY=(S>=T ? C-B : D-A);
    if(N) *N=FVector(-DX,-DY,Grid).GetSafeNormal();
    return A+S*DX+T*DY;
}

ESurface FIslandData::BedType(double X,double Y,double Z) const
{
    if(Z<2.7) return ESurface::Sand;
    if(X>6200.&&Y>1510.) return ESurface::Grass;
    if(X< -3200.&&FMath::Abs(Y)<1190.) return ESurface::Grass;
    if(X< -3450.&&X> -4514.&&Y>=1190.&&Y<1490.) return ESurface::Dirt;
    if(X> -2960.&&X< -1560.&&Y< -2560.&&Y> -3720.) return ESurface::Gravel;
    if(X< -3260.&&Y< -2720.&&Z>58.)
        return Whitepine::Shore(X,Y)<1.?ESurface::Ice:ESurface::Snow;
    if(X>3500.&&Y>2200.) return Z>135.?ESurface::Gravel:ESurface::Grass;
    if(Y< -2480.&&FMath::Abs(X-1090.)<815.&&Z>143.) return ESurface::Snow;
    if(Y>700 && X>950) return ESurface::Dirt;
    if(Z>75) return ESurface::Gravel;
    return ESurface::Grass;
}

void FIslandData::TraceDeck(FIntPoint Key,const FVector& O,const FVector& D,double& Best,FGround& Result) const
{
    const FCell* Cell=Index.Find(Key);
    if(Cell)
    {
        for(int32 ID:Cell->Strips) Strips[ID].Trace(O,D,Best,Result);
        for(int32 ID:Cell->Faces)
        {
            const FFace& F=Surfaces[ID];
            const double Den=(F.N|D);
            if(Den>=-UpCutoff) continue;
            const double T=((F.A-O)|F.N)/Den;
            if(T<-0.0001 || T>=Best) continue;
            const FVector Hit=O+D*T;
            if(!F.Contains(Hit)) continue;
            Best=T;
            Result.Hit=true;
            Result.Point=Hit;
            Result.Normal=F.N;
            Result.Tangent=F.E1.GetSafeNormal();
            Result.Surface=F.Surface;
            Result.Guide=Result.Offset=Result.JumpRange=0.f;
            Result.Magnet=F.Magnet;
            Result.Boost=F.Boost;
            if(F.Patch!=INDEX_NONE)
            {
                Banks[F.Patch].Refine(Result,D);
                Best=(Result.Point-O)|D;
            }
        }
    }
}

FGround FIslandData::Trace(const FVector& O,const FVector& D,double Range) const
{
    FGround Result{};
    double Best=Range+0.00001;
    TraceDeck(Bucket(O.X,O.Y),O,D,Best,Result);
    if(D.Z>=-UpCutoff) return Result;

    // Dynamic car roofs and floors use the same clock as the shuttle meshes.
    if(O.Y>188. && O.Y<212. && O.X> -785. && O.X<785. && O.Z>18.5)
        for(const FVector& Tram:Trains)
        {
            if(Tram.Z<=0.) continue;
            for(double Z:{Tram.Z+3.01,Tram.Z})
            {
                const double T=(Z-O.Z)/D.Z;
                if(T<-.0001 || T>=Best) continue;
                const FVector P=O+D*T;
                if(FMath::Abs(P.X-Tram.X)>22.8 || FMath::Abs(P.Y-Tram.Y)>1.71) continue;
                Best=T;
                Result.Hit=true;
                Result.Point=P;
                Result.Normal=FVector::UpVector;
                Result.Tangent=FVector::ForwardVector;
                Result.Surface=ESurface::Asphalt;
                Result.Magnet=Result.Boost=0.f;
            }
        }

    FVector P=O,N;
    // Plane-ray projection converges in one step on a planar patch. A second or
    // third projection only matters for inclined probes crossing cell boundaries.
    for(int32 Step=0;Step<3;++Step)
    {
        const double H=Bed(P.X,P.Y,&N);
        const double Den=(D|N);
        if(Den>=-UpCutoff) break;
        const double T=((FVector(P.X,P.Y,H)-O)|N)/Den;
        if(T<-.0001 || T>=Best) break;
        const FVector Test=O+D*T;
        if(Step<2 && (D.X*D.X+D.Y*D.Y)>1.e-8 && FVector::DistSquared2D(Test,P)>1.e-5)
        {
            P=Test;
            continue;
        }
        Best=T;
        Result.Hit=true;
        Result.Normal=N;
        Result.Point=Test;
        Result.Surface=BedType(Test.X,Test.Y,Test.Z);
        Result.Guide=Result.Offset=Result.JumpRange=0.f;
        Result.Magnet=Result.Boost=0.f;
        break;
    }
    if(O.Z>=0.)
    {
        const double T=-O.Z/D.Z;
        if(T<Best)
        {
            Result.Hit=true;
            Result.Point=O+D*T;
            Result.Normal=FVector::UpVector;
            Result.Surface=ESurface::Water;
            Result.Guide=Result.Offset=Result.JumpRange=0.f;
            Result.Magnet=Result.Boost=0.f;
        }
    }
    if(Result.Hit && Result.Surface==ESurface::Asphalt && Result.Point.Y>2918. && Result.Point.Y<3582.
       && Result.Point.X>1788. && Result.Point.X<3092.) SmoothBank(Result,D);
    return Result;
}

FGround FIsland::Probe(const FVector& Origin,const FVector& Down,float Range) const
{
    FGround Hit=Data ? Data->Trace(Origin,Down,Range) : FGround{};
    if(Hit.Hit&&Hit.Surface==ESurface::Stunt&&Hit.Point.X< -4600.&&Hit.Point.X> -4750.)
        Hit.Bowl=Tern::ReadBowl(Hit);
    return Hit;
}

float FIsland::HeightAt(double X,double Y) const
{
    const FGround G=Probe(FVector(X,Y,2000.),FVector::DownVector,2100.f);
    return float(G.Point.Z);
}

float FIsland::Terrain(double X,double Y) const
{
    return Data ? float(Data->Bed(X,Y)) : -60.f;
}

FVector FIsland::ClipCamera(const FVector& Focus,const FVector& Desired,float Margin) const
{
    if(!Data) return Desired;
    const FVector V=Desired-Focus;
    const double Length=V.Size();
    if(Length<.12) return Desired;
    double First=1.;
    const int32 Samples=FMath::Clamp(FMath::CeilToInt(Length/4.),1,80);
    FIntPoint LastBucket(MAX_int32,MAX_int32);
    for(int32 Step=0;Step<=Samples;++Step)
    {
        const double T=double(Step)/Samples;
        if(T>First) break;
        const FVector P=Focus+V*T;
        const FIntPoint Key=Bucket(P.X,P.Y);
        if(Key==LastBucket) continue;
        LastBucket=Key;
        const FCell* Cell=Data->Index.Find(Key);
        if(!Cell) continue;
        for(int32 ID:Cell->Barriers)
        {
            const FBarrier& Wall=Data->Walls[ID];
            const FVector Delta=Focus-Wall.C;
            const FVector Y=Right(Wall.X);
            const FVector O(Delta|Wall.X,Delta|Y,Delta.Z);
            const FVector D(V|Wall.X,V|Y,V.Z);
            double Near=0.,Far=First;
            for(int32 Axis=0;Axis<3;++Axis)
            {
                const double H=Wall.Half[Axis]+Margin;
                if(FMath::Abs(D[Axis])<1.e-8)
                {
                    if(FMath::Abs(O[Axis])>H) { Far=-1.; break; }
                    continue;
                }
                const double A=(-H-O[Axis])/D[Axis],B=(H-O[Axis])/D[Axis];
                Near=FMath::Max(Near,FMath::Min(A,B));
                Far=FMath::Min(Far,FMath::Max(A,B));
                if(Far<Near) break;
            }
            if(Near>0. && Near<=Far) First=Near;
        }
    }
    FVector Camera=Focus+V*First;
    // Lift the view at very short distances rather than burying the camera in a car.
    if(First<.45) Camera.Z+=(.45-First)*FMath::Min(Length,9.);
    return Camera;
}

void FIslandData::MarkProp(int32 ID)
{
    FLooseProp& Prop=Loose[ID];
    if(Prop.Dirty || Prop.Batch==INDEX_NONE) return;
    Prop.Dirty=true;
    DirtyProps.Add(ID);
}

void FIslandData::Launch(int32 ID,FVector Velocity,FVector Spin)
{
    bLightDirty=true;
    const FLooseProp& Parent=Loose[ID];
    for(int32 J=-1;J<Parent.Pieces;++J)
    {
        const int32 IndexID=J<0 ? ID : Parent.FirstPiece+J;
        FLooseProp& Prop=Loose[IndexID];
        const double Eject=J<0 ? 0.:FMath::Min(4.,Velocity.Size()*.25);
        const FVector Side=Right(Velocity).GetSafeNormal();
        Prop.Vel=Velocity+Side*(J%2?Eject:-Eject)+Up(Eject*(.3+.23*J));
        Prop.Omega=Spin+Prop.Axis*Eject*(J%2?-1.2:1.7);
        Prop.Age=.001f;
        MarkProp(IndexID);
        Active.Add(IndexID);
    }
}

void FIslandData::UploadProps()
{
    if(DirtyProps.IsEmpty()) return;
    TArray<int32,TInlineAllocator<8>> DirtyBatches;
    for(int32 ID:DirtyProps)
    {
        FLooseProp& Prop=Loose[ID];
        Prop.Dirty=false;
        FPropBatch& Batch=Batches[Prop.Batch];
        if(!Batch.bDirty)
        {
            Batch.bDirty=true;
            DirtyBatches.Add(Prop.Batch);
        }
        const FVector Center=Prop.P*100.;
        for(int32 J=Prop.First;J<Prop.Last;++J)
        {
            Batch.Positions[J]=Center+Prop.Q.RotateVector(FVector(Batch.Rest[J].P));
            Batch.Normals[J]=Prop.Q.RotateVector(FVector(Batch.Rest[J].N));
        }
    }
    DirtyProps.Reset();
    for(int32 ID:DirtyBatches)
    {
        FPropBatch& Batch=Batches[ID];
        Batch.bDirty=false;
        if(Batch.Mesh.IsValid()) Batch.Mesh->UpdateMeshSection(0,Batch.Positions,Batch.Normals,{},{},{});
    }
}

void FIsland::BlastProps(FVector Center,float Radius,float Speed) const
{
    if(!Data || Radius<=0.f || Speed<=0.f) return;
    const double Range=FMath::Min(120.,double(Radius));
    const FIntPoint Min=Bucket(Center.X-Range,Center.Y-Range),Max=Bucket(Center.X+Range,Center.Y+Range);
    for(int32 Y=Min.Y;Y<=Max.Y;++Y)
        for(int32 X=Min.X;X<=Max.X;++X)
        {
            const FCell* Cell=Data->Index.Find(FIntPoint(X,Y));
            if(!Cell) continue;
            for(int32 ID:Cell->Props)
            {
                const FLooseProp& Prop=Data->Loose[ID];
                if(Prop.Age>0.f) continue;
                const FVector Offset=Prop.Home-Center;
                const double R=Offset.Size();
                if(R>Range+Prop.Radius) continue;
                const double Kick=FMath::Min(double(Speed),32.)*(1.-.79*Ramp(0.,Range,R));
                const FVector Dir=Offset.GetSafeNormal2D();
                const double Spin=(ID%2 ? 1.:-1.)*(6.+Kick*.49);
                Data->Launch(ID,Dir*Kick+Up(Kick*.55+2.),Right(Dir)*Spin+Up(Spin*.56));
            }
        }
}

bool FIsland::Resolve(FVector& Pos,FVector& Vel,float Radius,float Height,bool bWalker) const
{
    if(!Data) return false;
    bool Blocked=bWalker&&Data->CrowdContact(Pos,Vel,Radius,Height);
    const FCell* Cell=Data->Index.Find(Bucket(Pos.X,Pos.Y));
    if(Cell)
    {
        for(int32 ID:Cell->Props)
        {
            FLooseProp& Prop=Data->Loose[ID];
            if(Prop.Age>0.f || (!bWalker&&Vel.SizeSquared2D()<.49) || Pos.Z>Prop.P.Z+Prop.Half ||
               Pos.Z+Height<Prop.P.Z-Prop.Half) continue;
            const double Reach=Radius+Prop.Radius;
            const double Along=FMath::Clamp((Pos-Prop.Home)|Prop.Axis,-Prop.HalfSpan,Prop.HalfSpan);
            const FVector Touch=Prop.Home+Prop.Axis*Along;
            if(FVector::DistSquared2D(Pos,Touch)>=Reach*Reach) continue;
            if(bWalker || Vel.SizeSquared2D()<Prop.BreakSpeedSq)
            {
                const double Length=FVector::Dist2D(Pos,Touch);
                const FVector N=Length>.0001?(Pos-Touch).GetSafeNormal2D():Right(Prop.Axis);
                Pos+=N*(Reach-Length+.002);
                Vel-=N*FMath::Min(0.,Vel|N);
                Blocked=true;
                continue;
            }
            const double Speed=Vel.Size2D();
            const FVector Direction=Vel.GetSafeNormal2D();
            const FVector Side=Right(Direction);
            const double Offset=((Touch-Pos)|Side)/Reach;
            Data->Launch(ID,Direction*FMath::Min(23.,.43*Speed)+Side*Offset*5.+Up(FMath::Min(7.,1.6+Speed*.145)),
                Side*FMath::Min(19.,.49*Speed+3.)+Up(Offset*11.+Along*3.));
            Vel-=Direction*FMath::Min(2.6,Speed*Prop.Drag);
            Blocked=true;
        }
        for(int32 ID:Cell->Barriers)
        {
            const FBarrier& B=Data->Walls[ID];
            const FVector Delta=Pos-B.C;
            if(Delta.Z>B.Half.Z || Delta.Z+Height<-B.Half.Z) continue;
            const FVector Y=Right(B.X);
            const double U=Delta|B.X,V=Delta|Y;
            const double DU=FMath::Abs(U)-B.Half.X,DV=FMath::Abs(V)-B.Half.Y;
            if(DU>=Radius||DV>=Radius) continue;
            const FVector NXaxis=U<0. ? -B.X : B.X;
            const FVector NYaxis=V<0. ? -Y : Y;
            FVector N;
            double Depth=0.;
            if(DU>0. && DV>0.)
            {
                const double R2=DU*DU+DV*DV;
                if(R2>=Radius*Radius) continue;
                const double R=FMath::Sqrt(R2);
                Depth=Radius-R;
                N=(NXaxis*DU+NYaxis*DV)/R;
            }
            else
            {
                N=(DU>DV ? NXaxis : NYaxis);
                Depth=Radius-FMath::Max(DU,DV);
            }
            // A walking capsule meets a stair before its centre reaches
            // the next tread. Permit the step at the front of the capsule.
            if(B.Half.Z-Delta.Z<(bWalker?.28:FMath::Min(Depth,.65)))
            {
                Pos.Z=B.C.Z+B.Half.Z;
                Vel.Z=FMath::Max(0.,Vel.Z);
                Blocked=true;
                continue;
            }
            Pos+=N*(Depth+.002);
            const double VN=Vel|N;
            if(VN<0.)
            {
                const double Damping=FMath::Clamp(-VN*.006,0.,.30);
                Vel=bWalker?Vel-N*VN:(Vel-N*VN)*(1.-Damping)-N*VN*.24;
            }
            Blocked=true;
        }
    }
    const double H=Data->Bed(Pos.X,Pos.Y);
    if(Pos.Z<H-.10)
    {
        Pos.Z=H;
        Vel.Z=FMath::Max(0.,Vel.Z);
        Blocked=true;
    }
    return Blocked;
}

const TCHAR* FIsland::DistrictName(double X,double Y) const
{
    if(X< -5500.)return London::District(X,Y);
    if(Survey::Covers(X,Y))return X<10320.?TEXT("Castro"):Y<2470.?TEXT("Market Street"):X<10900.?TEXT("Mission Dolores"):TEXT("Mission District");
    if(X>8000.) return SF::District(X,Y);
    if(X>5920.&&Y>1510.&&Data&&Data->Bed(X,Y)>0.)
    {
        if(X>6310.&&X<6900.&&Y>2390.&&Y<2690.) return TEXT("Sakura Gardens");
        return TEXT("Sakura Isle");
    }
    if(X>5440.&&X<7790.&&Y> -1360.&&Y<1440.&&Data&&Data->Bed(X,Y)>0.)
    {
        if(X>6040.&&X<6810.&&Y>1020.&&Y<1190.) return TEXT("Belvedere Paddock");
        if(X>5980.&&X<7040.&&Y> -500.&&Y<808.) return TEXT("Belvedere Estate");
        return TEXT("Belvedere Downs");
    }
    if(X>5188.&&X<6340.&&Y>1330.&&Y<3440.&&Roads.IsValidIndex(FBelvedere::Access))
        for(int32 I=0;I<Roads[FBelvedere::Access].Num();I+=4)
            if(FVector::DistSquared2D(FVector(X,Y,0.),Roads[FBelvedere::Access][I])<56.*56.)
                return TEXT("Belvedere Viaduct");
    if(FMath::Square((X+906.)/126.)+FMath::Square((Y+948.)/119.)<1.) return TEXT("Skybank");
    if(X>3082.&&X<3275.&&Y>124.&&Y<580.) return TEXT("Northstar Ferry");
    if(X>2630.&&X<3070.&&Y>641.&&Y<2090.) return TEXT("Eastport Spillway");
    if(X>1490.&&X<2290.&&FMath::Abs(Y-3860.)<61.) return TEXT("Tidal Arch");
    if(X> -2950.&&X<2450.&&FMath::Abs(Y-3860.)<57.) return TEXT("Crosswind Highway");
    if(X> -2720.&&X<1460.&&FMath::Abs(Y-3860.)<232.&&(X>403.||X< -1250.)) return TEXT("Crosswind Farm");
    if(X< -2700.&&X> -5170.&&Y>3000.&&Y<3950.) return TEXT("Inversion Point");
    if(X> -1080.&&X< -12.&&Y> -3025.&&Y< -2540.) return TEXT("Tandem Cay");
    if(X< -3450.&&Y>1128.&&(Y<1490.||(X< -4390.&&Y<1790.))) return TEXT("Tern Point");
    if(X>3480.&&Y< -2880.) return TEXT("Circuit Starling");
    if(X> -171.&&X< -36.&&Y>1251.&&Y<1356.) return TEXT("Mirador Observatory");
    if(X< -2800.&&X> -3375.&&FMath::Abs(Y-600.)<32.) return TEXT("Vale Crossing");
    if(X< -3200.&&X> -5270.&&FMath::Abs(Y)<1190.&&Data)
    {
        if(FMath::Abs(Y-Vale::Canal(X-Vale::CenterX))<53.) return TEXT("Millrace Canal");
        if(Data->Bed(X,Y)>0.)
        {
            if(Y>620.&&Y<910.&&X> -3980.) return TEXT("Skyseed Field");
            if(Y>631.&&X> -4670.&&X< -4070.) return TEXT("Harvest Farm");
            if(Y< -602.) return TEXT("Golden Heights");
            return TEXT("Golden Vale");
        }
    }
    if(X> -2930.&&X< -1590.&&Y> -3690.&&Y< -2560.&&Data&&Data->Bed(X,Y)>0.)
        return TEXT("Basalt Quarry");
    if(X>2560.&&X<3755.&&Y>2700.&&Y<3100.&&Roads.IsValidIndex(79))
        for(int32 I=0;I<Roads[79].Num();I+=5)
            if(FVector::DistSquared2D(FVector(X,Y,0.),Roads[79][I])<63.*63.) return TEXT("Prism Link");
    if(X>3560.&&Y>2240.&&Data&&Data->Bed(X,Y)>0.)
    {
        if(X<3850.&&Y>3200.&&Y<3500.) return TEXT("Lumen Marina");
        if(X>5110.||Y>3700.) return TEXT("Cutwater");
        if(X>4410.) return TEXT("Lumen Heights");
        return Y>3240.?TEXT("Neon Harbor"):TEXT("Lumen Bay");
    }
    if(X< -3260.&&Y< -2720.&&Data&&Data->Bed(X,Y)>0.)
    {
        if(Whitepine::Shore(X,Y)<1.14) return TEXT("Twin Lakes");
        if(X< -4300.&&Y< -3770.) return TEXT("Whitepine Summit");
        if(X< -4220.||Y> -3100.) return TEXT("Whitepine Pass");
        return TEXT("Whitepine Valley");
    }
    if(X> -2920. && X< -1510. && Y>2510. && Y<3720.) return TEXT("Sunken Arcade");
    if(Y< -2500.&&Y> -3710.&&FMath::Abs(X-1090.)<790.)
    {
        if(FMath::Square((X-1282.)/191.)+FMath::Square((Y+3213.)/112.)<1.) return TEXT("Ice Lake");
        if(X>910.&&X<1640.&&Y< -2825.&&Y> -3390.) return TEXT("Powder Bowl");
        return TEXT("Frostline Pass");
    }
    if(X>= -3814.&&X<4790.&&FMath::Abs(Y+2401.)<76.)
        return X>2500.&&X<2980.?TEXT("Sable Tunnel"):TEXT("North Sound Express");
    if(Y<-1170.||Y>2160.||FMath::Abs(X)>3085.)
    {
        if(!Data||Data->Bed(X,Y)<=0.) return TEXT("Aurora Strait");
        if(Y<-1420.&&X<-3420.) return TEXT("Baywater");
        if(Y<-1050.&&X>3680.) return TEXT("Sunstone");
        if(X>3900.&&FMath::Abs(Y-780.)<840.) return TEXT("Mistral Air Station");
        if(X>1560.&&X<3260.&&Y>2750.) return TEXT("Embankment Speedway");
        if(Y>2570.&&FMath::Abs(X+380.)<1080.) return TEXT("Gale Caldera");
        if(Y>1280.&&X<-3100.) return TEXT("Kestrel");
        return TEXT("Outer Cays");
    }
    if(FMath::Abs(X+1520.)<174.&&FMath::Abs(Y-837.)<169.) return TEXT("Cedar Lake");
    if(FMath::Abs(X+2140.)<267.&&FMath::Abs(Y-1665.)<79.) return TEXT("Helios Farm");
    if(Y>920.&&Y<2150.&&FMath::Abs(X+1570.+100.*FMath::Cos(Y*.008))<126.) return TEXT("Cedar River");
    if(Y<-840.) return TEXT("Pearl Beach");
    if(X>2620.) return TEXT("Eastport");
    if(Y>650.)
    {
        if(X>950.) return TEXT("Ochre Basin");
        if(X<-950.) return TEXT("Cedar Ridge");
        return TEXT("Mirador Heights");
    }
    if(X<-990.&&X>-2450.&&Y>80.&&Y<542.) return TEXT("Club Aurora GP");
    if(X<-850.) return TEXT("Aurora International");
    if(X>850.) return TEXT("Vector Proving Grounds");
    if(FMath::Abs(X-500.)<85.&&FMath::Abs(Y-300.)<85.) return TEXT("Neon Park");
    if(Y<-450.) return TEXT("Sunset Mile");
    if(X>450.) return TEXT("Neon Arts District");
    if(X<-450.) return TEXT("West End");
    if(Y>320.) return TEXT("Garden Quarter");
    return TEXT("Central Aurora");
}

void FIsland::Build(AActor* Owner)
{
    if(Data)
    {
        Data->ReleaseLamps();
        Aurora::Sakura::Release(*Data);
        for(const auto& Piece:Data->SFInstances) if(Piece.IsValid()) Piece->DestroyComponent();
        for(const auto& Component:Data->Meshes)
            if(Component.IsValid()) Component->DestroyComponent();
    }
    Roads.Reset();
    RoadWidths.Reset();
    Data=MakeShared<FIslandData>();
    if(Owner)
    {
        const auto Surface=[&](const TCHAR* Suffix)->UMaterialInstanceDynamic*
        {
            const FString Path=FString::Printf(TEXT("/Game/Materials/M_Aurora%s.M_Aurora%s"),Suffix,Suffix);
            UMaterialInterface* Parent=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
            return Parent ? UMaterialInstanceDynamic::Create(Parent,Owner) : nullptr;
        };
        Data->Tarmac=Surface(TEXT("Road"));
        Data->Paving=Surface(TEXT("Paving"));
        Data->Brick=Surface(TEXT("Masonry"));
        Data->Frost=Surface(TEXT("Frost"));
        if(auto* Deck=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Stunt.M_Stunt"),nullptr,LOAD_NoWarn))
            Data->Steel=UMaterialInstanceDynamic::Create(Deck,Owner);
        else Data->Steel=Surface(TEXT("Stunt"));
        Data->Glass=Surface(TEXT("Glass"));
        Data->Soil=Surface(TEXT("Soil"));
        Data->Sea=Surface(TEXT("Ocean"));
    }
    FCity City(*this,*Data,Owner);
    City.Landscape();
    City.Roads();
    City.Hills();
    City.PlanHighline();
    City.Downtown();
    City.Outskirts();
    City.Highline();
    City.NorthSound();
    City.Frostline();
    City.Badlands();
    City.TidalLink();
    Aurora::Lumen::Build(City);
    Aurora::Whitepine::Build(City);
    City.Promenade();
    City.CarMeet();
    City.Ferry();
    City.Spillway();
    City.QuarryDistrict();
    City.SortingYard();
    Aurora::Vale::Build(City);
    Aurora::Tandem::Build(City);
    City.InversionPoint();
    City.WindFarm();
    City.CrosswindRoad();
    City.SectorBoards();
    Aurora::Gale::Build(City);
    Aurora::Skyport::Build(City);
    Aurora::Tern::Build(City);
    Aurora::Starling::Build(City);
    Aurora::Mirador::Build(City);
    Aurora::Belvedere::Build(City);
    Aurora::Canopy::Build(City);
    Aurora::Sakura::Build(City);
    Aurora::SF::Build(City);
    Aurora::London::Build(City);
    Aurora::Survey::Build(City);
    Aurora::WorldDetail::Build(City);
    City.Crowds();
    City.Flush();
    if(Owner) Data->CreateLamps(Owner);
    if(Owner) Data->Water(Owner,0.f,FVector::ZeroVector,0.f);
    UE_LOG(LogTemp,Display,TEXT("Port Aurora: %d roads / %d triangles / %d chunks / %d barriers"),
        Roads.Num(),City.TotalTriangles,Data->Meshes.Num(),Data->Walls.Num());
#if !UE_BUILD_SHIPPING
    AuditRoads(*this);
#endif
}

void FIsland::Advance(float Dt)
{
    if(!Data) return;
    if(Data->Bascule.Age>=0.f) SetBridgeAge(Data->Bascule.Age+Dt);
    if(Data->Active.IsEmpty()) return;
    for(int32 I=Data->Active.Num()-1;I>=0;--I)
    {
        FLooseProp& Prop=Data->Loose[Data->Active[I]];
        Prop.Age+=Dt;
        if(Prop.Age>12.f)
        {
            Data->bLightDirty=true;
            Prop.P=Prop.Home;
            Prop.Q=FQuat::Identity;
            Prop.Age=0.f;
            Data->MarkProp(Data->Active[I]);
            Data->Active.RemoveAtSwap(I,1,EAllowShrinking::No);
            continue;
        }
        if(Prop.Age>6.f || (Prop.Vel.IsNearlyZero(.035)&&Prop.Omega.IsNearlyZero(.08))) continue;
        Prop.Vel.Z-=9.81*Dt;
        Prop.P+=Prop.Vel*Dt;
        const double Spin=Prop.Omega.Size();
        if(Spin>.01)
            Prop.Q=(FQuat(Prop.Omega/Spin,Spin*Dt)*Prop.Q).GetNormalized();
        const FGround Bed=Data->Trace(Prop.P+Up(.67),FVector::DownVector,2.35);
        if(Bed.Hit)
        {
            const double Tilt=FMath::Abs(Prop.Q.GetUpVector().Z);
            const double Extent=Prop.Half*Tilt+Prop.Radius*FMath::Sqrt(FMath::Max(0.,1.-Tilt*Tilt))+
                                Prop.HalfSpan*FMath::Abs(Prop.Q.RotateVector(Prop.Axis).Z);
            if(Prop.P.Z<Bed.Point.Z+Extent)
            {
                Prop.P.Z=Bed.Point.Z+Extent;
                if(Prop.Vel.Z<0.) Prop.Vel.Z=Prop.Vel.Z<-1.2 ? -Prop.Vel.Z*.33:0.;
                Prop.Vel*=FMath::Exp(-4.1*Dt);
                Prop.Omega*=FMath::Exp(-5.4*Dt);
                if(Prop.Vel.SizeSquared()<.16 && Prop.Omega.SizeSquared()<.35)
                    Prop.Vel=Prop.Omega=FVector::ZeroVector;
            }
        }
        Data->MarkProp(Data->Active[I]);
    }
}

void FIslandData::StreamDetail(FVector ViewPos)
{
    if(Tiles.IsEmpty() || (bPrimed&&!bPrefetch&&FVector::DistSquared(ViewPos,LastStreamPos)<324.)) return;
    const bool Jump=!bPrimed || FVector::DistSquared(ViewPos,LastStreamPos)>320.*320.;
    int32 Allowance=Jump?Tiles.Num():5;
    int32 InScene=0;
    bPrefetch=false;
    LastStreamPos=ViewPos;
    for(FDetailTile& Tile:Tiles)
    {
        const double DistanceSq=FVector::DistSquared(ViewPos,Tile.Center);
        // Use distinct load/release radii so crossing a tile boundary does
        // not recreate render state when the player reverses or orbits.
        if(Tile.InScene)
        {
            const double Drop=Tile.DrawRange+396.;
            if(DistanceSq>Drop*Drop)
            {
                if(Tile.Mesh.IsValid()&&Tile.Mesh->IsRegistered()) Tile.Mesh->UnregisterComponent();
                Tile.InScene=false;
            }
        }
        else
        {
            const double Load=Tile.DrawRange+185.;
            if(DistanceSq>Load*Load) continue;
            const double Immediate=Tile.DrawRange+51.;
            if(Allowance<=0 && DistanceSq>Immediate*Immediate) { bPrefetch=true; continue; }
            if(!Tile.Mesh.IsValid()) continue;
            if(!Tile.Mesh->IsRegistered()) Tile.Mesh->RegisterComponent();
            Tile.InScene=true;
            --Allowance;
        }
        InScene+=int32(Tile.InScene);
    }
    if(!bPrimed)
        UE_LOG(LogTemp,Display,TEXT("Port Aurora detail streaming: %d / %d tiles in scene"),InScene,Tiles.Num());
    bPrimed=true;
}

void FIsland::Tick(float Time,FVector ViewPos,float Wet,float Darkness)
{
    if(!Data) return;
    Data->StreamDetail(ViewPos);
    Data->AnimateCrowds(Time,ViewPos);
    Data->RenderLift();
    Data->Quarry.Render();
    for(auto& Strip:Data->Field.Strips)
        if(Strip.Dirty) Strip.Render(Data->Field.Spraying);
    Data->Transit(Time);
    if(ViewPos.X< -2210.&&ViewPos.Y< -1420.)
        for(int32 Seat=0;Seat<FChairlift::Count;++Seat)
            if(auto* Chair=Data->Chairs[Seat].Get())
                Chair->SetWorldLocationAndRotation(FChairlift::Position(Time,Seat)*100.,
                                                  FChairlift::Forward(Time,Seat).ToOrientationQuat());
    for(int32 Car=0;Car<2;++Car)
    {
        if(!Data->CableCars[Car].IsValid()) continue;
        const FVector P=FGondola::Position(Time,Car);
        Data->CableCars[Car]->SetWorldLocation(P*100.);
        const double Phase=FMath::Fmod(double(Time),FGondola::Period*.5);
        const double Slide=Ramp(0.,.82,Phase)*Ramp(FGondola::Dwell,FGondola::Dwell-.82,Phase);
        for(int32 Leaf=0;Leaf<2;++Leaf)
            if(auto* Door=Data->CableDoors[Car*2+Leaf].Get())
                Door->SetWorldLocation((P+FVector((Leaf?1.:-1.)*1.31*Slide,0.,0.))*100.);
    }
    Data->ChangeLights(Time);
    Data->FountainSpray(Time,ViewPos);
    if(FVector::DistSquared(ViewPos,FShowroom::Stand(1))<210.*210.)
        for(int32 I=0;I<3;++I)
            if(auto* Plate=Data->Podiums[I].Get())
                Plate->SetWorldRotation(FRotator(0.,FShowroom::Yaw(I,Time),0.));
    if(!FMath::IsNearlyEqual(Data->Wetness,Wet,.001f))
    {
        Data->Wetness=Wet;
        for(auto Shader:{Data->Tarmac,Data->Paving,Data->Glass,Data->Soil,Data->Sea,Data->Brick,Data->Frost,Data->Steel})
            if(Shader.IsValid()) Shader->SetScalarParameterValue(TEXT("Wetness"),Wet);
    }
    if(!FMath::IsNearlyEqual(Data->LightLevel,Darkness,.001f))
    {
        Data->LightLevel=Darkness;
        if(Data->Glass.IsValid()) Data->Glass->SetScalarParameterValue(TEXT("Darkness"),Darkness);
        if(Data->Steel.IsValid()) Data->Steel->SetScalarParameterValue(TEXT("Darkness"),Darkness);
    }
    if(Data->Ocean.IsValid()) Data->Water(nullptr,Time,ViewPos,Wet);
    Data->Swim(Time,ViewPos);
    Aurora::Sakura::Animate(*Data,Time,ViewPos);
    Data->UploadProps();
    Data->LightStreets(ViewPos,Darkness);
    for(const auto& Rotor:Data->Rotors)
        if(Rotor.Mesh.IsValid())
        {
            const double Roll=Rotor.Turbine==INDEX_NONE?Rotor.Phase+Time*Rotor.Speed:
                -FWindFarm::Angle(Rotor.Turbine,Time)*(180./UE_DOUBLE_PI);
            Rotor.Mesh->SetWorldRotation(FRotator(0.,0.,Roll));
        }
    for(const auto& Boat:Data->Floaters)
        if(Boat.Mesh.IsValid() && FVector::DistSquared(ViewPos,Boat.Center)<825000.)
        {
            const FVector F=Boat.Axis,Side=Right(F),Center=Boat.Center;
            const double L=Boat.Length*.5,W=Boat.Length*.14;
            const double Pitch=(Wave(Center-F*L,Time,Wet)-Wave(Center+F*L,Time,Wet))/(2.*L);
            const double Roll=(Wave(Center+Side*W,Time,Wet)-Wave(Center-Side*W,Time,Wet))/(2.*W);
            const FQuat Tilt=FQuat(F,Roll)*FQuat(Side,Pitch);
            Boat.Mesh->SetWorldLocationAndRotation((Center+Up(Wave(Center,Time,Wet)))*100.,Tilt);
        }
    for(const auto& Ride:Data->Attractions)
        if(Ride.Mesh.IsValid() && FVector::DistSquared(ViewPos,Ride.Center)<13200000.)
        {
            const FQuat Rotation(FVector::RightVector,Ride.Angle+Time*Ride.Speed);
            if(Ride.Radius==0.) Ride.Mesh->SetWorldRotation(Rotation);
            else Ride.Mesh->SetWorldLocation((Ride.Center+Rotation.GetForwardVector()*Ride.Radius)*100.);
        }
    if(Data->bNight!=(Darkness>.24f))
    {
        Data->bNight=Darkness>.24f;
        for(const auto& Window:Data->Windows)
            if(Window.IsValid()) Window->SetVisibility(Data->bNight);
    }
}
}
