#include "PartnerPanel.h"
#include "PartnerSky.h"
#include "PartnerChunkExplorer.h"
#include "Camera/CameraActor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"
#include "Widgets/Colors/SColorBlock.h"

class FCartyxPartner : public IModuleInterface
{
    FTSTicker::FDelegateHandle Handle,Checks,ChunkShotHandle;
    FDelegateHandle ViewportHandle,TearDownHandle;
    TWeakObjectPtr<UGameViewportClient> View;
    TWeakObjectPtr<UWorld> MountedWorld;
    TSharedPtr<Crew::SPartnerPanel> Panel;
    TSharedPtr<Crew::SChunkExplorerOverlay> ChunkExplorer;
    TSharedPtr<SWidget> StartupCover;
    TSharedPtr<Crew::FSkyState> ChunkSky;
    TArray<TWeakObjectPtr<ACameraActor>> ChunkCams;
    int32 ChunkShotFrame = 0;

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
        FTSTicker::GetCoreTicker().RemoveTicker(ChunkShotHandle);
        ChunkShotHandle.Reset();
        ChunkSky.Reset();
        ChunkCams.Reset();
        if (Panel.IsValid()&&View.IsValid())
            View->RemoveViewportWidgetContent(Panel.ToSharedRef());
        Panel.Reset();
        if (ChunkExplorer.IsValid())
        {
            ChunkExplorer->UnregisterInput();
            if (View.IsValid()) View->RemoveViewportWidgetContent(ChunkExplorer.ToSharedRef());
        }
        ChunkExplorer.Reset();
        MountedWorld.Reset();
    }

    void StartChunkShowcase(UWorld* World)
    {
        ChunkSky = MakeShared<Crew::FSkyState>();
        ChunkSky->Init(World);
        ChunkSky->SetPreset(Crew::ESkyPhase::Day, Crew::ECloudMode::Partly, Crew::EWeatherMode::Dry, true);
        ChunkCams.Reset();
        for (TActorIterator<ACameraActor> It(World); It; ++It)
        {
#if WITH_EDITOR
            const FString Label = It->GetActorLabel();
#else
            const FString Label = It->GetName();
#endif
            if (Label.StartsWith(TEXT("Cam_")))
            {
                ChunkCams.Add(*It);
            }
        }
        ChunkCams.Sort([](const TWeakObjectPtr<ACameraActor>& A, const TWeakObjectPtr<ACameraActor>& B)
        {
            if (!A.IsValid() || !B.IsValid()) return A.IsValid();
#if WITH_EDITOR
            return A->GetActorLabel() < B->GetActorLabel();
#else
            return A->GetName() < B->GetName();
#endif
        });
        ChunkShotFrame = 0;
        if (APlayerController* PC0 = World->GetFirstPlayerController())
        {
            if (APawn* P = PC0->GetPawn())
            {
                P->SetActorHiddenInGame(true);
                P->SetActorEnableCollision(false);
            }
        }
        // Apply exact Octopath Traveler II Pop-Up Book Tilt-Shift + Vignette to every preview camera!
        for (const auto& C : ChunkCams)
        {
            if (!C.IsValid()) continue;
            if (auto* CC = C->GetCameraComponent())
            {
                CC->PostProcessBlendWeight = 1.0f;
                CC->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
                CC->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
                CC->PostProcessSettings.bOverride_DepthOfFieldSensorWidth = true;
                CC->PostProcessSettings.bOverride_VignetteIntensity = true;
                CC->PostProcessSettings.DepthOfFieldFstop = 2.4f;
                CC->PostProcessSettings.DepthOfFieldSensorWidth = 36.0f;
                CC->PostProcessSettings.DepthOfFieldFocalDistance = 3100.0f;
                CC->PostProcessSettings.VignetteIntensity = 0.48f;
            }
        }
        // Spawn Adam sprite at each camera's focal point so verification renders prove exact character-to-building scale!
        TWeakObjectPtr<AStaticMeshActor> ShotAdam;
        TWeakObjectPtr<AStaticMeshActor> ShotShadow;
        {
            auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
            auto* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Study/M_ChapterTraveler.M_ChapterTraveler"));
            auto* Shade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Study/M_BootShadow.M_BootShadow"));
            static Crew::FPicture ShotSheet;
            if (Plane && Paint && Shade && Crew::FNeighbors::Cast(ShotSheet, 1, 0) && ShotSheet.Texture.IsValid())
            {
                Paint->EnsureIsComplete();
                if (auto* MID = UMaterialInstanceDynamic::Create(Paint, World))
                {
                    MID->SetTextureParameterValue(TEXT("Strip"), ShotSheet.Texture.Get());
                    MID->SetScalarParameterValue(TEXT("Columns"), 4.f);
                    MID->SetScalarParameterValue(TEXT("Rows"), ShotSheet.Texture->GetSizeY() / 272.f);
                    MID->SetScalarParameterValue(TEXT("Width"), 204.f);
                    MID->SetScalarParameterValue(TEXT("Height"), 204.f);
                    MID->SetScalarParameterValue(TEXT("Frame"), 0.f);
                    FActorSpawnParameters SP;
                    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                    if (auto* Body = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(-1550, 0, 100), FRotator(90.f, 0.f, 0.f), SP))
                    {
                        auto* C = Body->GetStaticMeshComponent();
                        C->SetMobility(EComponentMobility::Movable);
                        C->SetStaticMesh(Plane);
                        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        C->SetMaterial(0, MID);
                        C->SetCastShadow(true);
                        C->SetBoundsScale(3.f);
                        Body->SetActorScale3D(FVector(2.04f, 2.04f, 0.01f));
                        ShotAdam = Body;
                    }
                    if (auto* Sh = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(-1550, 0, 4), FRotator::ZeroRotator, SP))
                    {
                        auto* C = Sh->GetStaticMeshComponent();
                        C->SetMobility(EComponentMobility::Movable);
                        C->SetStaticMesh(Plane);
                        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        C->SetMaterial(0, Shade);
                        C->SetCastShadow(false);
                        Sh->SetActorScale3D(FVector(0.76f, 0.66f, 0.01f));
                        ShotShadow = Sh;
                    }
                }
            }
        }
        UE_LOG(LogTemp, Display, TEXT("CHUNK1 showcase starting with %d cameras"), ChunkCams.Num());

        TWeakObjectPtr<UWorld> WeakWorld(World);
        ChunkShotHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this, WeakWorld, ShotAdam, ShotShadow](float Dt)
        {
            UWorld* W = WeakWorld.Get();
            if (!W || !ChunkSky.IsValid()) return false;
            APlayerController* PC = W->GetFirstPlayerController();
            if (!PC) return true;

            struct FChunkShotSpec { int32 CamIdx; Crew::ESkyPhase Phase; Crew::EWeatherMode Weather; const TCHAR* Suffix; int32 BoardDeckIdx; };
            static const FChunkShotSpec Specs[] = {
                {0, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,  TEXT("01_LongWharf_Day"),       -1},
                {1, Crew::ESkyPhase::Golden, Crew::EWeatherMode::Dry,  TEXT("02_IndiaWharf_Golden"),   -1},
                {2, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,  TEXT("03_StateStreet_Day"),     -1},
                {3, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,  TEXT("04_MarketPlaza_Day"),     -1},
                {4, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,  TEXT("05_SchoolStreet_Day"),    -1},
                {5, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,  TEXT("06_KingsChapel_Day"),     -1},
                {0, Crew::ESkyPhase::Golden, Crew::EWeatherMode::Dry,  TEXT("07_LongWharf_Golden"),    -1},
                {2, Crew::ESkyPhase::Dusk,   Crew::EWeatherMode::Rain, TEXT("08_StateStreet_RainDusk"),-1},
                {5, Crew::ESkyPhase::Dusk,   Crew::EWeatherMode::Dry,  TEXT("09_KingsChapel_Dusk"),    -1},
                {6, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,  TEXT("10_CustomHouse_Day"),     -1},
                {1, Crew::ESkyPhase::Golden, Crew::EWeatherMode::Dry,  TEXT("11_IndiaShip_Boarded"),    4},
                {0, Crew::ESkyPhase::Golden, Crew::EWeatherMode::Dry,  TEXT("12_LongWharfShip_Boarded"),0},
                {7, Crew::ESkyPhase::Golden, Crew::EWeatherMode::Dry,      TEXT("13_CentralWharf_Golden"),  -1},
                {2, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Snow,     TEXT("14_StateStreet_SnowDay"),  -1},
                {0, Crew::ESkyPhase::Dusk,   Crew::EWeatherMode::Downpour, TEXT("15_LongWharf_Downpour"),   -1},
                {2, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,      TEXT("16_StreetCutaway_Pads"),   -1},
                {8, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,      TEXT("17_TremontRow_Day"),       -1},
                {9, Crew::ESkyPhase::Day,    Crew::EWeatherMode::Dry,      TEXT("18_TremontTheatre_Day"),   -1},
            };

            const int32 Warmup = 45;
            const int32 Step = 32;
            if (ChunkShotFrame >= Warmup)
            {
                const int32 Local = ChunkShotFrame - Warmup;
                const int32 Idx = Local / Step;
                const int32 Sub = Local % Step;
                if (Idx < UE_ARRAY_COUNT(Specs))
                {
                    const auto& S = Specs[Idx];
                    if (ChunkCams.IsValidIndex(S.CamIdx) && ChunkCams[S.CamIdx].IsValid())
                    {
                        ACameraActor* Cam = ChunkCams[S.CamIdx].Get();
                        if (Sub == 0)
                        {
                            PC->SetViewTarget(Cam);
                            ChunkSky->SetPreset(S.Phase, Crew::ECloudMode::Partly, S.Weather, true);
                            double AX = 0.0, AY = 0.0, AZ = 0.0;
                            FVector CamLoc = Cam->GetActorLocation();
                            const auto& Decks = Crew::SChunkExplorerOverlay::BoardableDecks();
                            if (S.BoardDeckIdx >= 0 && Decks.IsValidIndex(S.BoardDeckIdx))
                            {
                                const auto& D = Decks[S.BoardDeckIdx];
                                AX = D.CenterX;
                                AY = D.CenterY;
                                AZ = D.DeckZ;
                                CamLoc = FVector(AX - 2950.0, AY, AZ + 1020.0);
                                Cam->SetActorLocationAndRotation(CamLoc, FRotator(-15.5f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
                            }
                            else
                            {
                                AX = CamLoc.X + 2950.0;
                                AY = CamLoc.Y;
                                AZ = Crew::SChunkExplorerOverlay::AnalyticalGroundZ(AX, AY);
                            }
                            if (ShotAdam.IsValid()) ShotAdam->SetActorLocation(FVector(AX, AY, AZ + 216.0 * 46.0 / 136.0 + 1.2), false, nullptr, ETeleportType::TeleportPhysics);
                            if (ShotShadow.IsValid()) ShotShadow->SetActorLocation(FVector(AX, AY, AZ + 3.0), false, nullptr, ETeleportType::TeleportPhysics);
                            if (auto* CamMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Study/MPC_Boston1840Cam.MPC_Boston1840Cam")))
                            {
                                UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC, TEXT("PlayerPos"),
                                    FLinearColor(float(AX), float(AY), float(AZ), 0.0f));
                                if (FCString::Strstr(S.Suffix, TEXT("StreetCutaway")) != nullptr)
                                {
                                    // Demonstrate full-street South cutaway (Row 1..3 dissolved -> architectural footprint pads!)
                                    UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC, TEXT("StreetCut"),
                                        FLinearColor(5860.f, 5860.f, 1.0f, 1.0f));
                                }
                                else
                                {
                                    UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC, TEXT("StreetCut"),
                                        FLinearColor(-99999.f, -99999.f, 0.f, 0.f));
                                }
                                if (S.BoardDeckIdx >= 0 && Decks.IsValidIndex(S.BoardDeckIdx))
                                {
                                    const auto& D = Decks[S.BoardDeckIdx];
                                    UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC, TEXT("ShipCut"),
                                        FLinearColor(float(D.CenterX), float(D.CenterY), float(D.DeckZ + D.SailCutOffset), 1.0f));
                                }
                                else
                                {
                                    UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC, TEXT("ShipCut"),
                                        FLinearColor(0.f, 0.f, 99999.f, 0.f));
                                }
                            }
                            if (auto* CC = Cam->GetCameraComponent())
                            {
                                CC->PostProcessSettings.DepthOfFieldFocalDistance = float(FVector::Distance(CamLoc, FVector(AX, AY, AZ + 100.0)));
                            }
                        }
                        ChunkSky->Tick(W, static_cast<double>(ChunkShotFrame) * 0.016, FMath::Clamp(Dt, 0.005f, 0.05f), Cam->GetActorLocation().Y, false);
                        {
                            const FVector CL = Cam->GetActorLocation();
                            ChunkSky->SetWeatherOrigin(FVector(CL.X + 2950.0, CL.Y, Crew::SChunkExplorerOverlay::AnalyticalGroundZ(CL.X + 2950.0, CL.Y)));
                        }
                        if (Sub == 26)
                        {
                            const FString Name = FString::Printf(TEXT("Chunk1_%s"), S.Suffix);
                            const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Agent") / Name + TEXT(".png"));
                            UE_LOG(LogTemp, Display, TEXT("CHUNK1 SHOT %s"), *Name);
                            FScreenshotRequest::RequestScreenshot(File, true, false);
                        }
                    }
                }
                else if (Sub == 12)
                {
                    UE_LOG(LogTemp, Display, TEXT("CHUNK1 showcase finished"));
                    FPlatformMisc::RequestExit(false);
                    return false;
                }
            }
            else if (ChunkCams.Num() > 0 && ChunkCams[0].IsValid())
            {
                PC->SetViewTarget(ChunkCams[0].Get());
                ChunkSky->Tick(W, 0.0, 0.016f, ChunkCams[0]->GetActorLocation().Y, false);
            }
            ++ChunkShotFrame;
            return true;
        }));
    }

    bool WatchWorld(float)
    {
        if (!GEngine||!GEngine->GameViewport) return true;
        View=GEngine->GameViewport;
        UWorld* World=View->GetWorld();
        if (!World||!World->HasBegunPlay()||!World->GetFirstPlayerController()) return true;

        // If OpenLevel switched worlds, cleanly tear down the old panel and mount on the new world.
        if (MountedWorld.IsValid() && MountedWorld.Get()==World && (Panel.IsValid() || ChunkExplorer.IsValid() || ChunkSky.IsValid())) return true;
        if (Panel.IsValid() || ChunkExplorer.IsValid() || ChunkSky.IsValid()) UnmountPanel();

        const FString MapName=World->GetMapName();
        if (!IsGameMap(MapName))
        {
            RemoveCover();
            View->bDisableWorldRendering=false;
            MountedWorld=World;
            if (MapName.Contains(TEXT("Boston1840")))
            {
                if (FParse::Param(FCommandLine::Get(),TEXT("Chunk1Shot")))
                {
                    StartChunkShowcase(World);
                }
                else
                {
                    ChunkExplorer=SNew(Crew::SChunkExplorerOverlay).Visibility(EVisibility::Visible);
                    View->AddViewportWidgetContent(ChunkExplorer.ToSharedRef(),100);
                    ChunkExplorer->BindWorld(World);
                    auto* PC=World->GetFirstPlayerController();
                    PC->bShowMouseCursor=true;
                    PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(ChunkExplorer).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
                    FSlateApplication::Get().SetKeyboardFocus(ChunkExplorer);
                    UE_LOG(LogTemp,Display,TEXT("Cartyx | %s interactive explorer ready"),*MapName);
                }
            }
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
