#include "Course.h"
#include "Geo.h"
#if !defined(OD_SIM_HARNESS)
#include "Materials/MaterialInstanceDynamic.h"
#endif

namespace OD {
static FIntVector TileCell(FVector P) { return FIntVector(FMath::FloorToInt(P.X/28),FMath::FloorToInt(P.Y/28),FMath::FloorToInt(P.Z/28)); }

#if !defined(OD_SIM_HARNESS)
void FTrack::Pavement(float Wetness,float Darkness) {
    if(!Paving.IsValid())return;
    if(SurfaceWet!=Wetness)Paving->SetScalarParameterValue(TEXT("Wetness"),Wetness);
    if(SurfaceDark!=Darkness)Paving->SetScalarParameterValue(TEXT("Darkness"),Darkness);
    SurfaceWet=Wetness;SurfaceDark=Darkness;
}
#endif
void FTrack::Build(AActor* Root,const TArray<FTile>& In) {
#if !defined(OD_SIM_HARNESS)
    Paving.Reset();SurfaceWet=SurfaceDark=-1;
#endif
    if(Mesh.IsValid()) Mesh->DestroyComponent();
    Mesh.Reset();
    for(auto& Item:Obstacles)if(Item.Mesh.IsValid()) Item.Mesh->DestroyComponent();
    Obstacles.Reset();
    ClearLights();
    Tiles=In;
    Cells.Reset();
    if(Tiles.Num()<2) return;
    SpawnObstacles(Root);
    SpawnObjects(Root);
    FGeo Road,Paint,Light,Metal;
    const FColor Navy(35,43,63), Tin(98,116,136), Ice(236,245,248), Flash(255,84,38), Cyan(34,245,216), Violet(138,78,251);
    double Path=0;
    for(int32 I=1;I<Tiles.Num();++I) {
        const FTile &A=Tiles[I-1],&B=Tiles[I];
        if(A.Gap) continue;
        FVector AZ=A.Q.GetUpVector(), BZ=B.Q.GetUpVector(), AY=A.Q.GetRightVector(), BY=B.Q.GetRightVector();
        double L=(B.P-A.P).Size();
        if(L<.01) continue;
        double R=A.Half;
        bool Tube=A.Tube>0, Full=A.Tube>.75;
        FVector Extent=Tube?FVector(R+8):AY.GetAbs()*R+FVector(7);
        FVector Center=(A.P+B.P)*.5+(Tube?AZ*R:FVector::ZeroVector);
        FIntVector Lo=TileCell(Center-Extent),Hi=TileCell(Center+Extent);
        for(int32 X=Lo.X;X<=Hi.X;++X) for(int32 Y=Lo.Y;Y<=Hi.Y;++Y) for(int32 Z=Lo.Z;Z<=Hi.Z;++Z)
            Cells.FindOrAdd(FIntVector(X,Y,Z)).Add(I);
        if(!Root||A.Moving) continue;
        int32 Band=FMath::FloorToInt(Path/12);
        const auto SurfaceType=A.Style.Surface();
        const bool Detail=I%5==0;
        FColor Pave=I%12==0?FColor(67,72,88):FColor(72,78,94);
        FColor Shoulder=Tin;
        switch(SurfaceType) {
        case ESurface::Asphalt:Pave=FColor(58,60,64);Shoulder=FColor(82,83,86);break;
        case ESurface::Dirt:Pave=Detail?FColor(140,83,53):FColor(144,88,54);Shoulder=FColor(110,65,43);break;
        case ESurface::Gravel:Pave=Detail?FColor(136,123,103):FColor(142,130,112);Shoulder=FColor(167,154,135);break;
        case ESurface::Sand:Pave=Detail?FColor(210,168,99):FColor(216,173,103);Shoulder=FColor(198,148,75);break;
        case ESurface::Snow:Pave=FColor(215,229,242);Shoulder=FColor(240,245,251);break;
        case ESurface::Ice:Pave=Detail?FColor(120,178,204):FColor(127,183,211);Shoulder=FColor(165,215,232);break;
        case ESurface::Grass:Pave=Detail?FColor(85,123,61):FColor(77,115,58);Shoulder=FColor(64,102,47);break;
        default:break;
        }
        FColor Line=A.Gravity<1?Violet:Cyan;
#if !defined(OD_SIM_HARNESS)
        if(A.Style.Neon){FTrackProp Color;Color.Color=A.Style.Neon-1;Line=Color.Tint();}
#endif
        const FColor Accent=A.Style.Neon?Line:Flash;
        auto PavementUV=[&](double From,double To) {
#if !defined(OD_SIM_HARNESS)
            Road.UV.Last(3)={Path,From};Road.UV.Last(2)={Path+L,From};
            Road.UV.Last(1)={Path+L,To};Road.UV.Last()={Path,To};
#endif
        };
        auto Strip=[&](FGeo& G,double W0,double H0,double W1,double H1,FColor C) {
            G.Face(A.P+AY*W0+AZ*H0,B.P+BY*W0+BZ*H0,B.P+BY*W1+BZ*H1,A.P+AY*W1+AZ*H1,C);
        };
        if(Tube) {
            const int32 Sides=Full?28:14;
            const double Alpha=Full?UE_DOUBLE_PI:UE_DOUBLE_HALF_PI;
            for(int32 J=0;J<Sides;++J) {
                double Angle=-Alpha+J*(2*Alpha/Sides),Next=Angle+2*Alpha/Sides;
                double W0=R*FMath::Sin(Angle), H0=R*(1-FMath::Cos(Angle)), W1=R*FMath::Sin(Next), H1=R*(1-FMath::Cos(Next));
                Strip(Road,W0,H0,W1,H1,A.Style.Material?(J%4==0?Shoulder:Pave):J%4==0?FColor(61,78,102):Navy);
                PavementUV(Angle*R,Next*R);
                if(J%4==0) Strip(Light,W0*.996,(H0-R)*.996+R,FMath::Lerp(W0,W1,.045)*.996,(FMath::Lerp(H0,H1,.045)-R)*.996+R,A.Style.Neon||Band%4?Line:Violet);
                if(I%7==0 || I==1 || Tiles[I-2].Tube==0) Metal.Beam(A.P+AY*W0+AZ*H0,A.P+AY*W1+AZ*H1,.14,Ice);
            }
        } else {
            Strip(Road,-R,0,R,0,Pave);
            PavementUV(-R,R);
            if(A.Trap==ETrap::Tunnel) {
                Strip(Metal,-R,8.4,R,8.4,Navy);
                for(int K:{-1,1}) {
                    Strip(Metal,K*R,1.03,K*R,8.4,I%5?Tin:Navy);
                    Strip(Light,K*(R-.11),3.28,K*(R-.11),3.45,A.Style.Neon?Line:Violet);
                    if(I%3==0)Strip(Light,K*(R-.28),8.35,K*(R-2.),8.35,Ice);
                }
            }
            Strip(Metal,R,-.48,-R,-.48,Navy);
            for(int32 K : {-1,1}) {
                if(A.Style.Material&&R>=4.) {
                    // Raised shoulders and a pair of worn lines on the loose material.
                    Strip(Paint,(R-1.39)*K,.016,(R-2.02)*K,.016,Shoulder);
                    if(A.Style.Material>=2&&SurfaceType!=ESurface::Ice) {
                        const float Spread=.82f+.17f*FMath::Sin(Path*.018f);
                        Strip(Paint,(Spread-.14)*K,.012,(Spread+.14)*K,.012,Shoulder);
                    }
                    if(SurfaceType==ESurface::Ice&&I%4==0) {
                        const FVector P=A.P+AZ*.021;
                        Paint.Face(P+AY*K*(R-.6),P+AY*K*(R-.6)+A.Q.GetForwardVector()*.24,
                            B.P+BZ*.021+BY*K*(R*.33)+B.Q.GetForwardVector()*.035,B.P+BZ*.021+BY*K*(R*.33),Shoulder);
                    }
                }
                Strip(Paint,(R-1.1)*K,.024,(R-.22)*K,.024,Band%2?Ice:Accent);
                Strip(Paint,(R-1.52)*K,.025,(R-1.4)*K,.025,Ice);
                Strip(Metal,R*K,-.48,R*K,.08,Tin);
                if(A.Guard&&A.Style.HasRail(K)) {
                    const double Height=A.Style.Edge==3?2.85:1.05;
                    Strip(Metal,(R-.13)*K,.08,(R-.13)*K,Height,Navy);
                    Strip(Light,(R-.15)*K,.78,(R-.15)*K,.94,Line);
                    if(Height>2.)Strip(Light,(R-.15)*K,Height-.14,(R-.15)*K,Height-.02,Line);
                    Strip(Paint,(R-.16)*K,Height+.02,(R+.12)*K,Height+.02,Ice);
                    Strip(Metal,(R+.12)*K,Height,(R+.12)*K,-.5,Accent);
                    if(I%5==0) Metal.Beam(A.P+AY*((R+.15)*K)-AZ*.5,A.P+AY*((R+.15)*K)+AZ*(Height+.04),.14,Tin);
                }else if(A.Style.Neon)Strip(Light,(R-.1)*K,.05,R*K,.05,Line);
            }
            if(I%22==0) {
                Metal.Beam(A.P-AY*R-AZ*.64,A.P+AY*R-AZ*.64,.28,Navy);
                if(A.P.Z>30 && AZ.Z>.97 && I%66==0) {
                    FVector C=A.P-AZ*2;
                    Metal.Beam(C,FVector(C.X,C.Y,-5),.92,Tin);
                    for(int32 K : {-1,1}) Metal.Beam(C-AZ*6,A.P+AY*(R*.8*K)-AZ*.68,.42,Navy);
                }
            }
            if(A.Style.Gravity && A.Gravity!=1.f && A.Pad==0) {
                // Keep the driving material legible under a custom gravity zone.
                const FColor Indicator=A.Gravity<1?Violet:FColor(255,157,28);
                for(int K:{-1,1}) {
                    Strip(Light,(R-1.1)*K,.042,(R-.84)*K,.042,Indicator);
                    if(I%3==0) {
                        const auto Lateral=AY*(K*(R-1.4)),Tip=BY*(K*(R-2.3));
                        auto Start=A.P+AZ*.067+Lateral,End=B.P+BZ*.067+Tip;
                        if(A.Gravity>1){Start=A.P+AZ*.067+Tip;End=B.P+BZ*.067+Lateral;}
                        Light.Beam(Start,End,.116,Indicator);
                    }
                }
            } else if(A.Pad!=0 || A.Gravity<1) {
                FColor V=A.Pad<0?Flash:A.Pad>0?Cyan:Violet;
                Strip(Paint,-R+1.3,.022,R-1.3,.022,A.Pad<0?FColor(143,34,36):A.Pad>0?FColor(9,119,121):FColor(66,34,128));
                if(I%2==0) for(int32 K : {-1,1}) {
                    const FVector O=A.P+AZ*.055, D=B.P+BZ*.055, W=AY*((R-1.8)*K), T=(B.P-A.P)*.26;
                    if(A.Pad>=0) Light.Face(O+W,D,D+T,O+W+T,V,AZ);
                    else Light.Face(D+W,O,O+T,D+W+T,V,AZ);
                }
            } else if(I%4==0) Strip(Paint,-.078,.025,.078,.025,Ice);
        }
        Path+=L;
    }
    if(Root) {
        Mesh=Surface(Root);
        Road.Upload(Mesh.Get(),0,EMat::Road); Paint.Upload(Mesh.Get(),1,EMat::Matte);
        Light.Upload(Mesh.Get(),2,EMat::Lamp); Metal.Upload(Mesh.Get(),3,EMat::Metal);
#if !defined(OD_SIM_HARNESS)
        if(auto* Steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Stunt.M_Stunt"),nullptr,LOAD_NoWarn)) {
            Paving=UMaterialInstanceDynamic::Create(Steel,Mesh.Get());
            Mesh->SetMaterial(0,Paving.Get());
        } else
#endif
        if(auto* Tarmac=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_AuroraStunt.M_AuroraStunt")))Mesh->SetMaterial(0,Tarmac);
    }
}

// Intersect the probe ray with each nearby cross section. Construct a smoothly
// interpolated contact frame, so changes in pitch do not introduce hard seams.
FGround FTrack::Probe(const FVector& O,const FVector& Down,float Max) const {
    FGround Hit;
    if(Tiles.IsEmpty()) return Hit;
    auto* Candidates=Cells.Find(TileCell(O));
    if(!Candidates) return Hit;
    double Min=Max+.005;
    for(int32 I:*Candidates) {
        const FTile& A=Tiles[I-1];
        const FTile& B=Tiles[I];
        if(A.Offset<-.45)continue;
        FVector Delta=B.P-A.P;
        double Length=Delta.Size();
        FVector X=Delta/Length;
        double U=((O-A.P)|X);
        if(U < -Max-1.5 || U>Length+Max+1.5) continue;
        const double T=FMath::Clamp(U/Length,0.,1.);
        const FQuat Q=FQuat::FastLerp(A.Q,B.Q,T).GetNormalized();
        FVector Y=Q.GetRightVector(),Z=(X^Y).GetSafeNormal();
        Y=Z^X;
        const FVector R=O-A.P-Z*A.Offset;
        double H=R|Z, W=R|Y, DZ=Down|Z, DY=Down|Y;
        double D=0, Radius=A.Half;
        FVector N=Q.GetUpVector();
        if(A.Tube>0) {
            double K=H-Radius, V=DZ*DZ+DY*DY, Bc=K*DZ+W*DY, C=W*W+K*K-Radius*Radius;
            double Disc=Bc*Bc-V*C;
            if(Disc<0 || V<.001) continue;
            D=(-Bc+FMath::Sqrt(Disc))/V;
            if(D>Min || D<-.35 || (A.Tube<.75 && K+D*DZ>.1)) continue;
            N=(-(W+D*DY)*Y-(K+D*DZ)*Z).GetSafeNormal();
        } else {
            if(DZ>-.07) continue;
            D=-H/DZ;
            if(D>Min || D<-.35 || FMath::Abs(W+D*DY)>Radius+.2) continue;
        }
        U+=D*(Down|X);
        if(U<-.35 || U>Length+.35) continue;
        Min=D;
        Hit.Hit=true; Hit.Point=O+D*Down; Hit.Normal=N;
        Hit.Surface=A.Style.Surface(); Hit.Tangent=X; Hit.Boost=A.Pad;
        Hit.Gravity=A.Gravity; Hit.Magnet=A.Style.Magnet*.01f;
        Hit.Guide=A.Guide; Hit.JumpRange=A.JumpRange; Hit.Offset=float(W+D*DY);
    }
    return Hit;
}

float FTrack::Constrain(FState& S,float HalfWidth) const {
    if(Tiles.IsEmpty()) return 0;
    auto* Candidates=Cells.Find(TileCell(S.Pos));
    if(!Candidates) return 0;
    double Impulse=0;
    for(int32 I:*Candidates) {
        const FTile& A=Tiles[I-1];
        if(!A.Guard || A.Tube>0 || A.Offset<-.45) continue;
        const FTile& B=Tiles[I];
        FVector Delta=B.P-A.P;
        double T=((S.Pos-A.P)|Delta)/Delta.SizeSquared();
        if(T<0 || T>1) continue;
        FQuat Q=FQuat::FastLerp(A.Q,B.Q,T).GetNormalized();
        FVector R=S.Pos-FMath::Lerp(A.P,B.P,T), Y=Q.GetRightVector(), Z=Q.GetUpVector();
        double W=R|Y,H=R|Z;
        if(!A.Style.HasRail(W)||H<-.7 || H>(A.Style.Edge==3?2.93:1.13) || FMath::Abs(W)<A.Half-HalfWidth-.17 || FMath::Abs(W)>A.Half+.75) continue;
        FVector Out=Y*FMath::Sign(W);
        S.Pos-=Out*(FMath::Abs(W)-A.Half+HalfWidth+.17);
        double V=Out|S.Vel;
        if(V>0) {
            S.Vel-=Out*(1.17*V);
            Impulse=FMath::Max(Impulse,V);
        }
    }
    return float(Impulse);
}
}
