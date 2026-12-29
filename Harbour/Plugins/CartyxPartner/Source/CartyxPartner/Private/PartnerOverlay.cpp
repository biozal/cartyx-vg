#include "PartnerPanel.h"
#include "UnrealClient.h"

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
    if (Street.Map)
    {
        D.Box(-1600,-900,4560,2650,Fade(Black,.63f));
        D.Frame(136,74,1088,703,Dark,Bronze);
        D.Label(186,135,TEXT("Boston"),31,Paper,2);
        D.Label(186,189,TEXT("LONG WHARF    /    THE ROAD INLAND"),11,Gold,1);
        D.Button(1057,115,119,44,TEXT("Back   M"),[this]{Street.Map=false;});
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
        D.Jewel(X(Street.Player.Y),388,11,Teal);
        D.Jewel(X(Street.Player.Y),388,6,Dark);
        if (!Finished) D.Jewel(X(Goal.Pos.Y),365,9,Gold);
        D.Jewel(192,594,6,Teal); D.Label(216,594,Sheet.P.Name+TEXT("   /   ")+Street.District(),15,Teal,1);
        D.Jewel(192,644,6,Gold);D.Label(216,644,Finished?TEXT("The wagon is ready. Explore at your own pace."):Goal.Label,15,Gold,1);
        D.Label(186,715,TEXT("WASD   Walk       Shift   Run       E   Interact       R   Waves       F5   Save       Esc   Save and exit"),13,Grey);
        return;
    }
    Hud(25,23,474,82);
    D.Label(46,49,Street.District(),16,Gold,2);
    FString Arrow=Diff>=0?TEXT("  >"):TEXT("  <");
    FString Metric=Num(FMath::CeilToInt(FVector2D::Distance(Goal.Pos,Street.Player)/100.))+TEXT(" m");
    FString Nav=Finished?TEXT("The wagon is ready   ·   Explore Boston"):Goal.Label;
    D.Label(46,82,Nav,13,Paper,1,0,385);
    if (!Finished) D.Label(482,82,Goal.Near(Street.Player)?TEXT("E"):Metric+Arrow,13,Teal,1,-1);
    D.Button(1117,25,115,40,TEXT("Map   M"),[this]{Street.Map=true;},false,false,12);
    D.Button(1241,25,92,40,TEXT("Exit"),[this]{ExitPreview();},false,false,12);
    if (Street.Clock-SavedAt<2.) D.Label(952,45,TEXT("Journey saved"),13,Gold,1,148);
    if (Street.SaveFailed)
    {
        Hud(304,108,752,42);
        D.Label(304,130,TEXT("Save failed. F5 to retry. Esc again exits without saving."),13,Gold,1,752);
    }
    if (Street.Dialog())
    {
        const auto& Talk=Street.Lines[Street.Line];
        bool Portrait=Talk.Speaker==TEXT("The guide");
        Hud(148,137,1064,218);
        if (Portrait)
        {
            Art.Guide.Brush.SetUVRegion(FBox2f({.038f,.008f},{.501f,.883f}));
            D.Box(162,149,184,193,Ink::White,&Art.Guide.Brush);
        }
        float Start=Portrait?374:185;
        D.Label(Start,178,Talk.Speaker,18,Gold,2,0,540);
        D.Wrap(Start,218,1170-Start,Talk.Text,16);
        if (Street.Choosing&&Street.Line==Street.Lines.Num()-1)
        {
            bool First=Street.Pending==2;
            D.Button(185,287,488,46,First?TEXT("1    Shelter in the sail loft"):TEXT("1    Sign my name"),[this]{Street.Act(1);});
            D.Button(688,287,488,46,First?TEXT("2    Distract the watch"):TEXT("2    Use the guild’s mark"),[this]{Street.Act(2);});
        }
        else D.Button(997,288,180,44,TEXT("Continue   E"),[this]{Street.Act();},false,false,12);
    }
    else if (!Near.Label.IsEmpty())
    {
        D.Button(444,764,472,53,TEXT("E     ")+Near.Label,[this]{Street.Act();},false,true);
    }
    else
    {
        Hud(25,773,498,50);
        D.Label(44,799,TEXT("WASD   Walk      Shift   Run      E   Interact      M   Map"),12,Paper,1);
    }
}

// Exercise the native UI, both branches and the actual local save reader. The
// PartnerTest flag directs every write to a separate file, including autosaves.
void SPartnerPanel::TestStep()
{
    ++TestFrame;
    auto Shot=[](FString Name)
    {
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Agent")/Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(File,true,false);
    };
    auto Verify=[](bool Ok,const TCHAR* Msg)
    {
        if (!Ok) UE_LOG(LogTemp,Error,TEXT("CHAPTER CHECK FAILED %s"),Msg);
    };
    if (TestFrame==15)
    {
        FSheet Copy=Sheet;
        int N=0;
        for (int I=0;I<9;++I) for (int J=0;J<12;++J) for (int K=0;K<4;++K)
        {
            Copy.SetSpecies(I);Copy.SetClass(J);Copy.SetOrigin(K);
            Copy.SetMethod(TEXT("Standard"));
            Verify(Copy.Valid()&&Copy.Points()==0,TEXT("default sheet"));
            Copy.SetMethod(TEXT("Points"));Verify(Copy.Valid(),TEXT("point buy"));
            Copy.SetMethod(TEXT("Roll"));Verify(Copy.Valid(),TEXT("roll"));
            ++N;
        }
        UE_LOG(LogTemp,Display,TEXT("CHAPTER tested %d combinations"),N);
    }
    if (TestFrame==38) Shot(TEXT("PartnerIdentity"));
    if (TestFrame>=53&&TestFrame<=133&&(TestFrame-53)%20==0) Change((TestFrame-53)/20+1);
    if (TestFrame>=62&&TestFrame<=142&&(TestFrame-62)%20==0) Shot(TEXT("PartnerPage")+Num(Tab));
    if (TestFrame==158)
    {
        Verify(StartStreet(true),TEXT("enter"));
        if (!Street.Started){ExitPreview();return;}
    }
    if (TestFrame<159)return;
    auto Complete=[this,&Verify](int Choice)
    {
        int Before=Sheet.P.ChapterStep;
        Street.Act();
        for (int I=0;I<16&&Street.Dialog();++I) Street.Act(Choice);
        FSheet ReadBack=Sheet;
        Verify(ReadBack.Load()&&ReadBack.P.ChapterStep==Before+1&&ReadBack.P.Name==Sheet.P.Name,TEXT("checkpoint"));
    };
    if (TestFrame==251) Shot(TEXT("BostonStart"));
    if (TestFrame==262) {Street.Map=true;}
    if (TestFrame==272) {Shot(TEXT("BostonMap"));}
    if (TestFrame==282) {Street.Map=false;Street.Jump({-40,1233});Street.Act();}
    if (TestFrame==329) Shot(TEXT("BostonGuide"));
    if (TestFrame==340) {Street.Cancel();Complete(1);Street.Jump({-30,572});Complete(1);Street.Jump({-42,3337});}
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
        UE_LOG(LogTemp,Display,TEXT("CHAPTER checks finished"));
        ExitPreview();
    }
}
}
