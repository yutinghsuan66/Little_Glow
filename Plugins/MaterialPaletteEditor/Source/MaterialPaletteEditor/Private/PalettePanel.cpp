#include "PaletteInternal.h"
#include "TextureResource.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Styling/AppStyle.h"
#include "Modules/ModuleManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "MeshDescription.h"
#include "StaticMeshCompiler.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Colors/SColorPicker.h"
#include "Widgets/SBoxPanel.h"
#include "Misc/PackageName.h"
#include "Misc/MessageDialog.h"
#include "UObject/StrongObjectPtr.h"

namespace MaterialPaletteEditor
{
static IContentBrowserSingleton& Browser()
{
    return FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser").Get();
}
static UObject* Selected()
{
    TArray<FAssetData> Assets;
    Browser().GetSelectedAssets(Assets);
    return Assets.Num()==1 ? Assets[0].GetAsset() : nullptr;
}
static bool Exists(const FString& Path)
{
    return FindPackage(nullptr,*Path) || FPackageName::DoesPackageExist(Path);
}
template<class T> static T* Asset(const FString& Path)
{
    return NewObject<T>(CreatePackage(*Path),*FPackageName::GetLongPackageAssetName(Path),RF_Public|RF_Standalone|RF_Transactional);
}
static void Publish(UObject* Obj)
{
    FAssetRegistryModule::AssetCreated(Obj);
    Obj->MarkPackageDirty();
}

class SGlowPanel : public SCompoundWidget
{
    int32 N=4, Active=0;
    TArray<FCell> Cells;
    TArray<int32> Choices;
    TStrongObjectPtr<UMaterial> Material;
    TStrongObjectPtr<UTexture2D> Color, Properties;
    TStrongObjectPtr<UStaticMesh> Source;
    TSharedPtr<SVerticalBox> Body;
    FString Name=TEXT("Furniture"), Status=TEXT("Select a cell to edit. Save assets with Ctrl+Shift+S.");
    bool Dirty=false;
    static TSharedRef<SWidget> Button(FString Title,TFunction<void()> Action)
    {
        return SNew(SButton).Text(Label(Title)).HAlign(HAlign_Center)
            .OnClicked_Lambda([Action](){ auto Run=Action; Run(); return FReply::Handled(); });
    }
    void Row(TSharedRef<SWidget> Item)
    {
        Body->AddSlot().AutoHeight().Padding(0,4)[Item];
    }
    void Heading(FString Text)
    {
        Row(SNew(STextBlock).Text(Label(Text)).Font(FCoreStyle::GetDefaultFontStyle("Bold",12)));
    }
    bool Discard()
    {
        return !Dirty || FMessageDialog::Open(EAppMsgType::YesNo,Label(TEXT("Discard unapplied palette edits?")))==EAppReturnType::Yes;
    }
    void Reset(int32 Size)
    {
        if(!Discard()) return;
        Material.Reset(); Color.Reset(); Properties.Reset();
        N=Size; Active=0; Dirty=false;
        Cells.Init(FCell(),N*N);
        const FColor Light[]={{255,244,219},{255,221,176},{255,195,166},{239,185,200},{205,190,237},{168,206,242},{166,224,219},{207,225,180}};
        const FColor Dark[]={{60,50,49},{100,57,33},{122,50,40},{100,42,69},{57,44,93},{29,53,89},{23,70,76},{47,76,54}};
        for(int32 Y=0; Y<N; ++Y)
        {
            for(int32 X=0; X<N; ++X)
            {
                int32 Hue=X*8/N;
                float T=float(Y)/(N-1);
                auto Shade=FMath::Lerp(Light[Hue].ReinterpretAsLinear(),Dark[Hue].ReinterpretAsLinear(),T);
                Cells[Y*N+X].Color=FLinearColor::FromSRGBColor(Shade.ToFColor(false));
            }
        }
        Choices.Init(0,Choices.Num());
        Status=TEXT("Select a color to edit. New assets go to /Game/GlowPalettes/.");
        RefreshUV();
        Draw();
    }
    FString Root() const { return TEXT("/Game/GlowPalettes/")+Name+TEXT("/"); }
    void Apply()
    {
        bool New=!Material.IsValid();
        if(!New && (!IsValid(Material.Get()) || !IsValid(Color.Get()) || !IsValid(Properties.Get()))) { Status=TEXT("Reload the palette before applying."); return; }
        if(New)
        {
            if(Name.IsEmpty() || Name.Len()>48) { Status=TEXT("Name must be 1 to 48 characters."); return; }
            for(TCHAR C : Name)
                if(!FChar::IsAlnum(C) && C!='_') { Status=TEXT("Use letters, numbers and underscores."); return; }
            FString M=Root()+TEXT("M_")+Name, A=Root()+TEXT("T_")+Name+TEXT("_Color"), B=Root()+TEXT("T_")+Name+TEXT("_Properties");
            if(Exists(M)||Exists(A)||Exists(B)) { Status=TEXT("Name in use. Load the material or choose a new name."); return; }
            Material.Reset(Asset<UMaterial>(M));
            Color.Reset(Asset<UTexture2D>(A));
            Properties.Reset(Asset<UTexture2D>(B));
        }
        WriteMap(Color.Get(),N,Cells,false);
        WriteMap(Properties.Get(),N,Cells,true);
        auto Meta=Material->GetOutermost()->GetMetaData();
        Meta->SetValue(Material.Get(),TEXT("GlowPaletteVersion"),TEXT("1"));
        for(int32 I=0; I<Cells.Num(); ++I) Meta->SetValue(Material.Get(),*CellKey(I),*Cells[I].Name);
        Material->MarkPackageDirty();
        if(New)
        {
            Graph(Material.Get(),Color.Get(),Properties.Get());
            Publish(Color.Get()); Publish(Properties.Get()); Publish(Material.Get());
            Browser().SyncBrowserToAssets(TArray<UObject*>{Material.Get()});
        }
        Dirty=false;
        Status=TEXT("Applied to shared palette. Use Save All to write assets to disk.");
        RefreshUV();
        Draw();
    }
    void Load()
    {
        auto M=Cast<UMaterial>(Selected());
        if(!M || M->GetOutermost()->GetMetaData()->GetValue(M,TEXT("GlowPaletteVersion"))!=TEXT("1"))
        { Status=TEXT("Select a material created with Material Palette Editor in the Content Browser."); return; }
        UTexture2D *A=nullptr,*B=nullptr;
        for(auto Expr : M->GetExpressions())
        {
            auto Sample=Cast<UMaterialExpressionTextureSample>(Expr);
            if(!Sample) continue;
            UTexture* T=Sample->Texture;
            if(T && T->GetName().EndsWith(TEXT("_Color"))) A=Cast<UTexture2D>(T);
            if(T && T->GetName().EndsWith(TEXT("_Properties"))) B=Cast<UTexture2D>(T);
        }
        TArray64<uint8> X,Y;
        if(!A || !B || A->Source.GetFormat()!=TSF_BGRA8 || B->Source.GetFormat()!=TSF_BGRA8 ||
           !A->Source.GetMipData(X,0) || !B->Source.GetMipData(Y,0))
        { Status=TEXT("Missing or incompatible palette textures."); return; }
        int32 Size=A->Source.GetSizeX();
        if(Size<2 || Size>16 || !FMath::IsPowerOfTwo(Size) || A->Source.GetSizeY()!=Size ||
           B->Source.GetSizeX()!=Size || B->Source.GetSizeY()!=Size || X.Num()!=Size*Size*4 || Y.Num()!=X.Num())
        { Status=TEXT("Invalid grid dimensions."); return; }
        if(!Discard()) return;
        Material.Reset(M); Color.Reset(A); Properties.Reset(B);
        Name=M->GetName().Mid(2);
        N=Size; Active=0; Dirty=false;
        Cells.Init(FCell(),N*N);
        Choices.Init(0,Choices.Num());
        for(int32 I=0; I<Cells.Num(); ++I)
        {
            auto& C=Cells[I];
            C.Name=M->GetOutermost()->GetMetaData()->GetValue(M,*CellKey(I));
            C.Color=FLinearColor::FromSRGBColor(reinterpret_cast<FColor*>(X.GetData())[I]);
            auto P=reinterpret_cast<FColor*>(Y.GetData())[I];
            C.Metal=P.R/255.f; C.Rough=P.G/255.f; C.Spec=P.B/255.f; C.Glow=P.A/25.5f;
        }
        Status=TEXT("Loaded shared palette.");
        RefreshUV();
        Draw();
    }
    void SelectMesh()
    {
        auto Mesh=Cast<UStaticMesh>(Selected());
        if(!Mesh) { Status=TEXT("Select one Static Mesh in the Content Browser."); return; }
        FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
        Source.Reset(Mesh);
        Choices.Init(Active,Mesh->GetStaticMaterials().Num());
        Status=TEXT("All slots start on the active cell. Click a slot to assign a different cell.");
        RefreshUV();
        Draw();
    }
    void Generate()
    {
        if(!Material.IsValid() || !IsValid(Material.Get()) || Dirty) { Status=TEXT("Apply your palette first."); return; }
        if(!Source.IsValid() || Source->GetStaticMaterials().Num()!=Choices.Num()) { Status=TEXT("Select the source mesh again."); return; }
        FString Base=Root()+Source->GetName()+TEXT("_Palette"), Path=Base;
        for(int32 I=2; Exists(Path); ++I) Path=Base+FString::Printf(TEXT("_%d"),I);
        FStaticMeshCompilingManager::Get().FinishCompilation({Source.Get()});
        auto Copy=DuplicateObject<UStaticMesh>(Source.Get(),CreatePackage(*Path),*FPackageName::GetLongPackageAssetName(Path));
        if(!Copy) { Status=TEXT("Mesh duplication failed."); return; }
        Copy->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
        FStaticMeshCompilingManager::Get().FinishCompilation({Copy});
        FString Error=MapMesh(Copy,Material.Get(),N,Choices);
        if(!Error.IsEmpty())
        {
            Copy->GetOutermost()->SetDirtyFlag(false);
            Copy->ClearFlags(RF_Public|RF_Standalone);
            Copy->MarkAsGarbage();
            Status=Error;
            return;
        }
        Publish(Copy);
        Browser().SyncBrowserToAssets(TArray<UObject*>{Copy});
        Status=TEXT("Created ")+Path+TEXT(". Save All to keep it. Original mesh unchanged.");
    }
    void Slider(FString Title,float FCell::*Value,float Max=1)
    {
        Row(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(Title))]
            +SHorizontalBox::Slot()[SNew(SSpinBox<float>).MinValue(0.f).MaxValue(Max)
                .Value_Lambda([this,Value](){return Cells[Active].*Value;})
                .OnValueChanged_Lambda([this,Value](float V){Cells[Active].*Value=V; Dirty=true;})]);
    }
    void Pick()
    {
        FColorPickerArgs Args;
        Args.InitialColor=Cells[Active].Color;
        Args.bUseAlpha=false;
        Args.bIsModal=true;
        Args.ParentWidget=AsShared();
        Args.OnColorCommitted=FOnLinearColorValueChanged::CreateSP(this,&SGlowPanel::SetColor);
        OpenColorPicker(Args);
    }
    void SetColor(FLinearColor C)
    {
        C.A=1;
        Cells[Active].Color=C.GetClamped();
        Dirty=true;
    }
    static constexpr int32 Pixels=576;
    bool ShowUV=true;
    TStrongObjectPtr<UTexture2D> Wire;
    FSlateBrush WireBrush;
    TArray<FIntPoint> Lines;
    void PaintUV()
    {
        if(!ShowUV || Lines.IsEmpty()) return;
        if(!Wire.IsValid())
        {
            Wire.Reset(UTexture2D::CreateTransient(Pixels,Pixels,PF_B8G8R8A8));
            Wire->NeverStream=true;
            Wire->SRGB=true;
            Wire->Filter=TF_Bilinear;
            WireBrush.SetResourceObject(Wire.Get());
            WireBrush.DrawAs=ESlateBrushDrawType::Image;
            WireBrush.ImageSize=FVector2D(288,288);
        }
        auto& Bulk=Wire->GetPlatformData()->Mips[0].BulkData;
        auto Data=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
        FMemory::Memzero(Data,Pixels*Pixels*sizeof(FColor));
        for(auto L : Lines)
        {
            const int32 X=L.X%Pixels,Y=L.X/Pixels;
            int32 DX=L.Y%Pixels-X,DY=L.Y/Pixels-Y;
            int32 Steps=FMath::Max(1,FMath::Max(FMath::Abs(DX),FMath::Abs(DY)));
            bool SelectedCell=(X*N/Pixels)+(Y*N/Pixels)*N==Active;
            FColor Ink=SelectedCell?FColor(45,255,237,255):FColor(255,255,255,225);
            for(int32 I=0; I<=Steps; ++I)
            {
                int32 U=X+FMath::RoundToInt(float(DX*I)/Steps);
                int32 V=Y+FMath::RoundToInt(float(DY*I)/Steps);
                int32 P=V*Pixels+U;
                for(int32 Offset : {-Pixels,-1,1,Pixels})
                    if(P+Offset>=0 && P+Offset<Pixels*Pixels && Data[P+Offset].A==0) Data[P+Offset]=FColor(0,0,0,165);
                Data[P]=Ink;
                if(SelectedCell && U+1<Pixels) Data[P+1]=Ink;
            }
        }
        Bulk.Unlock();
        Wire->UpdateResource();
    }
    void RefreshUV()
    {
        Lines.Reset();
        if(!ShowUV || !Source.IsValid() || !IsValid(Source.Get())) return;
        if(!Source->IsMeshDescriptionValid(0)) { Status=TEXT("No editable LOD0."); return; }
        auto D=Source->GetMeshDescription(0);
        if(!D) return;
        TMap<FVertexInstanceID,FVector2f> Points;
        FString Error=Layout(Source.Get(),*D,N,Choices,Points);
        if(!Error.IsEmpty()) { Status=Error; return; }
        auto Pixel=[](FVector2f P){
            return FMath::Clamp(int32(P.X*Pixels),0,Pixels-1)+Pixels*FMath::Clamp(int32(P.Y*Pixels),0,Pixels-1);
        };
        TSet<FIntPoint> Unique;
        for(auto T : D->Triangles().GetElementIDs())
        {
            auto V=D->GetTriangleVertexInstances(T);
            for(int32 I=0; I<3; ++I)
            {
                int32 A=Pixel(Points.FindChecked(V[I])),B=Pixel(Points.FindChecked(V[(I+1)%3]));
                Unique.Add(FIntPoint(FMath::Min(A,B),FMath::Max(A,B)));
            }
        }
        Lines=Unique.Array();
        PaintUV();
    }

    void Draw()
    {
        Body->ClearChildren();
        Row(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(TEXT("Palette"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",13))]
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Load selected material"),[this]{Load();})]);
        auto Sizes=SNew(SHorizontalBox);
        Sizes->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)[SNew(STextBlock).Text(Label(TEXT("New")))];
        for(int32 Size : {2,4,8})
        {
            Sizes->AddSlot().Padding(1,0)[SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4,5))
                .ButtonColorAndOpacity(Size==N?FLinearColor(.035f,.32f,.38f):FLinearColor(.16f,.16f,.16f))
                .Text(Label(FString::Printf(TEXT("%d × %d"),Size,Size)))
                .OnClicked_Lambda([this,Size]{Reset(Size); return FReply::Handled();})];
        }
        Row(Sizes);
        Row(SNew(SEditableTextBox).Text(Label(Name)).IsReadOnly(Material.IsValid())
            .OnTextChanged_Lambda([this](const FText& T){Name=T.ToString();}));
        auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(0));
        const FSlateBrush* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        for(int32 I=0; I<Cells.Num(); ++I)
        {
            Grid->AddSlot(I%N,I/N).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            [SNew(SButton).ButtonStyle(FAppStyle::Get(),"NoBorder").ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
                .ToolTipText_Lambda([this,I]{
                    if(!Cells.IsValidIndex(I)) return FText::GetEmpty();
                    return Label(FString::Printf(TEXT("Cell %d   %s   #%s"),I+1,*Cells[I].Name,*Cells[I].Color.ToFColor(true).ToHex().Left(6)));
                })
                .OnClicked_Lambda([this,I]{Active=I; PaintUV(); Draw(); return FReply::Handled();})
                [SNew(SBorder).Padding(I==Active?1:0).BorderImage(White).BorderBackgroundColor(FLinearColor::Black)
                    [SNew(SBorder).Padding(I==Active?2:0).BorderImage(White).BorderBackgroundColor(FLinearColor::White)
                        [SNew(SBorder).Padding(0).BorderImage(White)
                            .BorderBackgroundColor_Lambda([this,I]{return FSlateColor(Cells.IsValidIndex(I)?Cells[I].Color:FLinearColor::Black);})]
                    ]
                ]
            ];
        }
        Row(SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            .HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(288).HeightOverride(288)
                [SNew(SOverlay)
                    +SOverlay::Slot()[Grid]
                    +SOverlay::Slot()[SNew(SImage).Image(&WireBrush)
                        .Visibility_Lambda([this]{return ShowUV && !Lines.IsEmpty()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})]
                ]]);
        Row(SNew(SCheckBox).IsChecked_Lambda([this]{return ShowUV?ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
            .OnCheckStateChanged_Lambda([this](ECheckBoxState State){ShowUV=State==ECheckBoxState::Checked; RefreshUV();})
            [SNew(STextBlock).Text(Label(TEXT("Show UV Overlay   ·   LOD 0")))]);
        Row(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
                [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",11)).Text(Label(FString::Printf(TEXT("Cell %02d"),Active+1)))]
            +SHorizontalBox::Slot()[SNew(SEditableTextBox).Text(Label(Cells[Active].Name)).HintText(Label(TEXT("Cell name")))
                .OnTextChanged_Lambda([this](const FText& T){Cells[Active].Name=T.ToString(); Dirty=true;})]);
        Row(SNew(SButton).ContentPadding(FMargin(5,4)).HAlign(HAlign_Fill)
            .OnClicked_Lambda([this]{Pick();return FReply::Handled();})
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[SNew(SColorBlock).Size(FVector2D(36,18)).Color_Lambda([this]{return Cells[Active].Color;})]
                +SHorizontalBox::Slot().VAlign(VAlign_Center)[SNew(STextBlock).Text(Label(TEXT("Base Color")))]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text_Lambda([this]{return Label(TEXT("#")+Cells[Active].Color.ToFColor(true).ToHex().Left(6));})]]);
        Slider(TEXT("Metallic"),&FCell::Metal);
        Slider(TEXT("Roughness"),&FCell::Rough);
        Slider(TEXT("Specular"),&FCell::Spec);
        Slider(TEXT("Emissive intensity"),&FCell::Glow,10);
        Row(Button(Material.IsValid()?TEXT("Apply to all users of this palette"):TEXT("Create palette assets"),[this]{Apply();}));
        Heading(TEXT("Mesh assignment"));
        Row(Button(TEXT("Use selected Static Mesh"),[this]{SelectMesh();}));
        if(!Source.IsValid() || Choices.Num()!=Source->GetStaticMaterials().Num()) return;
        Row(SNew(STextBlock).Text(Label(Source->GetName())));
        Row(Button(TEXT("Assign active cell to entire mesh"),[this]{Choices.Init(Active,Choices.Num()); RefreshUV();}));
        Row(SNew(STextBlock).AutoWrapText(true).Text(Label(TEXT("Opaque palette only. Replaces source shading on the copy. Requires free UV2."))));
        Row(Button(TEXT("Create single-slot copy"),[this]{Generate();}));
        Row(SNew(STextBlock).Text(Label(TEXT("Click a source slot to assign the active cell."))));
        for(int32 I=0; I<Choices.Num(); ++I)
        {
            FString Slot=FString::Printf(TEXT("%d   %s"),I,*Source->GetStaticMaterials()[I].MaterialSlotName.ToString());
            Row(SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SColorBlock).Size(FVector2D(28,20)).Color_Lambda([this,I]{return Choices.IsValidIndex(I)?Cells[Choices[I]].Color:FLinearColor::Black;})]
                +SHorizontalBox::Slot()[SNew(SButton).OnClicked_Lambda([this,I]{Choices[I]=Active; RefreshUV(); return FReply::Handled();})
                    .Text_Lambda([this,I,Slot]{if(!Choices.IsValidIndex(I)) return FText::GetEmpty(); return Label(Slot+FString::Printf(TEXT("    >    %d  "),Choices[I]+1)+Cells[Choices[I]].Name);})]);
        }
    }
public:
    SLATE_BEGIN_ARGS(SGlowPanel) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&)
    {
        ChildSlot[SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(12,8)[SNew(STextBlock).AutoWrapText(true)
                .Text_Lambda([this]{return Label((Dirty?FString(TEXT("Unapplied edits  |  ")):FString())+Status);})]
            +SVerticalBox::Slot().FillHeight(1)[SNew(SScrollBox)
                +SScrollBox::Slot().Padding(12,4)[SAssignNew(Body,SVerticalBox)]]];
        Reset(4);
    }
};

TSharedRef<SWidget> CreatePalettePanel()
{
    return SNew(SGlowPanel);
}
}
