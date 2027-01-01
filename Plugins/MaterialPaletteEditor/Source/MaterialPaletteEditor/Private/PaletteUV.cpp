#include "PaletteInternal.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "Materials/Material.h"

namespace MaterialPaletteEditor
{
struct FIsland
{
    FBox2f Bounds=FBox2f(ForceInit);
    int32 Cell=0, Index=0;
};

FString Layout(const UStaticMesh* Mesh,const FMeshDescription& D,int32 N,const TArray<int32>& Choices,TMap<FVertexInstanceID,FVector2f>& Output)
{
    FStaticMeshConstAttributes Attr(D);
    auto UV=Attr.GetVertexInstanceUVs();
    if(!UV.GetNumChannels() || !D.Triangles().Num()) return TEXT("No UV0 geometry to display.");
    auto Names=Attr.GetPolygonGroupMaterialSlotNames();
    TMap<FPolygonGroupID,int32> Cells;
    for(auto G : D.PolygonGroups().GetElementIDs())
    {
        if(!D.GetNumPolygonGroupPolygons(G)) continue;
        int32 Slot=INDEX_NONE;
        for(int32 I=0; I<Mesh->GetStaticMaterials().Num(); ++I)
        {
            if(Mesh->GetStaticMaterials()[I].ImportedMaterialSlotName!=Names[G]) continue;
            if(Slot!=INDEX_NONE) return TEXT("Source slot names are ambiguous.");
            Slot=I;
        }
        if(!Choices.IsValidIndex(Slot)) return TEXT("Cannot match a polygon group to its original slot.");
        if(Choices[Slot]<0 || Choices[Slot]>=N*N) return TEXT("Invalid palette cell.");
        Cells.Add(G,Choices[Slot]);
    }
    TArray<FIsland> Islands;
    TArray<int32> Counts;
    Counts.Init(0,N*N);
    TMap<FVertexInstanceID,int32> Owner;
    TSet<FTriangleID> Seen;
    TArray<FTriangleID> Stack;
    for(auto Seed : D.Triangles().GetElementIDs())
    {
        if(Seen.Contains(Seed)) continue;
        const auto Group=D.GetTrianglePolygonGroup(Seed);
        const int32 Cell=Cells.FindChecked(Group);
        const int32 Id=Islands.AddDefaulted();
        auto& Island=Islands[Id];
        Island.Cell=Cell;
        Island.Index=Counts[Cell]++;
        Stack.Add(Seed);
        Seen.Add(Seed);
        while(!Stack.IsEmpty())
        {
            const auto T=Stack.Pop(EAllowShrinking::No);
            for(auto V : D.GetTriangleVertexInstances(T))
            {
                FVector2f P=UV.Get(V,0);
                if(P.ContainsNaN()) return TEXT("UV0 contains invalid coordinates.");
                Island.Bounds+=P;
                if(auto Prev=Owner.Find(V); Prev && *Prev!=Id) return TEXT("Shared face corners require a UV seam.");
                Owner.Add(V,Id);
                for(auto Next : D.GetVertexInstanceConnectedTriangleIDs(V))
                {
                    if(Seen.Contains(Next)) continue;
                    if(Cells.FindChecked(D.GetTrianglePolygonGroup(Next))!=Cell) return TEXT("Shared face corners require a UV seam.");
                    Seen.Add(Next);
                    Stack.Add(Next);
                }
            }
            for(auto E : D.GetTriangleEdges(T))
            {
                for(auto Next : D.GetEdgeConnectedTriangleIDs(E))
                {
                    if(Seen.Contains(Next) || D.GetTrianglePolygonGroup(Next)!=Group) continue;
                    bool Seam=false;
                    for(auto Vertex : D.GetEdgeVertices(E))
                    {
                        auto A=D.GetVertexInstanceForTriangleVertex(T,Vertex);
                        auto B=D.GetVertexInstanceForTriangleVertex(Next,Vertex);
                        if(!UV.Get(A,0).Equals(UV.Get(B,0),1.e-6f)) Seam=true;
                    }
                    if(!Seam) { Seen.Add(Next); Stack.Add(Next); }
                }
            }
        }
    }
    Output.Reserve(Owner.Num());
    for(auto& Pair : Owner)
    {
        const FIsland& Island=Islands[Pair.Value];
        int32 K=Island.Cell;
        int32 Side=FMath::CeilToInt(FMath::Sqrt(float(Counts[K])));
        int32 Rows=FMath::DivideAndRoundUp(Counts[K],Side);
        FVector2f Center((Island.Index%Side+.5f)/Side,(Island.Index/Side+.5f)/Rows);
        FVector2f Span=Island.Bounds.GetSize();
        float Scale=.90f/FMath::Max(1.e-8f,FMath::Max(Span.X*Side,Span.Y*Rows));
        FVector2f Local=Center+(UV.Get(Pair.Key,0)-Island.Bounds.GetCenter())*Scale;
        FVector2f Point=(FVector2f(K%N,K/N)+FVector2f(.04f,.04f)+Local*.92f)/float(N);
        if(Point.ContainsNaN() || FMath::FloorToInt(Point.X*N)!=K%N || FMath::FloorToInt(Point.Y*N)!=K/N)
            return TEXT("UV island exceeded its assigned cell.");
        Output.Add(Pair.Key,Point);
    }
    return {};
}

FString MapMesh(UStaticMesh* Mesh, UMaterial* Mat, int32 N, const TArray<int32>& Choices)
{
    if(!Mesh || !Mat || Choices.Num()!=Mesh->GetStaticMaterials().Num() || Choices.IsEmpty()) return TEXT("Select the source mesh again.");
    if(Mesh->IsHiResMeshDescriptionValid() || !Mesh->IsMeshDescriptionValid(0)) return TEXT("Requires standard editable source geometry.");
    if(Mesh->GetLightMapCoordinateIndex()==2) return TEXT("UV2 is reserved for this mesh's lightmap.");
    TArray<TUniquePtr<FMeshDescription>> Drafts;
    TArray<FMeshSectionInfo> Flags;
    for(int32 L=0; L<Mesh->GetNumSourceModels(); ++L)
    {
        const auto& Build=Mesh->GetSourceModel(L).BuildSettings;
        if(Build.bGenerateLightmapUVs && (Build.DstLightmapIndex==2 || Build.SrcLightmapIndex==2)) return TEXT("UV2 is used by lightmap generation.");
        FMeshSectionInfo Info=Mesh->GetSectionInfoMap().Get(L,0);
        for(int32 S=1; S<Mesh->GetNumSections(L); ++S)
        {
            auto Other=Mesh->GetSectionInfoMap().Get(L,S);
            if(Other.bEnableCollision!=Info.bEnableCollision || Other.bCastShadow!=Info.bCastShadow ||
                Other.bVisibleInRayTracing!=Info.bVisibleInRayTracing || Other.bAffectDistanceFieldLighting!=Info.bAffectDistanceFieldLighting)
                return TEXT("Sections have different collision or visibility flags.");
        }
        Info.MaterialIndex=0;
        Flags.Add(Info);
        if(!Mesh->IsMeshDescriptionValid(L)) { Drafts.AddDefaulted(); continue; }
        Drafts.Add(MakeUnique<FMeshDescription>(*Mesh->GetMeshDescription(L)));
        auto& D=*Drafts.Last();
        FStaticMeshAttributes Attr(D);
        auto UV=Attr.GetVertexInstanceUVs();
        if(UV.GetNumChannels()>2) return TEXT("UV2 already contains data. Original UVs were preserved.");
        TMap<FVertexInstanceID,FVector2f> Points;
        FString Error=Layout(Mesh,D,N,Choices,Points);
        if(!Error.IsEmpty()) return Error;
        UV.SetNumChannels(3);
        for(auto& Pair : Points) UV.Set(Pair.Key,2,Pair.Value);
        TMap<FPolygonGroupID,FPolygonGroupID> Merge;
        FPolygonGroupID First(INDEX_NONE);
        for(auto G : D.PolygonGroups().GetElementIDs())
        {
            if(First.GetValue()==INDEX_NONE) First=G;
            else Merge.Add(G,First);
        }
        int32 Count=D.Triangles().Num();
        D.RemapPolygonGroups(Merge);
        FElementIDRemappings Remap;
        D.Compact(Remap);
        if(D.PolygonGroups().Num()!=1 || D.Triangles().Num()!=Count) return TEXT("Geometry validation failed.");
        FStaticMeshAttributes(D).GetPolygonGroupMaterialSlotNames()[FPolygonGroupID(0)]=FName("Palette");
    }
    Mesh->GetSectionInfoMap().Clear();
    Mesh->GetOriginalSectionInfoMap().Clear();
    Mesh->SetStaticMaterials({FStaticMaterial(Mat,TEXT("Palette"),TEXT("Palette"))});
    for(int32 L=0; L<Drafts.Num(); ++L)
    {
        Mesh->GetSectionInfoMap().Set(L,0,Flags[L]);
        Mesh->GetOriginalSectionInfoMap().Set(L,0,Flags[L]);
        if(!Drafts[L]) continue;
        *Mesh->GetMeshDescription(L)=MoveTemp(*Drafts[L]);
        Mesh->CommitMeshDescription(L);
    }
    Mesh->PostEditChange();
    FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
    for(int32 L=0; L<Mesh->GetNumLODs(); ++L)
        if(Mesh->GetNumSections(L)!=1 || Mesh->GetSectionInfoMap().Get(L,0).MaterialIndex!=0) return TEXT("Final section validation failed.");
    return {};
}
}
