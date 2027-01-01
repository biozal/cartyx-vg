#include "PartnerPanel.h"
#include "PartnerMotion.inl"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"

namespace Crew
{
void SPartnerPanel::Overlay(FPage& D)
{
    auto& P=Sheet.P;
    auto Goal=Street.Goal();
    auto Near=Street.Nearby();
    float Diff=Goal.Pos.Y-Street.Player.Y;
    bool Finished=P.ChapterStep>=6;
    auto Hud=[&](float X,float Y,float W,float H)
    {
        D.Box(X,Y,W,H,Fade(Black,.9f));
        D.Box(X,Y,3,H,Gold);
        D.Box(X+3,Y,W-3,1,Fade(Bronze,.68));
    };
    if (Street.DockPreview)
    {
        static const TCHAR* Builds[]={TEXT("Slim"),TEXT("Average"),TEXT("Muscular"),TEXT("Heavy")};
        Hud(24,24,487,76);
        D.Label(44,47,TEXT("Long Wharf    /    Character study"),15,Gold,1);
        D.Label(44,77,TEXT("Print seller     ·     Female druid     ·     Male ranger     ·     Cooper"),12,Paper);
        D.Button(527,25,171,40,Street.OriginalResidents?TEXT("N    Original NPCs"):TEXT("N    New NPCs"),
            [this]{Street.ToggleResidents();},false,false,12);
        D.Button(707,25,163,40,Street.FineDetail?TEXT("P    Double detail"):TEXT("P    Single detail"),
            [this]{Street.ToggleDensity();},false,false,12);
        D.Button(879,25,161,40,Street.OriginalHead?TEXT("H    Previous size"):TEXT("H    Smaller heads"),
            [this]{Street.ToggleHead();},false,false,12);
        D.Button(1049,25,148,40,FString(TEXT("B     "))+Builds[Street.FitBuild],
            [this]{Street.FitBuild=(Street.FitBuild+1)%4;},false,false,12);
        D.Button(1206,25,127,40,Street.InspectFit?TEXT("Z    Game view"):TEXT("Z    Zoom"),
            [this]{Street.InspectFit=!Street.InspectFit;},false,false,12);
        D.Button(527,74,171,36,TEXT("F    NPC faces   ")+Num(Street.ResidentFace+1)+TEXT("/4"),
            [this]{Street.NextResidentFace();},false,false,12);
        D.Button(707,74,163,36,TEXT("T    NPC dyes   ")+Num(Street.ResidentDye+1)+TEXT("/4"),
            [this]{Street.NextResidentDye();},false,false,12);
        D.Button(1206,74,127,36,TEXT("Esc    Exit"),[this]{ExitPreview();},false,false,12);
        return;
    }
    if (Street.Map)
    {
        D.Box(-1600,-900,4560,2650,Fade(Black,.63f));
        D.Frame(136,74,1088,703,Dark,Bronze);
        D.Label(186,135,TEXT("Boston"),31,Paper,2);
        D.Label(186,189,TEXT("LONG WHARF    /    THE ROAD INLAND"),11,Gold,1);
        D.Button(1057,115,119,44,PadActive?TEXT("Back   B"):TEXT("Back   M"),[this]{Street.Map=false;});
        if (PadActive)
        {
            D.Button(713,115,137,44,TEXT("Save"),[this]{Command(EKeys::F5);});
            D.Button(863,115,181,44,TEXT("Save and exit"),[this]{ExitPreview();});
            if (Street.SaveFailed||Street.Clock-SavedAt<2.)
                D.Label(1174,188,Street.SaveFailed?TEXT("Save failed"):TEXT("Journey saved"),13,Gold,1,-1);
        }
        D.Frame(183,235,990,303,Slate,LineColor);
        D.Box(184,236,408,301,Hex(TEXT("163047")));
        auto X=[](float Y){return 216+(Y+4100)*.045f;};
        D.Box(X(-4100),379,381,18,Bronze);
        D.Box(X(4400),382,526,12,LineColor);
        D.Box(X(-4100),387,916,2,Gold);
        D.Label(214,505,TEXT("BOSTON HARBOR"),11,Teal,1);
        const int Locations[]={-3500,-2200,0,1480,3550,4890,6550,9580,10780,13600,15200};
        const TCHAR* Names[]={TEXT("Chandlery"),TEXT("Landing"),TEXT("Customs"),TEXT("Stalls"),TEXT("Sail loft"),TEXT("Market"),TEXT("The Anchor"),TEXT("Town House"),TEXT("Printer"),TEXT("Chapel"),TEXT("Coach yard")};
        for(int I=0;I<11;++I)
        {
            float U=X(Locations[I]);bool Up=I%2==0;
            D.Box(U,Up?325:388,1,63,Bronze);
            D.Jewel(U,388,5,Gold);
            D.Label(U-70,Up?304:470,Names[I],12,Paper,1,140);
        }
        const int Inside=Street.Room();
        const float HousePos[]={0,3450,6602,10702,13747};
        float Here=Inside?HousePos[Inside]:Street.Player.Y;
        D.Jewel(X(Here),388,11,Teal);
        D.Jewel(X(Here),388,6,Dark);
        if (!Finished) D.Jewel(X(Inside?Here:Goal.Pos.Y),365,9,Gold);
        D.Jewel(192,594,6,Teal); D.Label(216,594,Sheet.P.Name+TEXT("   /   ")+Street.District(),15,Teal,1);
        D.Jewel(192,644,6,Gold);D.Label(216,644,Finished?TEXT("The wagon is ready. Explore at your own pace."):Goal.Label,15,Gold,1);
        D.Button(186,670,224,36,TEXT("T   Time: ")+Street.Sky.PhaseName(),[this]{Street.Sky.CyclePhase(Street.Clock);},false,false,12);
        D.Button(422,670,232,36,TEXT("C   Clouds: ")+Street.Sky.CloudName(),[this]{Street.Sky.CycleClouds(Street.Clock);},false,false,12);
        D.Button(666,670,214,36,TEXT("F   Weather: ")+Street.Sky.WeatherName(),[this]{Street.Sky.CycleWeather(Street.Clock);},false,false,12);
        D.Button(892,670,192,36,Street.Sky.AutoCycle?TEXT("U   Cycle: On"):TEXT("U   Cycle: Off"),[this]{Street.Sky.ToggleCycle(Street.Clock);},Street.Sky.AutoCycle,false,12);
        D.Label(186,750,PadActive?TEXT("Stick / D-pad   Walk      R / ZR   Run      A   Interact      B   Back      L   Waves      −   Save      X / +   Map"):
            TEXT("WASD   Walk       Shift   Run       E   Interact       R   Waves       F5   Save       Esc   Save and exit"),12,Grey);
        if (P.Look.Boston) D.Label(186,721,FString(PadActive?TEXT("Y"):TEXT("V"))+TEXT("    Change outfit    /    ")+FSheet::OutfitName(Sheet.Outfit()),13,Teal);
        D.Label(578,721,PadActive?TEXT("Right stick click    Sailor equipment"):TEXT("G    Sailor equipment"),13,Teal);
        return;
    }
    if (!Street.Dialog()&&!Street.Room()&&Street.Chat.A&&Street.Talking(Street.Chat.A))
    {
        const auto& Who=*Street.People[Street.Speaker()];
        FVector2D Pos;
        auto* PC=World->GetFirstPlayerController();
        if (PC&&PC->ProjectWorldLocationToScreen(FVector(Who.Pos,Who.HeightAtFeet+Who.Height*.71f),Pos))
        {
            int32 W=0,H=0;
            PC->GetViewportSize(W,H);
            double Scale=FMath::Min(W/1360.,H/850.);
            if (Scale>0)
            {
                Pos=FVector2D(680,425)+(Pos-FVector2D(W*.5,H*.5))/Scale;
                if (Pos.Y>157&&Pos.Y<742&&Pos.X>30&&Pos.X<1330)
                {
                    const FString Line=Street.Speaker()==Street.Chat.A?Street.Chat.Question:Street.Chat.Answer;
                    float Width=D.SizeOf(Line,D.Font(13)).X+34;
                    float X=FMath::Clamp(float(Pos.X)-Width*.5f,15.f,1345.f-Width);
                    D.Jewel(Pos.X,Pos.Y-14,6,Bronze);
                    D.Frame(X,Pos.Y-51,Width,38,Fade(Black,.95),Bronze);
                    D.Label(X,Pos.Y-32,Line,13,Paper,0,Width);
                }
            }
        }
    }
    Hud(25,23,474,82);
    D.Label(46,49,Street.District(),16,Gold,2);
    float Depth=Goal.Pos.X-Street.Player.X;
    FString Arrow=FMath::Abs(Depth)>FMath::Abs(Diff)?(Depth>0?(PadActive?TEXT("   ↑"):TEXT("   W")):(PadActive?TEXT("   ↓"):TEXT("   S"))):
        Diff>=0?TEXT("  >"):TEXT("  <");
    FString Metric=Num(FMath::CeilToInt(FVector2D::Distance(Goal.Pos,Street.Player)/100.))+TEXT(" m");
    FString Nav=Finished?TEXT("The wagon is ready   ·   Explore Boston"):Goal.Label;
    D.Label(46,82,Nav,13,Paper,1,0,385);
    if (!Finished) D.Label(482,82,Goal.Near(Street.Player)?(PadActive?TEXT("A"):TEXT("E")):Metric+Arrow,13,Teal,1,-1);
    if (Street.Room()&&!Street.Dialog())
        D.Button(900,25,208,40,PadActive?TEXT("Return outside    B"):TEXT("Return outside    X"),[this]{Street.Leave();},false,false,12);
    D.Button(1117,25,115,40,PadActive?TEXT("Map   X"):TEXT("Map   ")+FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::Map)),[this]{Street.Map=true;},false,false,12);
    D.Button(1241,25,92,40,(!Test||TitleTest)?TEXT("Menu"):TEXT("Exit"),[this]{
        if (!Test||TitleTest) {Paused=true; ClearInput(); PadFocus={-1,-1};}
        else ExitPreview();
    },false,false,12);
    if (!Street.Room() && Street.Clock-SavedAt<2.) D.Label(952,45,TEXT("Journey saved"),13,Gold,1,148);
    else if (!Street.Room() && Street.Clock-Street.Sky.ChangedAt<3.5)
    {
        Hud(710,25,396,40);
        D.Label(710,45,Street.Sky.Summary(),12,Gold,1,396,376);
    }
    if (Street.SaveFailed)
    {
        Hud(304,108,752,42);
        D.Label(304,130,PadActive?TEXT("Save failed. Press − to retry."):TEXT("Save failed. F5 to retry. Esc again exits without saving."),13,Gold,1,752);
    }
    if (Street.Dialog())
    {
        const auto& Talk=Street.Lines[Street.Line];
        const bool Traveler=Talk.Actor==0&&P.Look.Boston;
        const bool Portrait=Traveler||(Talk.Actor>=1&&Talk.Actor<=3);
        Hud(148,137,1064,218);
        if (Traveler)
        {
            // Same portrait and custom head as the contract, cropped to the
            // same 112-unit bust as the companions in their half-size cells.
            const float Drop=Sheet.CollarDrop();
            const float PreviewH=float(FArt::PlayerPreviewRows*544);
            Art.Sprite.Brush.SetUVRegion(FBox2f({704.f/2176.f,(84.f+Drop)/PreviewH},{928.f/2176.f,(308.f+Drop)/PreviewH}));
            D.Box(162,149,192,192,Ink::White,&Art.Sprite.Brush);
        }
        else if (Portrait)
        {
            const int Tile=Street.DialogueTile(Talk.Actor);
            auto& Brush=Art.Companion[Talk.Actor-1].Brush;
            const float U=(Tile%4)*.25f,V=(Tile/4)/6.f;
            Brush.SetUVRegion(FBox2f({U,V},{U+.25f,V+1.f/6.f}));
            D.Box(162,149,192,192,Ink::White,&Brush);
        }
        float Start=Portrait?374:185;
        D.Label(Start,178,Talk.Speaker,18,Gold,2,0,540);
        D.Wrap(Start,218,1170-Start,Talk.Text,16);
        if (Street.Choosing&&Street.Line==Street.Lines.Num()-1)
        {
            bool First=Street.Pending==2;
            auto Choice=[&](int I,const TCHAR* Label)
            {
                bool Selected=PadActive&&PadChoice==I;
                FString Prefix=PadActive?(Selected?TEXT("A    "):TEXT("")):Num(I+1)+TEXT("    ");
                D.Button(185+I*503,287,488,46,Prefix+Label,[this,I]{Street.Act(I+1);},Selected,Selected);
            };
            Choice(0,First?TEXT("Shelter in the sail loft"):TEXT("Sign my name"));
            Choice(1,First?TEXT("Distract the watch"):TEXT("Use the guild’s mark"));
        }
        else D.Button(997,288,180,44,PadActive?TEXT("Continue   A"):TEXT("Continue   E"),[this]{Street.Act();},false,false,12);
    }
    else if (!Near.Label.IsEmpty())
    {
        D.Button(444,764,472,53,(PadActive?TEXT("A     "):TEXT("E     "))+Near.Label,[this]{Street.Act();},false,true);
    }
    else
    {
        Hud(25,773,946,50);
        const FString KbHint = FString::Printf(TEXT("%s%s%s%s Walk   %s Run   %s Interact   %s Map   %s Menu   %s Sky   %s Clouds   %s Weather"),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::MoveNorth)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::MoveWest)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::MoveSouth)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::MoveEast)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::Sprint)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::Interact)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::Map)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::PauseMenu)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::SkyTime)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::SkyClouds)),
            *FGameSettings::FriendlyKeyName(Settings.GetKey(EGameAction::SkyWeather)));
        D.Label(44,799,PadActive?TEXT("Stick / D-pad   Walk     R / ZR   Run     A   Interact     X   Map     Menu   Pause     ZL + D-pad   Sky"):KbHint,12,Paper,1,0,910);
    }
}

void SPartnerPanel::TitleTestStep()
{
    auto Shot=[](FString Name)
    {
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Agent")/Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(File,true,false);
    };
    auto Verify=[](bool Ok,const TCHAR* Msg)
    {
        if (!Ok) UE_LOG(LogTemp,Error,TEXT("TITLE CHECK FAILED %s"),Msg);
    };

    if (GLevelLaunch.TitleTestPhase==0)
    {
        if (TestFrame==18)
        {
            Verify(TitleWorldMode && Screen==EGameScreen::Title &&
                   TitleCrew[0].Actor.IsValid() && TitleCrew[1].Actor.IsValid() && TitleCrew[2].Actor.IsValid() &&
                   Art.HasEp1TitleArt && Art.HasEp3TitleArt,TEXT("3D title screen loaded with real in-game Adam, Sandra & Joey"));
            Verify(Saves.IsEmpty(),TEXT("fresh title has no saves"));
            TitlePoseOverride=0; // Looking up at moonlight & stars
            TickTitleStage(FPlatformTime::Seconds());
        }
        if (TestFrame==22) Shot(TEXT("TitleScreen"));
        if (TestFrame==26) {TitlePoseOverride=2; TickTitleStage(FPlatformTime::Seconds());} // Looking warmly at each other
        if (TestFrame==30) Shot(TEXT("TitleScreenLookEachOther"));
        if (TestFrame==34) {TitlePoseOverride=4; TickTitleStage(FPlatformTime::Seconds());} // Move into hug — Step 1 reaching out
        if (TestFrame==38) Shot(TEXT("TitleScreenHugReach"));
        if (TestFrame==42) {TitlePoseOverride=6; TickTitleStage(FPlatformTime::Seconds());} // Joey hugs Sandra
        if (TestFrame==46) Shot(TEXT("TitleScreenHug"));
        if (TestFrame==50)
        {
            TitlePoseOverride=-1;
            CreditsTab=0;
            OpenScreen(EGameScreen::Credits,EGameScreen::Title);
        }
        if (TestFrame==58)
        {
            Verify(Screen==EGameScreen::Credits && CreditSections.Num()>=4,TEXT("credits screen sections"));
            Shot(TEXT("TitleCredits"));
        }
        if (TestFrame==64)
        {
            SettingsTab=0;
            OpenScreen(EGameScreen::Settings,EGameScreen::Title);
        }
        if (TestFrame==72) Shot(TEXT("TitleSettingsVideo"));
        if (TestFrame==78) {SettingsTab=1; Settings.SetQualityPreset(2); Settings.Apply(World.Get(),false);}
        if (TestFrame==86) Shot(TEXT("TitleSettingsGraphics"));
        if (TestFrame==92) {SettingsTab=2; Settings.Data.Audio.MasterVolume=70; Settings.Apply(World.Get(),false);}
        if (TestFrame==100) Shot(TEXT("TitleSettingsAudio"));
        if (TestFrame==106)
        {
            SettingsTab=3;
            Settings.SetKey(EGameAction::Interact,EKeys::G);
            Verify(Settings.GetKey(EGameAction::Interact)==EKeys::G,TEXT("keyboard rebind"));
        }
        if (TestFrame==114) Shot(TEXT("TitleSettingsKeyboard"));
        if (TestFrame==120)
        {
            SettingsTab=4;
            Settings.Data.Controller.DeadzonePercent=20;
            Settings.SetPadKey(EPadAction::Map,EKeys::Gamepad_FaceButton_Top);
            Verify(Settings.Save(),TEXT("settings save"));
            FGameSettings Check;
            Verify(Check.Load() && Check.GetKey(EGameAction::Interact)==EKeys::G &&
                   Check.Data.Audio.MasterVolume==70 && Check.Data.Controller.DeadzonePercent==20 &&
                   Check.Data.Graphics.QualityPreset==2,TEXT("settings reload persistence"));
        }
        if (TestFrame==128) Shot(TEXT("TitleSettingsController"));
        if (TestFrame==134)
        {
            Settings.ResetDefaults();
            Settings.Apply(World.Get(),false);
            Settings.Save();
            OpenScreen(EGameScreen::Title);
        }
        if (TestFrame==140)
        {
            StartNewGame();
            Sheet.P.Name=TEXT("Elowen");
            if (NameBox.IsValid()) NameBox->SetText(FText::FromString(Sheet.P.Name));
            Verify(Screen==EGameScreen::Creator,TEXT("new game opens creator"));
            GLevelLaunch.TitleTestPhase=1;
            Verify(StartStreet(true),TEXT("travel from 3D title creator to BostonChapter"));
        }
        return;
    }

    if (GLevelLaunch.TitleTestPhase==1)
    {
        if (TestFrame==28)
        {
            Verify(!TitleWorldMode && Screen==EGameScreen::Playing && Street.Started,TEXT("BostonChapter entered after OpenLevel"));
            Street.Jump({-35,1480});
            Verify(Street.Save(),TEXT("save at market stalls"));
            Paused=true;
        }
        if (TestFrame==38) Shot(TEXT("PauseMenu"));
        if (TestFrame==46)
        {
            GLevelLaunch.TitleTestPhase=2;
            ReturnToTitle(true);
        }
        return;
    }

    if (GLevelLaunch.TitleTestPhase==2)
    {
        if (TestFrame==20)
        {
            Verify(TitleWorldMode && Screen==EGameScreen::Title && !Street.Started && Saves.Num()==1,TEXT("returned to 3D title with save"));
            TitlePoseOverride=0;
            TickTitleStage(FPlatformTime::Seconds());
        }
        if (TestFrame==26) Shot(TEXT("TitleScreenWithSave"));
        if (TestFrame==32) OpenScreen(EGameScreen::LoadGame,EGameScreen::Title);
        if (TestFrame==40)
        {
            Verify(Screen==EGameScreen::LoadGame && Saves.Num()==1 && Saves[0].Name==TEXT("Elowen"),TEXT("load game lists saved character"));
            Shot(TEXT("LoadGameScreen"));
        }
        if (TestFrame==48)
        {
            GLevelLaunch.TitleTestPhase=3;
            Verify(LoadSavedGame(Saves[0]),TEXT("load saved game from 3D title back to BostonChapter"));
        }
        return;
    }

    if (GLevelLaunch.TitleTestPhase==3)
    {
        if (TestFrame==28)
        {
            Verify(!TitleWorldMode && Screen==EGameScreen::Playing && Street.Started && FMath::Abs(Street.Player.Y-1480.)<80.,TEXT("restored saved position in BostonChapter"));
            UE_LOG(LogTemp,Display,TEXT("TITLE checks finished"));
            FPlatformMisc::RequestExit(false);
        }
    }
}

// Exercise the native UI, both branches and the actual local save reader. The
// PartnerTest flag directs every write to a separate file, including autosaves.
void SPartnerPanel::TestStep()
{
    ++TestFrame;
    if (TitleTest) {TitleTestStep(); return;}
    auto Shot=[](FString Name)
    {
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Agent")/Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(File,true,false);
    };
    auto Verify=[](bool Ok,const TCHAR* Msg)
    {
        if (!Ok) UE_LOG(LogTemp,Error,TEXT("CHAPTER CHECK FAILED %s"),Msg);
    };
    static const bool SkySuite=FParse::Param(FCommandLine::Get(),TEXT("SkyTest"));
    if (SkySuite)
    {
        struct FSkyShot { const TCHAR* Name; ESkyPhase P; ECloudMode C; EWeatherMode W; FVector2D Loc; };
        static const FSkyShot Shots[] = {
            {TEXT("Sky_01_DayClear"),      ESkyPhase::Day,    ECloudMode::Clear,    EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_02_DayClouds"),     ESkyPhase::Day,    ECloudMode::Partly,   EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_15_DayOvercast"),   ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_03_GoldenClouds"),  ESkyPhase::Golden, ECloudMode::Partly,   EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_04_DuskClouds"),    ESkyPhase::Dusk,   ECloudMode::Partly,   EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_05_NightClear"),    ESkyPhase::Night,  ECloudMode::Clear,    EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_06_NightClouds"),   ESkyPhase::Night,  ECloudMode::Partly,   EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_16_NightOvercast"), ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_07_DawnClouds"),    ESkyPhase::Dawn,   ECloudMode::Partly,   EWeatherMode::Dry,      {-35,-138}},
            {TEXT("Sky_17_DayDrizzle"),    ESkyPhase::Day,    ECloudMode::Partly,   EWeatherMode::Drizzle,  {-35,-138}},
            {TEXT("Sky_08_DayRain"),       ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Rain,     {-35,-138}},
            {TEXT("Sky_18_DayDownpour"),   ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Downpour, {-35,-138}},
            {TEXT("Sky_09_NightRain"),     ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Rain,     {-35,-138}},
            {TEXT("Sky_10_DaySnow"),       ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Snow,     {-35,-138}},
            {TEXT("Sky_11_NightSnow"),     ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Snow,     {-35,-138}},
            {TEXT("Sky_12_SquareDay"),     ESkyPhase::Day,    ECloudMode::Partly,   EWeatherMode::Dry,      {-110,9610}},
            {TEXT("Sky_13_SquareRain"),    ESkyPhase::Dusk,   ECloudMode::Overcast, EWeatherMode::Rain,     {-110,9610}},
            {TEXT("Sky_14_SquareSnow"),    ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Snow,     {-110,9610}},
        };
        if (TestFrame==8)
        {
            Verify(StartStreet(false),TEXT("enter sky showcase"));
        }
        if (Street.Started && TestFrame>=130)
        {
            const int StepFrames=28;
            const int Local=TestFrame-130;
            const int Idx=Local/StepFrames;
            const int Sub=Local%StepFrames;
            if (Idx<UE_ARRAY_COUNT(Shots))
            {
                const auto& S=Shots[Idx];
                if (Sub==0)
                {
                    Street.Jump(S.Loc);
                    Street.Sky.SetPreset(S.P,S.C,S.W,true);
                    Street.Sky.ChangedAt=Street.Clock;
                }
                if (Sub==22)
                {
                    UE_LOG(LogTemp,Display,TEXT("SKY SHOT %s (%s)"),S.Name,*Street.Sky.Summary());
                    Shot(S.Name);
                }
            }
            else if (Sub==8)
            {
                UE_LOG(LogTemp,Display,TEXT("SKY showcase finished"));
                ExitPreview();
            }
        }
        return;
    }
    static const bool Traverse=FParse::Param(FCommandLine::Get(),TEXT("ChapterWalk"));
    if (Traverse)
    {
        // The benchmark runs the normal movement, collision and camera logic.
        // AgentCapture stops the process after the timed stretch.
        if (TestFrame==9)
        {
            Sheet.P.ChapterStep=3;
            Verify(StartStreet(false),TEXT("enter route test"));
        }
        if (TestFrame>=235 && Street.Started)
        {
            auto Position=Street.Player;
            Keys.Reset();
            // Use the clear aisle on the near side of the pier and the road.
            if (Position.Y>3060 && Position.Y<11500) Keys.Add(EKeys::LeftShift);
            if (Position.Y<16040)
            {
                double Lane=Position.Y<4490?-119.:-266.;
                if (Position.X>Lane) Keys.Add(EKeys::S);
                else Keys.Add(EKeys::D);
            }
            else if (TestFrame>0)
            {
                UE_LOG(LogTemp,Display,TEXT("CHAPTER traversed Long Wharf to coach yard at %.2f seconds"),Street.Clock);
                TestFrame=-100000;
            }
            if (Street.Clock>68) ExitPreview();
        }
        return;
    }
    // Exercise the same Slate hit testing and focus path as a real player.
    auto& App=FSlateApplication::Get();
    auto Click=[this,&App](float X,float Y)
    {
        auto Window=App.FindWidgetWindow(SharedThis(this));
        auto At=Design(GetCachedGeometry()).LocalToAbsolute(FVector2D(X,Y));
        if (!Window) {UE_LOG(LogTemp,Error,TEXT("No Slate window"));return;}
        const TSet<FKey> Pressed={EKeys::LeftMouseButton},Released;
        App.ProcessMouseButtonDownEvent(Window->GetNativeWindow(),FPointerEvent(0,At,At,Pressed,EKeys::LeftMouseButton,0,FModifierKeysState()));
        App.ProcessMouseButtonUpEvent(FPointerEvent(0,At,At,Released,EKeys::LeftMouseButton,0,FModifierKeysState()));
    };
    auto Key=[&App](FKey K,bool Down)
    {
        FKeyEvent Event(K,FModifierKeysState(),0u,false,0u,0u);
        if (Down) App.ProcessKeyDownEvent(Event); else App.ProcessKeyUpEvent(Event);
    };
    if (TestFrame==5&&CastStudy()&&FParse::Param(FCommandLine::Get(),TEXT("PartnerTest")))
        Verify(FArt::CheckWardrobe(Sheet),TEXT("Catfolk wardrobe, armor dyes and body designs"));
    if (TestFrame==5&&FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))&&FParse::Param(FCommandLine::Get(),TEXT("HeadFit")))
    {
        FSheet Body=Sheet;
        Body.New();
        Body.P.Name=TEXT("Body study");
        Body.P.Look.Build=92;
        Body.SetSpecies(2);
        Verify(Body.BostonDwarf()&&Body.BuildIndex()==1,TEXT("slim human selects heavy dwarf"));
        Body.P.Look.DwarfBuild=3;
        Body.SetSex(TEXT("male"));
        Body.SetClass(0);
        FSheet Restored=Sheet;
        Verify(Body.Save()&&Restored.Load()&&Restored.BostonDwarf()&&Restored.BuildIndex()==3,TEXT("saved dwarf build"));
        Body.SetSpecies(0);
        Verify(!Body.CollarDrop()&&!Body.BuildIndex(),TEXT("return to slim human"));
        Body.SetSpecies(2);
        Verify(Body.BuildIndex()==3,TEXT("return to massive dwarf"));
        Body.P.Look.Boston=false;
        Verify(!Body.CollarDrop()&&Body.StrideScale()==1,TEXT("classic uses its own dwarf shape"));
        Body.P.Look.Boston=true;
        Body.RollAppearance();
        Verify(Body.BostonDwarf()&&Body.BuildIndex()>=0&&Body.BuildIndex()<=3&&Body.P.Look.Build==92,TEXT("random dwarf keeps human build"));
        Verify(FArt::CheckHeadFits(Sheet),TEXT("head, neck and collar registration"));
        if (CastStudy())
        {
            FSheet Example=Sheet;
            Example.New();
            Example.P.Name=TEXT("Cast study");
            FArt Renderer;
            for(int I=9;I<Example.Data.Species.Num();++I)
            {
                Example.SetSpecies(I);
                for (const auto* Sex:{TEXT("male"),TEXT("female")})
                {
                    Example.SetSex(Sex);
                    auto& L=Example.P.Look;
                    if (!Example.Kind().Coats.IsEmpty())
                    {
                        L.House=L.Sex==TEXT("female");
                        L.Coat=L.House?1:Example.Kind().Coats.Num()-1;
                    }
                    L.Face=Example.Faces().Last();
                    FSheet Loaded=Sheet;
                    Verify(Example.Save()&&Loaded.Load()&&Loaded.P.Look.House==L.House&&Loaded.P.Look.Coat==L.Coat&&
                        Loaded.P.Look.Face==L.Face&&Loaded.P.Species==Example.P.Species,TEXT("study appearance round trip"));
                    Verify(Renderer.Compose(Example,1)&&Renderer.Compose(Example,3,true),TEXT("study portrait and world sprite"));
                }
            }
            Example.SetSpecies(0);
            Verify(Example.Valid()&&Renderer.Compose(Example,1),TEXT("return from study body to human"));
            // Use the isolated study test slot to simulate a pre-removal save.
            Example.SetSex(TEXT("male"));
            Example.P.Look.Beard=TEXT("Toothbrush");
            FString OldSave;
            Verify(!Example.Valid()&&FJsonObjectConverter::UStructToJsonObjectString(Example.P,OldSave)&&
                FFileHelper::SaveStringToFile(OldSave,*SavePath())&&Example.Load()&&
                Example.P.Look.Beard==TEXT("none"),TEXT("retired beard loads clean shaven"));
            Example.P.Look.Beard=TEXT("Chevron");
            Verify(Example.Beards()[10]==TEXT("Chevron")&&Example.Save()&&Example.Load()&&
                Example.P.Look.Beard==TEXT("Chevron")&&Renderer.Compose(Example,1),TEXT("next beard survives removal"));
        }
    }
    // Capture the same default hire on both sides of the contract. This
    // also exercises each species' world material and stride at real size.
    FString Study;
    if (FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))&&FParse::Value(FCommandLine::Get(),TEXT("-StudySpecies="),Study))
    {
        if (TestFrame==5)
        {
            const int Kind=Sheet.Data.Species.IndexOfByPredicate([&](const auto& K){return K.Id==Study;});
            if (Kind==INDEX_NONE) {Verify(false,TEXT("unknown study species"));ExitPreview();return;}
            Sheet.SetSpecies(Kind);
            Refresh();
            Verify(Ready&&Sheet.P.Look.Height==100,TEXT("default species height"));
        }
        if (TestFrame==12) Shot(Study+TEXT("-Creator"));
        if (TestFrame==17)
        {
            if (!StartStreet(true)) {Verify(false,TEXT("study enter Boston"));ExitPreview();return;}
            Verify(FMath::IsNearlyEqual(Street.People[0]->Height,272.f*Sheet.Kind().Scale,.01f),TEXT("species street scale"));
        }
        if (TestFrame==55) Shot(Study+TEXT("-Dock"));
        if (TestFrame==60) Key(EKeys::D,true);
        if (TestFrame==66) {Shot(Study+TEXT("-Walk"));Key(EKeys::LeftShift,true);}
        if (TestFrame==73) Shot(Study+TEXT("-Run"));
        if (TestFrame==80) {UE_LOG(LogTemp,Display,TEXT("CHAPTER species study finished"));ExitPreview();}
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))&&FParse::Param(FCommandLine::Get(),TEXT("LookResume")))
    {
        // Exercise the existing-character path using PartnerTest.json only.
        if (TestFrame==5)
        {
            Sheet.SetClass(5);
            auto& L=Sheet.P.Look;
            L.Face=TEXT("stern"); L.Hair=TEXT("bun"); L.Cloth=TEXT("4e8a4c");
            L.Height=90; L.Build=94;
            Sheet.P.ChapterStep=2;Sheet.P.North=-295;Sheet.P.East=7224;
            Verify(Sheet.Save(),TEXT("create monk checkpoint"));
            Existing=true;SavedClass=Sheet.P.CharacterClass;SavedSpecies=Sheet.P.Species;SavedLook=L;
            Refresh();
        }
        if (TestFrame==15) Shot(TEXT("MonkIdentity"));
        if (TestFrame==20) Click(1244,592);
        if (TestFrame==25) Click(736,365);
        if (TestFrame==32) Shot(TEXT("MonkFaces"));
        if (TestFrame==35) Click(930,786);
        if (TestFrame==48)
        {
            FSheet Loaded=Sheet;
            Verify(Street.Started&&Loaded.Load()&&Loaded.P.ChapterStep==2&&Loaded.P.Look.Face==Loaded.Faces()[9]&&
                Loaded.P.Look.Hair==TEXT("bun")&&Loaded.P.CharacterClass==TEXT("monk")&&
                FMath::Abs(Loaded.P.East-7224)<2,TEXT("new appearance resumes same checkpoint"));
            Shot(TEXT("MonkMarket"));
        }
        if (TestFrame==62) {UE_LOG(LogTemp,Display,TEXT("CHAPTER resume look checks finished"));ExitPreview();}
        return;
    }
    if (Street.DockPreview)
    {
        auto Tap=[&](FKey K){Key(K,true);Key(K,false);};
        if (TestFrame==80)
        {
            Verify(Street.FineDetail&&!Street.OriginalResidents&&!Street.OriginalHead,TEXT("dock defaults"));
            Shot(TEXT("DockFitFine"));
        }
        if (TestFrame==93) Tap(EKeys::P);
        if (TestFrame==110)
        {
            Verify(!Street.FineDetail,TEXT("dock detail"));
            Shot(TEXT("DockFit"));
        }
        if (TestFrame==120) Tap(EKeys::Z);
        if (TestFrame==136) Shot(TEXT("DockFitClose"));
        if (TestFrame==146) Tap(EKeys::P);
        if (TestFrame==162)
        {
            Verify(Street.InspectFit&&Street.FineDetail,TEXT("dock closeup"));
            Shot(TEXT("DockFitCloseFine"));
        }
        if (TestFrame==173||TestFrame==181||TestFrame==189) Tap(EKeys::B);
        if (TestFrame==202)
        {
            Verify(Street.FitBuild==0&&Street.People[0]->LastFrame==0&&Street.People[1]->LastFrame==0,TEXT("dock builds"));
            Shot(TEXT("DockFitSlim"));
        }
        if (TestFrame==211) {Tap(EKeys::B);Tap(EKeys::N);}
        if (TestFrame==227)
        {
            Verify(Street.OriginalResidents&&!Street.OriginalHead&&Street.FineDetail,TEXT("original residents"));
            Shot(TEXT("DockFitOriginalNPCs"));
        }
        if (TestFrame==237) {Tap(EKeys::N);Tap(EKeys::H);}
        if (TestFrame==254)
        {
            Verify(!Street.OriginalResidents&&Street.OriginalHead&&Street.FineDetail,TEXT("original portrait"));
            Shot(TEXT("DockFitOriginalHead"));
        }
        if (TestFrame==265) {Tap(EKeys::H);Tap(EKeys::F);Tap(EKeys::T);}
        if (TestFrame==278) Shot(TEXT("DockFitResidents1"));
        if (TestFrame==288) Tap(EKeys::F);
        if (TestFrame==292) Verify(Street.People[2]->LastFrame==6&&Street.People[3]->LastFrame==6,TEXT("independent faces"));
        if (TestFrame==296) Tap(EKeys::T);
        if (TestFrame==307) Shot(TEXT("DockFitResidents2"));
        if (TestFrame==318) {Tap(EKeys::F);Tap(EKeys::T);}
        if (TestFrame==330)
        {
            Verify(Street.People[2]->LastFrame==15&&Street.People[3]->LastFrame==15,TEXT("resident palettes"));
            Shot(TEXT("DockFitResidents3"));
        }
        if (TestFrame==340) Tap(EKeys::H);
        if (TestFrame==355)
        {
            Verify(Street.OriginalHead&&Street.People[3]->LastFrame==15,TEXT("portrait keeps resident face and dyes"));
            Shot(TEXT("DockFitResidents3Previous"));
        }
        if (TestFrame==366) {Tap(EKeys::H);Tap(EKeys::N);}
        if (TestFrame==372) Verify(Street.People[2]->LastFrame==0,TEXT("original resident fallback"));
        if (TestFrame==378) {Tap(EKeys::F);Tap(EKeys::T);}
        if (TestFrame==386)
        {
            Verify(!Street.OriginalResidents&&Street.ResidentDye==0&&Street.ResidentFace==0,TEXT("resident reset"));
            Tap(EKeys::Escape);
        }
        return;
    }
    auto PadTap=[&Key](FKey Button){Key(Button,true);Key(Button,false);};
    auto Axis=[&App](FKey K,float Value)
    {
        App.ProcessAnalogInputEvent(FAnalogInputEvent(K,FModifierKeysState(),0u,false,0u,0u,Value));
    };
    if (TestFrame==5)
    {
        PadTap(EKeys::Gamepad_DPad_Left);
        PadTap(EKeys::Gamepad_FaceButton_Bottom);
        Verify(PadNaming,TEXT("controller opens name entry"));
    }
    if (TestFrame==7)
    {
        PadTap(EKeys::Gamepad_FaceButton_Bottom);
        Verify(PadName==TEXT("Rowana"),TEXT("controller selects a letter"));
    }
    if (TestFrame==9)
    {
        PadTap(EKeys::Gamepad_FaceButton_Left);
        PadTap(EKeys::Gamepad_Special_Right);
        Verify(!PadNaming&&Sheet.P.Name==TEXT("Rowan"),TEXT("controller edits name"));
    }
    if (TestFrame==11)
    {
        PadTap(EKeys::Gamepad_RightShoulder);
        Verify(Tab==1&&Section==1&&Feature==0,TEXT("controller opens face gallery"));
    }
    if (TestFrame==13)
    {
        PadTap(EKeys::Gamepad_FaceButton_Right);
        PadTap(EKeys::Gamepad_FaceButton_Right);
        Verify(Tab==0,TEXT("controller back"));
        Change(0);
    }
    if (TestFrame==18) Click(884,228);
    if (TestFrame==20)
    {
        Verify(NameBox->HasKeyboardFocus(),TEXT("name focus"));
        App.ProcessKeyCharEvent(FCharacterEvent('r',FModifierKeysState(),0u,false));
        Verify(Sheet.P.Name.Contains(TEXT("r"))&&Sheet.P.Name!=TEXT("Rowan"),TEXT("typing"));
        NameBox->SetText(FText::FromString(TEXT("Rowan")));
        Click(1221,330);
        Verify(Section==1,TEXT("species panel"));
    }
    if (TestFrame==22)
    {
        Click(982,384);
        Verify(Sheet.P.Species==TEXT("elf"),TEXT("species button"));
    }
    if (TestFrame==23)
    {
        Click(759,384);
        Verify(Sheet.P.Species==TEXT("human"),TEXT("species return"));
    }
    if (TestFrame==25) Click(1223,304);
    if (TestFrame==27) {Click(1220,452); Verify(Section==2,TEXT("class panel"));}
    if (TestFrame==29) Click(1219,311);
    if (TestFrame==31) {Click(549,666); Click(360,666);Verify(Preview==1&&Facing==2,TEXT("walk preview"));}
    if (TestFrame==33) {Click(449,666);Verify(Preview==2,TEXT("run preview"));}
    if (TestFrame==35) {Click(90,665);Click(192,667);}
    if (TestFrame==36) {Click(788,593);Verify(ClassPortrait&&Sheet.P.Look.Face==Sheet.Faces()[10],TEXT("opening face selection"));}
    if (TestFrame==39) {Click(1240,592);Verify(Tab==1&&Section==1,TEXT("all faces shortcut"));}
    if (TestFrame==40) Shot(TEXT("PartnerGallery"));
    if (TestFrame==41) Change(0);
    if (TestFrame==42) {Click(1191,784);Verify(Tab==1&&Section==1,TEXT("next button"));}
    if (TestFrame==43) Click(745,210);
    if (TestFrame==44) {Click(960,332);Click(971,210);}
    if (TestFrame==45) {Click(878,355);Click(1112,579);}
    if (TestFrame==46)
    {
        Verify(Sheet.P.Look.Garb==1&&Sheet.P.Look.Face==Sheet.Faces()[10]&&Sheet.P.Look.Sex==TEXT("male"),TEXT("outfit and face selection"));
        Shot(TEXT("PartnerArmor"));
    }
    if (TestFrame==47) {Click(747,355);Click(892,579);}
    if (TestFrame==49) Shot(TEXT("PartnerFaces"));
    // Let Slate lay out the new hit targets after changing a tab or a page.
    if (TestFrame==48) Click(840,262);
    if (TestFrame==49||TestFrame==50) Click(1292,262);
    if (TestFrame==51)
    {
        Click(875,340);
        Verify(Ready&&Sheet.P.Look.Hair==Sheet.Styles()[21],TEXT("last hair page"));
        Click(1195,661);
    }
    if (TestFrame==70) Click(972,264);
    if (TestFrame==71) Click(1178,266);
    if (TestFrame==72)
    {
        Click(1130,460);
        Verify(Ready&&Sheet.P.Look.Beard==Sheet.Beards().Last()&&Sheet.P.Look.Face==Sheet.Faces()[9]&&
            Sheet.P.Look.Hair==Sheet.Styles()[21],TEXT("facial hair page preserves face and hair"));
        Shot(TEXT("PartnerWhiskers"));
    }
    if (TestFrame==52) Shot(TEXT("PartnerClose"));
    if (TestFrame==160) Key(EKeys::D,true);
    if (TestFrame==166)
    {
        const int F=Street.People[0]->LastFrame;
        Verify(Street.Started&&((F>=4&&F<16)||(F>=FArt::PlayerWalkOdd&&F<FArt::PlayerRunOdd)),TEXT("default walk gait"));
        Key(EKeys::LeftShift,true);
    }
    if (TestFrame==172)
    {
        Verify(Street.Started&&Street.People[0]->LastFrame>=16,TEXT("shift run gait"));
        Key(EKeys::D,false);
        Key(EKeys::LeftShift,false);
        Verify(Street.Player.Y> -137,TEXT("walk key"));
        Street.Jump({-35,-138});
    }
    if (TestFrame==173)
    {
        // Two shoppers meet head-on on Market Row. Repeat at short and
        // long frame times, then put a stationary third shopper in their way.
        for (double Dt:{1./60.,.05,.066})
        for (bool Queue:{false,true})
        {
            FStreet Lane;
            Lane.Sheet=&Sheet;
            Lane.Trail.Init({-320,6500},58);
            for (int I=0;I<(Queue?7:6);++I)
            {
                auto& W=*Lane.People.Add_GetRef(MakeUnique<FWalker>());
                W.Pos={-320.,6500.+100*I};
                if (I==6) W.Pos={0.,7210.};
                if (I==4||I==5)
                {
                    W.Pos={0.,I==4?6920.:7500.};
                    W.Speed=I==4?119.:141.;
                    W.Script.Add({EAct::Walk,{0.,I==4?7500.:6920.,0.},0});
                }
            }
            bool Arrived[2]={};
            double Gap=1000.,LongestWait=0.;
            for (;Lane.Clock<10.&&!(Arrived[0]&&Arrived[1]);Lane.Clock+=Dt)
            {
                for (int I=4;I<6;++I)
                {
                    auto& W=*Lane.People[I];
                    auto At=W.Pos;
                    if (!Arrived[I-4]) Arrived[I-4]=Lane.WalkResident(I,Dt,At,W.Facing);
                    LongestWait=FMath::Max(LongestWait,W.Blocked);
                    W.Pos=At;
                    for (int J=4;J<Lane.People.Num();++J)
                        if (J!=I) Gap=FMath::Min(Gap,FVector2D::Distance(At,Lane.People[J]->Pos));
                }
            }
            UE_LOG(LogTemp,Display,TEXT("CHAPTER pass dt %.3f queue %d spacing %.1f cm wait %.2f s travel %.2f s"),Dt,int(Queue),Gap,LongestWait,Lane.Clock);
            Verify(Gap>=78.&&LongestWait<.7&&Arrived[0]&&Arrived[1]&&Lane.People[4]->Pos.Y==7500&&
                   Lane.People[5]->Pos.Y==6920,TEXT("walkers find separate paths and reach their opposite destinations"));
        }
        for (auto P:{FVector2D(62,-893),FVector2D(80,-784),FVector2D(78,-685),
                     FVector2D(118,259),FVector2D(114,-1320),FVector2D(8,4211)})
            Verify(!Street.Walkable(P),TEXT("cargo footprint"));
        for (auto P:{FVector2D(-340,-893),FVector2D(-340,-1010),FVector2D(-340,4211),FVector2D(-260,-138)})
            Verify(Street.Walkable(P),TEXT("widened dock promenade walkable"));
        for (auto P:{FVector2D(-385,-138),FVector2D(-412,-635),FVector2D(-412,906),FVector2D(-370,0)})
            Verify(!Street.Walkable(P),TEXT("widened dock edge and front pilings"));
        Street.Jump({-118,-893});
        for (int I=0;I<14;++I) Street.Step({1,0},true,.05);
        Verify(Street.Player.X<=-21&&Street.Player.X> -31,TEXT("sprint stops at cargo"));
        Street.Jump({-119,Street.People[4]->Pos.Y});
        for (int I=0;I<14;++I) Street.Step({1,0},true,.05);
        Verify(Street.Player.X<0&&Street.Player.X> -49&&Street.Nearby().Label==TEXT("Wharf watch"),
               TEXT("watch blocks movement and remains reachable"));
        Street.Jump({42,-2214});
        Verify(Street.CanStand(Street.Player),TEXT("restore occupied position"));
        Street.Jump({-119,-138});
        TArray<uint64> Masks;
        Masks.SetNumZeroed(Street.People.Num());
        int Walkers=0,Sailors=0;
        bool Spoke=false,Reacted=false;
        for (int J=0;J<1400;++J)
        {
            Street.Step(FVector2D::ZeroVector,false,.05);
            for (int I=4;I<Street.People.Num();++I)
            {
                const auto& Person=*Street.People[I];
                const auto& Layout=Motion::Cast[Street.CastShift][I-4];
                if (Person.LastFrame>=Layout.Social&&Person.LastFrame<Layout.Social+12)
                {
                    if (I==Street.Speaker()) Spoke|=Person.LastFrame>Layout.Social;
                    else Reacted|=Person.LastFrame>Layout.Social;
                }
                if (Person.LastFrame>=0&&Person.LastFrame<64) Masks[I]|=uint64(1)<<Person.LastFrame;
                else Verify(false,TEXT("resident frame in range"));
                if (Person.Roaming()&&!Person.OnDeck&&I!=15&&!Street.CanStand(Person.Pos,I))
                {
                    UE_LOG(LogTemp,Error,TEXT("CHAPTER CHECK FAILED pedestrian %d obstructed at %.0f,%.0f"),I,Person.Pos.X,Person.Pos.Y);
                    return;
                }
            }
        }
        for (int I=4;I<Street.People.Num();++I)
        {
            const auto& Person=*Street.People[I];
            if (Person.Visits<Person.Script.Num()) UE_LOG(LogTemp,Error,TEXT("CHAPTER CHECK FAILED actor %d stalled on %d at %.0f,%.0f"),I,Person.Cue,Person.Pos.X,Person.Pos.Y);
            if (Person.Roaming()&&!Person.OnDeck&&I!=15)
            {
                ++Walkers;
                Verify((Masks[I]&240)==240,TEXT("complete walking cycle"));
                Verify(!Street.CanStand(Person.Pos),TEXT("pedestrian collision"));
            }
            if (Person.OnDeck)
            {
                ++Sailors;
                Verify((Masks[I]&0xfff0)==0xfff0,TEXT("complete deck gesture"));
            }
        }
        Verify(Walkers>=9&&Sailors==4,TEXT("street and deck actors"));
        Verify(Street.Transfers>=2&&Street.Exchanges>0,TEXT("crate round trip and street conversations"));
        Verify(Spoke&&Reacted,TEXT("separate speaking and listening gestures"));
        for (int Mode=1;Mode<=3;++Mode)
        {
            PadTap(EKeys::Gamepad_RightThumbstick);
            Street.Step({},false,.05);
            const int First=Motion::Cast[Street.CastShift][23-4].Guard+4*(Mode-1);
            const int F=Street.People[23]->LastFrame;
            Verify(Street.GuardPreview==Mode&&F>=First&&F<First+4,TEXT("sailor grip and weapon"));
        }
        Key(EKeys::G,true); Key(EKeys::G,false);
        Verify(!Street.GuardPreview,TEXT("sailors resume work"));
        UE_LOG(LogTemp,Display,TEXT("CHAPTER traffic checks %d routes, %d sailors, %d transfers, %d conversations"),Walkers,Sailors,Street.Transfers,Street.Exchanges);
        Street.Jump({-295,7224});
        const int BeforeVisits=Street.People[14]->Visits;
        double Closest=2000;
        for (int J=0;J<1800;++J)
        {
            Street.Step({},false,.05);
            for (int Other:{28,29}) Closest=FMath::Min(Closest,FVector2D::Distance(Street.People[14]->Pos,Street.People[Other]->Pos));
        }
        UE_LOG(LogTemp,Display,TEXT("CHAPTER Market Row closest pass %.1f cm, %d stops"),Closest,Street.People[14]->Visits-BeforeVisits);
        Verify(Closest>=72.&&Street.People[14]->Visits-BeforeVisits>=Street.People[14]->Script.Num(),TEXT("market traffic circulates past shopper"));
        Key(EKeys::V,true); Key(EKeys::V,false);
        Verify(Sheet.P.Look.Garb==1,TEXT("change outfit in town"));
        Street.Jump({-35,-138});
        Street.People[0]->Update(Street.Player,1,false,false,Street.Clock);
    }
    if (TestFrame==15)
    {
        FSheet Copy=Sheet;
        int N=0;
        for (int I=0;I<9;++I) for (int J=0;J<12;++J) for (int K=0;K<4;++K)
        {
            Copy.SetSpecies(I);Copy.SetClass(J);Copy.SetOrigin(K);
            Copy.SetMethod(TEXT("Standard"));
            Verify(Copy.Valid()&&Copy.Points()==0,TEXT("default sheet"));
            if (Copy.P.CharacterClass==TEXT("fighter"))
            {
                for (int Kit=0;Kit<3;++Kit)
                {
                    Copy.P.ClassKit=Kit;
                    Verify(Copy.Outfit()==(Kit+1)%3,TEXT("appearance follows equipment"));
                }
                Copy.P.ClassKit=0;
            }
            Copy.SetMethod(TEXT("Points"));Verify(Copy.Valid(),TEXT("point buy"));
            Copy.SetMethod(TEXT("Roll"));Verify(Copy.Valid(),TEXT("roll"));
            ++N;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("TailorTest")))
        {
            FArt Wardrobe;
            for (int Garb=0;Garb<3;++Garb)
            for (int I=0;I<9;++I)
            for (int J=0;J<(I?2:4);++J)
            {
                Copy.SetSpecies(I);
                Copy.SetSex((I?J:J/2)?TEXT("male"):TEXT("female"));
                Copy.P.Look.Style=J%2;
                Verify(Copy.Faces().Num()==FArt::FaceCount,TEXT("expanded Boston faces"));
                Copy.P.Look.Face=Copy.Faces()[Garb==2?9+(I+J)%6:(I+J+3*Garb)%9];
                Copy.P.Look.Garb=Garb;
                Copy.P.Look.Skin=Copy.Kind().Skin[2];
                const auto Choices=Copy.Beards();
                Verify(!Choices.Contains(TEXT("Toothbrush")),TEXT("retired beard hidden"));
                if(Choices.Num()>1)
                    Copy.P.Look.Beard=Choices[I==2?40+Garb*3:Garb==0?7:Garb==1?21:33];
                Verify(Wardrobe.Compose(Copy,0,true),TEXT("compose illustrated character"));
            }
            UE_LOG(LogTemp,Display,TEXT("CHAPTER rendered 60 character sets"));
            Copy.SetSpecies(2);Copy.SetSex(TEXT("male"));
            Verify(Copy.Beards().Num()==48&&Copy.Styles().Num()==25,TEXT("dwarf beard and hair counts"));
            Copy.P.Look.Beard=Copy.Beards().Last();
            Copy.P.Look.Face=Copy.Faces()[0];
            Verify(Wardrobe.Compose(Copy,1),TEXT("dwarf beard selection"));
            Verify(Wardrobe.Compose(Copy,1,true),TEXT("dwarf beard in motion"));
            Copy.SetSpecies(0);
            Verify(Copy.P.Look.Beard==TEXT("none")&&Copy.Beards().Num()==40,TEXT("species beard filters"));
            Copy.SetSex(TEXT("female"));
            Verify(Copy.Beards().Num()==1&&Copy.Styles().Num()==25,TEXT("body hair filters"));

        }
        UE_LOG(LogTemp,Display,TEXT("CHAPTER tested %d combinations"),N);
    }
    if (TestFrame==38) Shot(TEXT("PartnerIdentity"));
    if (TestFrame==54) Click(745,210);
    if (TestFrame==55) {Click(1170,548);Verify(!Sheet.P.Look.Boston&&Ready,TEXT("classic outfit"));}
    if (TestFrame==57) {Click(762,548);Verify(Sheet.P.Look.Boston&&Ready,TEXT("Boston outfit"));}
    if (TestFrame==58) Click(1230,210);
    if (TestFrame==59)
    {
        Verify(Tab==1&&Section==3,TEXT("armor dyes tab"));
        const float Step=FMath::Min(34.f,480.f/Sheet.Colors().Num());
        for(int I=0;I<4;++I) Click(833+Step*(I+2.5f),294+I*76);
        const auto& L=Sheet.P.Look;
        const auto Codes=Sheet.Colors();
        Verify(Ready&&L.UpperDye==Codes[2]&&L.PantsDye==Codes[3]&&L.CloakDye==Codes[4]&&L.BeltDye==Codes[5],
            TEXT("separate armor dye swatches"));
    }
    if (TestFrame==60) Shot(TEXT("PartnerDyes"));
    if (TestFrame==61)
    {
        Click(730,370);
        const auto& L=Sheet.P.Look;
        Verify(L.PantsDye.IsEmpty()&&!L.CloakDye.IsEmpty()&&!L.BeltDye.IsEmpty()&&!L.UpperDye.IsEmpty(),TEXT("reset one dye"));
        Click(740,591);
        Verify(L.UpperDye.IsEmpty()&&L.CloakDye.IsEmpty()&&L.BeltDye.IsEmpty(),TEXT("reset all dyes"));
        Click(743,210);
    }
    if (TestFrame>=53&&TestFrame<=133&&(TestFrame-53)%20==0) Change((TestFrame-53)/20+1);
    if (TestFrame>=62&&TestFrame<=142&&(TestFrame-62)%20==0) Shot(TEXT("PartnerPage")+Num(Tab));
    if (TestFrame==64) {Click(967,210);}
    if (TestFrame==65) {Click(767,582);Verify(Sheet.Outfit()==2,TEXT("match starting leather"));}
    if (TestFrame==67) Shot(TEXT("PartnerLeather"));
    if (TestFrame==69) Click(881,582);
    if (TestFrame==158)
    {
        Click(1189,788);
        Verify(Street.Started,TEXT("signing button"));
        if (!Street.Started) Verify(StartStreet(true),TEXT("enter"));
        if (!Street.Started){ExitPreview();return;}
    }
    if (TestFrame<159)return;
    if (TestFrame==176)
    {
        Axis(EKeys::Gamepad_LeftX,.12f);
        Verify(MoveAxis().IsNearlyZero(),TEXT("stick dead zone"));
        Axis(EKeys::Gamepad_LeftX,.58f);
        Verify(FMath::IsNearlyEqual(MoveAxis().Y,.5,.01),TEXT("analog walk"));
        Axis(EKeys::Gamepad_LeftX,1.f);
    }
    if (TestFrame==182)
    {
        const int F=Street.People[0]->LastFrame;
        Verify(Street.Player.Y> -137&&((F>=4&&F<16)||(F>=FArt::PlayerWalkOdd&&F<FArt::PlayerRunOdd)),TEXT("stick moves player"));
        Key(EKeys::Gamepad_RightShoulder,true);
    }
    if (TestFrame==188)
    {
        Verify(Street.People[0]->LastFrame>=16,TEXT("controller run"));
        Key(EKeys::Gamepad_RightShoulder,false);
        Axis(EKeys::Gamepad_LeftX,0);
        Verify(MoveAxis().IsNearlyZero(),TEXT("stick release"));
        Street.Jump({-35,-138});
        PadTap(EKeys::Gamepad_FaceButton_Left);
        Verify(Street.Map,TEXT("controller opens map"));
    }
    if (TestFrame==193)
    {
        PadTap(EKeys::Gamepad_FaceButton_Right);
        Verify(!Street.Map,TEXT("controller closes map"));
        const int Preset=Street.Sky.PresetIndex;
        const auto Weather=Street.Sky.Weather;
        Key(EKeys::Gamepad_DPad_Up,true); Key(EKeys::Gamepad_DPad_Right,true);
        Verify(MoveAxis().X>.7&&MoveAxis().Y>.7&&MoveAxis().Size()<=1.0001,TEXT("D-pad diagonal"));
        Key(EKeys::Gamepad_DPad_Right,false); Key(EKeys::Gamepad_DPad_Up,false);
        Verify(Street.Sky.PresetIndex==Preset&&Street.Sky.Weather==Weather,TEXT("walking leaves weather alone"));
        Key(EKeys::Gamepad_LeftTrigger,true);
        Key(EKeys::Gamepad_DPad_Right,true);
        Verify(Street.Sky.Weather!=Weather&&MoveAxis().IsNearlyZero(),TEXT("weather shortcut stays still"));
        Key(EKeys::Gamepad_DPad_Right,false);
        const auto Clouds=Street.Sky.Clouds;
        PadTap(EKeys::Gamepad_DPad_Left);
        Verify(Street.Sky.Clouds!=Clouds,TEXT("cloud shortcut"));
        PadTap(EKeys::Gamepad_DPad_Up);
        Verify(Street.Sky.PresetIndex!=Preset,TEXT("next weather preset"));
        PadTap(EKeys::Gamepad_DPad_Down);
        Key(EKeys::Gamepad_LeftTrigger,false);
        Verify(Street.Sky.PresetIndex==Preset&&MoveAxis().IsNearlyZero(),TEXT("return to previous weather preset"));
        UE_LOG(LogTemp,Display,TEXT("CHAPTER controller movement and creator checks finished"));
    }
    auto Complete=[this,&Verify,&PadTap](int Choice)
    {
        int Before=Sheet.P.ChapterStep;
        Street.Act();
        if (Street.Room()&&!Street.Dialog())
        {
            int Room=Street.Room();
            Street.Jump({-153,Street.Host().Pos.Y-641});
            Street.Act();
            Verify(Street.Dialog()&&Sheet.P.ClueDice.Num()==3,TEXT("clue"));
            Street.Cancel();
            Street.Jump({-93,Street.Host().Pos.Y-159});
            Street.Act();
            Verify(Street.Room()==Room&&Street.Dialog(),TEXT("interior encounter"));
        }
        for (int I=0;I<16&&Street.Dialog();++I)
        {
            if (Street.Choosing&&Street.Line==Street.Lines.Num()-1)
                PadTap(Choice==2?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_DPad_Left);
            PadTap(EKeys::Gamepad_FaceButton_Bottom);
        }
        if (Street.Room()) Street.Leave();
        FSheet ReadBack=Sheet;
        Verify(ReadBack.Load()&&ReadBack.P.ChapterStep==Before+1&&ReadBack.P.Name==Sheet.P.Name&&
            ReadBack.P.Look.Boston==Sheet.P.Look.Boston&&ReadBack.P.Look.Style==Sheet.P.Look.Style&&
            ReadBack.P.Look.Face==Sheet.P.Look.Face&&ReadBack.P.Look.Hair==Sheet.P.Look.Hair&&
            ReadBack.P.Look.Beard==Sheet.P.Look.Beard&&
            ReadBack.P.Look.Garb==Sheet.P.Look.Garb,TEXT("checkpoint and outfit"));
    };
    if (TestFrame==251) Shot(TEXT("BostonStart"));
    if (TestFrame==252) {Key(EKeys::V,true); Key(EKeys::V,false);Street.Jump({-43,350});}
    if (TestFrame==254) Shot(TEXT("BostonFamily"));
    if (TestFrame==255) Street.Jump({-109,-1150});
    if (TestFrame==261) Shot(TEXT("BostonFreight"));
    if (TestFrame==262) PadTap(EKeys::Gamepad_Special_Right);
    if (TestFrame==272) {Shot(TEXT("BostonMap"));}
    if (TestFrame==282) {Street.Map=false;Street.Jump({-40,1233});PadTap(EKeys::Gamepad_FaceButton_Bottom); Verify(Street.Dialog(),TEXT("controller starts dialogue"));}
    if (TestFrame==329)
    {
        Verify(Street.LineActor()==1&&Street.People[1]->LastFrame==28+Street.DialogueTile(1),TEXT("Adam's speaking pose"));
        Shot(TEXT("BostonGuide"));
    }
    if (TestFrame==332) Street.Act();
    if (TestFrame==337) Shot(TEXT("BostonTraveler"));
    if (TestFrame==340)
    {
        Street.Cancel();Complete(1);Street.Jump({-30,572});
        Street.Act();Street.Act();
    }
    if (TestFrame==361)
    {
        Verify(Street.People[2]->Pos.Y-Street.Player.Y>70&&Street.People[3]->Pos.Y-Street.People[2]->Pos.Y>70,
            TEXT("both children visible at the warrant"));
        Verify(Street.LineActor()==2&&Street.People[2]->LastFrame==28+Street.DialogueTile(2)&&
            Street.People[3]->LastFrame==28+Street.DialogueTile(3),TEXT("Joey speaks and Sandra listens"));
        Shot(TEXT("BostonJoey"));
    }
    if (TestFrame==362) {Street.Act();Street.Act();Street.Act();}
    if (TestFrame==384)
    {
        Verify(Street.LineActor()==3&&Street.People[3]->LastFrame==28+Street.DialogueTile(3)&&
            Street.People[2]->LastFrame==28+Street.DialogueTile(2),TEXT("Sandra speaks and Joey listens"));
        Shot(TEXT("BostonSandra"));
    }
    if (TestFrame==385) {Street.Cancel();Complete(1);Street.Jump({-42,3337});}
    if (TestFrame==395) Shot(TEXT("BostonLoft"));
    if (TestFrame==406) {Complete(1);Street.Jump({-119,5305});}
    if (TestFrame==467) Shot(TEXT("BostonMarket"));
    if (TestFrame==478) {Street.Jump({171,6566});Complete(1);Street.Jump({-219,9296});}
    if (TestFrame==541) Shot(TEXT("BostonSquare"));
    if (TestFrame==552) {Street.Jump({281,10674});Complete(1);}
    if (TestFrame==603) Shot(TEXT("BostonPress"));
    if (TestFrame==614) Street.Jump({-109,13688});
    if (TestFrame==665) Shot(TEXT("BostonChapel"));
    if (TestFrame==676) {Street.Jump({-21,14826});Complete(1);}
    if (TestFrame==731) Shot(TEXT("BostonCoach"));
    if (TestFrame==742)
    {
        Verify(Sheet.P.UsedOwnName&&!Sheet.P.ByBoat&&Sheet.P.ChapterStep==6,TEXT("loft ending"));
        Sheet.P.ChapterStep=0;
        Street.Jump({-39,1286});Complete(2);
        Street.Jump({-18,507});Complete(2);
        Street.Jump({-39,-2350});
    }
    if (TestFrame==801) Shot(TEXT("BostonLanding"));
    if (TestFrame==813)
    {
        Complete(2);
        Street.Jump({140,6596});Complete(2);
        Street.Jump({330,10743});Complete(2);
        Street.Jump({-19,14861});Complete(2);
        Verify(!Sheet.P.UsedOwnName&&Sheet.P.ByBoat&&Sheet.P.ChapterStep==6,TEXT("boat ending"));
    }
    if (TestFrame==823) {Street.Jump({-17,3431}); Street.Act();}
    if (TestFrame==881) Shot(TEXT("BostonWorkshop"));
    if (TestFrame==891) {Street.Leave();Street.Jump({206,6589}); Street.Act();}
    if (TestFrame==956) Shot(TEXT("BostonTavern"));
    if (TestFrame==965) {Street.Leave();Street.Jump({353,10705});Street.Act();}
    if (TestFrame==1029) Shot(TEXT("BostonPrintroom"));
    if (TestFrame==1040)
    {
        Street.Leave();
        // Enter the Boston Church sanctuary (Room 4) from the flagstone church walkway!
        Street.Jump({740,13747});
        Street.Act();
        Verify(Street.Room()==4,TEXT("entered Boston Church"));
        Street.Jump({-62,-28900-155});
        Street.Act();
        Verify(Street.People[0]->SeatState==ESeatState::Approaching||Street.People[0]->SeatState==ESeatState::SittingDown,TEXT("player begins sitting in church pew"));
        // Step deterministically 3.0s so the player is seated and Adam, Sandra & Joey are walking across the nave aisle!
        for (int K=0;K<60;++K) Street.Step({},false,0.05);
        Verify(Street.People[0]->SeatState==ESeatState::Seated&&Street.ChurchSceneActive,TEXT("player seated and companions walking up church aisle"));
    }
    if (TestFrame==1055)
    {
        Shot(TEXT("BostonChurchApproach"));
        // Step deterministically 8.0s so Adam, Sandra and Joey finish walking up and sitting down beside the player!
        for (int K=0;K<160;++K) Street.Step({},false,0.05);
        Verify(Street.People[0]->SeatState==ESeatState::Seated&&
            Street.People[1]->SeatState==ESeatState::Seated&&
            Street.People[2]->SeatState==ESeatState::Seated&&
            Street.People[3]->SeatState==ESeatState::Seated,TEXT("all four characters seated fluently on church pew"));
    }
    if (TestFrame==1070)
    {
        Shot(TEXT("BostonChurchPew"));
    }
    if (TestFrame==1082)
    {
        Street.Leave();
        UE_LOG(LogTemp,Display,TEXT("CHAPTER checks finished"));
        ExitPreview();
    }
}
}
