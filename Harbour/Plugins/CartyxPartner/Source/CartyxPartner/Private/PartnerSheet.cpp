#include "PartnerSheet.h"
#include "Interfaces/IPluginManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace Crew
{
const TArray<FString> Abilities={TEXT("Strength"),TEXT("Dexterity"),TEXT("Constitution"),TEXT("Intelligence"),TEXT("Wisdom"),TEXT("Charisma")};
const TArray<FString> Languages={TEXT("Common Sign Language"),TEXT("Draconic"),TEXT("Dwarvish"),TEXT("Elvish"),TEXT("Giant"),TEXT("Gnomish"),TEXT("Goblin"),TEXT("Halfling"),TEXT("Orc")};
const TArray<FString> Alignments={TEXT("Lawful Good"),TEXT("Neutral Good"),TEXT("Chaotic Good"),TEXT("Lawful Neutral"),TEXT("Neutral"),TEXT("Chaotic Neutral"),TEXT("Lawful Evil"),TEXT("Neutral Evil"),TEXT("Chaotic Evil")};

FString Resource(const FString& Path)
{
    return IPluginManager::Get().FindPlugin(TEXT("CartyxPartner"))->GetBaseDir()/TEXT("Resources")/Path;
}
bool CastStudy()
{
    return FParse::Param(FCommandLine::Get(),TEXT("CastStudy"));
}
FString StudyFile(const FString& File)
{
    return FPaths::ProjectSavedDir()/TEXT("Agent/CastStudy")/File;
}
FString SavePath()
{
    if (CastStudy()) return StudyFile(FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))?TEXT("Test.json"):TEXT("Preview.json"));
    return FPaths::ProjectSavedDir()/TEXT("SaveGames")/(FParse::Param(FCommandLine::Get(),TEXT("PartnerTest"))?TEXT("PartnerTest.json"):TEXT("Partner.json"));
}
FString Title(FString Id)
{
    if (!Id.IsEmpty()) Id[0]=FChar::ToUpper(Id[0]);
    return Id;
}
FString Signed(int32 Value){return FString::Printf(TEXT("%+d"),Value);}
bool ReadJson(const FString& Path,const UStruct* Type, void* Dest)
{
    FString Text;
    TSharedPtr<FJsonObject> Object;
    return FFileHelper::LoadFileToString(Text,*Path) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Object) &&
        FJsonObjectConverter::JsonObjectToUStruct(Object.ToSharedRef(),Type,Dest);
}
template<class T> static const T* Find(const TArray<T>& List, const FString& Id)
{
    return List.FindByPredicate([&](const T& E){return E.Id==Id;});
}
const FPartnerSpecies& FSheet::Kind() const { return *Find(Data.Species,P.Species); }
const FPartnerJob& FSheet::Job() const { return *Find(Data.Jobs,P.CharacterClass); }
const FPartnerOrigin& FSheet::Origin() const { return *Find(Data.Origins,P.Background); }
static FString Pick(const TArray<FString>& List){ return List[FMath::RandHelper(List.Num())]; }

bool FSheet::Init()
{
    if (!Read(Resource(TEXT("Catalog.json")),Data) || Data.Species.Num()!=9 || Data.Jobs.Num()!=12 || Data.Origins.Num()!=4 ||
        !Read(Resource(TEXT("Quay/Boston/styles.json")),Harbor)||Harbor.Beards.Num()!=48||Harbor.Parts.Num()!=6 ||
        !Read(Resource(TEXT("People/male/heads.json")),Male) || !Read(Resource(TEXT("People/female/heads.json")),Female)) return false;
    if (CastStudy())
    {
        FPartnerCatalog Preview;
        const TArray<FString> Ids={TEXT("catfolk"),TEXT("goblin"),TEXT("crowfolk"),TEXT("turtlefolk"),TEXT("lionfolk"),TEXT("robot")};
        if (!Read(StudyFile(TEXT("Species.json")),Preview)||Preview.Species.Num()!=Ids.Num()) return false;
        for (int I=0;I<Ids.Num();++I)
        {
            const auto& K=Preview.Species[I];
            if (K.Id!=Ids[I]||K.Portraits.Num()!=15||K.Skin.Num()<3||K.Shape.Num()!=2) return false;
            if (I==0)
            {
                if (K.Domestic.Num()!=15||K.DefaultCoats.Num()!=30||K.Coats.IsEmpty()) return false;
                for (int Shade:K.DefaultCoats) if (!K.Coats.IsValidIndex(Shade)) return false;
            }
        }
        Data.CastScale=MoveTemp(Preview.CastScale);
        Data.Species.Append(Preview.Species);
    }
    New();
    return true;
}
void FSheet::New()
{
    P=FPartnerRecord();
    P.Languages={TEXT("Elvish"),TEXT("Dwarvish")};
    P.Look.Cloth=Job().Dye;
    Fit();
    SetMethod(TEXT("Standard"));
    Train();
}
TArray<FString> FSheet::Faces() const
{
    if (P.Look.House&&!Kind().Domestic.IsEmpty()) return Kind().Domestic;
    if (!Kind().Portraits.IsEmpty()) return Kind().Portraits;
    TArray<FString> Result;
    const FString Prefix=TEXT("faces/")+P.Species+TEXT("_");
    for (auto Part:Heads().Parts)
        if (Part.RemoveFromStart(Prefix)) Result.Add(Part);
    if (P.Look.Boston) Result.Append(Harbor.Parts);
    return Result;
}
TArray<FString> FSheet::Styles() const
{
    TArray<FString> Result;
    if (Kind().Portraits.IsEmpty()&&P.Species!=TEXT("dragonborn")) Result=Heads().Hair;
    Result.Add(TEXT("bald"));
    return Result;
}
TArray<FString> FSheet::Beards() const
{
    TArray<FString> Result={TEXT("none")};
    if (Kind().Portraits.IsEmpty()&&P.Species!=TEXT("dragonborn")&&P.Look.Sex==TEXT("male"))
    {
        if (P.Look.Boston)
        {
            // Preserve the source atlas positions. Only the selectable
            // list is compacted, including for random appearances.
            Result.Append(Harbor.Beards.GetData(),P.Species==TEXT("dwarf")?48:40);
            Result.RemoveSingle(TEXT("Toothbrush"));
        }
        else Result.Append(Heads().Beards);
    }
    return Result;
}
TArray<FString> FSheet::Colors() const
{
    auto Colors=Data.Cloth;
    for (const auto& J:Data.Jobs) Colors.AddUnique(J.Dye);
    return Colors;
}
TArray<FString> FSheet::SizeChoices() const
{
    if (P.Species==TEXT("human")||P.Species==TEXT("tiefling")) return {TEXT("Medium"),TEXT("Small")};
    return {(P.Species==TEXT("gnome")||P.Species==TEXT("halfling")||P.Species==TEXT("goblin"))?TEXT("Small"):TEXT("Medium")};
}
void FSheet::Fit()
{
    auto& L=P.Look;
    if (!Kind().Portraits.IsEmpty()) L.Boston=true;
    if (Kind().Domestic.IsEmpty()) L.House=false;
    if (!Kind().Coats.IsValidIndex(L.Coat)) L.Coat=0;
    if (!Faces().Contains(L.Face)) L.Face=Faces()[0];
    if (!Styles().Contains(L.Hair)) L.Hair=Styles()[0];
    if (!Beards().Contains(L.Beard)) L.Beard=TEXT("none");
    if (!Kind().Skin.Contains(L.Skin)) L.Skin=Kind().Skin[2];
    if (!SizeChoices().Contains(P.Size)) P.Size=SizeChoices()[0];
}
void FSheet::SetSex(FString Id)
{
    P.Look.Sex=Id;
    Fit();
}
void FSheet::SetSpecies(int32 Index)
{
    if (Data.Species[Index].Id==P.Species) return;
    const bool WasBald=P.Species==TEXT("dragonborn")||!Kind().Portraits.IsEmpty();
    // An overlapping swatch (e.g. human and tiefling) is not a reason
    // to keep the old complexion when moving to a different palette.
    if(Kind().Skin!=Data.Species[Index].Skin) P.Look.Skin=Data.Species[Index].Skin[2];
    P.Species=Data.Species[Index].Id;
    P.Look.House=!Kind().Domestic.IsEmpty();
    P.Look.Coat=0;
    P.Lineage=Kind().Lineages.IsEmpty()?FString():Kind().Lineages[0];
    P.Size=SizeChoices()[0];
    if (WasBald) P.Look.Hair=TEXT("braids");
    Fit();
    if (P.Species==TEXT("dwarf") && Beards().Num()>1) P.Look.Beard=TEXT("braided");
    NormalizeSkills();
    if (P.Species==TEXT("elf") && P.Skills.Contains(P.SpeciesSkill)) Train();
}
void FSheet::SetClass(int32 Index)
{
    const auto& J=Data.Jobs[Index];
    if (J.Id==P.CharacterClass) return;
    if (P.Look.Cloth==Job().Dye) P.Look.Cloth=J.Dye;
    bool Auto=P.Method==TEXT("Standard") && P.Base==Job().Scores;
    P.CharacterClass=J.Id;
    P.ClassKit=0;
    if (Auto) SetMethod(TEXT("Standard"));
    Train();
}
void FSheet::SetOrigin(int32 Index)
{
    if (Data.Origins[Index].Id==P.Background) return;
    P.Background=Data.Origins[Index].Id;
    P.OriginKit=0;
    SuggestBonus();
    Train();
}
void FSheet::RollAppearance()
{
    auto& L=P.Look;
    L.Style=FMath::RandRange(0,1); L.Garb=FMath::RandRange(0,2);
    L.Sex=FMath::RandBool()?TEXT("female"):TEXT("male");
    L.Frame=FMath::RandBool()?TEXT("small"):TEXT("large");
    L.Face=Pick(Faces()); L.Hair=Pick(Styles()); L.Beard=Pick(Beards());
    L.Skin=Pick(Kind().Skin); L.HairColor=Pick(Data.Hair); L.EyeColor=Pick(Data.Eye); L.Cloth=Pick(Colors());
    L.Height=FMath::RandRange(90,110);
    if(BodyDesigns()) Design()=FMath::RandRange(0,3);
    const auto Swatches=Colors();
    for(auto* Slot:{&L.UpperDye,&L.PantsDye,&L.CloakDye,&L.BeltDye})
        *Slot=FMath::RandBool()?Pick(Swatches):FString();
    if(BostonDwarf()) L.DwarfBuild=FMath::RandRange(0,3);
    else L.Build=FMath::RandRange(92,110);
}
void FSheet::Suggest()
{
    static const TArray<FString> Starts={TEXT("Mae"),TEXT("El"),TEXT("Tav"),TEXT("Mar"),TEXT("Kel"),TEXT("Ash"),TEXT("Row"),TEXT("Cor"),TEXT("Tor"),TEXT("Is"),TEXT("Lor")};
    static const TArray<FString> Ends={TEXT("wyn"),TEXT("ren"),TEXT("in"),TEXT("a"),TEXT("an"),TEXT("ra"),TEXT("en"),TEXT("iel"),TEXT("is"),TEXT("den")};
    do { FString N=Pick(Starts)+Pick(Ends); if (P.Name!=N) { P.Name=N; return; } } while (true);
}
void FSheet::AssignBonus(int32 Two,int32 One)
{
    P.Bonus.Init(0,6);
    if (Two<0) { for (int32 I:Origin().Stats) P.Bonus[I]=1; }
    else { P.Bonus[Two]=2; P.Bonus[One]=1; }
}
void FSheet::SuggestBonus()
{
    auto S=Origin().Stats;
    S.Sort([this](int32 X,int32 Y){return Job().Scores[X]>Job().Scores[Y];});
    AssignBonus(S[0],S[1]);
}
void FSheet::SetMethod(FString Method)
{
    P.Method=Method;
    P.Base=Job().Scores;
    if (Method==TEXT("Roll"))
    {
        TArray<int32> Values;
        for (int32 I=0;I<6;++I)
        {
            int32 Sum=0,Lowest=6;
            for (int32 D=0;D<4;++D) { int32 V=FMath::RandRange(1,6); Sum+=V; Lowest=FMath::Min(Lowest,V); }
            Values.Add(Sum-Lowest);
        }
        Values.Sort();
        auto Order=Job().Scores; Order.Sort();
        for (int32 I=0;I<6;++I) P.Base[I]=Values[Order.Find(Job().Scores[I])];
    }
    SuggestBonus();
}
int32 FSheet::Points() const
{
    static const int32 Costs[]={0,1,2,3,4,5,7,9};
    int32 Left=27;
    for (auto ScoreValue:P.Base) { if (ScoreValue<8 || ScoreValue>15) return -1; Left-=Costs[ScoreValue-8]; }
    return Left;
}
int32 FSheet::Speed() const
{
    return (P.Species==TEXT("goliath")||P.Lineage==TEXT("Wood Elf"))?35:30;
}
int32 FSheet::Outfit() const
{
    if (P.Look.Garb>=0) return P.Look.Garb;
    const auto& Gear=Job().Gear[P.ClassKit];
    if (Gear.Contains(TEXT("Chain Mail"))||Gear.Contains(TEXT("Chain Shirt"))) return 1;
    return Gear.Contains(TEXT("Leather Armor"))?2:0;
}
const TCHAR* FSheet::OutfitName(int32 Index)
{
    static constexpr const TCHAR* Names[]={TEXT("Match gear"),TEXT("Travel coat"),TEXT("Steel armor"),TEXT("Leather")};
    return Names[Index+1];
}
int32 FSheet::AC() const
{
    int32 Defense=10+Mod(1);
    if (P.CharacterClass==TEXT("monk")) Defense+=FMath::Max(0,Mod(4));
    if (P.CharacterClass==TEXT("barbarian")) Defense+=FMath::Max(0,Mod(2));
    const auto& Gear=Job().Gear[P.ClassKit];
    if (Gear.Contains(TEXT("Chain Mail"))) Defense=16;
    else if (Gear.Contains(TEXT("Chain Shirt"))) Defense=13+FMath::Min(2,Mod(1));
    else if (Gear.Contains(TEXT("Leather Armor"))) Defense=(Gear.Contains(TEXT("Studded"))?12:11)+Mod(1);
    if (Gear.Contains(TEXT("Shield"))) Defense+=2;
    return Defense;
}
int32 FSheet::Initiative() const
{
    return Mod(1)+((Origin().Feat==TEXT("Alert")||P.HumanFeat==TEXT("Alert"))?2:0);
}

TArray<FString> FSheet::Feats() const
{
    if (P.Species!=TEXT("human")) return {};
    TArray<FString> Choices={TEXT("Skilled"),TEXT("Alert"),TEXT("Savage Attacker"),TEXT("Magic Initiate (Cleric)"),TEXT("Magic Initiate (Druid)"),TEXT("Magic Initiate (Wizard)")};
    Choices.Remove(Origin().Feat);
    return Choices;
}
TArray<FString> FSheet::AllowedSkills() const
{
    auto Options=Job().Skills;
    for (const auto& Skill:Origin().Skills) Options.Remove(Skill);
    return Options;
}
TArray<FString> FSheet::AllSkills() const
{
    auto Combined=Origin().Skills;
    Combined.Append(P.Skills);
    if (!P.SpeciesSkill.IsEmpty()) Combined.Add(P.SpeciesSkill);
    Combined.Append(P.Skilled);
    return Combined;
}
TArray<FString> FSheet::SkillPool() const
{
    return Find(Data.Jobs,TEXT("bard"))->Skills;
}
void FSheet::Train()
{
    P.Skills=AllowedSkills();
    P.Skills.SetNum(Job().Picks);
    NormalizeSkills();
}
void FSheet::NormalizeSkills()
{
    auto Available=SkillPool();
    for (const auto& S:Origin().Skills) Available.Remove(S);
    for (const auto& S:P.Skills) Available.Remove(S);
    if (P.Species==TEXT("elf"))
    {
        TArray<FString> Options={TEXT("Perception"),TEXT("Insight"),TEXT("Survival")};
        if (!Options.Contains(P.SpeciesSkill)) P.SpeciesSkill=Options[0];
        if (!Available.Contains(P.SpeciesSkill))
        {
            for (const auto& Option:Options) if (Available.Contains(Option)) { P.SpeciesSkill=Option; break; }
        }
    }
    else if (P.Species==TEXT("human"))
    {
        if (!Available.Contains(P.SpeciesSkill)) P.SpeciesSkill=Available[0];
    }
    else P.SpeciesSkill.Empty();
    if (!Feats().Contains(P.HumanFeat)) P.HumanFeat=Feats().IsEmpty()?FString():Feats()[0];
    Available.Remove(P.SpeciesSkill);
    P.Skilled.SetNum(P.HumanFeat==TEXT("Skilled")?3:0);
    for (auto& S:P.Skilled)
    {
        if (!Available.Contains(S)) S=Available[0];
        Available.Remove(S);
    }
    auto Known=AllSkills();
    P.Expertise.SetNum(P.CharacterClass==TEXT("rogue")?2:0);
    for (auto& S:P.Expertise)
    {
        if (!Known.Contains(S)) S=Known[0];
        Known.Remove(S);
    }
}
bool FSheet::Valid() const
{
    const auto& L=P.Look;
    if (P.ClueDice.Num()>3) return false;
    for (int Roll:P.ClueDice) if (Roll<0||Roll>20) return false;
    if (P.Version!=1 || P.ChapterStep<0 || P.ChapterStep>6 || !FMath::IsFinite(P.North) || !FMath::IsFinite(P.East) || P.Name.TrimStartAndEnd().IsEmpty() || P.Name.Len()>24 ||
        !Find(Data.Species,P.Species)||!Find(Data.Jobs,P.CharacterClass)||!Find(Data.Origins,P.Background)) return false;
    if (!(L.Sex==TEXT("male")||L.Sex==TEXT("female")) || !(L.Frame==TEXT("large")||L.Frame==TEXT("small")) ||
        (L.House&&Kind().Domestic.IsEmpty())||(L.Coat!=0&&!Kind().Coats.IsValidIndex(L.Coat))||
        (!Kind().Portraits.IsEmpty()&&!L.Boston)||!Faces().Contains(L.Face)||!Styles().Contains(L.Hair)||!Beards().Contains(L.Beard)||!Kind().Skin.Contains(L.Skin)||
        !Data.Hair.Contains(L.HairColor)||!Data.Eye.Contains(L.EyeColor)||!Colors().Contains(L.Cloth)||
        L.Style<0||L.Style>1||L.Garb< -1||L.Garb>2||L.Height<90||L.Height>110||L.Build<92||L.Build>110||
        L.DwarfBuild<0||L.DwarfBuild>3||!SizeChoices().Contains(P.Size)||
        !(Kind().Lineages.IsEmpty()?P.Lineage.IsEmpty():Kind().Lineages.Contains(P.Lineage))) return false;
    if(L.Chassis < -1||L.Chassis>3||L.Shell < -1||L.Shell>3) return false;
    const auto Swatches=Colors();
    for(const auto* Slot:{&L.UpperDye,&L.PantsDye,&L.CloakDye,&L.BeltDye})
        if(!Slot->IsEmpty()&&!Swatches.Contains(*Slot)) return false;
    if (!Job().Gear.IsValidIndex(P.ClassKit)||!Origin().Gear.IsValidIndex(P.OriginKit)) return false;
    if (P.Base.Num()!=6||P.Bonus.Num()!=6) return false;
    if (P.Method==TEXT("Standard"))
    {
        auto Numbers=P.Base; Numbers.Sort();
        if (Numbers!=TArray<int32>{8,10,12,13,14,15}) return false;
    }
    else if (P.Method==TEXT("Points")) { if (Points()<0) return false; }
    else if (P.Method!=TEXT("Roll")) return false;
    int32 Count=0;
    for(int I=0;I<6;I++)
    {
        if (P.Base[I]<3||P.Base[I]>18||P.Bonus[I]<0||P.Bonus[I]>2||
            (P.Bonus[I]&&!Origin().Stats.Contains(I))) return false;
        Count+=P.Bonus[I];
    }
    if (Count!=3||!Alignments.Contains(P.Alignment)||P.Languages.Num()!=2||P.Languages[0]==P.Languages[1]||
        !Languages.Contains(P.Languages[0])||!Languages.Contains(P.Languages[1])) return false;
    auto ValidSkills=AllowedSkills();
    if (P.Skills.Num()!=Job().Picks) return false;
    for (auto& Skill:P.Skills) if (!ValidSkills.Remove(Skill)) return false;
    if (HasChoices() && !(P.Species==TEXT("elf")?TArray<FString>{TEXT("Insight"),TEXT("Perception"),TEXT("Survival")}:SkillPool()).Contains(P.SpeciesSkill)) return false;
    if ((!HasChoices()&&!P.SpeciesSkill.IsEmpty()) || (P.Species==TEXT("human")?!Feats().Contains(P.HumanFeat):!P.HumanFeat.IsEmpty())) return false;
    if (P.Skilled.Num()!=(P.HumanFeat==TEXT("Skilled")?3:0) || P.Expertise.Num()!=(P.CharacterClass==TEXT("rogue")?2:0)) return false;
    auto Skills=SkillPool();
    for(auto& S:AllSkills()) if(!Skills.Remove(S)) return false;
    Skills=AllSkills();
    for(auto& S:P.Expertise) if(!Skills.Remove(S)) return false;
    return true;
}
bool FSheet::Load()
{
    const auto Previous=P;
    FPartnerRecord Saved;
    if (!Read(SavePath(),Saved)) return false;
    if (Saved.Look.Beard==TEXT("Toothbrush")) Saved.Look.Beard=TEXT("none");
    // Two dwarf drawings were replaced in their existing slots.
    if (Saved.Look.Boston&&Saved.Species==TEXT("dwarf"))
    {
        if (Saved.Look.Beard==TEXT("Clasped waterfall")) Saved.Look.Beard=Harbor.Beards[45];
        if (Saved.Look.Beard==TEXT("Kings chain")) Saved.Look.Beard=Harbor.Beards[47];
    }
    P=Saved;
    if (Valid()) return true;
    P=Previous;
    return false;
}
bool FSheet::Save() const
{
    FString Out;
    if (!Valid()||!FJsonObjectConverter::UStructToJsonObjectString(P,Out)) return false;
    const auto Path=SavePath(),Temp=Path+TEXT(".tmp");
    auto& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(Path),true);
    if (!FFileHelper::SaveStringToFile(Out,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
    return Files.Move(*Path,*Temp,true);
}
}
