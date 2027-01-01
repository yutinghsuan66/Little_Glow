#include "PaletteInternal.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"

namespace MaterialPaletteEditor
{
static const FName TabId("MaterialPaletteEditor");

class FModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if(IsRunningCommandlet()) return;
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabId,FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&){
            return SNew(SDockTab).TabRole(ETabRole::NomadTab)[CreatePalettePanel()];
        })).SetDisplayName(Label(TEXT("Material Palette Editor"))).SetMenuType(ETabSpawnerMenuType::Hidden);
        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FModule::Menu));
    }
    void Menu()
    {
        FToolMenuOwnerScoped Owner(this);
        auto Menu=UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
        Menu->FindOrAddSection("LittleGlow").AddMenuEntry(TabId,Label(TEXT("Material Palette Editor")),Label(TEXT("Edit shared palettes and generate single-slot meshes")),FSlateIcon(),
            FUIAction(FExecuteAction::CreateLambda([]{FGlobalTabmanager::Get()->TryInvokeTab(TabId);})));
    }
    virtual void ShutdownModule() override
    {
        if(IsRunningCommandlet()) return;
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TabId);
    }
};
}
IMPLEMENT_MODULE(MaterialPaletteEditor::FModule,MaterialPaletteEditor)
