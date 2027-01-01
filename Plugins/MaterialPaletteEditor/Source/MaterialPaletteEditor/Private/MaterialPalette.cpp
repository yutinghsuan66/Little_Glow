#include "PaletteInternal.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "MaterialEditingLibrary.h"

namespace MaterialPaletteEditor
{
void WriteMap(UTexture2D* T, int32 N, const TArray<FCell>& Cells, bool Masks)
{
    TArray<FColor> Data;
    for(const FCell& C : Cells)
    {
        Data.Add(Masks ? FLinearColor(C.Metal,C.Rough,C.Spec,C.Glow/10.f).ToFColor(false) : C.Color.ToFColor(true));
    }
    T->PreEditChange(nullptr);
    T->Source.Init(N,N,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(Data.GetData()));
    T->CompressionSettings=TC_EditorIcon;
    T->SRGB=!Masks;
    T->MipGenSettings=TMGS_NoMipmaps;
    T->Filter=TF_Nearest;
    T->AddressX=T->AddressY=TA_Clamp;
    T->NeverStream=true;
    T->PostEditChange();
    T->MarkPackageDirty();
}
void Graph(UMaterial* M,UTexture2D* Color,UTexture2D* Properties)
{
    auto Node=[M](UClass* Type,int32 X,int32 Y){
        return UMaterialEditingLibrary::CreateMaterialExpression(M,Type,X,Y);
    };
    auto UV=CastChecked<UMaterialExpressionTextureCoordinate>(Node(UMaterialExpressionTextureCoordinate::StaticClass(),-1000,0));
    UV->CoordinateIndex=2;
    auto Sample=[&](UTexture2D* T,int32 Y){
        auto S=CastChecked<UMaterialExpressionTextureSample>(Node(UMaterialExpressionTextureSample::StaticClass(),-760,Y));
        S->Texture=T;
        S->SamplerType=T->SRGB ? SAMPLERTYPE_Color : SAMPLERTYPE_LinearColor;
        S->Coordinates.Connect(0,UV);
        return S;
    };
    auto Base=Sample(Color,-240);
    auto Params=Sample(Properties,110);
    auto Scale=CastChecked<UMaterialExpressionMultiply>(Node(UMaterialExpressionMultiply::StaticClass(),-480,300));
    Scale->A.Connect(4,Params);
    Scale->ConstB=10;
    auto Glow=CastChecked<UMaterialExpressionMultiply>(Node(UMaterialExpressionMultiply::StaticClass(),-270,300));
    Glow->A.Connect(0,Base);
    Glow->B.Connect(0,Scale);
    auto D=M->GetEditorOnlyData();
    D->BaseColor.Connect(0,Base);
    D->Metallic.Connect(1,Params);
    D->Roughness.Connect(2,Params);
    D->Specular.Connect(3,Params);
    D->EmissiveColor.Connect(0,Glow);
    M->PostEditChange();
}
}
