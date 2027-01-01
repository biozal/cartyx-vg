#include "PartnerPanel.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/GameplayStatics.h"

namespace Crew
{
FLevelLaunch GLevelLaunch;

void SPartnerPanel::Construct(const FArguments& Args)
{
    World=(GEngine&&GEngine->GameViewport)?GEngine->GameViewport->GetWorld():nullptr;
    TitleWorldMode=World.IsValid()&&World->GetMapName().EndsWith(TEXT("TitleScreen"));
    TitleTest=FParse::Param(FCommandLine::Get(),TEXT("TitleTest"));
    Test=TitleTest||FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))||FParse::Param(FCommandLine::Get(),TEXT("SkyTest"));
    FString ThemeArg;
    if (FParse::Value(FCommandLine::Get(),TEXT("TitleTheme="),ThemeArg))
        UseEpisode3Theme=ThemeArg.Equals(TEXT("ep3"),ESearchCase::IgnoreCase)||ThemeArg.Equals(TEXT("castle"),ESearchCase::IgnoreCase);
    PadAttached=FSlateApplication::Get().IsGamepadAttached();
    PadActive=PadAttached&&!Test;
    UE_LOG(LogTemp,Display,TEXT("Boston gamepad at startup: %s"),PadAttached?TEXT("connected"):TEXT("none"));
    Street.DockPreview=FParse::Param(FCommandLine::Get(),TEXT("DockFit"));
    if (Street.DockPreview&&!Test)
    {
        int32 Face=1;
        if (FParse::Value(FCommandLine::Get(),TEXT("DockFace="),Face))
            Street.ResidentFace=FMath::Clamp(Face,1,4)-1;
        Street.InspectFit=FParse::Param(FCommandLine::Get(),TEXT("DockZoom"));
        UE_LOG(LogTemp,Display,TEXT("Dock study face %d, close view %d"),Street.ResidentFace+1,int(Street.InspectFit));
    }
    if (TitleTest && GLevelLaunch.TitleTestPhase==0)
    {
        IFileManager::Get().DeleteDirectory(*FSaveStore::SlotsDir(),false,true);
        IFileManager::Get().Delete(*FGameSettings::SettingsPath(),false,true,true);
    }
    Settings.Load();
    Settings.Apply(World.Get(),false);

    if (!Sheet.Init() || !Art.Dock.Load(TEXT("LongWharf.png")) ||
        !Art.Companion[0].Load(TEXT("Quay/Boston/portrait-guide.png")) ||
        !Art.Companion[1].Load(TEXT("Quay/Boston/portrait-joey.png")) ||
        !Art.Companion[2].Load(TEXT("Quay/Boston/portrait-sandra.png"))) return;

    const bool WordmarkOk=Art.TitleWordmark.Load(TEXT("Title/TitleWordmark.png"));
    // Real in-game full-body Boston cast & ship crew with Figure.hlsl normal packing:
    //   0 = Adam (1), 1 = Sandra (3), 2 = Joey (2),
    //   3 = Helmsman (32), 4 = Rigging Sailor (30), 5 = Swabbing Sailor (31), 6 = Foremast Sailor (33)
    static constexpr int TitleCastIds[FArt::TitleCrewCount]={1,3,2,32,30,31,33};
    bool CrewOk=true;
    for (int I=0;I<FArt::TitleCrewCount;++I)
        CrewOk=CrewOk && FNeighbors::Cast(Art.TitleCrew[I],TitleCastIds[I],0);
    Art.HasEp1TitleArt=WordmarkOk && CrewOk;
    Art.HasEp3TitleArt=WordmarkOk &&
                       Art.Ep3CastleBackdrop.Load(TEXT("Title/Episode3/TitleBackdrop.png")) &&
                       Art.Ep3Bats.Load(TEXT("Title/Episode3/TitleBats.png"));
    LoadCreditsData();
    RefreshSaves();

    Existing=!Street.DockPreview&&!Test&&(!Saves.IsEmpty()||IFileManager::Get().FileExists(*SavePath()));
    if (Existing && !Saves.IsEmpty())
    {
        if (FSaveStore::LoadSlot(Saves[0].FilePath,Sheet))
        {
            SavedSpecies=Sheet.P.Species; SavedClass=Sheet.P.CharacterClass; SavedLook=Sheet.P.Look;
        }
        else Warning=TEXT("Could not read your save. It will only be replaced if you confirm.");
    }
    else if (Existing && Sheet.Load())
    {
        SavedSpecies=Sheet.P.Species; SavedClass=Sheet.P.CharacterClass; SavedLook=Sheet.P.Look;
    }
    if ((Test&&!TitleTest)||Street.DockPreview) Sheet.P.Name=TEXT("Rowan");
    Ready=Art.Compose(Sheet,Facing);
    FFileHelper::LoadFileToString(License,*Resource(TEXT("SRD.txt")));
    ChildSlot[SNew(SConstraintCanvas)
        +SConstraintCanvas::Slot().Anchors(FAnchors(0,0)).Alignment(FVector2D(0,0)).Offset(FMargin(698,212,410,39))
        [
            SAssignNew(NameBox,SEditableText)
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",17))
            .ColorAndOpacity(Paper).HintText(FText::FromString(TEXT("Enter your name")))
            .Text(FText::FromString(Sheet.P.Name))
            .SelectAllTextWhenFocused(true)
            .OnTextChanged_Lambda([this](const FText& Text)
            {
                Sheet.P.Name=Text.ToString();
                Warning=Sheet.P.Name.Len()>24?TEXT("Use a name of up to 24 characters."):TEXT("");
            })
            .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type Why)
            {
                if (Why==ETextCommit::OnEnter) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
            })
        ]];
    Change(0);
    // Real game boots straight into the animated Title Screen.
    // Legacy chapter/sky/dock automated tests still enter the creator directly.
    if (TitleTest || (!Test && !Street.DockPreview))
    {
        OpenScreen(EGameScreen::Title);
    }
    else
    {
        Screen=EGameScreen::Creator;
    }
}
void SPartnerPanel::BindWorld(UWorld* InWorld)
{
    World=InWorld;
    TitleWorldMode=World.IsValid()&&World->GetMapName().EndsWith(TEXT("TitleScreen"));
    Settings.Apply(World.Get(),false);
    if (TitleWorldMode)
    {
        InitTitleStage(World.Get());
        UpdateWorldRendering();
    }
    else if (GLevelLaunch.AutoPlay)
    {
        const FString TargetSave=GLevelLaunch.SaveFile;
        GLevelLaunch.AutoPlay=false;
        GLevelLaunch.SaveFile.Empty();
        if (!TargetSave.IsEmpty())
        {
            FSheet Loaded=Sheet;
            if (FSaveStore::LoadSlot(TargetSave,Loaded))
            {
                Sheet.P=Loaded.P;
                SavedSpecies=Sheet.P.Species; SavedClass=Sheet.P.CharacterClass; SavedLook=Sheet.P.Look;
                if (NameBox.IsValid()) NameBox->SetText(FText::FromString(Sheet.P.Name));
                Refresh();
            }
        }
        StartStreet(false);
    }
}
void SPartnerPanel::UpdateWorldRendering()
{
    if (!GEngine||!GEngine->GameViewport) return;
    if (TitleWorldMode)
        GEngine->GameViewport->bDisableWorldRendering=(Screen==EGameScreen::Creator||UseEpisode3Theme);
    else
        GEngine->GameViewport->bDisableWorldRendering=!(Screen==EGameScreen::Playing&&Street.Started);
}
void SPartnerPanel::InitTitleStage(UWorld* InWorld)
{
    if (!InWorld) return;
    TitleCamera.Reset();
    TitleShipActor.Reset();
    TitleShipParts.Reset();
    if (TActorIterator<ACameraActor> It(InWorld); It) TitleCamera=*It;
    for (TActorIterator<AStaticMeshActor> It(InWorld); It; ++It)
    {
        if (It->ActorHasTag(TEXT("TitleGalleon"))) TitleShipActor=*It;
        else if (It->ActorHasTag(TEXT("TitleGalleonPart"))) TitleShipParts.Add(*It);
    }
    if (TitleCamera.IsValid())
    {
        TitleCamBaseRot=TitleCamera->GetActorRotation();
        if (InWorld->GetFirstPlayerController())
            InWorld->GetFirstPlayerController()->SetViewTarget(TitleCamera.Get());
    }

    TitleWarmupFrames=0;
    TitleFadeStart=-1.;
    TitleZoomFov=42.f;
    TitleZoomTarget=42.f;

    // Nocturnal moonlit ocean sky/water MPC parameters — dark, rich, never washed out!
    if (auto* SkyMpc=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Study/MPC_BostonSky.MPC_BostonSky")))
    {
        auto SetS=[&](const TCHAR* K,float V){UKismetMaterialLibrary::SetScalarParameterValue(InWorld,SkyMpc,K,V);};
        auto SetV=[&](const TCHAR* K,FLinearColor C){UKismetMaterialLibrary::SetVectorParameterValue(InWorld,SkyMpc,K,C);};
        SetS(TEXT("TimeOfDay"),0.0f);
        SetS(TEXT("CloudCover"),0.20f);
        SetS(TEXT("CloudDarkness"),0.22f);
        SetS(TEXT("RainAmount"),0.0f);
        SetS(TEXT("SnowAmount"),0.0f);
        SetS(TEXT("WindStrength"),0.85f);
        SetS(TEXT("LampFactor"),1.0f);
        SetS(TEXT("StarVisibility"),1.0f);
        SetS(TEXT("SunVisibility"),0.0f);
        SetS(TEXT("MoonVisibility"),1.0f);
        SetV(TEXT("ZenithColor"),{0.0018f,0.0046f,0.0155f,1.f});
        SetV(TEXT("MidSkyColor"),{0.0055f,0.0132f,0.034f,1.f});
        SetV(TEXT("HorizonColor"),{0.0145f,0.0280f,0.056f,1.f});
        SetV(TEXT("SunGlowColor"),{0.012f,0.024f,0.052f,0.12f});
        // Subtle cool moonlit ambient on the real in-game characters
        SetV(TEXT("AmbientTint"),{0.022f,0.032f,0.058f,1.f});
        SetV(TEXT("FogTint"),{0.014f,0.026f,0.054f,1.f});
    }
    if (auto* TideMpc=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Study/MPC_HarbourTide.MPC_HarbourTide")))
    {
        UKismetMaterialLibrary::SetScalarParameterValue(InWorld,TideMpc,TEXT("Long swell cm"),48.f);
        UKismetMaterialLibrary::SetScalarParameterValue(InWorld,TideMpc,TEXT("Water density"),1.0f);
    }

    // Spawn all 7 REAL in-game full-body Boston characters & working ship crew at true human scale,
    // solidly planted on the 33m galleon's forecastle bow deck & stern quarterdeck!
    for (int I=0;I<FArt::TitleCrewCount;++I)
    {
        if (TitleCrew[I].Actor.IsValid()) TitleCrew[I].Actor->Destroy();
        TitleCrew[I]={};
    }

    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* BaseMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Study/M_TitleTrio.M_TitleTrio"));
    if (Plane && BaseMat)
    {
        BaseMat->EnsureIsComplete();
        // Exact Boston relative heights:
        //   0=Adam (1.18), 1=Sandra (0.86), 2=Joey (0.73),
        //   3=Helmsman (1.08), 4=Rigging Sailor (1.05), 5=Swabbing Sailor (1.05), 6=Foremast Watch (1.05)
        static constexpr float Scales[FArt::TitleCrewCount]={1.18f,0.86f,0.73f,1.08f,1.05f,1.05f,1.05f};
        for (int I=0;I<FArt::TitleCrewCount;++I)
        {
            if (!Art.TitleCrew[I].Texture.IsValid()) continue;
            auto* Mid=UMaterialInstanceDynamic::Create(BaseMat,InWorld);
            const float H=272.f*Scales[I];
            const float W=H;
            const float TexRows=float(Art.TitleCrew[I].Texture->GetSizeY())/272.f;
            Mid->SetTextureParameterValue(TEXT("Strip"),Art.TitleCrew[I].Texture.Get());
            Mid->SetScalarParameterValue(TEXT("Columns"),4.f);
            Mid->SetScalarParameterValue(TEXT("Rows"),TexRows);
            Mid->SetScalarParameterValue(TEXT("Width"),W);
            Mid->SetScalarParameterValue(TEXT("Height"),H);
            Mid->SetScalarParameterValue(TEXT("Frame"),I<3?1.f:0.f);

            auto* A=InWorld->SpawnActor<AStaticMeshActor>();
            auto* C=A->GetStaticMeshComponent();
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Plane);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetMaterial(0,Mid);
            C->SetCastShadow(false);
            C->SetBoundsScale(4.0f);
            A->SetActorRotation(FRotator(90.f,0.f,0.f));
            A->SetActorScale3D(FVector(H*0.01f,W*0.01f,0.01f));

            TitleCrew[I].Actor=A;
            TitleCrew[I].Mat=Mid;
            TitleCrew[I].Height=H;
            TitleCrew[I].Width=W;
            TitleCrew[I].LastFrame=-1;
            TitleCrew[I].Flipped=false;
        }
        TickTitleStage(FPlatformTime::Seconds());
    }
}
void SPartnerPanel::TickTitleStage(double Time)
{
    // Drive the 33m Meshy galleon smoothly over the live forward-advected open-ocean waves!
    // Matches title_screen.py: SHIP_X=1400, SHIP_Y=560, SHIP_HEADING=0.36 rad, SHIP_SCALE=17.5, SHIP_BASE_Z=1098.75.
    constexpr float ShipX=1400.f,ShipY=560.f,ShipBaseZ=1098.75f,ShipH=0.36f,ShipScale=17.5f;
    const float YawDeg=-90.f+FMath::RadiansToDegrees(ShipH);
    const double WorldT=World.IsValid()?World->GetTimeSeconds():Time;
    const float Heave=12.f+18.f*FMath::Sin(WorldT*1.12)+7.f*FMath::Sin(WorldT*2.05+0.9);
    const float PitchDeg=1.65f*FMath::Cos(WorldT*1.12+0.25)+0.55f*FMath::Sin(WorldT*1.95);
    const float RollDeg=1.15f*FMath::Sin(WorldT*0.86+0.6)+0.35f*FMath::Cos(WorldT*1.65);

    FTransform ShipXf(FRotator(PitchDeg,YawDeg,RollDeg),FVector(ShipX,ShipY,ShipBaseZ+Heave),FVector(ShipScale));
    if (TitleShipActor.IsValid())
    {
        TitleShipActor->SetActorLocationAndRotation(ShipXf.GetLocation(),ShipXf.GetRotation().Rotator());
        ShipXf=TitleShipActor->GetActorTransform();
    }
    for (const auto& Part : TitleShipParts)
    {
        if (Part.IsValid())
            Part->SetActorLocationAndRotation(ShipXf.GetLocation(),ShipXf.GetRotation().Rotator());
    }

    // Lock EVERY character's boot soles rigidly to the exact moving oak deck point via ShipXf.TransformPosition!
    // Zero vertical offset drift and zero floating at any heave, pitch, or roll angle!
    auto ShipDeckPos=[&ShipXf](float LocalX,float LocalY,float LocalZ,float CharHeight,float DepthBias) -> FVector
    {
        FVector DeckWorld=ShipXf.TransformPosition(FVector(LocalX,LocalY,LocalZ));
        DeckWorld.X+=DepthBias;
        DeckWorld.Z+=CharHeight*(46.f/136.f);
        return DeckWorld;
    };

    // Real full-body choreography on the galleon's open forecastle bow deck (18.0s loop):
    //   0.0 -  4.2s : Adam, Sandra & Joey (standing close together!) gaze up at the 3D moon & stars
    //   4.2 -  7.0s : Turn warmly toward each other
    //   7.0 -  8.2s : Joey takes a cozy short step right into Sandra's arms (real walk frames 8..11)
    //   8.2 - 12.2s : Joey hugs Sandra warmly while Adam watches with hand on heart
    //  12.2 - 13.4s : Joey steps gently back right beside Sandra
    //  13.4 - 18.0s : Return to gazing up at the moonlight & stars
    double Cycle=FMath::Fmod(Time,18.0);
    if (TitlePoseOverride==0) Cycle=1.5;
    else if (TitlePoseOverride==2) Cycle=5.5;
    else if (TitlePoseOverride==4) Cycle=7.6;
    else if (TitlePoseOverride==6) Cycle=10.2;

    // EXACT measured Meshy oak deck floor coordinates (verified from GLB geometry so ZERO boots
    // ever float in mid-air at any pitch/roll angle or along any walk path!):
    //   0 = Adam (-18.5, deck=-41.4), 1 = Sandra (-26.8, deck=-39.8), 2 = Joey (-30.4, deck=-39.2, close to Sandra!),
    //   3 = Helmsman (+47.5, deck=-33.5, driving at the 3D oak ship's wheel on the stern quarterdeck),
    //   4 = Rigging Sailor (+34.5, deck=-47.5, hauling lines solidly on the raised aft waist step),
    //   5 = Swabbing Sailor (+57.5..+62.5, deck=-28.8, working the upper stern deck behind the Helmsman),
    //   6 = Forecastle Sailor (-14.5..-11.8, deck=-41.7, tending lines cleanly on the flat forecastle behind foremast)
    float Lx[FArt::TitleCrewCount]={-18.5f,-26.8f,-30.4f, +50.0f, +34.5f, +59.0f, -13.5f};
    float Ly[FArt::TitleCrewCount]={-11.5f,-11.0f,-10.6f,  -6.5f, -11.0f,  -9.5f,  -9.5f};
    float Lz[FArt::TitleCrewCount]={-41.8f,-40.0f,-39.4f, -31.8f, -47.5f, -28.8f, -41.7f};
    float DepthBias[FArt::TitleCrewCount]={0.f,0.f,-2.5f, 0.f, 0.f, 1.5f, 2.0f};
    int Frame[FArt::TitleCrewCount]={1,1,1, 8,8,8,8};
    bool Flip[FArt::TitleCrewCount]={false,false,false, false,false,false,false};

    // 1. Adam, Sandra & Joey bow animation (Joey stays cozy right beside Sandra!)
    if (Cycle<4.2)
    {
        Frame[0]=1; Frame[1]=1; Frame[2]=1;
    }
    else if (Cycle<7.0)
    {
        Frame[0]=(Cycle>5.0&&Cycle<6.2)?29:1;
        Frame[1]=(Cycle>4.8&&Cycle<6.4)?30:1;
        Frame[2]=(Cycle>5.0&&Cycle<6.5)?30:1;
        Flip[2]=true;
    }
    else if (Cycle<8.2)
    {
        const float U=FMath::Clamp(float((Cycle-7.0)/1.2),0.f,1.f);
        const float Smooth=U*U*(3.f-2.f*U);
        Lx[2]=FMath::Lerp(-30.4f,-28.3f,Smooth);
        Ly[2]=FMath::Lerp(-10.6f,-10.9f,Smooth);
        Lz[2]=FMath::Lerp(-39.4f,-39.8f,Smooth);
        Frame[0]=29;
        Frame[1]=(U>0.40f)?31:30;
        Frame[2]=8+(int(Cycle*6.5)&3);
        Flip[2]=true;
    }
    else if (Cycle<12.2)
    {
        Lx[2]=-28.3f; Ly[2]=-10.9f; Lz[2]=-39.8f;
        Frame[0]=35; Frame[1]=34; Frame[2]=31;
        Flip[2]=true;
    }
    else if (Cycle<13.4)
    {
        const float U=FMath::Clamp(float((Cycle-12.2)/1.2),0.f,1.f);
        const float Smooth=U*U*(3.f-2.f*U);
        Lx[2]=FMath::Lerp(-28.3f,-30.4f,Smooth);
        Ly[2]=FMath::Lerp(-10.9f,-10.6f,Smooth);
        Lz[2]=FMath::Lerp(-39.8f,-39.4f,Smooth);
        Frame[0]=28; Frame[1]=28;
        Frame[2]=8+(int(Cycle*6.5)&3);
        Flip[2]=false;
    }
    else
    {
        Frame[0]=1; Frame[1]=1; Frame[2]=1;
    }

    // 2. Helmsman (Slot 3) steering steadily at the 3D ship's wheel on the top back stern quarterdeck!
    {
        static constexpr int HelmSweep[]={8,8,9,10,11,12,12,13,14,15,14,13,11,10,9,8};
        Frame[3]=HelmSweep[int(Time*2.4)%16];
        Flip[3]=false; // Facing forward (-X) toward the ship's wheel & bow
    }

    // 3. Rigging Sailor (Slot 4) hauling lines solidly on the raised aft waist step (deck z=-47.5)
    {
        const double W=FMath::Fmod(Time+2.3,10.0);
        if (W<6.8) Frame[4]=8+(int(W*3.6)&7);
        else Frame[4]=int(W*2.2)&3;
        Flip[4]=false;
    }

    // 4. Swabbing Sailor (Slot 5) working & pacing gently on the upper stern deck (deck z=-28.8)
    {
        const double W=FMath::Fmod(Time+5.1,14.0);
        if (W<5.0)
        {
            Lx[5]=+57.5f; Lz[5]=-28.8f;
            Frame[5]=8+(int(W*3.2)&7);
            Flip[5]=false;
        }
        else if (W<7.0)
        {
            const float U=float((W-5.0)/2.0);
            Lx[5]=FMath::Lerp(+57.5f,+62.5f,U);
            Lz[5]=-28.8f;
            Frame[5]=4+(int(W*5.5)&3);
            Flip[5]=true; // Walking aft (+X, left)
        }
        else if (W<12.0)
        {
            Lx[5]=+62.5f; Lz[5]=-28.8f;
            Frame[5]=8+(int(W*3.2)&7);
            Flip[5]=false;
        }
        else
        {
            const float U=float((W-12.0)/2.0);
            Lx[5]=FMath::Lerp(+62.5f,+57.5f,U);
            Lz[5]=-28.8f;
            Frame[5]=4+(int(W*5.5)&3);
            Flip[5]=false; // Walking forward (-X, right)
        }
    }

    // 5. Forecastle Sailor (Slot 6) tending lines solidly on the flat oak forecastle deck (Lx=-14.5..-11.8, z=-41.7)
    {
        const double W=FMath::Fmod(Time+1.4,13.0);
        if (W<5.5)
        {
            Lx[6]=-14.5f; Lz[6]=-41.5f;
            Frame[6]=8+(int(W*3.0)&7);
            Flip[6]=false;
        }
        else if (W<7.0)
        {
            const float U=float((W-5.5)/1.5);
            Lx[6]=FMath::Lerp(-14.5f,-11.8f,U);
            Lz[6]=FMath::Lerp(-41.5f,-41.8f,U);
            Frame[6]=4+(int(W*5.2)&3);
            Flip[6]=true;
        }
        else if (W<11.5)
        {
            Lx[6]=-11.8f; Lz[6]=-41.8f;
            Frame[6]=8+(int(W*3.0)&7);
            Flip[6]=false;
        }
        else
        {
            const float U=float((W-11.5)/1.5);
            Lx[6]=FMath::Lerp(-11.8f,-14.5f,U);
            Lz[6]=FMath::Lerp(-41.8f,-41.5f,U);
            Frame[6]=4+(int(W*5.2)&3);
            Flip[6]=false;
        }
    }

    for (int I=0;I<FArt::TitleCrewCount;++I)
    {
        auto& C=TitleCrew[I];
        if (!C.Actor.IsValid()||!C.Mat.IsValid()) continue;
        const bool Walking=(I<3)?(Frame[I]>=8&&Frame[I]<=11):(Frame[I]>=4&&Frame[I]<=7);
        const int Rise=Walking?0:FMath::RoundToInt(1.+FMath::Sin(Time*2.1+I*1.7));
        const float Span=C.Height*(1.f+Rise/178.f);
        C.Mat->SetScalarParameterValue(TEXT("Height"),Span);
        C.Actor->SetActorScale3D(FVector(Span*0.01f,C.Width*0.01f,0.01f));
        C.Actor->SetActorLocation(ShipDeckPos(Lx[I],Ly[I],Lz[I],Span,DepthBias[I]));

        if (Flip[I]!=C.Flipped)
        {
            C.Mat->SetScalarParameterValue(TEXT("Width"),Flip[I]?-C.Width:C.Width);
            C.Flipped=Flip[I];
        }
        if (Frame[I]!=C.LastFrame)
        {
            C.Mat->SetScalarParameterValue(TEXT("Frame"),float(Frame[I]));
            C.LastFrame=Frame[I];
        }
    }
}
void SPartnerPanel::RefreshSaves()
{
    Saves=FSaveStore::Scan(Sheet);
    Existing=!Street.DockPreview&&(!Test||TitleTest)&&!Saves.IsEmpty();
}
void SPartnerPanel::ShowStatus(const FString& Message,double Duration)
{
    StatusBanner=Message;
    StatusUntil=FPlatformTime::Seconds()+Duration;
}
void SPartnerPanel::OpenScreen(EGameScreen NextScreen,EGameScreen BackTo)
{
    Screen=NextScreen;
    ReturnScreen=BackTo;
    PadFocus={-1,-1};
    RebindKeyAction=-1;
    RebindPadAction=-1;
    Warning.Empty();
    UpdateWorldRendering();
    if (NameBox.IsValid())
        NameBox->SetVisibility(Screen==EGameScreen::Creator&&Tab==0?EVisibility::Visible:EVisibility::Collapsed);
    if (Screen!=EGameScreen::Playing) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
}
void SPartnerPanel::StartNewGame()
{
    Sheet.New();
    Sheet.P.SaveId.Empty();
    if (NameBox.IsValid()) NameBox->SetText(FText::FromString(Sheet.P.Name));
    Refresh();
    Change(0);
    OpenScreen(EGameScreen::Creator,EGameScreen::Title);
}
bool SPartnerPanel::LoadSavedGame(const FSaveSlotSummary& Slot)
{
    FSheet Loaded=Sheet;
    if (!FSaveStore::LoadSlot(Slot.FilePath,Loaded))
    {
        Warning=TEXT("Unable to load that saved journey.");
        return false;
    }
    if (TitleWorldMode)
    {
        if (!World.IsValid()) return false;
        Traveling=true;
        GLevelLaunch.AutoPlay=true;
        GLevelLaunch.SaveFile=Slot.FilePath;
        if (GEngine&&GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering=true;
        const FString TargetMap=Slot.MapId.IsEmpty()?TEXT("BostonChapter"):Slot.MapId;
        UGameplayStatics::OpenLevel(World.Get(),FName(*(TEXT("/Game/Study/")+TargetMap)));
        return true;
    }
    if (Street.Started)
    {
        Street.Stop(World.Get());
        GEngine->GameViewport->bDisableWorldRendering=true;
    }
    Sheet.P=Loaded.P;
    SavedSpecies=Sheet.P.Species; SavedClass=Sheet.P.CharacterClass; SavedLook=Sheet.P.Look;
    if (NameBox.IsValid()) NameBox->SetText(FText::FromString(Sheet.P.Name));
    Refresh();
    if (!Ready) return false;
    return StartStreet(false);
}
void SPartnerPanel::ReturnToTitle(bool SaveFirst)
{
    if (SaveFirst && Street.Started && (!Test||TitleTest))
    {
        if (PlayTimerAccum>=1.)
        {
            Sheet.P.PlaySeconds+=int32(PlayTimerAccum);
            PlayTimerAccum=FMath::Frac(PlayTimerAccum);
        }
        Street.Save();
    }
    if (Street.Started) Street.Stop(World.Get());
    Paused=false;
    ClearInput();
    if (!TitleWorldMode && (!Test||TitleTest) && World.IsValid())
    {
        Traveling=true;
        Screen=EGameScreen::Title;
        GLevelLaunch.AutoPlay=false;
        GLevelLaunch.SaveFile.Empty();
        if (GEngine&&GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering=true;
        UGameplayStatics::OpenLevel(World.Get(),FName(TEXT("/Game/Study/TitleScreen")));
        return;
    }
    RefreshSaves();
    OpenScreen(EGameScreen::Title);
}
void SPartnerPanel::Refresh()
{
    Ready=Art.Compose(Sheet,Facing);
    if (!Ready) Warning=TEXT("Could not load that outfit.");
}
void SPartnerPanel::Change(int To)
{
    PadFocus={-1,-1};
    Tab=FMath::Clamp(To,0,5); SwapIndex=-1; Section=Tab==1?1:0; CloseUp=false;
    if (Tab==1) {Feature=FeaturePage=0;Preview=0;ClassPortrait=true;}
    Credits=Confirm=false;
    if (NameBox.IsValid())
        NameBox->SetVisibility(Screen==EGameScreen::Creator&&Tab==0?EVisibility::Visible:EVisibility::Collapsed);
    if (!Street.Started) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
}
void SPartnerPanel::Resume(bool ApplyLook)
{
    FSheet Saved=Sheet;
    const bool Loaded=!Saves.IsEmpty()?FSaveStore::LoadSlot(Saves[0].FilePath,Saved):Saved.Load();
    if (!Loaded) {Warning=TEXT("Unable to load the save.");return;}
    if (ApplyLook)
    {
        if (Saved.P.Species!=Sheet.P.Species||Saved.P.CharacterClass!=Sheet.P.CharacterClass)
        {
            Warning=TEXT("Choose your saved class and species to apply this appearance.");
            return;
        }
        Saved.P.Look=Sheet.P.Look;
        if (!Saved.Valid()) {Warning=TEXT("This appearance does not fit the saved character.");return;}
    }
    Sheet.P=Saved.P;
    Refresh();
    if (Ready&&StartStreet(false)&&ApplyLook&&Street.Save()) SavedAt=Street.Clock;
}
bool SPartnerPanel::StartStreet(bool Save)
{
    if (Street.Started) return true;
    auto& P=Sheet.P;
    P.Name.TrimStartAndEndInline();
    if (!Sheet.Valid())
    {
        Warning=TEXT("Check your name, ability scores and training.");
        return false;
    }
    if (Save&&!Street.DockPreview)
    {
        if (P.SaveId.IsEmpty()) P.SaveId=FSaveStore::MakeSaveId(P.Name);
        P.ChapterStep=0; P.ClueDice.Reset(); P.ByBoat=false; P.UsedOwnName=false; P.North=-35; P.East=-138;
        P.MapId=TEXT("BostonChapter"); P.LocationName=TEXT("Long Wharf"); P.PlaySeconds=0;
        if (!FSaveStore::SaveSlot(Sheet,TEXT("Long Wharf"))){Warning=TEXT("Unable to write a character save.");return false;}
    }
    if (!World.IsValid()||!World->HasBegunPlay())
    {
        Warning=TEXT("World is still loading — please try again in a moment.");
        return false;
    }
    if (TitleWorldMode)
    {
        Traveling=true;
        GLevelLaunch.AutoPlay=true;
        GLevelLaunch.SaveFile=P.SaveId.IsEmpty()?SavePath():FSaveStore::SlotPath(P.SaveId);
        if (GEngine&&GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering=true;
        const FString TargetMap=P.MapId.IsEmpty()?TEXT("BostonChapter"):P.MapId;
        UGameplayStatics::OpenLevel(World.Get(),FName(*(TEXT("/Game/Study/")+TargetMap)));
        return true;
    }
    if (!Street.Start(World.Get(),Sheet))
    {
        Warning=TEXT("Boston could not start. Rebuild the chapter assets.");
        return false;
    }
    Hits.Reset();
    Screen=EGameScreen::Playing;
    Paused=false;
    PlayTimerAccum=0.;
    if (NameBox.IsValid()) NameBox->SetVisibility(EVisibility::Collapsed);
    GEngine->GameViewport->bDisableWorldRendering=false;
    ClearInput();
    RefreshSaves();
    UE_LOG(LogTemp,Display,TEXT("Boston entered at checkpoint %d"),P.ChapterStep);
    return true;
}
void SPartnerPanel::Next()
{
    if (Screen!=EGameScreen::Creator||Street.Started) return;
    if (Credits||Confirm) {Change(Tab);return;}
    if (Tab==0 && Section) {Section=0;return;}
    if (Sheet.P.Name.TrimStartAndEnd().IsEmpty() || Sheet.P.Name.Len()>24)
    {
        Change(0);Warning=TEXT("Enter a name from 1 to 24 characters, or choose Suggest.");return;
    }
    Warning.Empty();
    if (Tab<5) Change(Tab+1);
    else StartStreet(true);
}
void SPartnerPanel::ExitPreview()
{
    if (Street.Started&&(!Test||TitleTest)&&!Street.Save()){Street.SaveFailed=true;return;}
    FPlatformMisc::RequestExit(false);
}
FReply SPartnerPanel::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    PadActive=false;
    const bool InStreet=Screen==EGameScreen::Playing && !Paused && Street.Started && !Street.DockPreview && !Street.Map && !Street.Dialog();
    if (InStreet && E.GetEffectingButton()==EKeys::RightMouseButton)
    {
        CamDragging=true;
        LastMousePos=E.GetScreenSpacePosition();
        return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
    }
    if (InStreet && E.GetEffectingButton()==EKeys::MiddleMouseButton)
    {
        Street.ResetCamera();
        return FReply::Handled().SetUserFocus(SharedThis(this));
    }
    auto At=Design(G).AbsoluteToLocal(E.GetScreenSpacePosition());
    if (Screen==EGameScreen::Creator && NameBox->GetVisibility().IsVisible() && FSlateRect(684,201,1124,253).ContainsPoint(At))
        return FReply::Handled().SetUserFocus(NameBox.ToSharedRef());
    auto Result=FReply::Handled().SetUserFocus(SharedThis(this));
    for (int I=Hits.Num()-1;I>=0;--I) if (Hits[I].Area.ContainsPoint(At))
    {
        Action Invoke=Hits[I].Invoke; Invoke();break;
    }
    return Result;
}
FReply SPartnerPanel::OnMouseButtonUp(const FGeometry&,const FPointerEvent& E)
{
    if (CamDragging && E.GetEffectingButton()==EKeys::RightMouseButton)
    {
        CamDragging=false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    return FReply::Unhandled();
}
FReply SPartnerPanel::OnMouseMove(const FGeometry&,const FPointerEvent& E)
{
    if (CamDragging)
    {
        const FVector2D Cur=E.GetScreenSpacePosition();
        const FVector2D Delta=Cur-LastMousePos;
        LastMousePos=Cur;
        const float Sens=FMath::Clamp(Settings.Data.Controller.SensitivityPercent/100.f,0.5f,2.0f);
        Street.OrbitCamera(float(Delta.X)*0.28f*Sens, float(-Delta.Y)*0.16f*Sens);
        return FReply::Handled();
    }
    return FReply::Unhandled();
}
FReply SPartnerPanel::OnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    if (Screen==EGameScreen::Playing && !Paused && Street.Started && !Street.DockPreview && !Street.Map && !Street.Dialog())
    {
        Street.ZoomCamera(-E.GetWheelDelta()*0.08f);
        return FReply::Handled();
    }
    return FReply::Unhandled();
}
FReply SPartnerPanel::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    const FKey K=E.GetKey();
    if (!E.IsRepeat()&&!K.IsGamepadKey())
    {
        if (Screen==EGameScreen::Settings && RebindKeyAction>=0)
        {
            if (K==EKeys::Escape) {RebindKeyAction=-1; ShowStatus(TEXT("Key rebinding cancelled."));}
            else if (!K.IsMouseButton())
            {
                Settings.SetKey(static_cast<EGameAction>(RebindKeyAction),K);
                RebindKeyAction=-1;
                ShowStatus(TEXT("Key updated — click Apply & Save to keep."));
            }
            return FReply::Handled();
        }
        if (Screen==EGameScreen::Settings && RebindPadAction>=0 && K==EKeys::Escape)
        {
            RebindPadAction=-1;
            ShowStatus(TEXT("Controller rebinding cancelled."));
            return FReply::Handled();
        }
        if (PadNaming)
        {
            if (K==EKeys::Enter||K==EKeys::Escape) FinishName(K==EKeys::Enter);
            return FReply::Handled();
        }
        PadActive=false;
        Keys.Add(K);
        Command(K,E.IsShiftDown());
    }
    return FReply::Handled();
}
void SPartnerPanel::Command(FKey K,bool Shift)
{
    if (Street.DockPreview)
    {
        if (K==EKeys::Escape) ExitPreview();
        if (K==EKeys::P) Street.ToggleDensity();
        if (K==EKeys::N) Street.ToggleResidents();
        if (K==EKeys::F) Street.NextResidentFace();
        if (K==EKeys::T) Street.NextResidentDye();
        if (K==EKeys::H) Street.ToggleHead();
        if (K==EKeys::B) Street.FitBuild=(Street.FitBuild+1)%4;
        if (K==EKeys::Z) Street.InspectFit=!Street.InspectFit;
        return;
    }
    if (Screen==EGameScreen::Title)
    {
        if (K==EKeys::Escape) FPlatformMisc::RequestExit(false);
        else if (K==EKeys::Equals||K==EKeys::Add)
            TitleZoomTarget=FMath::Clamp(TitleZoomTarget-4.f,16.f,58.f);
        else if (K==EKeys::Hyphen||K==EKeys::Subtract)
            TitleZoomTarget=FMath::Clamp(TitleZoomTarget+4.f,16.f,58.f);
        else if (K==EKeys::Zero||K==EKeys::NumPadZero)
            TitleZoomTarget=42.f;
        else if (K==EKeys::Up||K==EKeys::W) {PadActive=true; NavigatePad({0,-1});}
        else if (K==EKeys::Down||K==EKeys::S) {PadActive=true; NavigatePad({0,1});}
        else if (K==EKeys::Enter||K==EKeys::SpaceBar)
        {
            const int I=FocusedHit();
            if (I!=INDEX_NONE) {Action Invoke=Hits[I].Invoke; Invoke();}
            else if (!Saves.IsEmpty()) LoadSavedGame(Saves[0]);
            else StartNewGame();
        }
        return;
    }
    if (Screen==EGameScreen::LoadGame || Screen==EGameScreen::Credits || Screen==EGameScreen::Settings)
    {
        if (K==EKeys::Escape)
        {
            DeleteConfirmId.Empty();
            OpenScreen(ReturnScreen,EGameScreen::Title);
        }
        else if (Screen==EGameScreen::Settings && K==EKeys::Tab)
        {
            SettingsTab=(SettingsTab+(Shift?4:1))%5;
            RebindKeyAction=-1; RebindPadAction=-1;
        }
        else if (Screen==EGameScreen::Credits && K==EKeys::Tab && !CreditSections.IsEmpty())
        {
            CreditsTab=(CreditsTab+(Shift?CreditSections.Num()-1:1))%CreditSections.Num();
        }
        return;
    }
    if (Screen==EGameScreen::Playing && Street.Started)
    {
        if (Paused)
        {
            if (K==EKeys::Escape || Settings.MatchesKey(EGameAction::PauseMenu,K)) {Paused=false; ClearInput();}
            return;
        }
        if (K==EKeys::Escape || Settings.MatchesKey(EGameAction::PauseMenu,K))
        {
            if (Street.Map||Street.Dialog()) Street.Cancel();
            else if (Street.Room()) Street.Leave();
            else if (Street.SaveFailed) FPlatformMisc::RequestExit(false);
            else if (Test && !TitleTest) ExitPreview();
            else {Paused=true; ClearInput(); PadFocus={-1,-1};}
            return;
        }
        if (Settings.MatchesKey(EGameAction::LeaveRoom,K) && Street.Room()&&!Street.Dialog()) Street.Leave();
        if (Settings.MatchesKey(EGameAction::Map,K)&&!Street.Dialog()) Street.Map=!Street.Map;
        if (Settings.MatchesKey(EGameAction::Interact,K)) Street.Act();
        if (Street.Choosing && (K==EKeys::One||K==EKeys::Two)) Street.Act(K==EKeys::One?1:2);
        if (Settings.MatchesKey(EGameAction::QuickSave,K)&&Street.Save()) SavedAt=Street.Clock;
        if (Settings.MatchesKey(EGameAction::CycleOutfit,K)&&!Street.Dialog()&&!Street.Map) Street.ChangeOutfit();
        if (K==EKeys::G&&!Street.Dialog()&&!Street.Map) Street.GuardPreview=(Street.GuardPreview+1)%4;
        if (!Street.Dialog())
        {
            if (K==EKeys::NumPadEight||K==EKeys::PageUp) Street.Sky.CyclePreset(+1,Street.Clock);
            if (K==EKeys::NumPadTwo||K==EKeys::PageDown) Street.Sky.CyclePreset(-1,Street.Clock);
            if (Settings.MatchesKey(EGameAction::SkyTime,K)) Street.Sky.CyclePhase(Street.Clock);
            if (Settings.MatchesKey(EGameAction::SkyClouds,K)) Street.Sky.CycleClouds(Street.Clock);
            if (Settings.MatchesKey(EGameAction::SkyWeather,K)) Street.Sky.CycleWeather(Street.Clock);
            if (Settings.MatchesKey(EGameAction::SkyCycle,K)) Street.Sky.ToggleCycle(Street.Clock);
        }
        if (Settings.MatchesKey(EGameAction::ToggleWaves,K))
        {
            auto* Water=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Study/MPC_HarbourTide.MPC_HarbourTide"));
            Rough=!Rough;
            if (Water) UKismetMaterialLibrary::SetScalarParameterValue(World.Get(),Water,TEXT("Long swell cm"),Rough?65.f:0.f);
        }
        return;
    }
    // Character Creator
    if (K==EKeys::Escape)
    {
        if (Credits||Confirm) Change(Tab);
        else if (Tab==0 && Section) Section=0;
        else if (!Test||TitleTest) ReturnToTitle(false);
        else ExitPreview();
    }
    else if (K==EKeys::Enter) Next();
    else if (K==EKeys::Tab) Change((Tab+(Shift?5:1))%6);
    else if (K==EKeys::Left||K==EKeys::Right) {ClassPortrait=false;Facing=(Facing+(K==EKeys::Left?7:1))%8;Refresh();}
}
FReply SPartnerPanel::OnKeyUp(const FGeometry&,const FKeyEvent& E){Keys.Remove(E.GetKey());return FReply::Handled();}
void SPartnerPanel::OnFocusLost(const FFocusEvent& E){ClearInput();SCompoundWidget::OnFocusLost(E);}
void SPartnerPanel::Tick(const FGeometry& G,const double Time,const float Delta)
{
    SCompoundWidget::Tick(G,Time,Delta);
    if (Traveling) return;
    if (Delta>0.0001f) SmoothedFps=FMath::Lerp(SmoothedFps,1.f/Delta,0.1f);
    PadTick(Delta);
    if (TitleWorldMode && Screen!=EGameScreen::Creator && !UseEpisode3Theme)
    {
        ++TitleWarmupFrames;
        const int WarmupTarget=TitleTest?12:42;
        if (TitleWarmupFrames>=WarmupTarget && TitleFadeStart<0.)
            TitleFadeStart=FPlatformTime::Seconds();
        // Hidden Title Screen zoom Easter egg (+ / = zooms in, - zooms out, 0 resets!)
        if (Screen==EGameScreen::Title)
        {
            const float ZoomSpeed=22.f*FMath::Min(Delta,0.066f);
            if (Keys.Contains(EKeys::Equals)||Keys.Contains(EKeys::Add))
                TitleZoomTarget=FMath::Clamp(TitleZoomTarget-ZoomSpeed,16.f,58.f);
            if (Keys.Contains(EKeys::Hyphen)||Keys.Contains(EKeys::Subtract))
                TitleZoomTarget=FMath::Clamp(TitleZoomTarget+ZoomSpeed,16.f,58.f);
        }
        TitleZoomFov=FMath::Lerp(TitleZoomFov,TitleZoomTarget,1.f-FMath::Exp(-10.f*FMath::Min(Delta,0.066f)));
        if (TitleCamera.IsValid())
        {
            if (auto* CamComp=TitleCamera->GetCameraComponent())
                CamComp->SetFieldOfView(TitleZoomFov);
            // Gently pan slightly toward the bow trio as you zoom in close, preserving exact level framing at default 42 deg!
            const float ZoomIn=FMath::Clamp((42.f-TitleZoomFov)/26.f,0.f,1.f);
            TitleCamera->SetActorRotation(FRotator(
                TitleCamBaseRot.Pitch-2.8f*ZoomIn,
                TitleCamBaseRot.Yaw+2.6f*ZoomIn,
                TitleCamBaseRot.Roll));
        }
        TickTitleStage(FPlatformTime::Seconds());
    }
    if (Screen==EGameScreen::Playing && Street.Started && !Paused)
    {
        PlayTimerAccum+=Delta;
        if (PlayTimerAccum>=1.)
        {
            Sheet.P.PlaySeconds+=int32(PlayTimerAccum);
            PlayTimerAccum=FMath::Frac(PlayTimerAccum);
        }
        const bool PadRun=Settings.Data.Controller.Enabled &&
            (Keys.Contains(Settings.GetPadKey(EPadAction::Sprint)) ||
             Keys.Contains(EKeys::Gamepad_RightShoulder) || Keys.Contains(EKeys::Gamepad_RightTrigger));
        const bool Run=Settings.IsActionHeld(EGameAction::Sprint,Keys)||PadRun;
        Street.AutoCamera=Settings.Data.Controller.AutoCamera && !Test;
        if (!Street.DockPreview && !Street.Map && !Street.Dialog())
        {
            const float Sens=FMath::Clamp(Settings.Data.Controller.SensitivityPercent/100.f,0.5f,2.0f);
            if (Settings.Data.Controller.Enabled)
            {
                const double Dead=FMath::Clamp(Settings.Data.Controller.DeadzonePercent/100.,0.10,0.45);
                if (RightStick.SizeSquared()>Dead*Dead)
                {
                    const FVector2D Rs=RightStick.GetSafeNormal()*FMath::Clamp((RightStick.Size()-Dead)/FMath::Max(0.1,0.92-Dead),0.,1.);
                    Street.OrbitCamera(float(Rs.X)*115.f*Sens*Delta, float(Rs.Y)*42.f*Sens*Delta);
                }
            }
            const int KeyOrbit=int(Keys.Contains(EKeys::RightBracket))-int(Keys.Contains(EKeys::LeftBracket));
            if (KeyOrbit!=0) Street.OrbitCamera(float(KeyOrbit)*88.f*Sens*Delta, 0.f);
            if (Keys.Contains(EKeys::H)) Street.ResetCamera();
        }
        Street.Step(MoveAxis(),Run,Delta);
    }
    Invalidate(EInvalidateWidgetReason::Paint);
}
int32 SPartnerPanel::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    auto* Self=const_cast<SPartnerPanel*>(this);
    Self->Hits.Reset();
    const FGeometry Layout=Design(G);
    const FVector2f Full=G.GetLocalSize();
    const float Scale=FMath::Max(.001f,FMath::Min(Full.X/1360.f,Full.Y/850.f));
    const float PadX=FMath::Max(0.f,(Full.X-1360.f*Scale)*.5f/Scale);
    const float PadY=FMath::Max(0.f,(Full.Y-850.f*Scale)*.5f/Scale);
    Self->ViewportBounds=FSlateRect(-PadX,-PadY,1360.f+PadX,850.f+PadY);
    FPage D{Layout,Out,Layer,Self->Hits,PadActive?FVector2D(-1,-1):FVector2D(Layout.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos()))};
    Self->Draw(D);
    if (!Traveling && Settings.Data.Video.ShowFPS)
    {
        D.Frame(1248,808,92,28,Fade(Black,0.82f),Bronze);
        D.Label(1248,822,FString::Printf(TEXT("%.0f FPS"),SmoothedFps),11,Gold,1,92);
    }
    const bool ShowPadFocus=!Traveling && PadActive && (Screen!=EGameScreen::Playing || Paused || Street.Map || Street.DockPreview);
    if (ShowPadFocus) Self->DrawFocus(D);
    return SCompoundWidget::OnPaint(Args,Layout,Clip,Out,D.Layer+1,Style,Enabled);
}

void SPartnerPanel::Draw(FPage& D)
{
    if (Traveling) {D.Box(-3200,-1800,9600,5200,Black); return;}
    if (Screen==EGameScreen::Title)
    {
        DrawTitleScreen(D);
        // Hold solid midnight curtain while the 3D ocean, sky light & mesh cards finish warming up,
        // then smoothly fade directly from black into the finished Title Screen (zero partial-ship flash!).
        if (TitleWorldMode && !UseEpisode3Theme)
        {
            float CurtainAlpha=1.f;
            if (TitleFadeStart>=0.)
            {
                const float FadeDur=TitleTest?0.05f:0.65f;
                const float T=FMath::Clamp(float((FPlatformTime::Seconds()-TitleFadeStart)/FadeDur),0.f,1.f);
                CurtainAlpha=1.f-(T*T*(3.f-2.f*T));
            }
            if (CurtainAlpha>0.005f)
            {
                D.Box(ViewportBounds.Left-40.f,ViewportBounds.Top-40.f,
                      (ViewportBounds.Right-ViewportBounds.Left)+80.f,
                      (ViewportBounds.Bottom-ViewportBounds.Top)+80.f,
                      Fade(Black,CurtainAlpha));
            }
        }
        return;
    }
    if (Screen==EGameScreen::LoadGame) {DrawLoadGame(D); return;}
    if (Screen==EGameScreen::Credits) {DrawCreditsScreen(D); return;}
    if (Screen==EGameScreen::Settings) {DrawSettingsScreen(D); return;}
    if (Screen==EGameScreen::Playing && Street.Started && World.IsValid())
    {
        Overlay(D);
        if (Paused) DrawPauseMenu(D);
        return;
    }
    auto& P=Sheet.P;
    D.Box(-1600,-900,4560,2650,Black);
    D.Box(0,0,640,850,Ink::White,&Art.Dock.Brush);
    for (int I=0;I<48;++I)
    {
        float T=I/48.f;
        D.Box(0,I*4,640,4,Fade(Black,.84f*(1-T)));
        D.Box(0,850-(I+1)*4,640,4,Fade(Black,.98f*(1-T*T)));
    }
    D.Label(0,48,TEXT("CARTYX"),28,Paper,2,640);
    D.Box(112,84,84,1,Bronze);D.Box(444,84,84,1,Bronze);
    D.Jewel(206,84,4,Gold);D.Jewel(434,84,4,Gold);
    D.Label(0,84,TEXT("Episode 1 - \u00C2mes Perdues"),11,Gold,1,640,220);
    if (Tab==1 && CloseUp)
    {
        D.Frame(103,137,434,474,Fade(Dark,.85),Bronze);
    }
    else
    {
        for (int I=1;I<=23;++I)
        {
            float W=FMath::Sqrt(1-I*I/576.f)*112;
            D.Box(320-W,618-I,2*W,2*I,Fade(Black,.072f));
        }
    }
    double Time=FPlatformTime::Seconds();
    const bool Running=Preview==2;
    const bool SittingPreview=P.Look.Boston&&Preview==3;
    double Pace=Running?FGait::Run:FGait::Walk;
    double Phase=FMath::Frac(Time*Pace/FGait::Cycle(Running,Sheet.Kind().Scale*P.Look.Height*.01f*Sheet.StrideScale()));
    int Pose=Preview?FGait::Frame(Phase,Running):int64(Time*5.5)%8;
    const float Span=P.Look.Boston?.25f:.125f;
    const float RowSpan=P.Look.Boston?(1.f/float(FArt::PlayerPreviewRows)):(1.f/3.f);
    float U=0.f,V=0.f;
    const bool Portrait=P.Look.Boston&&ClassPortrait&&!Preview;
    if (P.Look.Boston)
    {
        int Cell=Portrait?1:0;
        if (SittingPreview)
        {
            static constexpr int SitSeq[]={0,0,1,2,3,3,3,3,2,1};
            Cell=20+SitSeq[int(Time*3.6)%10];
        }
        else if (Preview==1||Preview==2)
        {
            const int Step8=int(Phase*8)&7;
            Cell=(Running?12:4)+Step8;
        }
        U=(Cell%4)*Span;
        V=(Cell/4)*RowSpan;
    }
    else
    {
        U=(Pose%8)*Span;
        V=(Pose/8)*RowSpan;
    }
    if (Tab==1 && CloseUp)
    {
        if (!P.Look.Boston) V+=(1-Sheet.Kind().Shape[1])*.154f;
        const float ScaleH=3.f*RowSpan;
        V+=Sheet.CollarDrop()/(544.f*(P.Look.Boston?float(FArt::PlayerPreviewRows):3.f));
        Art.Sprite.Brush.SetUVRegion(FBox2f({U+Span*.25f,V+.014f*ScaleH},{U+Span*.75f,V+.197f*ScaleH}));
        D.Box(105,139,430,470,Ink::White,&Art.Sprite.Brush);
    }
    else
    {
        float H=5.22f*Sheet.Kind().Scale*P.Look.Height;
        if (P.Look.Boston&&!Preview) H*=1.f+FMath::RoundToInt(1.+FMath::Sin(Time*2.13))/178.f;
        // Boston fits the garment inside the atlas. Keep the head square.
        float W=P.Look.Boston?H:5.22f*Sheet.Kind().Scale*P.Look.Build;
        Art.Sprite.Brush.SetUVRegion(FBox2f({U,V},{U+Span,V+RowSpan}));
        D.Box(320-W*.5f,618-H*114.f/136,W,H,Ink::White,&Art.Sprite.Brush);
    }
    if (P.Look.Boston&&!(Tab==1&&CloseUp))
    {
        const FString Caption=!Sheet.HasWardrobe()?Title(P.Species)+TEXT("   ·   Body preview"):
            SittingPreview?TEXT("Seated   ·   Chair / Pew"):
            Portrait?Title(P.CharacterClass)+TEXT(" portrait"):FString(FSheet::OutfitName(Sheet.Outfit()))+TEXT("   ·   Travel gear");
        D.Frame(154,126,278,35,Fade(Dark,.86f),Bronze);
        D.Label(154,144,Caption,12,Paper,1,278);
        D.Button(442,126,76,35,TEXT("Sit"),[this]{ClassPortrait=false;Preview=3;},SittingPreview,false,12);
    }
    D.Button(66,647,48,42,TEXT("<"),[this]{ClassPortrait=false;Facing=(Facing+7)%8;Refresh();});
    if (P.Look.Boston)
        D.Button(123,647,110,42,TEXT("Portrait"),[this]{ClassPortrait=true;Preview=0;},Portrait,false,13);
    const TCHAR* Modes[]={Sheet.HasWardrobe()?TEXT("Gear"):TEXT("Idle"),TEXT("Walk"),TEXT("Run")};
    for (int I=0;I<3;++I)
        D.Button((P.Look.Boston?242:164)+I*(P.Look.Boston?94:108),647,P.Look.Boston?86:100,42,!P.Look.Boston&&!I?TEXT("Idle"):Modes[I],
            [this,I]{ClassPortrait=false;Preview=I;},!Portrait&&Preview==I,false,13);
    D.Button(526,647,48,42,TEXT(">"),[this]{ClassPortrait=false;Facing=(Facing+1)%8;Refresh();});
    D.Label(0,728,P.Name.IsEmpty()?TEXT("The new hire"):P.Name,24,Paper,2,640,562);
    D.Label(0,763,TEXT("Level 1   ·   ")+Title(P.Species)+TEXT(" ")+Title(P.CharacterClass)+TEXT("   ·   ")+P.Background,14,Gold,1,640);
    const FString Stats[]={TEXT("HP   ")+Num(Sheet.HP()),TEXT("AC   ")+Num(Sheet.AC()),TEXT("Speed   ")+Num(Sheet.Speed())+TEXT(" ft"),TEXT("Initiative   ")+Signed(Sheet.Initiative())};
    if (Tab>=2) for (int I=0;I<4;++I) D.Label(28+I*146,809,Stats[I],13,Paper,1,146);
    D.Box(640,0,720,850,Dark);D.Box(639,0,2,850,Bronze);
    D.Box(650,12,1,826,LineColor);
    D.Jewel(650,26,5,Gold);D.Jewel(650,824,5,Gold);
    const TCHAR* Titles[]={TEXT("Create your character"),TEXT("Appearance"),TEXT("Your background"),TEXT("Ability scores"),TEXT("Training"),TEXT("Freight hand wanted")};
    D.Label(684,31,TEXT("NEW CHARACTER     /     ")+Num(Tab+1)+TEXT("  OF  6"),11,Gold,1);
    if (PadActive&&!PadNaming)
        D.Label(900,31,TEXT("A  Select     B  Back     L / R  Pages     +  Next"),11,Teal,1,0,235);
    if (PadNaming) {DrawNamePad(D);return;}
    D.Label(684,74,Titles[Tab],24,Paper,2,0,535);
    if (!Test||TitleTest)
        D.Button(1142,31,84,36,TEXT("Title"),[this]{ReturnToTitle(false);},false,false,12);
    D.Button(1234,31,82,36,TEXT("Exit"),[this]{ExitPreview();},false,false,12);
    if (Credits||Confirm)
    {
        Hits.Reset();
        D.Label(686,189,Credits?TEXT("Rules and artwork"):TEXT("Replace this journey?"),22,Gold,2);
        if (Credits)
        {
            D.Wrap(686,253,608,License,14);
            D.Wrap(686,491,602,TEXT("The character builder adapts the level 1 rules. Spells and class feature selections are still in development."),14,Grey);
            D.Wrap(686,604,602,TEXT("Boston art made with OpenAI image generation. Classic sprites from Glimdrath. Cinzel by the Cinzel Project Authors, SIL Open Font License 1.1."),14,Grey);
        }
        else
        {
            D.Wrap(686,260,606,TEXT("Signing a new contract replaces the saved character and their Boston checkpoint on this Mac."),15);
            D.Button(1086,760,226,52,TEXT("Replace and sign"),[this]{StartStreet(true);},false,true);
        }
        D.Button(684,760,123,52,TEXT("Back"),[this]{Change(Tab);});
        return;
    }
    static const TCHAR* Tabs[]={TEXT("Identity"),TEXT("Look"),TEXT("Origin"),TEXT("Scores"),TEXT("Skills"),TEXT("Contract")};
    for (int I=0;I<6;I++)
    {
        float X=684+I*106;
        D.Label(X,131,Tabs[I],13,I==Tab?Gold:Grey,1,102);
        D.Box(X,153,102,I==Tab?3:1,I==Tab?Gold:LineColor);
        Hits.Add({FSlateRect(X,110,X+104,157),[this,I]{Change(I);}});
    }
    Creator(D);
    D.Box(683,741,633,1,LineColor);
    if (!Warning.IsEmpty()) D.Label(684,721,Warning,12,Gold,1,0,630);
    D.Button(684,763,122,51,Tab?TEXT("Back"):(!Test||TitleTest?TEXT("Title"):TEXT("Credits")),[this]{
        if(Tab) Change(Tab-1);
        else if (!Test||TitleTest) ReturnToTitle(false);
        else {Credits=true;NameBox->SetVisibility(EVisibility::Collapsed);}
    });
    if (Existing&&Tab==0&&(Test&&!TitleTest)) D.Button(820,763,155,51,TEXT("Continue save"),[this]{Resume(false);},false,false,12);
    const bool CanApply=Existing&&P.Species==SavedSpecies&&P.CharacterClass==SavedClass&&
        !FPartnerLook::StaticStruct()->CompareScriptStruct(&P.Look,&SavedLook,0);
    if (CanApply&&Tab==1)
        D.Button(820,763,257,51,TEXT("Save look & continue"),[this]{Resume(true);},false,false,13);
    if (Tab==0 && !Section)
    {
        if (CanApply)
            D.Button(1006,664,310,43,TEXT("Save look & continue"),[this]{Resume(true);},false,false,14);
        D.Button(684,664,CanApply?310:632,43,CanApply?TEXT("Review new contract"):TEXT("Review contract with these choices"),[this]{
            if (Sheet.P.Name.TrimStartAndEnd().IsEmpty()||Sheet.P.Name.Len()>24) {Next();return;}
            Warning.Empty(); Change(5);
        });
    }
    const TCHAR* NextLabel[]={TEXT("Customize   >"),TEXT("Origin   >"),TEXT("Scores   >"),TEXT("Skills   >"),TEXT("Review   >"),TEXT("Sign and enter")};
    D.Button(1093,763,223,51,Tab==0&&Section?TEXT("Use selection"):NextLabel[Tab],[this]{Next();},false,true,14);
}
}
