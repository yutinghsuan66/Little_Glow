#include "TitleDesignToolLibrary.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "ScopedTransaction.h"
#include "UObject/UnrealType.h"

bool UTitleDesignToolLibrary::EnsureTutorialCanvas(UWidgetBlueprint* Blueprint)
{
    if (!Blueprint || !Blueprint->WidgetTree) return false;
    if (Blueprint->WidgetTree->RootWidget)
        return Blueprint->WidgetTree->RootWidget->IsA<UCanvasPanel>();
    Blueprint->Modify();
    Blueprint->WidgetTree->Modify();
    Blueprint->WidgetTree->RootWidget = Blueprint->WidgetTree->ConstructWidget<UCanvasPanel>(
        UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    return true;
}

bool UTitleDesignToolLibrary::ApplyLittleGlowLogo()
{
    auto* Blueprint=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/UI/WBP_TitleScreen.WBP_TitleScreen"));
    auto* Base=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Title_L.Title_L"));
    auto* Glow=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Title_L2.Title_L2"));
    if(!Blueprint || !Blueprint->WidgetTree || !Base || !Glow) return false;
    UWidgetTree* Tree=Blueprint->WidgetTree;
    auto* Canvas=Cast<UCanvasPanel>(Tree->RootWidget);
    auto* Menu=Cast<UVerticalBox>(Tree->FindWidget(TEXT("W_Menu")));
    auto* Artwork=Cast<UOverlay>(Tree->FindWidget(TEXT("TitleArtwork")));
    auto* Image=Cast<UImage>(Tree->FindWidget(TEXT("TitleImage")));
    auto* Blink=Cast<UImage>(Tree->FindWidget(TEXT("TwinkleStar")));
    if(!Canvas || !Menu || !Artwork || !Image || !Blink) return false;
    // The widget blueprint template exposes focusability as a reflected editor property.
    const FBoolProperty* IsFocusableProperty = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable"));
    if (!IsFocusableProperty) return false;
    const FScopedTransaction Transaction(NSLOCTEXT("TitleDesign","ReferenceLayout","Apply title reference layout"));
    Blueprint->Modify(); Tree->Modify(); Canvas->Modify(); Menu->Modify(); Artwork->Modify();
    auto* Frame=Cast<UScaleBox>(Tree->FindWidget(TEXT("TitleLogoFrame")));
    if(!Frame)
    {
        Frame=Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(),TEXT("TitleLogoFrame"));
        Artwork->RemoveFromParent();
        Frame->AddChild(Artwork);
        Canvas->AddChildToCanvas(Frame);
    }
    Frame->Modify(); Frame->SetStretch(EStretch::ScaleToFit);
    Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* FrameSlot=Cast<UCanvasPanelSlot>(Frame->Slot);
    FrameSlot->SetAnchors(FAnchors(.035f,.20f,.365f,.52f));
    FrameSlot->SetOffsets(FMargin(0)); FrameSlot->SetAutoSize(false);
    if(auto* ContentSlot=Cast<UScaleBoxSlot>(Artwork->Slot))
    {
        ContentSlot->SetHorizontalAlignment(HAlign_Left);
        ContentSlot->SetVerticalAlignment(VAlign_Top);
    }
    const FVector2D Size(Base->Source.GetSizeX(),Base->Source.GetSizeY());
    UImage* Images[]={Image,Blink}; UTexture2D* Textures[]={Base,Glow};
    for(int32 I=0;I<2;++I)
    {
        auto* Layer=Images[I]; Layer->Modify();
        Layer->SetBrushFromTexture(Textures[I],true);
        FSlateBrush Brush=Layer->GetBrush(); Brush.SetUVRegion(FBox2f(FVector2f(0,0),FVector2f(1,1)));
        Layer->SetBrush(Brush); Layer->SetDesiredSizeOverride(Size);
        Layer->SetColorAndOpacity(FLinearColor::White); Layer->SetRenderOpacity(1.f);
        Layer->SetVisibility(ESlateVisibility::HitTestInvisible);
        if(auto* Slot=Cast<UOverlaySlot>(Layer->Slot))
        {
            Slot->Modify(); Slot->SetPadding(FMargin(0));
            Slot->SetHorizontalAlignment(HAlign_Fill); Slot->SetVerticalAlignment(VAlign_Fill);
        }
    }
    if(auto* Slot=Cast<UCanvasPanelSlot>(Menu->Slot))
    {
        Slot->Modify(); Slot->SetAnchors(FAnchors(.155f,.558f));
        Slot->SetAlignment(FVector2D::ZeroVector); Slot->SetPosition(FVector2D::ZeroVector); Slot->SetAutoSize(true);
    }
    const TCHAR* Names[]={TEXT("NewGameButton"),TEXT("OptionsButton"),TEXT("QuitButton"),TEXT("BackButton"),TEXT("ApplyResolutionButton"),TEXT("W_KeepResolutionButton")};
    for(const TCHAR* Name:Names)
    {
        auto* Button=Cast<UButton>(Tree->FindWidget(Name)); if(!Button) continue;
        Button->Modify(); Button->SetBackgroundColor(FLinearColor::White); Button->SetColorAndOpacity(FLinearColor::White);
        IsFocusableProperty->SetPropertyValue_InContainer(Button, true);
        FButtonStyle Style=Button->GetStyle();
        Style.Normal.DrawAs=ESlateBrushDrawType::NoDrawType;
        Style.Hovered=Style.Normal; Style.Pressed=Style.Normal;
        Style.NormalPadding=FMargin(7.f,3.f); Style.PressedPadding=Style.NormalPadding;
        Button->SetStyle(Style);
        if(auto* Slot=Cast<UVerticalBoxSlot>(Button->Slot))
        {
            Slot->Modify(); Slot->SetHorizontalAlignment(HAlign_Left); Slot->SetVerticalAlignment(VAlign_Center);
            Slot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic)); Slot->SetPadding(FMargin(0,0,0,8));
        }
        if(auto* Label=Cast<UTextBlock>(Button->GetContent()))
        {
            Label->Modify(); Label->SetText(FText::FromString(Label->GetText().ToString().ToUpper()));
            Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),24)); Label->SetJustification(ETextJustify::Left);
            Label->SetColorAndOpacity(FLinearColor::White); Label->SetShadowOffset(FVector2D::ZeroVector);
            if(auto* Slot=Cast<UButtonSlot>(Label->Slot)) { Slot->SetPadding(FMargin(0)); Slot->SetHorizontalAlignment(HAlign_Left); }
        }
    }
    for(const TCHAR* Name:{TEXT("W_OptionsContainer"),TEXT("W_Tutorial")})
        if(auto* Widget=Tree->FindWidget(Name)) { Widget->Modify(); Widget->SetVisibility(ESlateVisibility::Collapsed); }
    Menu->SetVisibility(ESlateVisibility::Visible);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if(auto* CDO=Blueprint->GeneratedClass->GetDefaultObject())
        if(auto* Period=FindFProperty<FFloatProperty>(CDO->GetClass(),TEXT("StarTwinklePeriod")))
            Period->SetPropertyValue_InContainer(CDO,.2f);
    Blueprint->MarkPackageDirty();
    UE_LOG(LogTemp,Display,TEXT("TITLE_REFERENCE_APPLIED base=%dx%d glow=%dx%d period=0.2"),Base->Source.GetSizeX(),Base->Source.GetSizeY(),Glow->Source.GetSizeX(),Glow->Source.GetSizeY());
    return true;
}

#include "Animation/WidgetAnimation.h"
#include "MovieScene.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "K2Node_Event.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "EdGraphSchema_K2.h"
#include "EdGraph/EdGraph.h"

bool UTitleDesignToolLibrary::AddTitleStarTwinkleAnimation()
{
    auto* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/WBP_TitleScreen.WBP_TitleScreen"));
    if (!Blueprint || !Blueprint->WidgetTree) return false;
    auto* Star = Cast<UImage>(Blueprint->WidgetTree->FindWidget(TEXT("TwinkleStar")));
    UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
    if (!Star || !Graph) return false;
    const FName AnimationName(TEXT("StarTwinkle_UMG"));
    for (UWidgetAnimation* Existing : Blueprint->Animations)
        if (Existing && Existing->GetFName() == AnimationName)
        {
            for (UEdGraphNode* Node : Graph->Nodes)
                if (auto* Event = Cast<UK2Node_Event>(Node))
                    if (Event->EventReference.GetMemberName() == TEXT("Construct"))
                    {
                        Event->Modify();
                        Event->SetEnabledState(ENodeEnabledState::Enabled);
                        Event->NodeConnectionListChanged();
                    }
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
            FKismetEditorUtilities::CompileBlueprint(Blueprint);
            Blueprint->MarkPackageDirty();
            UE_LOG(LogTemp, Display, TEXT("TITLE_UMG_CONSTRUCT_ENABLED"));
            return Blueprint->Status != BS_Error;
        }

    const FScopedTransaction Transaction(NSLOCTEXT("TitleDesign", "StarTwinkle", "Create star twinkle UMG animation"));
    Blueprint->Modify(); Graph->Modify(); Star->Modify();
    Star->SetRenderOpacity(1.f);
    auto* Animation = NewObject<UWidgetAnimation>(Blueprint, AnimationName, RF_Transactional);
    Animation->SetDisplayLabel(TEXT("StarTwinkle_UMG"));
    auto* Scene = NewObject<UMovieScene>(Animation, AnimationName, RF_Transactional);
    Animation->MovieScene = Scene;
    Scene->SetDisplayRate(FFrameRate(30, 1));
    Scene->SetTickResolutionDirectly(FFrameRate(30, 1));
    Scene->SetPlaybackRange(0, 240);
    const FGuid Guid = Scene->AddPossessable(TEXT("TwinkleStar"), UImage::StaticClass());
    FWidgetAnimationBinding Binding;
    Binding.WidgetName = Star->GetFName();
    Binding.AnimationGuid = Guid;
    Animation->AnimationBindings.Add(Binding);
    auto* Track = Scene->AddTrack<UMovieSceneFloatTrack>(Guid);
    Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
    auto* Section = CastChecked<UMovieSceneFloatSection>(Track->CreateNewSection());
    Track->AddSection(*Section);
    Section->SetRange(TRange<FFrameNumber>::All());
    auto& Channel = Section->GetChannel();
    const int32 Frames[] = {0, 18, 45, 75, 96, 129, 156, 192, 216, 240};
    const float Opacity[] = {.65f, 1.f, .08f, .85f, .25f, 1.f, .10f, .90f, .25f, .65f};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Frames); ++I)
        Channel.AddCubicKey(FFrameNumber(Frames[I]), Opacity[I], RCTM_Auto);
    Blueprint->Animations.Add(Animation);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);

    UK2Node_Event* Construct = nullptr;
    for (UEdGraphNode* Node : Graph->Nodes)
        if (auto* Event = Cast<UK2Node_Event>(Node))
            if (Event->EventReference.GetMemberName() == TEXT("Construct")) Construct = Event;
    if (!Construct)
    {
        int32 Y = 1000;
        Construct = FKismetEditorUtilities::AddDefaultEventNode(Blueprint, Graph, TEXT("Construct"), UUserWidget::StaticClass(), Y);
    }
    if (!Construct) return false;
    Construct->SetEnabledState(ENodeEnabledState::Enabled);
    FGraphNodeCreator<UK2Node_VariableGet> GetCreator(*Graph);
    auto* Get = GetCreator.CreateNode();
    Get->VariableReference.SetSelfMember(AnimationName);
    Get->NodePosX = Construct->NodePosX + 240;
    Get->NodePosY = Construct->NodePosY + 170;
    GetCreator.Finalize();
    FGraphNodeCreator<UK2Node_CallFunction> PlayCreator(*Graph);
    auto* Play = PlayCreator.CreateNode();
    Play->SetFromFunction(UUserWidget::StaticClass()->FindFunctionByName(TEXT("PlayAnimation")));
    Play->NodePosX = Construct->NodePosX + 480;
    Play->NodePosY = Construct->NodePosY;
    PlayCreator.Finalize();
    Play->FindPinChecked(TEXT("NumLoopsToPlay"))->DefaultValue = TEXT("0");
    const auto* Schema = GetDefault<UEdGraphSchema_K2>();
    auto* Out = Construct->FindPinChecked(UEdGraphSchema_K2::PN_Then);
    const TArray<UEdGraphPin*> Previous = Out->LinkedTo;
    Out->BreakAllPinLinks();
    bool bConnected = Schema->TryCreateConnection(Out, Play->FindPinChecked(UEdGraphSchema_K2::PN_Execute));
    bConnected &= Schema->TryCreateConnection(Get->GetValuePin(), Play->FindPinChecked(TEXT("InAnimation")));
    for (auto* Next : Previous)
        bConnected &= Schema->TryCreateConnection(Play->FindPinChecked(UEdGraphSchema_K2::PN_Then), Next);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    Blueprint->MarkPackageDirty();
    UE_LOG(LogTemp, Display, TEXT("TITLE_UMG_TWINKLE_CREATED keys=10 duration=8s loops=0 connected=%d"), bConnected);
    return bConnected && Blueprint->Status != BS_Error;
}



#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_BlendListByBool.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "EdGraphSchema_K2.h"

FString UTitleDesignToolLibrary::ConfigureDogSwimming(bool bApply)
{
    auto* BP=LoadObject<UAnimBlueprint>(nullptr,TEXT("/Game/Characters/SpaceDog/ABP_SpaceDog_Float.ABP_SpaceDog_Float"));
    if(!BP) return TEXT("ERROR: no dog AnimBP");
    TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
    FString Report;
    UAnimGraphNode_Root* Root=nullptr;
    UK2Node_CallFunction* Press=nullptr;
    UAnimGraphNode_SequencePlayer* OriginalPlayer=nullptr;
    UAnimGraphNode_BlendListByBool* OriginalBlend=nullptr;
    UK2Node_VariableGet* PressGetter=nullptr;
    for(auto* G:Graphs) for(UEdGraphNode* N:G->Nodes)
    {
        Report+=G->GetName()+TEXT(" ")+N->GetClass()->GetName()+TEXT(" ")+N->GetNodeTitle(ENodeTitleType::ListView).ToString()+TEXT("\n");
        for(auto* P:N->Pins) Report+=TEXT("  ")+P->PinName.ToString()+TEXT("=")+P->DefaultValue+FString::Printf(TEXT(" links=%d\n"),P->LinkedTo.Num());
        if(auto* R=Cast<UAnimGraphNode_Root>(N)) Root=R;
        if(auto* B=Cast<UAnimGraphNode_BlendListByBool>(N)) OriginalBlend=B;
        if(auto* V=Cast<UK2Node_VariableGet>(N)) if(V->VariableReference.GetMemberName()==TEXT("Active Value")) PressGetter=V;
        if(auto* C=Cast<UK2Node_CallFunction>(N)) if(C->FunctionReference.GetMemberName()==TEXT("IsDogPressingDown")) Press=C;
        if(auto* S=Cast<UAnimGraphNode_SequencePlayer>(N)) OriginalPlayer=S;
        if(N->NodeComment==TEXT("Little Glow water animation")) return TEXT("Already configured\n")+Report;
    }
    if(!bApply) return Report;
    auto* Gentle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/SpaceDog/AN_SwimRelaxed.AN_SwimRelaxed"));
    auto* Active=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/SpaceDog/AN_SwimDown.AN_SwimDown"));
    auto* Fn=FindObject<UFunction>(nullptr,TEXT("/Script/LittleGlow.SpaceLightPawn:IsDogUnderwater"));
    if(!Root || !Press || !PressGetter || !OriginalBlend || !Gentle || !Active || !Fn) return TEXT("ERROR: missing root, press function, animation or water function\n")+Report;
    auto* OldPose=OriginalBlend->FindPin(TEXT("Pose"));
    auto* Input=OldPose && OldPose->LinkedTo.Num()==1?OldPose->LinkedTo[0]:nullptr;
    auto* Self=Press->FindPin(UEdGraphSchema_K2::PN_Self);
    if(!Input || Input->LinkedTo.Num()!=1 || !Self || Self->LinkedTo.IsEmpty()) return TEXT("ERROR: original graph links missing\n")+Report;
    auto* PawnPin=Self->LinkedTo[0];
    auto* PressSetter=Cast<UK2Node_VariableSet>(Press->GetReturnValuePin()->LinkedTo[0]->GetOwningNode());
    if(!PressSetter) return TEXT("ERROR: missing input setter");
    FEdGraphPinType BoolType;BoolType.PinCategory=UEdGraphSchema_K2::PC_Boolean;
    FBlueprintEditorUtils::AddMemberVariable(BP,TEXT("DogUnderwater"),BoolType,TEXT("false"));
    auto* Graph=OriginalBlend->GetGraph();auto* Schema=Graph->GetSchema();
    BP->Modify();Graph->Modify();
    auto Add=[&](UEdGraphNode* N,int X,int Y){N->GetGraph()->AddNode(N,false,false);N->CreateNewGuid();N->NodePosX=X;N->NodePosY=Y;N->PostPlacedNewNode();N->AllocateDefaultPins();};
    auto* P0=NewObject<UAnimGraphNode_SequencePlayer>(Graph);P0->Node.SetSequence(Gentle);P0->Node.SetLoopAnimation(true);Add(P0,400,600);
    auto* P1=NewObject<UAnimGraphNode_SequencePlayer>(Graph);P1->Node.SetSequence(Active);P1->Node.SetLoopAnimation(true);Add(P1,400,800);
    auto* Swim=NewObject<UAnimGraphNode_BlendListByBool>(Graph);Add(Swim,700,650);
    auto* EventGraph=Press->GetGraph();
    auto* Water=NewObject<UK2Node_CallFunction>(EventGraph);Water->SetFromFunction(Fn);Add(Water,1000,300);
    auto* WaterSet=NewObject<UK2Node_VariableSet>(EventGraph);WaterSet->VariableReference.SetSelfMember(TEXT("DogUnderwater"));Add(WaterSet,1300,100);
    auto* WaterGet=NewObject<UK2Node_VariableGet>(Graph);WaterGet->VariableReference.SetSelfMember(TEXT("DogUnderwater"));Add(WaterGet,850,1000);
    auto* Select=NewObject<UAnimGraphNode_BlendListByBool>(Graph);Add(Select,1050,250);Select->NodeComment=TEXT("Little Glow water animation");
    // Bool blend nodes use pose 0 for true, pose 1 for false.
    bool OK=true;
    auto Link=[&](UEdGraphPin* A,UEdGraphPin* B){if(!A||!B||!Schema->TryCreateConnection(A,B)) OK=false;};
    Link(P1->FindPin(TEXT("Pose")),Swim->FindPin(TEXT("BlendPose_0")));
    Link(P0->FindPin(TEXT("Pose")),Swim->FindPin(TEXT("BlendPose_1")));
    Link(PressGetter->FindPin(TEXT("Active Value")),Swim->FindPin(TEXT("bActiveValue")));
    Link(PawnPin,Water->FindPin(UEdGraphSchema_K2::PN_Self));
    Link(Water->GetReturnValuePin(),WaterSet->FindPin(TEXT("DogUnderwater")));
    Link(PressSetter->FindPin(UEdGraphSchema_K2::PN_Then),WaterSet->FindPin(UEdGraphSchema_K2::PN_Execute));
    Link(WaterGet->FindPin(TEXT("DogUnderwater")),Select->FindPin(TEXT("bActiveValue")));
    Link(Swim->FindPin(TEXT("Pose")),Select->FindPin(TEXT("BlendPose_0")));
    Link(OldPose,Select->FindPin(TEXT("BlendPose_1")));
    for(auto* N:{Swim,Select}) for(int I=0;I<2;++I) if(auto* P=N->FindPin(*FString::Printf(TEXT("BlendTime_%d"),I))) P->DefaultValue=N==Select?TEXT("0.8"):TEXT("0.55");
    // Retain the original animation pause/play-rate input in both new clips.
    if(OriginalPlayer) if(auto* Rate=OriginalPlayer->FindPin(TEXT("PlayRate")))
        for(auto* N:{P0,P1})
        {
            for(auto& Pin:N->ShowPinForProperties) if(Pin.PropertyName==TEXT("PlayRate")) Pin.bShowPin=true;
            N->ReconstructNode();
            if(auto* NewRate=N->FindPin(TEXT("PlayRate"))) { NewRate->DefaultValue=Rate->DefaultValue;for(auto* Source:Rate->LinkedTo) Link(Source,NewRate); }
        }
    if(!OK) return TEXT("ERROR: could not link swimming graph\n")+Report;
    Schema->BreakSinglePinLink(Input,OldPose);Link(Select->FindPin(TEXT("Pose")),Input);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
    return (OK && BP->Status!=BS_Error?TEXT("SUCCESS\n"):TEXT("ERROR: compilation\n"))+Report;
}
