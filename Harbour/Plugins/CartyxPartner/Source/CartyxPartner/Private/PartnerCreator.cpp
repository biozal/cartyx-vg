#include "PartnerPanel.h"
namespace Crew
{
static void Cycle(FPage& D,float X,float Y,float W,FString Label,const TArray<FString>& Options,int Index,TFunction<void(int)> Set)
{
    D.Label(X,Y,Label,11,Grey,1);
    int N=Options.Num();
    if (!N) return;
    D.Label(X+37,Y+39,Title(Options[FMath::Max(0,Index)]),14,Paper,1,W-74,W-83);
    if (N>1)
    {
        D.Button(X,Y+20,37,38,TEXT("<"),[=]{Set((Index+N-1)%N);});
        D.Button(X+W-37,Y+20,37,38,TEXT(">"),[=]{Set((Index+1)%N);});
    }
}
static void PickField(FPage& D,float X,float Y,float W,FString Label,TArray<FString> Options,FString& Id,Action After)
{
    Cycle(D,X,Y,W,Label,Options,Options.Find(Id),[Options,&Id,After](int I){Id=Options[I];After();});
}
static void Colors(FPage& D,float Y,FString Text,TArray<FString> Codes,FString& Field,Action After)
{
    D.Label(684,Y,Text,12,Paper,1);
    float Step=FMath::Min(34.f,480.f/Codes.Num());
    for (int I=0;I<Codes.Num();++I)
    {
        float X=833+Step*I;
        FString Code=Codes[I];
        bool Picked=Code==Field;
        D.Frame(X,Y-16,Step-2,32,Dark,Picked?Paper:LineColor);
        D.Box(X+3,Y-13,Step-8,26,Hex(*Code));
        if (Picked) D.Jewel(X+Step*.5f-1,Y+18,4,Gold);
        D.Hits.Add({FSlateRect(X,Y-16,X+Step-2,Y+16),[Code,&Field,After]{Field=Code;After();}});
    }
}
static FString Short(int I){return Abilities[I].Left(3).ToUpper();}
void SPartnerPanel::Creator(FPage& D)
{
    auto& P=Sheet.P;
    auto& L=P.Look;
    const auto& Data=Sheet.Data;
    const auto& J=Sheet.Job();
    const auto& O=Sheet.Origin();
    auto Redraw=[this]{Refresh();};
    auto None=[]{};
    if (Tab==0)
    {
        D.Label(684,185,TEXT("NAME ON THE CONTRACT"),11,Grey,1);
        D.Frame(684,201,440,52,Black,NameBox->HasKeyboardFocus()?Gold:Bronze);
        D.Button(1137,201,179,52,TEXT("Suggest a name"),[this]{Sheet.Suggest();NameBox->SetText(FText::FromString(Sheet.P.Name));});
        D.Label(684,289,TEXT("Species"),17,Gold,2);
        D.Label(1316,289,FString::Join(Sheet.Kind().Traits,TEXT("  ·  ")),11,Grey,0,-1,487);
        for (int I=0;I<Data.Species.Num();++I)
        {
            const auto& K=Data.Species[I];
            D.Button(684+I%3*213,311+I/3*49,206,42,Title(K.Id),[this,I]{Sheet.SetSpecies(I);Refresh();},P.Species==K.Id);
        }
        D.Label(684,491,TEXT("Class"),17,Gold,2);
        D.Label(1316,491,J.Role,12,Grey,0,-1,482);
        for (int I=0;I<Data.Jobs.Num();++I)
        {
            const auto& V=Data.Jobs[I];
            D.Button(684+I%4*160,514+I/4*49,152,42,Title(V.Id),[this,I]{Sheet.SetClass(I);Refresh();},P.CharacterClass==V.Id);
        }
        D.Label(684,685,TEXT("Hit die   d")+Num(J.Die)+TEXT("       Saving throws   ")+J.Saves,13,Teal);
    }
    if (Tab==1)
    {
        D.Button(684,181,195,43,TEXT("Randomize look"),[this]{Sheet.RollAppearance();Refresh();});
        D.Button(1121,181,195,43,CloseUp?TEXT("Full length"):TEXT("Zoom in"),[this]{CloseUp=!CloseUp;},CloseUp);
        auto Sexes=TArray<FString>{TEXT("female"),TEXT("male")};
        Cycle(D,684,251,298,TEXT("STYLE"),Sexes,Sexes.Find(L.Sex),[this,Sexes](int I){Sheet.SetSex(Sexes[I]);Refresh();});
        PickField(D,1015,251,300,TEXT("FRAME"),{TEXT("small"),TEXT("large")},L.Frame,Redraw);
        PickField(D,684,336,198,TEXT("FACE"),Sheet.Faces(),L.Face,Redraw);
        PickField(D,901,336,198,TEXT("HAIR"),Sheet.Styles(),L.Hair,Redraw);
        PickField(D,1118,336,198,TEXT("BEARD"),Sheet.Beards(),L.Beard,Redraw);
        auto Gauge=[&](int X,FString Label,int& Value,int Min)
        {
            TArray<FString> Choices;
            for (int I=Min;I<=110;++I) Choices.Add(Num(I)+TEXT("%"));
            Cycle(D,X,417,300,Label,Choices,Value-Min,[&Value,Min](int I){Value=I+Min;});
        };
        Gauge(684,TEXT("HEIGHT"),L.Height,90);Gauge(1015,TEXT("BUILD"),L.Build,92);
        Colors(D,521,TEXT("Skin"),Sheet.Kind().Skin,L.Skin,Redraw);
        Colors(D,571,TEXT("Hair"),Data.Hair,L.HairColor,Redraw);
        Colors(D,621,TEXT("Eyes"),Data.Eye,L.EyeColor,Redraw);
        Colors(D,671,TEXT("Clothing"),Sheet.Colors(),L.Cloth,Redraw);
    }
    if (Tab==2)
    {
        D.Label(684,188,TEXT("Background"),17,Gold,2);
        for (int I=0;I<4;++I)
        {
            const auto& Id=Data.Origins[I].Id;
            D.Button(684+I*160,215,152,46,Id,[this,I]{Sheet.SetOrigin(I);},P.Background==Id);
        }
        D.Label(684,288,O.Feat+TEXT("    ·    ")+FString::Join(O.Skills,TEXT(", "))+TEXT("    ·    ")+O.Tool,13,Teal,1,0,627);
        if (!Sheet.Kind().Lineages.IsEmpty())
            PickField(D,684,329,300,TEXT("ANCESTRY"),Sheet.Kind().Lineages,P.Lineage,None);
        else
        {
            D.Label(684,329,TEXT("SPECIES"),11,Grey,1);
            D.Label(684,368,Title(P.Species),14,Paper,1);
        }
        PickField(D,1016,329,300,TEXT("SIZE"),Sheet.SizeChoices(),P.Size,None);
        auto Kit=[&](float Y,FString TitleText,const TArray<FString>& Items,int32& Value)
        {
            D.Label(684,Y,TitleText,15,Gold,2);
            for (int I=0;I<Items.Num();++I)
                D.Button(1052+I*90,Y-18,84,36,Items[I].EndsWith(TEXT(" GP"))&&Items[I].Len()<9?Items[I]:FString::Printf(TEXT("Kit %c"),'A'+I),[&Value,I]{Value=I;},Value==I,false,12);
            D.Wrap(684,Y+49,627,Items[Value],13,Paper);
        };
        Kit(439,Title(P.CharacterClass)+TEXT(" equipment"),J.Gear,P.ClassKit);
        Kit(588,P.Background+TEXT(" equipment"),O.Gear,P.OriginKit);
    }
    if (Tab==3) Scores(D);
    if (Tab==4) Proficiencies(D);
    if (Tab==5)
    {
        D.Frame(684,182,632,197,Slate,Bronze);
        D.Label(707,221,TEXT("Boston to Nashville, Tennessee"),18,Gold,2,0,585);
        D.Wrap(708,264,583,TEXT("One partner needed to help load, guard and deliver trade goods. Meet the man in the black cloak at Long Wharf before the lamps are lit."),15);
        D.Label(684,416,P.Name.IsEmpty()?TEXT("Unsigned"):P.Name,20,Paper,2,0,615);
        D.Label(684,461,P.Alignment+TEXT("   ·   ")+P.Size+(P.Lineage.IsEmpty()?FString():TEXT("   ·   ")+P.Lineage),13,Grey);
        for (int I=0;I<6;++I)
        {
            float X=684+I*106;
            D.Frame(X,495,101,81,Slate,LineColor);
            D.Label(X,517,Short(I),11,Teal,1,101);
            D.Label(X,552,Num(Sheet.Score(I))+TEXT("  ")+Signed(Sheet.Mod(I)),15,Paper,1,101);
        }
        D.Wrap(684,612,623,TEXT("Trained in ")+FString::Join(Sheet.AllSkills(),TEXT(", ")),13,Paper);
        D.Label(684,689,TEXT("Signing saves this character and opens Long Wharf."),13,Teal);
    }
}
void SPartnerPanel::Scores(FPage& D)
{
    auto& P=Sheet.P;
    const static TArray<FString> Types={TEXT("Standard"),TEXT("Points"),TEXT("Roll")};
    const TCHAR* Labels[]={TEXT("Standard array"),TEXT("Point buy"),TEXT("Roll 4d6")};
    for (int I=0;I<3;++I)
        D.Button(684+I*213,181,206,42,Labels[I],[this,I]{SwapIndex=-1;Sheet.SetMethod(Types[I]);},P.Method==Types[I]);
    bool Points=P.Method==TEXT("Points");
    FString Hint=Points?Num(Sheet.Points())+TEXT(" of 27 points left. Lower a score to free up points."):
        P.Method==TEXT("Roll")?TEXT("Lowest die dropped. Choose two scores to swap. Roll again to reroll."):
        TEXT("Choose two base scores to swap. Select Standard array to reset.");
    D.Label(684,253,Hint,13,Teal,0,0,630);
    D.Label(684,299,TEXT("ABILITY"),11,Grey,1);
    D.Label(917,299,TEXT("BASE"),11,Grey,1,81);
    D.Label(1049,299,TEXT("ORIGIN"),11,Grey,1,77);
    D.Label(1144,299,TEXT("TOTAL"),11,Grey,1,77);
    D.Label(1232,299,TEXT("MOD"),11,Grey,1,77);
    for (int I=0;I<6;++I)
    {
        float Y=337+I*41;
        D.Label(684,Y,Abilities[I],14,Paper,1);
        auto Adjust=[this,I](int Delta)
        {
            auto& V=Sheet.P.Base[I];V+=Delta;if (Sheet.Points()<0) V-=Delta;
        };
        if (Points)
        {
            D.Button(873,Y-17,37,34,TEXT("-"),[Adjust]{Adjust(-1);});
            D.Button(1004,Y-17,37,34,TEXT("+"),[Adjust]{Adjust(1);});
            D.Label(917,Y,Num(P.Base[I]),15,Paper,1,81);
        }
        else D.Button(913,Y-17,89,34,Num(P.Base[I]),[this,I]
        {
            if (SwapIndex==-1) SwapIndex=I;
            else {Swap(Sheet.P.Base[SwapIndex],Sheet.P.Base[I]);SwapIndex=-1;}
        },SwapIndex==I);
        D.Label(1049,Y,P.Bonus[I]?Signed(P.Bonus[I]):TEXT("–"),14,Teal,1,77);
        D.Label(1144,Y,Num(Sheet.Score(I)),15,Gold,1,77);
        D.Label(1232,Y,Signed(Sheet.Mod(I)),15,Paper,1,77);
    }
    D.Label(684,590,Sheet.Origin().Id+TEXT(" increases"),15,Gold,2);
    int K=0;
    for (int I:Sheet.Origin().Stats) for (int J:Sheet.Origin().Stats) if (J!=I)
    {
        D.Button(684+(K%3)*166,615+(K/3)*43,160,38,Short(I)+TEXT(" +2   ")+Short(J)+TEXT(" +1"),
                 [this,I,J]{Sheet.AssignBonus(I,J);},P.Bonus[I]==2&&P.Bonus[J]==1,false,11);++K;
    }
    D.Button(1182,615,134,81,TEXT("+1 to all 3"),[this]{Sheet.AssignBonus(-1,-1);},!P.Bonus.Contains(2),false,12);
}
void SPartnerPanel::Proficiencies(FPage& D)
{
    auto& P=Sheet.P;
    D.Label(684,187,Title(P.CharacterClass)+TEXT(" training"),16,Gold,2);
    D.Label(1316,187,TEXT("Select a skill to replace the oldest pick"),11,Grey,0,-1);
    D.Label(684,220,TEXT("Background    ")+FString::Join(Sheet.Origin().Skills,TEXT("  ·  ")),12,Teal);
    auto List=Sheet.AllowedSkills();
    int Columns=List.Num()>12?4:3;
    for (int I=0;I<List.Num();++I)
    {
        auto Skill=List[I];
        float W=640.f/Columns;
        D.Button(684+I%Columns*W,246+I/Columns*43,W-8,38,Skill,[this,Skill]
        {
            auto& V=Sheet.P.Skills;
            auto Before=Sheet.P;
            V.Remove(Skill);
            if (V.Num()>=Sheet.Job().Picks) V.RemoveAt(0);
            V.Add(Skill);
            Sheet.NormalizeSkills();
            if (V.Contains(Sheet.P.SpeciesSkill))
            {
                Sheet.P=Before;
                Warning=TEXT("Leave Perception, Insight or Survival for Keen Senses.");
            }
            else Warning.Empty();
        },P.Skills.Contains(Skill),false,12);
    }
    auto Refit=[this]{Sheet.NormalizeSkills();};
    auto None=[]{};
    if (Sheet.HasChoices())
    {
        auto Options=P.Species==TEXT("human")?Sheet.SkillPool():TArray<FString>{TEXT("Perception"),TEXT("Insight"),TEXT("Survival")};
        for (auto& Item:P.Skills) Options.Remove(Item);
        for (auto& Item:Sheet.Origin().Skills) Options.Remove(Item);
        PickField(D,684,439,270,TEXT("SPECIES SKILL"),Options,P.SpeciesSkill,Refit);
        if (P.Species==TEXT("human")) PickField(D,978,439,338,TEXT("ORIGIN FEAT"),Sheet.Feats(),P.HumanFeat,Refit);
    }
    int N=P.Skilled.Num()+P.Expertise.Num();
    for (int I=0;I<N;++I)
    {
        bool Expert=I>=P.Skilled.Num();
        auto& V=Expert?P.Expertise[I-P.Skilled.Num()]:P.Skilled[I];
        auto Choices=Expert?Sheet.AllSkills():Sheet.SkillPool();
        for (auto& Item:(Expert?P.Expertise:Sheet.AllSkills())) if (Item!=V) Choices.Remove(Item);
        int C=Expert?I-P.Skilled.Num():I;
        float W=640.f/(Expert?2:3);
        PickField(D,684+C*W,Expert&&N==5?352:529,W-9,Expert?TEXT("EXPERTISE"):TEXT("SKILLED"),Choices,V,Refit);
    }
    PickField(D,684,636,204,TEXT("ALIGNMENT"),Alignments,P.Alignment,None);
    for (int I=0;I<2;++I)
    {
        auto Options=Languages;
        Options.Remove(P.Languages[1-I]);
        PickField(D,898+I*214,636,204,I?TEXT("LANGUAGE 2"):TEXT("COMMON + LANGUAGE 1"),Options,P.Languages[I],None);
    }
}
}
