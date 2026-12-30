#include "PartnerPanel.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"

class FCartyxPartner : public IModuleInterface
{
    FTSTicker::FDelegateHandle Handle,Checks;
    TWeakObjectPtr<UGameViewportClient> View;
    TSharedPtr<SWidget> Root;
    bool Mount(float)
    {
        if (!GEngine||!GEngine->GameViewport) return true;
        View=GEngine->GameViewport;
        UWorld* World=View->GetWorld();
        if (!World||!World->HasBegunPlay()||!World->GetFirstPlayerController()) return true;
        if (!World->GetMapName().EndsWith(TEXT("BostonChapter"))) return false;
        auto Panel=SNew(Crew::SPartnerPanel).Visibility(EVisibility::Visible);
        if (!Panel->Ready)
        {
            UE_LOG(LogTemp,Error,TEXT("Cartyx creator could not load the catalog or artwork"));
            return false;
        }
        Root=Panel;
        // SWidget::Tick runs inside paint, before Slate registers this widget
        // in the hit-test grid. Send test input between complete Slate frames.
        if (FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))||FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))||FParse::Param(FCommandLine::Get(),TEXT("TitleTest")))
        {
            Checks=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak=Panel.ToWeakPtr()](float)
            {
                if (auto UI=Weak.Pin()) { UI->TestStep();return true; }
                return false;
            }));
        }
        View->AddViewportWidgetContent(Root.ToSharedRef(),100);
        View->bDisableWorldRendering=true;
        if (FParse::Param(FCommandLine::Get(),TEXT("DockFit"))&&!Panel->StartStreet(false))
        {
            UE_LOG(LogTemp,Error,TEXT("Dock preview failed. Use Preview Dock.command to export the review poses first."));
            FPlatformMisc::RequestExit(false);
            return false;
        }
        auto* PC=World->GetFirstPlayerController();
        PC->bShowMouseCursor=true;
        PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        FSlateApplication::Get().SetKeyboardFocus(Panel);
        int32 Width=0,Height=0;
        PC->GetViewportSize(Width,Height);
        UE_LOG(LogTemp,Display,TEXT("Cartyx | Episode 1 - Gaa-wanishingig Abinoojiinyag ready, viewport %dx%d"),Width,Height);
        return false;
    }
    void StartupModule() override
    {
        if (!IsRunningCommandlet()) Handle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FCartyxPartner::Mount));
    }
    void ShutdownModule() override
    {
        FTSTicker::GetCoreTicker().RemoveTicker(Handle);
        FTSTicker::GetCoreTicker().RemoveTicker(Checks);
        if (Root&&View.IsValid())
        {
            View->RemoveViewportWidgetContent(Root.ToSharedRef());
            View->bDisableWorldRendering=false;
        }
        Root.Reset();
    }
};
IMPLEMENT_MODULE(FCartyxPartner,CartyxPartner)
