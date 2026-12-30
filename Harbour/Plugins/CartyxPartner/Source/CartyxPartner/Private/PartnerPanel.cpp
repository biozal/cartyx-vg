#include "PartnerPanel.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"

namespace Crew
{
void SPartnerPanel::Construct(const FArguments& Args)
{
    World=GEngine->GameViewport->GetWorld();
    Test=FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))||FParse::Param(FCommandLine::Get(),TEXT("SkyTest"));
    Street.DockPreview=FParse::Param(FCommandLine::Get(),TEXT("DockFit"));
    if (Street.DockPreview&&!Test)
    {
        int32 Face=1;
        if (FParse::Value(FCommandLine::Get(),TEXT("DockFace="),Face))
            Street.ResidentFace=FMath::Clamp(Face,1,4)-1;
        Street.InspectFit=FParse::Param(FCommandLine::Get(),TEXT("DockZoom"));
        UE_LOG(LogTemp,Display,TEXT("Dock study face %d, close view %d"),Street.ResidentFace+1,int(Street.InspectFit));
    }
    if (!Sheet.Init() || !Art.Dock.Load(TEXT("LongWharf.png")) || !Art.Guide.Load(TEXT("Guide.png"))) return;
    Existing=!Street.DockPreview&&!Test&&IFileManager::Get().FileExists(*SavePath());
    if (Existing && !Sheet.Load()) Warning=TEXT("Could not read your save. It will only be replaced if you confirm.");
    if (Test||Street.DockPreview) Sheet.P.Name=TEXT("Rowan");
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
}
void SPartnerPanel::Refresh()
{
    Ready=Art.Compose(Sheet,Facing);
    if (!Ready) Warning=TEXT("Could not load that outfit.");
}
void SPartnerPanel::Change(int To)
{
    Tab=FMath::Clamp(To,0,5); SwapIndex=-1; Section=0; CloseUp=false;
    Credits=Confirm=false;
    NameBox->SetVisibility(Tab==0?EVisibility::Visible:EVisibility::Collapsed);
    if (!Street.Started) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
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
        P.ChapterStep=0; P.ClueDice.Reset(); P.ByBoat=false; P.UsedOwnName=false; P.North=-35; P.East=-138;
        if (!Sheet.Save()){Warning=TEXT("Unable to write a character save.");return false;}
    }
    if (!Street.Start(World.Get(),Sheet))
    {
        Warning=TEXT("Boston could not start. Rebuild the chapter assets.");
        return false;
    }
    Hits.Reset();
    NameBox->SetVisibility(EVisibility::Collapsed);
    GEngine->GameViewport->bDisableWorldRendering=false;
    Keys.Empty();
    UE_LOG(LogTemp,Display,TEXT("Boston entered at checkpoint %d"),P.ChapterStep);
    return true;
}
void SPartnerPanel::Next()
{
    if (Street.Started) return;
    if (Credits||Confirm) {Change(Tab);return;}
    if (Tab==0 && Section) {Section=0;return;}
    if (Sheet.P.Name.TrimStartAndEnd().IsEmpty() || Sheet.P.Name.Len()>24)
    {
        Change(0);Warning=TEXT("Enter a name from 1 to 24 characters, or choose Suggest.");return;
    }
    Warning.Empty();
    if (Tab<5) Change(Tab+1);
    else if (Existing) Confirm=true;
    else StartStreet(true);
}
void SPartnerPanel::ExitPreview()
{
    if (Street.Started&&!Test&&!Street.Save()){Street.SaveFailed=true;return;}
    FPlatformMisc::RequestExit(false);
}
FReply SPartnerPanel::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    auto At=Design(G).AbsoluteToLocal(E.GetScreenSpacePosition());
    if (NameBox->GetVisibility().IsVisible() && FSlateRect(684,201,1124,253).ContainsPoint(At))
        return FReply::Handled().SetUserFocus(NameBox.ToSharedRef());
    auto Result=FReply::Handled().SetUserFocus(SharedThis(this));
    for (int I=Hits.Num()-1;I>=0;--I) if (Hits[I].Area.ContainsPoint(At))
    {
        Action Invoke=Hits[I].Invoke; Invoke();break;
    }
    return Result;
}
FReply SPartnerPanel::OnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
    if (!E.GetKey().IsGamepadKey()) return FReply::Unhandled();
    if (NameBox.IsValid()&&NameBox->HasKeyboardFocus()) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
    return OnKeyDown(G,E);
}
FReply SPartnerPanel::OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& E)
{
    const FKey K=E.GetKey();
    if (!K.IsGamepadKey()) return FReply::Unhandled();
    // World +X is inland (stick up), world +Y is screen right.
    if (K==EKeys::Gamepad_LeftY) Stick.X=E.GetAnalogValue();
    else if (K==EKeys::Gamepad_LeftX) Stick.Y=E.GetAnalogValue();
    return FReply::Handled();
}
FReply SPartnerPanel::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    const FKey K=E.GetKey();
    Keys.Add(K);
    if (E.IsRepeat()) return FReply::Handled();
    if (Street.DockPreview)
    {
        if (K==EKeys::Escape||K==EKeys::Gamepad_FaceButton_Right) ExitPreview();
        if (K==EKeys::P) Street.ToggleDensity();
        if (K==EKeys::N) Street.ToggleResidents();
        if (K==EKeys::F) Street.NextResidentFace();
        if (K==EKeys::T) Street.NextResidentDye();
        if (K==EKeys::H) Street.ToggleHead();
        if (K==EKeys::B) Street.FitBuild=(Street.FitBuild+1)%4;
        if (K==EKeys::Z) Street.InspectFit=!Street.InspectFit;
        return FReply::Handled();
    }
    if (K==EKeys::Escape)
    {
        if (Street.Map||Street.Dialog()) Street.Cancel();
        else if (Street.Room()) Street.Leave();
        else if (Credits||Confirm) Change(Tab);
        else if (Tab==0 && Section) Section=0;
        else if (Street.SaveFailed) FPlatformMisc::RequestExit(false);
        else ExitPreview();
    }
    else if (Street.Started)
    {
        if (K==EKeys::Gamepad_FaceButton_Right)
        {
            if (Street.Map||Street.Dialog()) Street.Cancel();
            else if (Street.Room()) Street.Leave();
            return FReply::Handled();
        }
        if (K==EKeys::X && Street.Room()&&!Street.Dialog()) Street.Leave();
        if ((K==EKeys::M||K==EKeys::Gamepad_FaceButton_Left||K==EKeys::Gamepad_Special_Right)&&!Street.Dialog()) Street.Map=!Street.Map;
        if (K==EKeys::E||K==EKeys::Enter||K==EKeys::SpaceBar||K==EKeys::Gamepad_FaceButton_Bottom)
            Street.Act(K==EKeys::Gamepad_FaceButton_Bottom&&Street.Choosing?1:0);
        if (Street.Choosing && (K==EKeys::One||K==EKeys::Two)) Street.Act(K==EKeys::One?1:2);
        if ((K==EKeys::F5||K==EKeys::Gamepad_Special_Left)&&Street.Save()) SavedAt=Street.Clock;
        if ((K==EKeys::V||K==EKeys::Gamepad_FaceButton_Top)&&!Street.Dialog()&&!Street.Map) Street.ChangeOutfit();
        if (!Street.Dialog())
        {
            if (K==EKeys::Gamepad_DPad_Up||K==EKeys::NumPadEight||K==EKeys::PageUp) Street.Sky.CyclePreset(+1,Street.Clock);
            if (K==EKeys::Gamepad_DPad_Down||K==EKeys::NumPadTwo||K==EKeys::PageDown) Street.Sky.CyclePreset(-1,Street.Clock);
            if (K==EKeys::T) Street.Sky.CyclePhase(Street.Clock);
            if (K==EKeys::C||K==EKeys::Gamepad_DPad_Left) Street.Sky.CycleClouds(Street.Clock);
            if (K==EKeys::F||K==EKeys::Gamepad_DPad_Right) Street.Sky.CycleWeather(Street.Clock);
            if (K==EKeys::U) Street.Sky.ToggleCycle(Street.Clock);
        }
        if (K==EKeys::R||K==EKeys::Gamepad_LeftShoulder)
        {
            auto* Water=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Study/MPC_HarbourTide.MPC_HarbourTide"));
            Rough=!Rough;
            if (Water) UKismetMaterialLibrary::SetScalarParameterValue(World.Get(),Water,TEXT("Long swell cm"),Rough?65.f:0.f);
        }
    }
    else if (K==EKeys::Enter||K==EKeys::Gamepad_Special_Right||K==EKeys::Gamepad_FaceButton_Bottom) Next();
    else if (K==EKeys::Gamepad_FaceButton_Right) {if (Credits||Confirm) Change(Tab); else if (Tab) Change(Tab-1);}
    else if (K==EKeys::Gamepad_LeftShoulder||K==EKeys::Gamepad_RightShoulder) Change((Tab+(K==EKeys::Gamepad_LeftShoulder?5:1))%6);
    else if (K==EKeys::Tab) Change((Tab+(E.IsShiftDown()?5:1))%6);
    else if (K==EKeys::Left||K==EKeys::Right) {Facing=(Facing+(K==EKeys::Left?7:1))%8;Refresh();}
    return FReply::Handled();
}
FReply SPartnerPanel::OnKeyUp(const FGeometry&,const FKeyEvent& E){Keys.Remove(E.GetKey());return FReply::Handled();}
void SPartnerPanel::OnFocusLost(const FFocusEvent& E){Keys.Reset();Stick=FVector2D::ZeroVector;SCompoundWidget::OnFocusLost(E);}
void SPartnerPanel::Tick(const FGeometry& G,const double Time,const float Delta)
{
    SCompoundWidget::Tick(G,Time,Delta);
    if (Street.Started)
    {
        auto Held=[this](FKey K,FKey Alt){return int32(Keys.Contains(K)||Keys.Contains(Alt));};
        FVector2D Axis(double(Held(EKeys::W,EKeys::Up)-Held(EKeys::S,EKeys::Down)),
                       double(Held(EKeys::D,EKeys::Right)-Held(EKeys::A,EKeys::Left)));
        if (Axis.IsNearlyZero() && Stick.SizeSquared()>.24*.24)
            Axis=Stick.GetSafeNormal()*FMath::Clamp((Stick.Size()-.24)/.68,0.,1.);
        const bool Run=Held(EKeys::LeftShift,EKeys::RightShift)!=0 ||
                       Keys.Contains(EKeys::Gamepad_RightShoulder) || Keys.Contains(EKeys::Gamepad_RightTrigger);
        Street.Step(Axis,Run,Delta);
    }
    Invalidate(EInvalidateWidgetReason::Paint);
}
int32 SPartnerPanel::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    auto* Self=const_cast<SPartnerPanel*>(this);
    Self->Hits.Reset();
    const FGeometry Layout=Design(G);
    FPage D{Layout,Out,Layer,Self->Hits,Layout.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos())};
    Self->Draw(D);
    return SCompoundWidget::OnPaint(Args,Layout,Clip,Out,D.Layer+1,Style,Enabled);
}

void SPartnerPanel::Draw(FPage& D)
{
    if (Street.Started) {Overlay(D);return;}
    auto& P=Sheet.P;
    D.Box(-1600,-900,4560,2650,Black);
    D.Box(0,0,640,850,Ink::White,&Art.Dock.Brush);
    for (int I=0;I<48;++I)
    {
        float T=I/48.f;
        D.Box(0,I*4,640,4,Fade(Black,.84f*(1-T)));
        D.Box(0,850-(I+1)*4,640,4,Fade(Black,.98f*(1-T*T)));
    }
    D.Label(0,54,TEXT("Cartyx - Name We Carry"),25,Paper,2,640);
    D.Box(157,94,98,1,Bronze);D.Box(385,94,98,1,Bronze);
    D.Jewel(266,94,4,Gold);D.Jewel(374,94,4,Gold);
    D.Label(0,94,TEXT("B O S T O N"),10,Gold,1,640);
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
    double Phase=FMath::Frac(Time*Pace/FGait::Cycle(Running,Sheet.Kind().Scale*P.Look.Height*.01f));
    int Pose=Preview?FGait::Frame(Phase,Running):int64(Time*5.5)%8;
    const float Span=P.Look.Boston?.25f:.125f;
    float U=P.Look.Boston?(Preview?(int(Phase*4)&3)*Span:0.f):Pose%8*Span;
    float V=(Pose/8)/3.f;
    if (Tab==1 && CloseUp)
    {
        if (!P.Look.Boston) V+=(1-Sheet.Kind().Shape[1])*.154f;
        Art.Sprite.Brush.SetUVRegion(FBox2f({U+Span*.25f,V+.014f},{U+Span*.75f,V+.197f}));
        D.Box(105,139,430,470,Ink::White,&Art.Sprite.Brush);
    }
    else
    {
        float H=5.22f*Sheet.Kind().Scale*P.Look.Height;
        if (P.Look.Boston&&!Preview) H*=1.f+FMath::RoundToInt(1.+FMath::Sin(Time*2.13))/178.f;
        float W=5.22f*Sheet.Kind().Scale*P.Look.Build;
        Art.Sprite.Brush.SetUVRegion(FBox2f({U,V},{U+Span,V+1.f/3.f}));
        D.Box(320-W*.5f,618-H*114.f/136,W,H,Ink::White,&Art.Sprite.Brush);
    }
    D.Button(104,647,48,42,TEXT("<"),[this]{Facing=(Facing+7)%8;Refresh();});
    const TCHAR* Modes[]={TEXT("Idle"),TEXT("Walk"),TEXT("Run")};
    for (int I=0;I<3;++I)
        D.Button(165+I*106,647,99,42,Modes[I],[this,I]{Preview=I;},Preview==I,false,13);
    D.Button(488,647,48,42,TEXT(">"),[this]{Facing=(Facing+1)%8;Refresh();});
    D.Label(0,728,P.Name.IsEmpty()?TEXT("The new hire"):P.Name,24,Paper,2,640,562);
    D.Label(0,763,TEXT("Level 1   ·   ")+Title(P.Species)+TEXT(" ")+Title(P.CharacterClass)+TEXT("   ·   ")+P.Background,14,Gold,1,640);
    const FString Stats[]={TEXT("HP   ")+Num(Sheet.HP()),TEXT("AC   ")+Num(Sheet.AC()),TEXT("Speed   ")+Num(Sheet.Speed())+TEXT(" ft"),TEXT("Initiative   ")+Signed(Sheet.Initiative())};
    if (Tab>=2) for (int I=0;I<4;++I) D.Label(28+I*146,809,Stats[I],13,Paper,1,146);
    D.Box(640,0,720,850,Dark);D.Box(639,0,2,850,Bronze);
    D.Box(650,12,1,826,LineColor);
    D.Jewel(650,26,5,Gold);D.Jewel(650,824,5,Gold);
    const TCHAR* Titles[]={TEXT("Create your character"),TEXT("Appearance"),TEXT("Your background"),TEXT("Ability scores"),TEXT("Training"),TEXT("Freight hand wanted")};
    D.Label(684,31,TEXT("LONG WHARF     /     ")+Num(Tab+1)+TEXT("  OF  6"),11,Gold,1);
    D.Label(684,74,Titles[Tab],24,Paper,2,0,535);
    D.Button(1234,31,82,36,TEXT("Exit"),[this]{ExitPreview();},false,false,12);
    if (Credits||Confirm)
    {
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
    D.Button(684,763,122,51,Tab?TEXT("Back"):TEXT("Credits"),[this]{if(Tab) Change(Tab-1);else{Credits=true;NameBox->SetVisibility(EVisibility::Collapsed);}});
    if (Existing&&Tab==0) D.Button(820,763,155,51,TEXT("Continue save"),[this]{if(Sheet.Load())StartStreet(false);else Warning=TEXT("Unable to load the save.");},false,false,12);
    if (Tab==0 && !Section)
        D.Button(684,617,632,57,TEXT("Review contract with these choices"),[this]{
            if (Sheet.P.Name.TrimStartAndEnd().IsEmpty()||Sheet.P.Name.Len()>24) {Next();return;}
            Warning.Empty(); Change(5);
        });
    const TCHAR* NextLabel[]={TEXT("Customize   >"),TEXT("Origin   >"),TEXT("Scores   >"),TEXT("Skills   >"),TEXT("Review   >"),TEXT("Sign and enter")};
    D.Button(1093,763,223,51,Tab==0&&Section?TEXT("Use selection"):NextLabel[Tab],[this]{Next();},false,true,14);
}
}
