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
void SPartnerPanel::FaceTile(FPage& D,int Cell,float X,float Y,float Width)
{
    auto& B=Art.Portraits.Brush;
    const float U=(Cell%4)*.25f,V=float(Cell/4)/FArt::IconRows;
    B.SetUVRegion(FBox2f({U,V},{U+.25f,V+1.f/FArt::IconRows}));
    D.Box(X,Y,Width,Width,Ink::White,&B);
}
void SPartnerPanel::SetArtStyle(bool Boston)
{
    auto& L=Sheet.P.Look;
    if (Boston==L.Boston) return;
    // Classic has fewer face and beard slots. Preserve the Boston selections
    // unless the player deliberately picks something else while in Classic.
    if (!Boston)
    {
        BostonFace=L.Face;
        BostonBeard=L.Beard;
    }
    else
    {
        if (L.Face==ClassicFace&&!BostonFace.IsEmpty()) L.Face=BostonFace;
        if (L.Beard==ClassicBeard&&!BostonBeard.IsEmpty()) L.Beard=BostonBeard;
    }
    L.Boston=Boston;
    Sheet.Fit();
    if (!Boston)
    {
        ClassicFace=L.Face;
        ClassicBeard=L.Beard;
    }
    Refresh();
}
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
        D.Hits.Add({FSlateRect(684,201,1124,253),[this]{
            PadName=Sheet.P.Name;PadUpper=PadName.IsEmpty();PadNaming=true;
            NameBox->SetVisibility(EVisibility::Collapsed);
        }});
        D.Button(1137,201,179,52,TEXT("Suggest a name"),[this]{Sheet.Suggest();NameBox->SetText(FText::FromString(Sheet.P.Name));});
        if (!Section)
        {
            auto Choice=[&](int Y,FString Label,FString Name,FString Description,int To)
            {
                D.Label(684,Y,Label,11,Grey,1);
                D.Label(684,Y+44,Title(Name),21,Gold,2,0,411);
                D.Button(1149,Y+21,167,47,TEXT("Change ")+Label.ToLower(),[this,To]{Section=To;});
                D.Wrap(684,Y+88,623,Description,14,Paper);
            };
            Choice(281,TEXT("SPECIES"),P.Species,FString::Join(Sheet.Kind().Traits,TEXT("   ·   ")),1);
            Choice(405,TEXT("CLASS"),P.CharacterClass,J.Role,2);
            if (L.Boston&&Ready)
            {
                D.Label(684,538,TEXT("CHOOSE A FACE"),11,Grey,1);
                const auto Faces=Sheet.Faces();
                for (int I=0;I<6;++I)
                {
                    const float X=684+82*I;
                    D.Button(X,559,76,78,TEXT(""),[this,Face=Faces[9+I],I]
                    {
                        Sheet.P.Look.Face=Face;Sheet.P.Look.Style=(9+I)%2;
                        Preview=0;ClassPortrait=true;Refresh();
                    },L.Face==Faces[9+I]);
                    FaceTile(D,9+I,X+2,561,72);
                }
                D.Button(1180,559,136,78,TEXT("All 15 faces  >"),[this]{Change(1);},false,false,13);
            }
            else if (!L.Boston)
                D.Button(684,559,632,78,TEXT("Explore Boston faces and outfits"),[this]{SetArtStyle(true);Change(1);});
        }
        else
        {
            const bool Species=Section==1;
            D.Label(684,309,Species?TEXT("Choose a species"):TEXT("Choose a class"),19,Gold,2);
            D.Button(1188,286,128,46,TEXT("Done"),[this]{Section=0;},false,true);
            const int Count=Species?Data.Species.Num():Data.Jobs.Num();
            for (int I=0;I<Count;++I)
            {
                FString Id=Species?Data.Species[I].Id:Data.Jobs[I].Id;
                const bool Extended=Count>12;
                D.Button(684+I%3*215,358+I/3*(Extended?54:62),202,Extended?46:51,Title(Id),[this,Species,I]
                {
                    if (Species) Sheet.SetSpecies(I); else Sheet.SetClass(I);
                    Preview=0;ClassPortrait=true;Refresh();
                },Id==(Species?P.Species:P.CharacterClass));
            }
            D.Wrap(684,635,622,Species?FString::Join(Sheet.Kind().Traits,TEXT("   ·   ")):J.Role,15,Teal);
            if (!Species) D.Label(684,682,TEXT("Hit die   d")+Num(J.Die)+TEXT("       Saving throws   ")+J.Saves,13,Grey);
        }
        return;
    }
    auto Sections=[&](TArray<FString> Names)
    {
        float W=644.f/Names.Num();
        for (int I=0;I<Names.Num();++I)
            D.Button(684+I*W,187,W-12,47,Names[I],[this,I]{Section=I;SwapIndex=-1;},I==Section);
    };
    if (Tab==1)
    {
        Sections({TEXT("Body"),TEXT("Face & hair"),TEXT("Colors"),Sheet.BodyDesigns()?TEXT("Body dyes"):TEXT("Armor dyes")});
        if (Section==0)
        {
            auto Sexes=TArray<FString>{TEXT("female"),TEXT("male")};
            Cycle(D,684,294,295,TEXT("BODY"),Sexes,Sexes.Find(L.Sex),[this,Sexes](int I){Sheet.SetSex(Sexes[I]);Refresh();});
            if (Sheet.BodyDesigns())
            {
                const bool Machine=P.Species==TEXT("robot");
                const TArray<FString> Designs=Machine?
                    TArray<FString>{TEXT("Brass boiler"),TEXT("Porcelain"),TEXT("Ironworks"),TEXT("Firefly")}:
                    TArray<FString>{TEXT("Amber"),TEXT("Slate"),TEXT("Snapper"),TEXT("Seafarer")};
                Cycle(D,1020,294,296,Machine?TEXT("CHASSIS"):TEXT("SHELL"),Designs,Sheet.BodyRow(),
                    [this](int I){Sheet.Design()=I;Refresh();});
            }
            else if (!Sheet.HasWardrobe())
                D.Label(1020,322,TEXT("Crowfolk travel gear"),15,Paper,1);
            else if (L.Boston)
            {
                TArray<FString> Clothes;
                for (int I=-1;I<=2;++I) Clothes.Add(FSheet::OutfitName(I));
                Cycle(D,1020,294,296,TEXT("OUTFIT"),Clothes,L.Garb+1,[this](int I){Sheet.P.Look.Garb=I-1;ClassPortrait=false;Refresh();});
            }
            else PickField(D,1020,294,296,TEXT("FRAME"),{TEXT("small"),TEXT("large")},L.Frame,Redraw);
            auto Gauge=[&](float X,FString Label,int& Value,int Min)
            {
                TArray<FString> Choices;
                for (int I=Min;I<=110;++I) Choices.Add(Num(I)+TEXT("%"));
                Cycle(D,X,412,296,Label,Choices,Value-Min,[this,&Value,Min](int I){Value=I+Min;Refresh();});
            };
            Gauge(684,TEXT("HEIGHT"),L.Height,90);
            if(Sheet.BostonDwarf())
                Cycle(D,1020,412,296,TEXT("DWARF BUILD"),{TEXT("Stout"),TEXT("Heavy"),TEXT("Burly"),TEXT("Massive")},
                    L.DwarfBuild,[this](int I){Sheet.P.Look.DwarfBuild=I;Refresh();});
            else Gauge(1020,TEXT("BUILD"),L.Build,92);
            D.Label(684,515,TEXT("ART STYLE"),11,Grey,1);
            D.Button(684,533,295,46,TEXT("Boston"),[this]{SetArtStyle(true);},L.Boston);
            if (Sheet.Kind().Portraits.IsEmpty())
                D.Button(1020,533,296,46,TEXT("Classic"),[this]{SetArtStyle(false);},!L.Boston);
            if(Sheet.BodyDesigns())
                D.Label(684,605,TEXT("Pick a design above. Use Body dyes to customize its finish."),13,Grey);
            else if (!Sheet.HasWardrobe())
                D.Label(684,605,TEXT("Customize your travel outfit in Armor dyes."),13,Grey);
            else D.Label(684,605,L.Boston?TEXT("Portrait shows class clothing. Gear, Walk and Run show your outfit in Boston."):TEXT("Classic uses class outfits and individual hair and beard options."),13,Grey);
        }
        else if (Section==1&&L.Boston)
        {
            const auto Faces=Sheet.Faces(),Styles=Sheet.Styles(),Beards=Sheet.Beards();
            const bool CanBeard=Beards.Num()>1;
            if((Feature==2&&!CanBeard)||(Feature==1&&Styles.Num()<2)) { Feature=0; FeaturePage=0; }
            const auto& Options=Feature==0?Faces:Feature==1?Styles:Beards;
            const int Active=Options.Find(Feature==0?L.Face:Feature==1?L.Hair:L.Beard);
            // Keep "none" accessible on every page and give the eight
            // additional dwarf beards a page of their own.
            const int First=Feature==2?1:0;
            const int Extras=Feature==2&&Sheet.P.Species==TEXT("dwarf")?8:0;
            const int SharedEnd=Options.Num()-Extras;
            const int SharedPages=(SharedEnd-First+9)/10;
            const int Pages=SharedPages+int(Extras>0);
            FeaturePage=FMath::Clamp(FeaturePage,0,Pages-1);
            auto Group=[&](int I,const TCHAR* Label)
            {
                D.Button(684+I*117,246,111,36,Label,[this,I]{Feature=I;FeaturePage=0;},Feature==I,false,12);
            };
            Group(0,TEXT("Face"));
            if(Styles.Num()>1) Group(1,TEXT("Hair"));
            if(CanBeard) Group(2,TEXT("Facial hair"));
            if(Feature==2)
                D.Button(1035,246,110,36,TEXT("Clean shaven"),[this]{Sheet.P.Look.Beard=TEXT("none");Refresh();},Active==0,false,12);
            if(Pages>1)
            {
                D.Button(1156,246,44,36,TEXT("<"),[this,Pages]{FeaturePage=(FeaturePage+Pages-1)%Pages;});
                D.Label(1202,265,Title(Num(FeaturePage+1)+TEXT(" / ")+Num(Pages)),13,Paper,1,66);
                D.Button(1272,246,44,36,TEXT(">"),[this,Pages]{FeaturePage=(FeaturePage+1)%Pages;});
            }
            for(int I=0;I<10;++I)
            {
                const bool ExtraPage=FeaturePage==SharedPages;
                const int Slot=ExtraPage?SharedEnd+I:First+FeaturePage*10+I;
                if(Slot>=(ExtraPage?Options.Num():SharedEnd)) break;
                // Show the six new profiles first without renumbering atlas or save IDs.
                const int Item=Feature==0&&Sheet.Kind().Portraits.IsEmpty()?(Slot+9)%FArt::FaceCount:Slot;
                const float X=684+(I%5)*128,Y=294+(I/5)*119;
                D.Button(X,Y,120,112,TEXT(""),[this,Value=Options[Item],Item,GroupIndex=Feature]
                {
                    auto& Look=Sheet.P.Look;
                    if(GroupIndex==0) {Look.Face=Value; Look.Style=Item%2;}
                    else if(GroupIndex==1) Look.Hair=Value;
                    else Look.Beard=Value;
                    Refresh();
                },Active==Item);
                const int Cell=(Feature==0?0:Feature==1?FArt::HairStart:FArt::BeardStart)+Item;
                FaceTile(D,Cell,X+14,Y-2,92);
                D.Label(X+2,Y+96,Title(Options[Item]),11,Active==Item?Gold:Paper,1,116,113);
            }
            if (!Sheet.Kind().Domestic.IsEmpty())
            {
                for(int I=0;I<2;++I)
                    D.Button(684+I*207,553,193,48,I?TEXT("Wild cats"):TEXT("House cats"),[this,I]{
                        Sheet.P.Look.House=!I; Sheet.P.Look.Coat=0; FeaturePage=0; Sheet.Fit(); Refresh();
                    },L.House==!I);
                D.Label(1100,577,TEXT("Coat dye in Colors"),14,Paper,1);
            }
            else if (!Sheet.Kind().OwnBody)
            {
                D.Label(684,547,TEXT("OUTFIT"),11,Grey,1);
                for(int I=-1;I<=2;++I)
                    D.Button(684+(I+1)*162,562,146,44,FSheet::OutfitName(I),
                        [this,I]{Sheet.P.Look.Garb=I;ClassPortrait=false;Refresh();},L.Garb==I,false,12);
            }
        }
        else if (Section==1)
        {
            PickField(D,684,280,632,TEXT("FACE"),Sheet.Faces(),L.Face,Redraw);
            PickField(D,684,389,632,TEXT("HAIR"),Sheet.Styles(),L.Hair,Redraw);
            PickField(D,684,498,632,TEXT("BEARD"),Sheet.Beards(),L.Beard,Redraw);
        }
        else if (Section==2)
        {
            if (Sheet.Kind().Portraits.IsEmpty())
            {
                Colors(D,316,TEXT("Skin"),Sheet.Kind().Skin,L.Skin,Redraw);
                if (!L.Boston||P.Species!=TEXT("dragonborn"))
                    Colors(D,396,TEXT("Hair"),Data.Hair,L.HairColor,Redraw);
                Colors(D,476,TEXT("Eyes"),Data.Eye,L.EyeColor,Redraw);
            }
            else if (!Sheet.Kind().Coats.IsEmpty())
                Cycle(D,684,316,410,TEXT("COAT COLOR"),Sheet.Kind().Coats,L.Coat,[this](int I){Sheet.P.Look.Coat=I;Refresh();});
            else D.Label(684,316,TEXT("Choose a face to change its colors and markings."),16,Paper,1);
            D.Button(684,539,312,48,Sheet.BodyDesigns()?TEXT("Choose body dyes"):TEXT("Choose armor dyes"),[this]{Section=3;});
        }
        else
        {
            const bool Machine=P.Species==TEXT("robot"),Shell=P.Species==TEXT("turtlefolk");
            const auto Codes=Sheet.Colors();
            auto Row=[&](float Y,const TCHAR* Label,FString& Slot)
            {
                D.Label(684,Y-25,Label,13,Paper,1);
                D.Button(684,Y-7,130,34,TEXT("Original"),[this,&Slot]{Slot.Reset();Refresh();},Slot.IsEmpty(),false,12);
                Colors(D,Y+10,TEXT(""),Codes,Slot,Redraw);
            };
            Row(284,Machine?TEXT("Chest"):Shell?TEXT("Belly plates"):TEXT("Upper"),L.UpperDye);
            Row(360,Machine?TEXT("Legs"):Shell?(Sheet.BodyRow()<2?TEXT("Sash"):TEXT("Shell crest")):P.Species==TEXT("crowfolk")?TEXT("Skirt"):TEXT("Pants / hem"),L.PantsDye);
            Row(436,Machine?TEXT("Arms"):Shell?TEXT("Shell"):TEXT("Cloak / trim"),L.CloakDye);
            Row(512,Machine?TEXT("Joints"):TEXT("Belt"),L.BeltDye);
            D.Button(684,573,160,42,TEXT("Reset all dyes"),[this]{
                auto& Look=Sheet.P.Look;
                Look.UpperDye.Reset();Look.PantsDye.Reset();Look.CloakDye.Reset();Look.BeltDye.Reset();
                Refresh();
            },false,false,12);
            D.Label(867,594,TEXT("Each color follows its piece when visible."),13,Grey,1);
        }
        D.Button(684,639,204,47,TEXT("Randomize look"),[this]{Sheet.RollAppearance();Refresh();});
        D.Button(1121,639,195,47,CloseUp?TEXT("Full length"):TEXT("Zoom in"),[this]{CloseUp=!CloseUp;},CloseUp);
    }
    if (Tab==2)
    {
        Sections({TEXT("Background"),TEXT("Equipment")});
        if (Section==0)
        {
            D.Label(684,289,TEXT("What did you do before this job?"),17,Gold,2);
            for (int I=0;I<Data.Origins.Num();++I)
            {
                const auto& Id=Data.Origins[I].Id;
                D.Button(684+I*161,324,149,47,Id,[this,I]{Sheet.SetOrigin(I);},P.Background==Id);
            }
            D.Label(684,427,TEXT("Feat"),14,Grey);
            D.Label(684,469,TEXT("Skills"),14,Grey);
            D.Label(684,511,TEXT("Tool"),14,Grey);
            D.Label(850,427,O.Feat,15,Paper,1);
            D.Label(850,469,FString::Join(O.Skills,TEXT(", ")),15,Paper,1);
            D.Label(850,511,O.Tool,15,Paper,1);
            if (!Sheet.Kind().Lineages.IsEmpty())
                PickField(D,684,599,300,TEXT("ANCESTRY"),Sheet.Kind().Lineages,P.Lineage,None);
            else D.Label(684,636,Title(P.Species),16,Paper,1);
            PickField(D,1016,599,300,TEXT("SIZE"),Sheet.SizeChoices(),P.Size,None);
        }
        else
        {
            auto Kit=[&](float Y,FString TitleText,const TArray<FString>& Items,int32& Value)
            {
                D.Label(684,Y,TitleText,15,Gold,2);
                for (int I=0;I<Items.Num();++I)
                    D.Button(1052+I*90,Y-21,84,42,Items[I].EndsWith(TEXT(" GP"))&&Items[I].Len()<9?Items[I]:FString::Printf(TEXT("Kit %c"),'A'+I),[this,&Value,I]{Value=I;if (&Value==&Sheet.P.ClassKit&&Sheet.P.Look.Boston&&Sheet.P.Look.Garb<0) Refresh();},Value==I,false,12);
                D.Wrap(684,Y+59,627,Items[Value],14,Paper);
            };
            Kit(302,Title(P.CharacterClass)+TEXT(" equipment"),J.Gear,P.ClassKit);
            Kit(518,P.Background+TEXT(" equipment"),O.Gear,P.OriginKit);
            if (L.Boston&&Sheet.HasWardrobe())
            {
                D.Label(684,673,FString(L.Garb<0?TEXT("Wearing   "):TEXT("Custom look   "))+FSheet::OutfitName(Sheet.Outfit()),14,Teal,1);
                if (L.Garb>=0) D.Button(1111,651,205,45,TEXT("Match gear"),[this]{Sheet.P.Look.Garb=-1;Refresh();});
            }
        }
    }
    if (Tab==3)
    {
        Sections({TEXT("Ability scores"),TEXT("Background bonus")});
        Scores(D);
    }
    if (Tab==4)
    {
        Sections({TEXT("Class skills"),TEXT("Talents"),TEXT("Languages")});
        Proficiencies(D);
    }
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
    if (Section==1)
    {
        D.Label(684,295,Sheet.Origin().Id+TEXT(" increases"),18,Gold,2);
        D.Wrap(684,344,620,TEXT("Choose a pair of bonuses, or raise all three eligible scores by one."),14,Grey);
        int K=0;
        for (int I:Sheet.Origin().Stats) for (int J:Sheet.Origin().Stats) if (J!=I)
        {
            D.Button(684+(K%2)*322,404+(K/2)*65,310,52,Short(I)+TEXT(" +2     ")+Short(J)+TEXT(" +1"),
                     [this,I,J]{Sheet.AssignBonus(I,J);},P.Bonus[I]==2&&P.Bonus[J]==1);++K;
        }
        D.Button(684,599,632,52,TEXT("+1 to all three"),[this]{Sheet.AssignBonus(-1,-1);},!P.Bonus.Contains(2));
        return;
    }
    const static TArray<FString> Types={TEXT("Standard"),TEXT("Points"),TEXT("Roll")};
    const TCHAR* Labels[]={TEXT("Standard array"),TEXT("Point buy"),TEXT("Roll 4d6")};
    for (int I=0;I<3;++I)
        D.Button(684+I*213,275,206,42,Labels[I],[this,I]{SwapIndex=-1;Sheet.SetMethod(Types[I]);},P.Method==Types[I]);
    bool Points=P.Method==TEXT("Points");
    FString Hint=Points?Num(Sheet.Points())+TEXT(" of 27 points left. Lower a score to free up points."):
        P.Method==TEXT("Roll")?TEXT("Lowest die dropped. Choose two scores to swap. Roll again to reroll."):
        TEXT("Choose two base scores to swap. Select Standard array to reset.");
    D.Label(684,348,Hint,13,Teal,0,0,630);
    D.Label(684,392,TEXT("ABILITY"),11,Grey,1);
    D.Label(917,392,TEXT("BASE"),11,Grey,1,81);
    D.Label(1049,392,TEXT("ORIGIN"),11,Grey,1,77);
    D.Label(1144,392,TEXT("TOTAL"),11,Grey,1,77);
    D.Label(1232,392,TEXT("MOD"),11,Grey,1,77);
    for (int I=0;I<6;++I)
    {
        float Y=435+I*48;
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
}
void SPartnerPanel::Proficiencies(FPage& D)
{
    auto& P=Sheet.P;
    if (Section==0)
    {
        D.Label(684,291,Title(P.CharacterClass)+TEXT(" training"),16,Gold,2);
        D.Label(1316,291,TEXT("Select a skill to replace the oldest pick"),11,Grey,0,-1);
        D.Label(684,338,TEXT("Background    ")+FString::Join(Sheet.Origin().Skills,TEXT("  ·  ")),12,Teal);
        auto List=Sheet.AllowedSkills();
        int Columns=List.Num()>12?4:3;
        for (int I=0;I<List.Num();++I)
        {
            auto Skill=List[I];
            float W=640.f/Columns;
            D.Button(684+I%Columns*W,387+I/Columns*57,W-9,48,Skill,[this,Skill]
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
        D.Label(684,666,TEXT("Selected   ")+FString::Join(P.Skills,TEXT(", ")),14,Teal,1,0,621);
        return;
    }
    if (Section==2)
    {
        D.Label(684,292,TEXT("Languages"),18,Gold,2);
        D.Label(684,339,TEXT("You speak Common. Pick two more languages."),14,Grey);
        for (int I=0;I<2;++I)
        {
            auto Options=Languages;
            Options.Remove(P.Languages[1-I]);
            PickField(D,684+I*330,392,302,I?TEXT("SECOND LANGUAGE"):TEXT("FIRST LANGUAGE"),Options,P.Languages[I],[]{});
        }
        PickField(D,684,548,632,TEXT("ALIGNMENT"),Alignments,P.Alignment,[]{});
        return;
    }
    auto Refit=[this]{Sheet.NormalizeSkills();};
    D.Label(684,290,TEXT("Talents and expertise"),19,Gold,2);
    if (!Sheet.HasChoices()&&P.Expertise.IsEmpty()&&P.Skilled.IsEmpty())
        D.Wrap(684,375,615,TEXT("Your current species, class and background need no additional skill choices."),15,Paper);
    if (Sheet.HasChoices())
    {
        auto Options=P.Species==TEXT("human")?Sheet.SkillPool():TArray<FString>{TEXT("Perception"),TEXT("Insight"),TEXT("Survival")};
        for (auto& Item:P.Skills) Options.Remove(Item);
        for (auto& Item:Sheet.Origin().Skills) Options.Remove(Item);
        PickField(D,684,359,270,TEXT("SPECIES SKILL"),Options,P.SpeciesSkill,Refit);
        if (P.Species==TEXT("human")) PickField(D,978,359,338,TEXT("ORIGIN FEAT"),Sheet.Feats(),P.HumanFeat,Refit);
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
        PickField(D,684+C*W,Expert&&N==5?586:475,W-9,Expert?TEXT("EXPERTISE"):TEXT("SKILLED"),Choices,V,Refit);
    }
}
}
