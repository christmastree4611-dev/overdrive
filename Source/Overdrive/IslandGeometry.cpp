#include "IslandPrivate.h"

namespace OD::Aurora
{
FProcMeshSection& FCity::Section(FVector P,EMat M)
{
    const double Size=(Detail==0||Detail==3 ? 640. : 240.);
    const FIntVector K=Detail>=4 ? FIntVector(PropKey,0,Detail) :
        FIntVector(FMath::FloorToInt(P.X/Size),FMath::FloorToInt(P.Y/Size),Detail);
    FChunk& Chunk=Chunks.FindOrAdd(K);
    if(Detail==4) return Chunk.Sections.FindOrAdd(EMat::Matte);
    if(bMasonry) return Chunk.Masonry;
    if(bFrost) return Chunk.Frost;
    if(bSteel) return Chunk.Steel;
    return bPaving ? Chunk.Paving : Chunk.Sections.FindOrAdd(M);
}

uint32 FCity::Vertex(FProcMeshSection& S,FVector P,FVector N,FColor Color)
{
    ++TotalVertices;
    const int32 ID=S.ProcVertexBuffer.AddDefaulted();
    FProcMeshVertex& V=S.ProcVertexBuffer[ID];
    V.Position=P*100.;
    V.Normal=N;
    V.Tangent.TangentX=FMath::Abs(N.Z)>.99 ? FVector::ForwardVector : Right(N).GetSafeNormal();
    V.UV0=FVector2D(P.X,P.Y);
    V.Color=FLinearColor::FromSRGBColor(Color).ToFColor(false);
    S.SectionLocalBox+=V.Position;
    return uint32(ID);
}

void FCity::Flush()
{
    if(!Owner) return;
    for(auto& Pair:Chunks)
    {
        UProceduralMeshComponent* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        if(Pair.Key.Z==3) Mesh->SetCastShadow(false);
        if(Pair.Key.Z==3)
        {
            Mesh->SetVisibility(false);
            D.Windows.Add(Mesh);
        }
        else if(Pair.Key.Z==4)
        {
            FPropBatch& Batch=D.Batches[Pair.Key.X];
            Batch.Mesh=Mesh;
            auto& S=Pair.Value.Sections.FindChecked(EMat::Matte);
            S.SectionLocalBox=FBox(Batch.Positions);
        }
        else if(Pair.Key.Z==5)
        {
            FAttraction& Part=D.Attractions[Pair.Key.X];
            Part.Mesh=Mesh;
            Mesh->SetCullDistance(360000.f);
            Mesh->SetWorldLocation(Part.Center*100.);
        }
        else if(Pair.Key.Z==6)
        {
            FFloater& Boat=D.Floaters[Pair.Key.X];
            Boat.Mesh=Mesh;
            Mesh->SetCullDistance(Boat.Length>5.?175000.f:69000.f);
            Mesh->SetWorldLocation(Boat.Center*100.);
        }
        else if(Pair.Key.Z==7)
        {
            FSchool& Group=D.Schools[Pair.Key.X];
            Group.Mesh=Mesh;
            Mesh->SetCastShadow(false);
            Mesh->SetVisibility(false);
            Mesh->SetCullDistance(21000.f);
            Mesh->SetWorldLocation(Group.Center*100.);
        }
        else if(Pair.Key.Z==8)
        {
            FBascule& Lift=D.Bascule;
            Lift.Decks[Pair.Key.X]=Mesh;
            if(Pair.Key.X==0) Mesh->SetWorldLocation(Lift.Hinge*100.);
            else if(Pair.Key.X==1) Mesh->SetWorldLocation(Lift.Tongue()*100.);
            else if(Pair.Key.X==2) Mesh->SetWorldLocation(Lift.JackBase*100.);
            else Mesh->SetVisibility(false);
        }
        else if(Pair.Key.Z==9)
        {
            D.Balance.Screen=Mesh;
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(36000.f);
        }
        else if(Pair.Key.Z==10)
        {
            const int32 Slot=Pair.Key.X;
            D.Podiums[Slot]=Mesh;
            Mesh->SetWorldLocation(FShowroom::Stand(Slot)*100.);
            Mesh->SetCullDistance(58000.f);
        }
        else if(Pair.Key.Z==11)
        {
            D.Shuttles[Pair.Key.X]=Mesh;
            Mesh->SetWorldLocation(FTram::Position(0.f,Pair.Key.X/3)*100.);
            Mesh->SetCullDistance(225000.f);
        }
        else if(Pair.Key.Z==12)
        {
            D.Signals[Pair.Key.X].Mesh=Mesh;
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(59500.f);
        }
        else if(Pair.Key.Z==13)
        {
            D.Fountain.Mesh=Mesh;
            Mesh->SetWorldLocation(D.Fountain.Center*100.);
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(22500.f);
        }
        else if(Pair.Key.Z==14||Pair.Key.Z==15)
        {
            const int32 Slot=Pair.Key.X;
            const bool Door=Pair.Key.Z==15;
            if(Door) D.CableDoors[Slot]=Mesh;
            else D.CableCars[Slot]=Mesh;
            Mesh->SetWorldLocation(FGondola::Position(0.f,Door?Slot/2:Slot)*100.);
            Mesh->SetCullDistance(265000.f);
        }
        else if(Pair.Key.Z==16)
        {
            D.JumpDisplays[Pair.Key.X].Screen=Mesh;
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(85000.f);
        }
        else if(Pair.Key.Z==17)
        {
            FFootway& Street=D.Footways[Pair.Key.X];
            Street.Mesh=Mesh;
            Mesh->SetVisibility(false);
            Mesh->SetWorldLocation(Street.Center*100.);
            Mesh->SetCullDistance(24500.f);
        }
        else if(Pair.Key.Z==18)
        {
            const int32 Seat=Pair.Key.X;
            D.Chairs[Seat]=Mesh;
            Mesh->SetWorldLocationAndRotation(FChairlift::Position(0.f,Seat)*100.,
                                             FChairlift::Forward(0.f,Seat).ToOrientationQuat());
            Mesh->SetCullDistance(142000.f);
        }
        else if(Pair.Key.Z==19)
        {
            D.Quarry.Loads[Pair.Key.X].Mesh=Mesh;
            Mesh->SetWorldLocation(FQuarry::Center()*100.);
            Mesh->SetVisibility(false);
            Mesh->SetCullDistance(49000.f);
        }
        else if(Pair.Key.Z==20)
        {
            D.Field.Strips[Pair.Key.X].Mesh=Mesh;
            Mesh->SetCullDistance(130000.f);
        }
        else if(Pair.Key.Z==21)
        {
            Mesh->SetWorldLocation(FWindFarm::Hub(Pair.Key.X)*100.);
            D.Rotors.Add({Mesh,0.f,0.f,Pair.Key.X});
        }
        else if(Pair.Key.Z==22)
        {
            D.SpeedDisplays[Pair.Key.X].Screen=Mesh;
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(141000.f);
        }
        else if(Pair.Key.Z==23)
        {
            D.PitRig.Mesh[Pair.Key.X]=Mesh;
            Mesh->SetVisibility(false);
            Mesh->SetCullDistance(59000.f);
        }
        else if(Pair.Key.Z==24)
        {
            D.StartLights[Pair.Key.X]=Mesh;
            Mesh->SetVisibility(false);
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistance(82000.f);
        }
        int32 Index=0;
        for(auto& MaterialData:Pair.Value.Sections)
        {
            FProcMeshSection& S=MaterialData.Value;
            TotalTriangles+=S.ProcIndexBuffer.Num()/3;
            Mesh->SetProcMeshSection(Index,S);
            if(bTerrain && MaterialData.Key==EMat::Matte && D.Soil.IsValid())
                Mesh->SetMaterial(Index,D.Soil.Get());
            else if(MaterialData.Key==EMat::Road && D.Tarmac.IsValid())
                Mesh->SetMaterial(Index,D.Tarmac.Get());
            else if(MaterialData.Key==EMat::Glass && D.Glass.IsValid())
                Mesh->SetMaterial(Index,D.Glass.Get());
            else Mesh->SetMaterial(Index,Material(MaterialData.Key));
            S.Reset();
            ++Index;
        }
        const auto Surface=[&](FProcMeshSection& Geometry,UMaterialInterface* Shader)
        {
            if(Geometry.ProcIndexBuffer.IsEmpty()) return;
            TotalTriangles+=Geometry.ProcIndexBuffer.Num()/3;
            Mesh->SetProcMeshSection(Index,Geometry);
            Mesh->SetMaterial(Index,Shader ? Shader:Material(EMat::Matte));
            Geometry.Reset();
            ++Index;
        };
        Surface(Pair.Value.Paving,D.Paving.Get());
        Surface(Pair.Value.Masonry,D.Brick.Get());
        Surface(Pair.Value.Frost,D.Frost.Get());
        Surface(Pair.Value.Steel,D.Steel.Get());
        const int32 Layer=Pair.Key.Z;
        const float DrawRange=Layer==1?800.f:Layer==2?450.f:Layer==4?380.f:0.f;
        if(DrawRange>0.f)
        {
            // Keep generated vertex data on the actor. Only tiles near the
            // camera register a scene proxy and allocate GPU vertex buffers.
            Owner->AddInstanceComponent(Mesh);
            Mesh->SetCullDistance(DrawRange*100.f);
            const FVector Center=Mesh->CalcBounds(FTransform::Identity).Origin*.01;
            D.Tiles.Add({Mesh,Center,DrawRange,false});
        }
        else Mesh->RegisterComponent();
        D.Meshes.Add(Mesh);
    }
    Chunks.Reset();
}

void FCity::Tri(FVector A,FVector B,FVector C,FColor Tint,EMat M)
{
    if(!Owner) return;
    FProcMeshSection& S=Section(A,M);
    const FVector N=((B-A)^(C-A)).GetSafeNormal();
    const uint32 I=Vertex(S,A,N,Tint);
    Vertex(S,B,N,Tint);
    Vertex(S,C,N,Tint);
    S.ProcIndexBuffer.Append({I,I+2,I+1});
}

void FCity::Quad(FVector A,FVector B,FVector C,FVector E,FColor Tint,EMat M)
{
    if(!Owner) return;
    FProcMeshSection& S=Section(A,M);
    const FVector N=((C-A)^(E-B)).GetSafeNormal();
    const uint32 I=Vertex(S,A,N,Tint);
    Vertex(S,B,N,Tint);
    Vertex(S,C,N,Tint);
    Vertex(S,E,N,Tint);
    S.ProcIndexBuffer.Append({I,I+2,I+1,I,I+3,I+2});
}

void FCity::Box(FVector C,FVector Size,FColor Tint,EMat M,FVector X,bool bBottom)
{
    if(!Owner) return;
    const FVector A=X*Size.X*.5,B=Right(X)*Size.Y*.5,H=Up(Size.Z*.5);
    const FVector P=C-A-B,Q=C+A-B,R=C+A+B,S=C-A+B;
    Quad(P+H,Q+H,R+H,S+H,Tint,M);
    Quad(P-H,Q-H,Q+H,P+H,Tint,M);
    Quad(Q-H,R-H,R+H,Q+H,Tint,M);
    Quad(R-H,S-H,S+H,R+H,Tint,M);
    Quad(S-H,P-H,P+H,S+H,Tint,M);
    if(bBottom) Quad(S-H,R-H,Q-H,P-H,Tint,M);
}

void FCity::Slab(FVector C,FVector Size,FColor Tint,EMat M,ESurface S)
{
    bPaving=(M==EMat::Matte && S==ESurface::Asphalt);
    Box(C,Size,Tint,M);
    bPaving=false;
    const FVector O=C+Up(Size.Z*.5),X(Size.X*.5,0.,0.),Y(0.,Size.Y*.5,0.);
    D.Floor(O-X-Y,O+X-Y,O+X+Y,O-X+Y,S);
}

void FCity::Stripe(FVector A,FVector B,double Width,FColor Tint,EMat M)
{
    if(!Owner) return;
    const FVector R=Right(B-A).GetSafeNormal()*(Width*.5);
    Quad(A-R,B-R,B+R,A+R,Tint,M);
}

void FCity::Pole(FVector A,FVector B,double R1,double R2,FColor Tint,int32 Sides,EMat M)
{
    if(!Owner) return;
    const FVector Axis=(B-A).GetSafeNormal();
    FVector F,R;
    Axis.FindBestAxisVectors(F,R);
    R=Axis^F;
    FVector P=F;
    for(int32 I=1;I<=Sides;++I)
    {
        const double Angle=I*2.*PI/Sides;
        const FVector Q=F*FMath::Cos(Angle)+R*FMath::Sin(Angle);
        if(R2<.001) Tri(A+P*R1,A+Q*R1,B,Tint,M);
        else Quad(A+P*R1,A+Q*R1,B+Q*R2,B+P*R2,Tint,M);
        P=Q;
    }
}

void FCity::Ring(FVector P,double R,double W,FColor Tint,int32 Sides,EMat M)
{
    if(!Owner) return;
    FVector A=FVector::ForwardVector;
    for(int32 I=1;I<=Sides;++I)
    {
        const FVector B=Az(I*2.*PI/Sides);
        Quad(P+A*R,P+A*(R+W),P+B*(R+W),P+B*R,Tint,M);
        A=B;
    }
}
}
