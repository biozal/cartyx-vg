#include "PartnerPanel.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Colors/SColorBlock.h"

class FCartyxPartner : public IModuleInterface
{
    FTSTicker::FDelegateHandle Handle,Checks;
    FDelegateHandle ViewportHandle,TearDownHandle;
    TWeakObjectPtr<UGameViewportClient> View;
    TWeakObjectPtr<UWorld> MountedWorld;
    TSharedPtr<Crew::SPartnerPanel> Panel;
    TSharedPtr<SWidget> StartupCover;

    bool IsTitleMap(const FString& MapName) const
    {
        return MapName.EndsWith(TEXT("TitleScreen"));
    }

    bool IsGameMap(const FString& MapName) const
    {
        return MapName.EndsWith(TEXT("TitleScreen")) || MapName.EndsWith(TEXT("BostonChapter"));
    }

    bool ShouldShieldStartup() const
    {
        if (IsRunningCommandlet()||FParse::Param(FCommandLine::Get(),TEXT("DockFit"))) return false;
        const FString Cmd(FCommandLine::Get());
        // Cover BOTH TitleScreen and BostonChapter from the very first frame with a clean midnight
        // curtain until the 3D scene has finished streaming/warming up — zero partial-ship flash!
        return !Cmd.Contains(TEXT("--editor"));
    }

    void ShieldViewport()
    {
        if (!ShouldShieldStartup()||!GEngine||!GEngine->GameViewport) return;
        View=GEngine->GameViewport;
        const FString Cmd(FCommandLine::Get());
        if (Cmd.Contains(TEXT("BostonChapter")) && !Cmd.Contains(TEXT("TitleScreen")))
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

    void UnmountPanel()
    {
        FTSTicker::GetCoreTicker().RemoveTicker(Checks);
        Checks.Reset();
        if (Panel.IsValid()&&View.IsValid())
            View->RemoveViewportWidgetContent(Panel.ToSharedRef());
        Panel.Reset();
        MountedWorld.Reset();
    }

    bool WatchWorld(float)
    {
        if (!GEngine||!GEngine->GameViewport) return true;
        View=GEngine->GameViewport;
        UWorld* World=View->GetWorld();
        if (!World||!World->HasBegunPlay()||!World->GetFirstPlayerController()) return true;

        // If OpenLevel switched worlds, cleanly tear down the old panel and mount on the new world.
        if (MountedWorld.IsValid() && MountedWorld.Get()==World && Panel.IsValid()) return true;
        if (Panel.IsValid()) UnmountPanel();

        const FString MapName=World->GetMapName();
        if (!IsGameMap(MapName))
        {
            RemoveCover();
            View->bDisableWorldRendering=false;
            MountedWorld=World;
            return true;
        }

        const bool OnTitle=IsTitleMap(MapName);
        Panel=SNew(Crew::SPartnerPanel).Visibility(EVisibility::Visible);
        if (!Panel->Ready)
        {
            UE_LOG(LogTemp,Error,TEXT("Cartyx could not load the catalog or artwork"));
            RemoveCover();
            View->bDisableWorldRendering=false;
            Panel.Reset();
            return false;
        }

        View->AddViewportWidgetContent(Panel.ToSharedRef(),100);
        View->bDisableWorldRendering=!OnTitle;
        RemoveCover();
        MountedWorld=World;
        Panel->BindWorld(World);

        if (FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))||FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))||FParse::Param(FCommandLine::Get(),TEXT("TitleTest")))
        {
            Checks=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak=Panel.ToWeakPtr()](float)
            {
                if (auto UI=Weak.Pin()) { UI->TestStep();return true; }
                return false;
            }));
        }

        if (!OnTitle && FParse::Param(FCommandLine::Get(),TEXT("DockFit")) && !Panel->StartStreet(false))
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
        UE_LOG(LogTemp,Display,TEXT("Cartyx | %s ready, viewport %dx%d"),*MapName,Width,Height);
        return true;
    }

    void OnWorldTearDown(UWorld* World)
    {
        if (MountedWorld.IsValid() && MountedWorld.Get()==World)
        {
            UnmountPanel();
        }
    }

    void StartupModule() override
    {
        if (IsRunningCommandlet()) return;
        ViewportHandle=UGameViewportClient::OnViewportCreated().AddRaw(this,&FCartyxPartner::ShieldViewport);
        TearDownHandle=FWorldDelegates::OnWorldBeginTearDown.AddRaw(this,&FCartyxPartner::OnWorldTearDown);
        ShieldViewport();
        Handle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FCartyxPartner::WatchWorld));
    }

    void ShutdownModule() override
    {
        UGameViewportClient::OnViewportCreated().Remove(ViewportHandle);
        FWorldDelegates::OnWorldBeginTearDown.Remove(TearDownHandle);
        FTSTicker::GetCoreTicker().RemoveTicker(Handle);
        RemoveCover();
        UnmountPanel();
        if (View.IsValid()) View->bDisableWorldRendering=false;
    }
};
IMPLEMENT_MODULE(FCartyxPartner,CartyxPartner)
