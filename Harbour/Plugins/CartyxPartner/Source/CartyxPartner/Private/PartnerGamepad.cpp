#include "PartnerPanel.h"

namespace Crew
{
void SPartnerPanel::ClearInput()
{
    Keys.Reset();
    Stick=FVector2D::ZeroVector;
    RightStick=FVector2D::ZeroVector;
    CamDragging=false;
    LastDirection=FIntPoint::ZeroValue;
    RepeatDelay=0;
}

// The game uses a Slate UI-only viewport. Intercept pad events on the
// way to the text box as well as when the panel itself owns focus.
FReply SPartnerPanel::OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E)
{
    const FKey K=E.GetKey();
    if (!K.IsGamepadKey()) return FReply::Unhandled();
    if (!Settings.Data.Controller.Enabled && !(Screen==EGameScreen::Settings && SettingsTab==4))
        return FReply::Handled();
    if (!E.IsRepeat()&&!Keys.Contains(K))
    {
        if (Screen==EGameScreen::Settings && RebindPadAction>=0)
        {
            if (K!=EKeys::Gamepad_DPad_Up && K!=EKeys::Gamepad_DPad_Down &&
                K!=EKeys::Gamepad_DPad_Left && K!=EKeys::Gamepad_DPad_Right)
            {
                Settings.SetPadKey(static_cast<EPadAction>(RebindPadAction),K);
                RebindPadAction=-1;
                ShowStatus(TEXT("Controller button updated — click Apply & Save."));
            }
            return FReply::Handled();
        }
        if (NameBox->HasKeyboardFocus()) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
        PadActive=true;
        Keys.Add(K);
        PadPress(K);
    }
    return FReply::Handled();
}

FReply SPartnerPanel::OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& E)
{
    const FKey K=E.GetKey();
    if (!K.IsGamepadKey()) return FReply::Unhandled();
    if (!Settings.Data.Controller.Enabled) {Stick=FVector2D::ZeroVector; RightStick=FVector2D::ZeroVector; return FReply::Handled();}
    // World +X is inland (stick up), world +Y is screen right.
    const float InvY=Settings.Data.Controller.InvertY?-1.f:1.f;
    const float InvX=Settings.Data.Controller.InvertX?-1.f:1.f;
    if (K==EKeys::Gamepad_LeftY) Stick.X=E.GetAnalogValue()*InvY;
    else if (K==EKeys::Gamepad_LeftX) Stick.Y=E.GetAnalogValue()*InvX;
    else if (K==EKeys::Gamepad_RightX) RightStick.X=E.GetAnalogValue()*InvX;
    else if (K==EKeys::Gamepad_RightY) RightStick.Y=E.GetAnalogValue()*InvY;
    const double Dead=FMath::Clamp(Settings.Data.Controller.DeadzonePercent/100.,0.10,0.45);
    if (Stick.SizeSquared()>Dead*Dead || RightStick.SizeSquared()>Dead*Dead) PadActive=true;
    return FReply::Handled();
}

FVector2D SPartnerPanel::MoveAxis() const
{
    const bool PadOn=Settings.Data.Controller.Enabled;
    int Forward=int(Settings.IsActionHeld(EGameAction::MoveNorth,Keys)||(PadOn&&Keys.Contains(EKeys::Gamepad_DPad_Up)))
               -int(Settings.IsActionHeld(EGameAction::MoveSouth,Keys)||(PadOn&&Keys.Contains(EKeys::Gamepad_DPad_Down)));
    int Right=int(Settings.IsActionHeld(EGameAction::MoveEast,Keys)||(PadOn&&Keys.Contains(EKeys::Gamepad_DPad_Right)))
             -int(Settings.IsActionHeld(EGameAction::MoveWest,Keys)||(PadOn&&Keys.Contains(EKeys::Gamepad_DPad_Left)));
    if (Forward||Right) return FVector2D(Forward,Right).GetSafeNormal();
    if (!PadOn) return FVector2D::ZeroVector;
    const double Dead=FMath::Clamp(Settings.Data.Controller.DeadzonePercent/100.,0.10,0.45);
    const double Sens=FMath::Clamp(Settings.Data.Controller.SensitivityPercent/100.,0.50,2.00);
    // Radial dead zone keeps diagonal motion smooth and filters resting drift.
    return Stick.GetSafeNormal()*FMath::Clamp(((Stick.Size()-Dead)/FMath::Max(0.1,0.92-Dead))*Sens,0.,1.);
}

void SPartnerPanel::PadTick(float Delta)
{
    auto& App=FSlateApplication::Get();
    const bool Attached=App.IsGamepadAttached();
    if (Attached!=PadAttached)
    {
        PadAttached=Attached;
        PadActive=Attached&&Settings.Data.Controller.Enabled;
        ClearInput();
        UE_LOG(LogTemp,Display,TEXT("Boston gamepad %s"),Attached?TEXT("connected"):TEXT("disconnected"));
    }
    if (!Test&&!App.IsActive()) {ClearInput();return;}
    if (!Street.Choosing) PadChoice=0;
    const bool InMenu = Screen!=EGameScreen::Playing || Paused || Street.Map || Street.Dialog() || Street.DockPreview;
    if (!PadActive||!InMenu) return;
    FIntPoint Dir=FIntPoint::ZeroValue;
    Dir.X=int(Keys.Contains(EKeys::Gamepad_DPad_Right))-int(Keys.Contains(EKeys::Gamepad_DPad_Left));
    Dir.Y=int(Keys.Contains(EKeys::Gamepad_DPad_Down))-int(Keys.Contains(EKeys::Gamepad_DPad_Up));
    if (Dir.X) Dir.Y=0;
    if (Dir==FIntPoint::ZeroValue&&Stick.SizeSquared()>.52*.52)
    {
        if (FMath::Abs(Stick.Y)>FMath::Abs(Stick.X)) Dir.X=Stick.Y>0?1:-1;
        else Dir.Y=Stick.X>0?-1:1;
    }
    RepeatDelay-=Delta;
    if (Dir!=FIntPoint::ZeroValue&&(Dir!=LastDirection||RepeatDelay<=0))
    {
        NavigatePad(Dir);
        RepeatDelay=Dir!=LastDirection?.38:.145;
    }
    LastDirection=Dir;
}

// Resolve against the most recent painting. Buttons, swatches and portrait
// tiles already publish their bounds and callbacks for clicks and touch.
int SPartnerPanel::FocusedHit() const
{
    if (Hits.IsEmpty()) return INDEX_NONE;
    FVector2D At=PadFocus;
    if (At.X<0)
    {
        if (Screen==EGameScreen::Title || Screen==EGameScreen::LoadGame ||
            Screen==EGameScreen::Credits || Screen==EGameScreen::Settings || Paused) return 0;
        if (PadNaming||Street.Started) return 0;
        if (Credits||Confirm) return Hits.Num()-1; // default to Back on a replacement
        if (Tab==0&&!Section) At=Existing?FVector2D(897,788):FVector2D(1226,227);
        else if (Tab==5) At={1204,788};
        else At={750,210};
    }
    int Best=0;
    double Score=UE_BIG_NUMBER;
    for (int I=0;I<Hits.Num();++I)
    {
        const auto& B=Hits[I].Area;
        if (B.ContainsPoint(At)) return I;
        const double Dist=(FVector2D(B.GetCenter())-At).SizeSquared();
        if (Dist<Score) {Best=I;Score=Dist;}
    }
    return Best;
}

void SPartnerPanel::NavigatePad(FIntPoint Dir)
{
    if (Screen==EGameScreen::Playing && !Paused && Street.Dialog() && !Street.Map)
    {
        if (Street.Choosing&&Street.Line==Street.Lines.Num()-1) PadChoice=Dir.X+Dir.Y>0?1:0;
        return;
    }
    const int Current=FocusedHit();
    if (Current==INDEX_NONE) return;
    const FVector2D From=Hits[Current].Area.GetCenter();
    double Score=UE_BIG_NUMBER;
    for (const FHit& Hit:Hits)
    {
        const auto& B=Hit.Area;
        const FVector2D Point=B.GetCenter(),To=Point-From;
        const double Along=To.X*Dir.X+To.Y*Dir.Y;
        if (Along<3) continue;
        // Favor the same row/column, including the full span of wide buttons.
        double Gap=Dir.X?FMath::Max(B.Top-From.Y,From.Y-B.Bottom):FMath::Max(B.Left-From.X,From.X-B.Right);
        double Cost=Along+(Gap>0?150.+Gap*4.:0.)+.18*FMath::Abs(Dir.X?To.Y:To.X);
        if (Cost<Score) {Score=Cost;PadFocus=Point;}
    }
}

void SPartnerPanel::DrawFocus(FPage& D)
{
    const int I=FocusedHit();
    if (I==INDEX_NONE) return;
    const auto& B=Hits[I].Area;
    PadFocus=B.GetCenter();
    const float X=B.Left-3,Y=B.Top-3,W=B.Right-B.Left+6,H=B.Bottom-B.Top+6;
    D.Box(X,Y,W,3,Teal); D.Box(X,Y+H-3,W,3,Teal);
    D.Box(X,Y,3,H,Teal); D.Box(X+W-3,Y,3,H,Teal);
}

void SPartnerPanel::PadPress(FKey K)
{
    const bool Accept=K==EKeys::Gamepad_FaceButton_Bottom,Back=K==EKeys::Gamepad_FaceButton_Right;
    const bool X=K==EKeys::Gamepad_FaceButton_Left,Y=K==EKeys::Gamepad_FaceButton_Top;
    const bool Start=K==EKeys::Gamepad_Special_Right,Select=K==EKeys::Gamepad_Special_Left;
    const bool L=K==EKeys::Gamepad_LeftShoulder,R=K==EKeys::Gamepad_RightShoulder;
    if (K==EKeys::Gamepad_DPad_Left||K==EKeys::Gamepad_DPad_Right||
        K==EKeys::Gamepad_DPad_Up||K==EKeys::Gamepad_DPad_Down)
    {
        // Keep the D-pad available for walking, menus and replies. Consume
        // only weather chords so a held direction cannot move the party.
        if (Screen==EGameScreen::Playing && !Paused && Street.Started && !Street.DockPreview && !Street.Map && !Street.Dialog() &&
            Keys.Contains(Settings.GetPadKey(EPadAction::WeatherMod)))
        {
            Keys.Remove(K);
            if (K==EKeys::Gamepad_DPad_Up) Command(EKeys::PageUp);
            if (K==EKeys::Gamepad_DPad_Down) Command(EKeys::PageDown);
            if (K==EKeys::Gamepad_DPad_Left) Command(Settings.GetKey(EGameAction::SkyClouds));
            if (K==EKeys::Gamepad_DPad_Right) Command(Settings.GetKey(EGameAction::SkyWeather));
            return;
        }
        LastDirection=FIntPoint::ZeroValue;
        PadTick(0);
        return;
    }
    if (Street.DockPreview)
    {
        if (Back) {ExitPreview();return;}
    }
    else if (Screen==EGameScreen::Title)
    {
        if (Back) return;
    }
    else if (Screen==EGameScreen::LoadGame)
    {
        if (Back) {DeleteConfirmId.Empty(); OpenScreen(ReturnScreen,EGameScreen::Title); return;}
    }
    else if (Screen==EGameScreen::Credits)
    {
        if (Back) {OpenScreen(ReturnScreen,EGameScreen::Title); return;}
        if ((L||R) && !CreditSections.IsEmpty())
        {
            CreditsTab=(CreditsTab+(R?1:CreditSections.Num()-1))%CreditSections.Num();
            PadFocus={-1,-1};
            return;
        }
    }
    else if (Screen==EGameScreen::Settings)
    {
        if (Back) {OpenScreen(ReturnScreen,EGameScreen::Title); return;}
        if (L||R) {SettingsTab=(SettingsTab+(R?1:4))%5; PadFocus={-1,-1}; return;}
    }
    else if (Screen==EGameScreen::Playing && Street.Started)
    {
        if (Paused)
        {
            if (Back || Settings.MatchesPad(EPadAction::PauseMenu,K)) {Paused=false; ClearInput(); return;}
        }
        else
        {
            if (Settings.MatchesPad(EPadAction::Back,K))
            {
                if (Street.Map||Street.Dialog()) Street.Cancel();
                else if (Street.Room()) Street.Leave();
                PadChoice=0;
                return;
            }
            if (Street.Dialog())
            {
                if (Settings.MatchesPad(EPadAction::Interact,K))
                {
                    Street.Act(Street.Choosing&&Street.Line==Street.Lines.Num()-1?PadChoice+1:0);
                    PadChoice=0;
                }
                return;
            }
            if (Settings.MatchesPad(EPadAction::PauseMenu,K))
            {
                if (Test && !TitleTest) {PadFocus={-1,-1}; Command(Settings.GetKey(EGameAction::Map));}
                else {Paused=true; ClearInput(); PadFocus={-1,-1};}
                return;
            }
            if (Settings.MatchesPad(EPadAction::Map,K)) {PadFocus={-1,-1}; Command(Settings.GetKey(EGameAction::Map)); return;}
            if (Settings.MatchesPad(EPadAction::QuickSave,K)) {Command(Settings.GetKey(EGameAction::QuickSave)); return;}
            if (!Street.Map)
            {
                if (Settings.MatchesPad(EPadAction::Interact,K)) Street.Act();
                if (Settings.MatchesPad(EPadAction::CycleOutfit,K)) Command(Settings.GetKey(EGameAction::CycleOutfit));
                if (Settings.MatchesPad(EPadAction::ToggleWaves,K)) Command(Settings.GetKey(EGameAction::ToggleWaves));
                if (K==EKeys::Gamepad_RightThumbstick) Command(EKeys::G);
                if (K==EKeys::Gamepad_LeftThumbstick) Street.ResetCamera();
                return;
            }
        }
    }
    else if (PadNaming)
    {
        if (Back||Start) {FinishName(Start);return;}
        if (X&&!PadName.IsEmpty()) PadName.LeftChopInline(1);
        if (Y) PadUpper=!PadUpper;
    }
    else // Character Creator
    {
        if (Back)
        {
            if (Credits||Confirm) Change(Tab);
            else if (Section) {Section=0; PadFocus={-1,-1};}
            else if (Tab) Change(Tab-1);
            else if (!Test||TitleTest) ReturnToTitle(false);
            return;
        }
        if (!Confirm&&!Credits)
        {
            if (L||R) {Change(Tab+(R?1:-1));return;}
            if (Start) {PadFocus={-1,-1};Next();return;}
        }
    }
    if (!Accept) return;
    const int I=FocusedHit();
    if (I==INDEX_NONE) return;
    Action Invoke=Hits[I].Invoke;
    const int OldSection=Section;
    const bool WasNaming=PadNaming;
    Hits.Reset();
    Invoke();
    if (Confirm||Credits||Section!=OldSection||(PadNaming&&!WasNaming)) PadFocus={-1,-1};
}

void SPartnerPanel::FinishName(bool Accept)
{
    if (Accept)
    {
        PadName.TrimStartAndEndInline();
        if (PadName.IsEmpty()) return;
        NameBox->SetText(FText::FromString(PadName));
    }
    PadNaming=false;
    PadFocus={902,227};
    NameBox->SetVisibility(EVisibility::Visible);
    Hits.Reset();
}

void SPartnerPanel::DrawNamePad(FPage& D)
{
    Hits.Reset();
    D.Label(684,74,TEXT("Name on the contract"),24,Paper,2,0,520);
    D.Frame(684,134,632,65,Black,Bronze);
    D.Label(704,167,PadName+TEXT("_"),18,Paper,1,0,510);
    D.Label(1298,167,Num(PadName.Len())+TEXT(" / 24"),12,Teal,1,-1);
    const FString Letters=PadUpper?TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ'-"):TEXT("abcdefghijklmnopqrstuvwxyz'-");
    auto Add=[this](TCHAR C)
    {
        if (PadName.Len()<24) {PadName.AppendChar(C);PadUpper=C==' '||C=='-';}
    };
    for (int I=0;I<Letters.Len();++I)
        D.Button(684+I%7*92,259+I/7*68,80,55,Letters.Mid(I,1),[Add,C=Letters[I]]{Add(C);},false,false,16);
    D.Button(684,531,140,52,TEXT("Y   Case"),[this]{PadUpper=!PadUpper;});
    D.Button(836,531,312,52,TEXT("Space"),[Add]{Add(' ');});
    D.Button(1160,531,156,52,TEXT("X   Delete"),[this]{if (!PadName.IsEmpty()) PadName.LeftChopInline(1);});
    D.Label(684,643,TEXT("A   Select letter      B   Cancel      +   Done"),14,Teal,1);
    D.Button(684,763,144,51,TEXT("Cancel"),[this]{FinishName(false);});
    D.Button(1093,763,223,51,TEXT("Done"),[this]{FinishName(true);},false,true);
}
}
