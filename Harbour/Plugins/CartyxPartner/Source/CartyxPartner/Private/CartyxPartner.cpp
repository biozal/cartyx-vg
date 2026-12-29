#include "PartnerPanel.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"

class FCartyxPartner : public IModuleInterface
{
    FTSTicker::FDelegateHandle Handle;
    TWeakObjectPtr<UGameViewportClient> View;
    TSharedPtr<SWidget> Root;
    bool Mount(float)
    {
        if (!GEngine||!GEngine->GameViewport) return true;
        View=GEngine->GameViewport;
        UWorld* World=View->GetWorld();
        if (!World||!World->HasBegunPlay()||!World->GetFirstPlayerController()) return true;
        if (!World->GetMapName().EndsWith(TEXT("BostonChapter"))) return false;
        auto Panel=SNew(Crew::SPartnerPanel);
        if (!Panel->Ready)
        {
            UE_LOG(LogTemp,Error,TEXT("Cartyx creator could not load the catalog or artwork"));
            return false;
        }
        Root=SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(1360).HeightOverride(850)[Panel]];
        View->AddViewportWidgetContent(Root.ToSharedRef(),100);
        View->bDisableWorldRendering=true;
        auto* PC=World->GetFirstPlayerController();
        PC->bShowMouseCursor=true;
        PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        FSlateApplication::Get().SetKeyboardFocus(Panel);
        UE_LOG(LogTemp,Display,TEXT("Cartyx - Name We Carry | Long Wharf ready"));
        return false;
    }
    void StartupModule() override
    {
        if (!IsRunningCommandlet()) Handle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FCartyxPartner::Mount));
    }
    void ShutdownModule() override
    {
        FTSTicker::GetCoreTicker().RemoveTicker(Handle);
        if (Root&&View.IsValid())
        {
            View->RemoveViewportWidgetContent(Root.ToSharedRef());
            View->bDisableWorldRendering=false;
        }
        Root.Reset();
    }
};
IMPLEMENT_MODULE(FCartyxPartner,CartyxPartner)
