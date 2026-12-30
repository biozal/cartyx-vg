#pragma once
#include "CoreMinimal.h"
#include "PartnerSheet.generated.h"

USTRUCT()
struct FPartnerSpecies
{
    GENERATED_BODY()
    UPROPERTY() FString Id;
    UPROPERTY() TArray<FString> Skin;
    UPROPERTY() TArray<FString> Traits;
    UPROPERTY() TArray<FString> Lineages;
    UPROPERTY() TArray<FString> Portraits;
    UPROPERTY() TArray<FString> Domestic;
    UPROPERTY() TArray<FString> Coats;
    UPROPERTY() TArray<int32> DefaultCoats;
    UPROPERTY() bool OwnBody=false;
    UPROPERTY() TArray<float> Shape;
    UPROPERTY() float Scale=1;
};
USTRUCT()
struct FPartnerJob
{
    GENERATED_BODY()
    UPROPERTY() FString Id;
    UPROPERTY() FString Role;
    UPROPERTY() FString Dye;
    UPROPERTY() int32 Die=0;
    UPROPERTY() TArray<int32> Scores;
    UPROPERTY() FString Saves;
    UPROPERTY() int32 Picks=0;
    UPROPERTY() TArray<FString> Skills;
    UPROPERTY() TArray<FString> Gear;
};
USTRUCT()
struct FPartnerOrigin
{
    GENERATED_BODY()
    UPROPERTY() FString Id;
    UPROPERTY() TArray<int32> Stats;
    UPROPERTY() FString Feat;
    UPROPERTY() TArray<FString> Skills;
    UPROPERTY() FString Tool;
    UPROPERTY() TArray<FString> Gear;
};
USTRUCT()
struct FPartnerCatalog
{
    GENERATED_BODY()
    UPROPERTY() TArray<FPartnerSpecies> Species;
    UPROPERTY() TMap<FString,float> CastScale;
    UPROPERTY() TArray<FPartnerJob> Jobs;
    UPROPERTY() TArray<FPartnerOrigin> Origins;
    UPROPERTY() TArray<FString> Hair;
    UPROPERTY() TArray<FString> Eye;
    UPROPERTY() TArray<FString> Cloth;
};
USTRUCT()
struct FPartnerHeads
{
    GENERATED_BODY()
    UPROPERTY() TArray<FString> Hair;
    UPROPERTY() TArray<FString> Beards;
    UPROPERTY() TArray<FString> Parts;
    UPROPERTY() TArray<int32> Pieces;
};
USTRUCT()
struct FPartnerLook
{
    GENERATED_BODY()
    UPROPERTY() bool Boston=true;
    UPROPERTY() bool House=false;
    UPROPERTY() int32 Coat=0;
    UPROPERTY() int32 Style=0;
    UPROPERTY() int32 Garb=-1; // -1 follows equipped armor
    UPROPERTY() FString Sex=TEXT("female");
    UPROPERTY() FString Frame=TEXT("small");
    UPROPERTY() FString Face=TEXT("freckled");
    UPROPERTY() FString Hair=TEXT("ponytail");
    UPROPERTY() FString Beard=TEXT("none");
    UPROPERTY() FString Skin=TEXT("e3a577");
    UPROPERTY() FString HairColor=TEXT("a8683a");
    UPROPERTY() FString EyeColor=TEXT("3fae68");
    UPROPERTY() FString Cloth;
    // Empty slots preserve the artist's finish and the legacy class accent.
    UPROPERTY() FString UpperDye;
    UPROPERTY() FString PantsDye;
    UPROPERTY() FString CloakDye;
    UPROPERTY() FString BeltDye;
    // -1 keeps the old body paired with the selected portrait set.
    UPROPERTY() int32 Chassis=-1;
    UPROPERTY() int32 Shell=-1;
    UPROPERTY() int32 Height=100;
    UPROPERTY() int32 Build=100;
    // A dwarf always starts on its own Heavy cut. Switching species
    // preserves the independent build chosen for each body family.
    UPROPERTY() int32 DwarfBuild=1;
};

USTRUCT()
struct FPartnerRecord
{
    GENERATED_BODY()
    UPROPERTY() int32 Version=1;
    UPROPERTY() FString Name;
    UPROPERTY() FString Species=TEXT("human");
    UPROPERTY() FString CharacterClass=TEXT("ranger");
    UPROPERTY() FString Background=TEXT("Soldier");
    UPROPERTY() FPartnerLook Look;
    UPROPERTY() FString Lineage;
    UPROPERTY() FString Size=TEXT("Medium");
    UPROPERTY() FString Method=TEXT("Standard");
    UPROPERTY() TArray<int32> Base;
    UPROPERTY() TArray<int32> Bonus;
    UPROPERTY() TArray<FString> Skills;
    UPROPERTY() TArray<FString> Languages;
    UPROPERTY() FString Alignment=TEXT("Neutral Good");
    UPROPERTY() FString SpeciesSkill;
    UPROPERTY() FString HumanFeat;
    UPROPERTY() TArray<FString> Skilled;
    UPROPERTY() TArray<FString> Expertise;
    UPROPERTY() int32 ClassKit=0;
    UPROPERTY() int32 OriginKit=0;
    UPROPERTY() int32 ChapterStep=0;
    UPROPERTY() TArray<int32> ClueDice;
    UPROPERTY() bool ByBoat=false;
    UPROPERTY() bool UsedOwnName=false;
    UPROPERTY() float North=-35;
    UPROPERTY() float East=-138;
    // Real-game save slot metadata (backward-compatible with Version 1 saves).
    UPROPERTY() FString SaveId;
    UPROPERTY() FString Episode=TEXT("Episode 1 - Gaa-wanishingig Abinoojiinyag");
    UPROPERTY() FString MapId=TEXT("BostonChapter");
    UPROPERTY() FString LocationName=TEXT("Long Wharf");
    UPROPERTY() FString SavedAtUtc;
    UPROPERTY() int32 PlaySeconds=0;
};

namespace Crew
{
    FString Resource(const FString& Path);
    FString Title(FString Id);
    FString Signed(int32 Value);
    FString SavePath();
    bool CastStudy();
    FString StudyFile(const FString& File);
    extern const TArray<FString> Abilities, Languages, Alignments;
    struct FSheet
    {
        FPartnerCatalog Data;
        FPartnerHeads Male,Female,Harbor;
        FPartnerRecord P;
        bool Init();
        void New();
        bool Load();
        bool Save() const;
        bool Valid() const;
        void SetClass(int32 Index);
        void SetSpecies(int32 Index);
        void SetOrigin(int32 Index);
        void SetMethod(FString Method);
        void SetSex(FString Id);
        void Fit();
        void RollAppearance();
        bool BostonDwarf() const { return P.Look.Boston&&P.Species==TEXT("dwarf"); }
        bool HasWardrobe() const { return !Kind().OwnBody||P.Species==TEXT("catfolk"); }
        bool BodyDesigns() const { return P.Species==TEXT("robot")||P.Species==TEXT("turtlefolk"); }
        int32& Design() { return P.Species==TEXT("robot")?P.Look.Chassis:P.Look.Shell; }
        int32 BodyRow() const
        {
            const int32 Id=P.Species==TEXT("robot")?P.Look.Chassis:P.Species==TEXT("turtlefolk")?P.Look.Shell:-1;
            return Id<0?int32(P.Look.Sex==TEXT("female")):Id;
        }
        int BuildIndex() const
        {
            const int B=P.Look.Build;
            return BostonDwarf()?P.Look.DwarfBuild:B<97?0:B<103?1:B<107?2:3;
        }
        // In 544px design space the sole remains fixed at 456.
        static constexpr int DwarfDrop=76;
        int CollarDrop() const { return BostonDwarf()?DwarfDrop:0; }
        float StrideScale() const { return BostonDwarf()?.88f:1.f; }
        void Train();
        void NormalizeSkills();
        void SuggestBonus();
        void Suggest();
        void AssignBonus(int32 Two,int32 One);
        int32 Score(int32 I) const { return P.Base[I]+P.Bonus[I]; }
        int32 Mod(int32 I) const { return FMath::FloorToInt((Score(I)-10)/2.f); }
        int32 HP() const { return Job().Die+Mod(2)+(P.Species==TEXT("dwarf")); }
        int32 Speed() const;
        int32 AC() const;
        int32 Outfit() const;
        static const TCHAR* OutfitName(int32 Index);
        int32 Points() const;
        int32 Initiative() const;
        const FPartnerSpecies& Kind() const;
        const FPartnerJob& Job() const;
        const FPartnerOrigin& Origin() const;
        const FPartnerHeads& Heads() const { return P.Look.Sex==TEXT("male")?Male:Female; }
        TArray<FString> Faces() const;
        TArray<FString> Styles() const;
        TArray<FString> Beards() const;
        TArray<FString> Colors() const;
        TArray<FString> Feats() const;
        TArray<FString> AllowedSkills() const;
        TArray<FString> AllSkills() const;
        TArray<FString> SkillPool() const;
        TArray<FString> SizeChoices() const;
        bool HasChoices() const { return P.Species==TEXT("human")||P.Species==TEXT("elf"); }
    };
    bool ReadJson(const FString& Path, const UStruct* Type, void* Dest);
    template <class T> bool Read(const FString& Path, T& Target) { return ReadJson(Path,T::StaticStruct(),&Target); }
}
