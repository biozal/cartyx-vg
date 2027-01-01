#pragma once
#include "PartnerStreet.h"
#include "GameSettings.h"
#include "GameSaves.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SEditableText.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace Crew
{
using Action=TFunction<void()>;
struct FHit
{
    FSlateRect Area;
    Action Invoke;
};
using Ink=FLinearColor;
inline Ink Hex(const TCHAR* H){return Ink::FromSRGBColor(FColor::FromHex(H));}
inline Ink Fade(Ink C,float A){C.A=A;return C;}
inline const Ink Paper=Hex(TEXT("f6ecd6")),Gold=Hex(TEXT("efc077")),Grey=Hex(TEXT("a3b6c6")),
    Bronze=Hex(TEXT("95724a")),LineColor=Hex(TEXT("384a56")),Pine=Hex(TEXT("214449")),
    Teal=Hex(TEXT("91d5c6")),Dark=Hex(TEXT("0b1321")),Slate=Hex(TEXT("152332")),Black=Hex(TEXT("070d18"));

enum class EGameScreen : uint8
{
    Title = 0,
    LoadGame,
    Creator,
    Playing,
    Settings,
    Credits
};

struct FLevelLaunch
{
    bool AutoPlay = false;
    FString SaveFile;
    int TitleTestPhase = 0;
};
extern FLevelLaunch GLevelLaunch;

struct FCreditsEntry
{
    FString Heading;
    FString Body;
};

struct FCreditsSection
{
    FString Tab;
    FString Title;
    TArray<FCreditsEntry> Entries;
};
inline FString Num(int X){return FString::FromInt(X);}
struct FPage
{
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int Layer;
    TArray<FHit>& Hits;
    FVector2D Mouse;
    FPaintGeometry Rect(float X,float Y,float W,float H) const
    {
        return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y)));
    }
    void Box(float X,float Y,float W,float H,Ink Color,const FSlateBrush* Brush=nullptr)
    {
        FSlateDrawElement::MakeBox(Out,Layer++,Rect(X,Y,W,H),Brush?Brush:FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),ESlateDrawEffect::None,Color);
    }
    void Frame(float X,float Y,float W,float H,Ink Fill,Ink Border)
    {
        Box(X,Y,W,H,Border); Box(X+1,Y+1,W-2,H-2,Fill);
    }
    FSlateFontInfo Font(float Size,int Weight=0) const
    {
        static const FSlateFontInfo Heading(MakeShared<FCompositeFont>(FName(TEXT("Bold")),Resource(TEXT("Cinzel.ttf")),EFontHinting::Default,EFontLoadingPolicy::LazyLoad),26);
        auto F=Weight==2?Heading:FCoreStyle::GetDefaultFontStyle(Weight?TEXT("Bold"):TEXT("Regular"),12);
        F.Size=Size;
        return F;
    }
    FVector2D SizeOf(const FString& Text,const FSlateFontInfo& F) const
    {
        return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,F);
    }
    // Y is the optical centre of a line. A negative width denotes right alignment.
    void Label(float X,float Y,const FString& Str,float Size,Ink Color,int Weight=0,float Width=0,float Max=0)
    {
        if (Str.IsEmpty()) return;
        auto F=Font(Size,Weight);
        auto Ext=SizeOf(Str,F);
        if (Max>0 && Ext.X>Max)
        {
            F.Size=Size*Max/Ext.X;
            Ext=SizeOf(Str,F);
        }
        if (Width>0) X+=(Width-Ext.X)*.5f;
        if (Width<0) X-=Ext.X;
        FSlateDrawElement::MakeText(Out,Layer++,Rect(X,Y-Ext.Y*.5f,Ext.X+5,Ext.Y+3),Str,F,ESlateDrawEffect::None,Color);
    }
    float Wrap(float X,float Y,float Width,const FString& Str,float Size=14,Ink Color=Paper)
    {
        TArray<FString> Words;
        Str.ParseIntoArrayWS(Words);
        auto F=Font(Size);
        FString Row;
        for (const auto& Word:Words)
        {
            if (!Row.IsEmpty()&&SizeOf(Row+TEXT(" ")+Word,F).X>Width)
            {
                Label(X,Y,Row,Size,Color);Row.Empty();Y+=Size*1.84f;
            }
            if (!Row.IsEmpty()) Row+=TEXT(" ");
            Row+=Word;
        }
        Label(X,Y,Row,Size,Color);
        return Y+Size*1.84f;
    }
    void Jewel(float X,float Y,float R,Ink Color)
    {
        for (int I=0;I<R;++I) Box(X-R+I,Y-I-1,2*(R-I),2*I+2,Color);
    }
    void Button(float X,float Y,float W,float H,const FString& Text,Action Do,bool Selected=false,bool Bright=false,float Size=13)
    {
        const FSlateRect B(X,Y,X+W,Y+H);
        bool Hot=B.ContainsPoint(Mouse);
        Hits.Add({B,MoveTemp(Do)});
        Ink Fill=Bright?(Hot?Paper:Gold):Selected?Pine:Hot?Hex(TEXT("284058")):Slate;
        Frame(X,Y,W,H,Fill,Hot?Paper:Selected||Bright?Gold:LineColor);
        if (Selected&&!Bright&&W>74) {Box(X+1,Y+1,3,H-2,Gold);Jewel(X+13,Y+H/2,3,Gold);}
        Label(X,Y+H*.5f,Text,Size,Bright?Dark:Selected?Gold:Paper,1,W,W-(Selected?29:14));
    }
};
class SPartnerPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPartnerPanel){}
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    void BindWorld(UWorld* InWorld);
    bool Ready=false;
    bool StartStreet(bool Save);
    void TestStep();
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override;
    virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override;
    virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override;
    virtual FReply OnMouseWheel(const FGeometry& G,const FPointerEvent& E) override;
    virtual FReply OnTouchStarted(const FGeometry& G,const FPointerEvent& E) override {return OnMouseButtonDown(G,E);}
    virtual FReply OnKeyDown(const FGeometry& G,const FKeyEvent& E) override;
    virtual FReply OnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E) override;
    virtual FReply OnAnalogValueChanged(const FGeometry& G,const FAnalogInputEvent& E) override;
    virtual FReply OnKeyUp(const FGeometry& G,const FKeyEvent& E) override;
    virtual void OnFocusLost(const FFocusEvent& E) override;
    virtual void Tick(const FGeometry& G,const double Time,const float Delta) override;
    virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const override;
private:
    TWeakObjectPtr<UWorld> World;
    FSheet Sheet;
    FArt Art;
    FStreet Street;
    FGameSettings Settings;
    TArray<FSaveSlotSummary> Saves;
    TArray<FCreditsSection> CreditSections;
    EGameScreen Screen=EGameScreen::Title;
    EGameScreen ReturnScreen=EGameScreen::Title;
    bool Paused=false,TitleTest=false,UseEpisode3Theme=false,TitleWorldMode=false,Traveling=false;
    int TitlePoseOverride=-1,TitleWarmupFrames=0;
    double TitleFadeStart=-1.;
    float TitleZoomFov=42.f,TitleZoomTarget=42.f;
    FRotator TitleCamBaseRot=FRotator(5.4f,0.f,0.f);
    FSlateRect ViewportBounds=FSlateRect(0.f,0.f,1360.f,850.f);
    TWeakObjectPtr<ACameraActor> TitleCamera;
    TWeakObjectPtr<AStaticMeshActor> TitleShipActor;
    TArray<TWeakObjectPtr<AStaticMeshActor>> TitleShipParts;
    struct FTitleCrewMember
    {
        TWeakObjectPtr<AStaticMeshActor> Actor;
        TWeakObjectPtr<UMaterialInstanceDynamic> Mat;
        float Height=272.f,Width=272.f;
        int LastFrame=-1;
        bool Flipped=false;
    };
    FTitleCrewMember TitleCrew[FArt::TitleCrewCount]; // 0..2 = Adam/Sandra/Joey, 3 = Helmsman, 4..6 = Working Sailors
    int SettingsTab=0,CreditsTab=0,LoadPage=0,KeyPage=0;
    int RebindKeyAction=-1,RebindPadAction=-1;
    FString DeleteConfirmId,StatusBanner;
    double StatusUntil=-100.,PlayTimerAccum=0.;
    float SmoothedFps=60.f;
    int Feature=0,FeaturePage=0;
    FString BostonFace,BostonBeard,ClassicFace,ClassicBeard;
    void SetArtStyle(bool Boston);
    bool ClassPortrait=true;
    FString SavedSpecies,SavedClass;
    FPartnerLook SavedLook;
    void Resume(bool ApplyLook);
    void FaceTile(FPage& D,int Face,float X,float Y,float Width);
    int Tab=0,Section=0,Preview=0,Facing=1,SwapIndex=-1,TestFrame=0;
    bool Credits=false,Confirm=false,Existing=false,Test=false,CloseUp=false,Rough=false;
    double SavedAt=-100.;
    FString Warning,License;
    TArray<FHit> Hits;
    TSet<FKey> Keys;
    TSharedPtr<SEditableText> NameBox;
    bool PadActive=false,PadAttached=false,PadNaming=false,PadUpper=false;
    FString PadName;
    FVector2D Stick=FVector2D::ZeroVector;
    FVector2D RightStick=FVector2D::ZeroVector;
    bool CamDragging=false;
    FVector2D LastMousePos=FVector2D::ZeroVector;
    FVector2D PadFocus={-1,-1};
    FIntPoint LastDirection=FIntPoint::ZeroValue;
    double RepeatDelay=0;
    int PadChoice=0;
    void ClearInput();
    void PadPress(FKey Key);
    void PadTick(float Delta);
    void NavigatePad(FIntPoint Direction);
    FVector2D MoveAxis() const;
    int FocusedHit() const;
    void DrawFocus(FPage& D);
    void DrawNamePad(FPage& D);
    void FinishName(bool Accept);
    void Command(FKey Key,bool Shift=false);
    // Keep the hit-test root at the size of the game viewport. The virtual
    // canvas is shared by painting, text layout, pointer input and UI tests.
    static FGeometry Design(const FGeometry& G)
    {
        const FVector2f Size=G.GetLocalSize();
        const FVector2f Base(1360,850);
        float Scale=FMath::Max(.001f,FMath::Min(Size.X/Base.X,Size.Y/Base.Y));
        return G.MakeChild(Base,FSlateLayoutTransform(Scale,(Size-Base*Scale)*.5f));
    }
    void Change(int To);
    void Refresh();
    void RefreshSaves();
    void LoadCreditsData();
    void InitTitleStage(UWorld* InWorld);
    void TickTitleStage(double Time);
    void UpdateWorldRendering();
    void OpenScreen(EGameScreen NextScreen,EGameScreen BackTo=EGameScreen::Title);
    void StartNewGame();
    bool LoadSavedGame(const FSaveSlotSummary& Slot);
    void ReturnToTitle(bool SaveFirst);
    void ShowStatus(const FString& Message,double Duration=3.0);
    void Draw(FPage& D);
    void DrawTitleBackdrop(FPage& D,bool Dimmed);
    void DrawEpisode1SeaBackdrop(FPage& D,bool Dimmed);
    void DrawEpisode3CastleBackdrop(FPage& D,bool Dimmed);
    void DrawStoneBorder(FPage& D);
    void DrawTitleScreen(FPage& D);
    void DrawLoadGame(FPage& D);
    void DrawCreditsScreen(FPage& D);
    void DrawPauseMenu(FPage& D);
    void DrawSettingsScreen(FPage& D);
    void DrawSettingsVideo(FPage& D);
    void DrawSettingsGraphics(FPage& D);
    void DrawSettingsAudio(FPage& D);
    void DrawSettingsKeyboard(FPage& D);
    void DrawSettingsController(FPage& D);
    void TitleTestStep();
    void Creator(FPage& D);
    void Scores(FPage& D);
    void Proficiencies(FPage& D);
    void Overlay(FPage& D);
    void Next();

    void ExitPreview();
};
}
