#pragma once

#include "CoreMinimal.h"
#include "MeshDescription.h"

class UStaticMesh;
class UMaterial;
class UTexture2D;
class SWidget;

namespace MaterialPaletteEditor
{
struct FCell
{
    FString Name;
    FLinearColor Color = FLinearColor::White;
    float Metal = 0, Rough = .5f, Spec = .5f, Glow = 0;
};

inline FText Label(const FString& S) { return FText::FromString(S); }
inline FString CellKey(int32 Index) { return FString::Printf(TEXT("GlowCell%d"),Index); }

void WriteMap(UTexture2D* T, int32 N, const TArray<FCell>& Cells, bool Masks);
void Graph(UMaterial* M,UTexture2D* Color,UTexture2D* Properties);
FString Layout(const UStaticMesh* Mesh,const FMeshDescription& D,int32 N,const TArray<int32>& Choices,TMap<FVertexInstanceID,FVector2f>& Output);
FString MapMesh(UStaticMesh* Mesh, UMaterial* Mat, int32 N, const TArray<int32>& Choices);
TSharedRef<SWidget> CreatePalettePanel();
}
