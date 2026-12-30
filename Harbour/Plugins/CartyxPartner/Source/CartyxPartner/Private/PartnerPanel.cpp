#include "PartnerPanel.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"

namespace Crew
{
void SPartnerPanel::Construct(const FArguments& Args)
{
    World=(GEngine&&GEngine->GameViewport)?GEngine->GameViewport->GetWorld():nullptr;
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
    if (TitleTest)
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
    bool BowOk=Art.Ep1SeaBackdrop.Load(TEXT("Title/Episode1/GalleonBackdrop.png"));
    for (int I=0;I<6;++I)
        BowOk=BowOk && Art.Ep1ShipBow[I].Load(FString::Printf(TEXT("Title/Episode1/GalleonTrio_%d.png"),I));
    Art.HasEp1TitleArt=WordmarkOk && BowOk;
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
    Settings.Apply(World.Get(),false);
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
    // Future multi-map routing hook: if Slot.MapId differs from current map,
    // travel will load /Game/.../<MapId> before entering gameplay.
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
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering=true;
    Paused=false;
    ClearInput();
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
    if (Delta>0.0001f) SmoothedFps=FMath::Lerp(SmoothedFps,1.f/Delta,0.1f);
    PadTick(Delta);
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
        Street.Step(MoveAxis(),Run,Delta);
    }
    Invalidate(EInvalidateWidgetReason::Paint);
}
int32 SPartnerPanel::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    auto* Self=const_cast<SPartnerPanel*>(this);
    Self->Hits.Reset();
    const FGeometry Layout=Design(G);
    FPage D{Layout,Out,Layer,Self->Hits,PadActive?FVector2D(-1,-1):FVector2D(Layout.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos()))};
    Self->Draw(D);
    if (Settings.Data.Video.ShowFPS)
    {
        D.Frame(1248,808,92,28,Fade(Black,0.82f),Bronze);
        D.Label(1248,822,FString::Printf(TEXT("%.0f FPS"),SmoothedFps),11,Gold,1,92);
    }
    const bool ShowPadFocus=PadActive && (Screen!=EGameScreen::Playing || Paused || Street.Map || Street.DockPreview);
    if (ShowPadFocus) Self->DrawFocus(D);
    return SCompoundWidget::OnPaint(Args,Layout,Clip,Out,D.Layer+1,Style,Enabled);
}

void SPartnerPanel::Draw(FPage& D)
{
    if (Screen==EGameScreen::Title) {DrawTitleScreen(D); return;}
    if (Screen==EGameScreen::LoadGame) {DrawLoadGame(D); return;}
    if (Screen==EGameScreen::Credits) {DrawCreditsScreen(D); return;}
    if (Screen==EGameScreen::Settings) {DrawSettingsScreen(D); return;}
    if (Screen==EGameScreen::Playing || Street.Started)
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
    D.Label(0,84,TEXT("Episode 1 - Gaa-wanishingig Abinoojiinyag"),11,Gold,1,640,220);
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
    double Pace=Running?FGait::Run:FGait::Walk;
    double Phase=FMath::Frac(Time*Pace/FGait::Cycle(Running,Sheet.Kind().Scale*P.Look.Height*.01f*Sheet.StrideScale()));
    int Pose=Preview?FGait::Frame(Phase,Running):int64(Time*5.5)%8;
    const float Span=P.Look.Boston?.25f:.125f;
    float U=P.Look.Boston?(Preview?(int(Phase*4)&3)*Span:0.f):Pose%8*Span;
    float V=(Pose/8)/3.f;
    const bool Portrait=P.Look.Boston&&ClassPortrait&&!Preview;
    if (Portrait) U=Span;
    if (Tab==1 && CloseUp)
    {
        if (!P.Look.Boston) V+=(1-Sheet.Kind().Shape[1])*.154f;
        V+=Sheet.CollarDrop()/1632.f;
        Art.Sprite.Brush.SetUVRegion(FBox2f({U+Span*.25f,V+.014f},{U+Span*.75f,V+.197f}));
        D.Box(105,139,430,470,Ink::White,&Art.Sprite.Brush);
    }
    else
    {
        float H=5.22f*Sheet.Kind().Scale*P.Look.Height;
        if (P.Look.Boston&&!Preview) H*=1.f+FMath::RoundToInt(1.+FMath::Sin(Time*2.13))/178.f;
        // Boston fits the garment inside the atlas. Keep the head square.
        float W=P.Look.Boston?H:5.22f*Sheet.Kind().Scale*P.Look.Build;
        Art.Sprite.Brush.SetUVRegion(FBox2f({U,V},{U+Span,V+1.f/3.f}));
        D.Box(320-W*.5f,618-H*114.f/136,W,H,Ink::White,&Art.Sprite.Brush);
    }
    if (P.Look.Boston&&!(Tab==1&&CloseUp))
    {
        const FString Caption=!Sheet.HasWardrobe()?Title(P.Species)+TEXT("   ·   Body preview"):
            Portrait?Title(P.CharacterClass)+TEXT(" portrait"):FString(FSheet::OutfitName(Sheet.Outfit()))+TEXT("   ·   Travel gear");
        D.Frame(181,126,278,35,Fade(Dark,.86f),Bronze);
        D.Label(181,144,Caption,12,Paper,1,278);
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
