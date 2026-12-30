#include "PartnerPanel.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Colors/SColorBlock.h"

class FCartyxPartner : public IModuleInterface
{
    FTSTicker::FDelegateHandle Handle,Checks;
    FDelegateHandle ViewportHandle;
    TWeakObjectPtr<UGameViewportClient> View;
    TSharedPtr<Crew::SPartnerPanel> Panel;
    TSharedPtr<SWidget> StartupCover;
    bool WorldBound=false;

    bool ShouldInterceptStartup() const
    {
        if (IsRunningCommandlet()||FParse::Param(FCommandLine::Get(),TEXT("DockFit"))) return false;
        const FString Cmd(FCommandLine::Get());
        return Cmd.Contains(TEXT("BostonChapter")) && !Cmd.Contains(TEXT("--editor"));
    }

    void ShieldViewport()
    {
        if (!ShouldInterceptStartup()||!GEngine||!GEngine->GameViewport) return;
        View=GEngine->GameViewport;
        View->bDisableWorldRendering=true;
        if (!StartupCover.IsValid()&&!Panel.IsValid())
        {
            StartupCover=SNew(SColorBlock).Color(FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("070d18"))));
            View->AddViewportWidgetContent(StartupCover.ToSharedRef(),101);
        }
    }

    void RemoveCover()
    {
        if (StartupCover.IsValid()&&View.IsValid())
            View->RemoveViewportWidgetContent(StartupCover.ToSharedRef());
        StartupCover.Reset();
    }

    bool Mount(float)
    {
        if (!GEngine||!GEngine->GameViewport) return true;
        View=GEngine->GameViewport;
        if (ShouldInterceptStartup()&&!Panel.IsValid())
        {
            // Keep world rendering off from frame 0 so the Boston dock never flashes before the Title Screen.
            View->bDisableWorldRendering=true;
            Panel=SNew(Crew::SPartnerPanel).Visibility(EVisibility::Visible);
            if (!Panel->Ready)
            {
                UE_LOG(LogTemp,Error,TEXT("Cartyx creator could not load the catalog or artwork"));
                RemoveCover();
                View->bDisableWorldRendering=false;
                Panel.Reset();
                return false;
            }
            View->AddViewportWidgetContent(Panel.ToSharedRef(),100);
            RemoveCover();
            FSlateApplication::Get().SetKeyboardFocus(Panel);
        }
        UWorld* World=View->GetWorld();
        if (!World||!World->HasBegunPlay()||!World->GetFirstPlayerController()) return true;
        if (!World->GetMapName().EndsWith(TEXT("BostonChapter")))
        {
            RemoveCover();
            if (Panel.IsValid())
            {
                View->RemoveViewportWidgetContent(Panel.ToSharedRef());
                Panel.Reset();
            }
            View->bDisableWorldRendering=false;
            return false;
        }
        if (!Panel.IsValid())
        {
            Panel=SNew(Crew::SPartnerPanel).Visibility(EVisibility::Visible);
            if (!Panel->Ready)
            {
                UE_LOG(LogTemp,Error,TEXT("Cartyx creator could not load the catalog or artwork"));
                RemoveCover();
                Panel.Reset();
                return false;
            }
            View->AddViewportWidgetContent(Panel.ToSharedRef(),100);
            View->bDisableWorldRendering=true;
            RemoveCover();
        }
        Panel->BindWorld(World);
        WorldBound=true;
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
        if (IsRunningCommandlet()) return;
        ViewportHandle=UGameViewportClient::OnViewportCreated().AddRaw(this,&FCartyxPartner::ShieldViewport);
        ShieldViewport();
        Handle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FCartyxPartner::Mount));
    }
    void ShutdownModule() override
    {
        UGameViewportClient::OnViewportCreated().Remove(ViewportHandle);
        FTSTicker::GetCoreTicker().RemoveTicker(Handle);
        FTSTicker::GetCoreTicker().RemoveTicker(Checks);
        RemoveCover();
        if (Panel.IsValid()&&View.IsValid())
        {
            View->RemoveViewportWidgetContent(Panel.ToSharedRef());
            View->bDisableWorldRendering=false;
        }
        Panel.Reset();
    }
};
IMPLEMENT_MODULE(FCartyxPartner,CartyxPartner)
