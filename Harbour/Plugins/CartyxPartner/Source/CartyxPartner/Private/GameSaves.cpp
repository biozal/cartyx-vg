#include "GameSaves.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Crew
{
static bool IsIsolatedTest()
{
    return FParse::Param(FCommandLine::Get(), TEXT("PartnerTest")) ||
           FParse::Param(FCommandLine::Get(), TEXT("TitleTest"));
}

FString FSaveStore::SlotsDir()
{
    return FPaths::ProjectSavedDir() / TEXT("SaveGames") /
           (IsIsolatedTest() ? TEXT("TestSlots") : TEXT("Slots"));
}

FString FSaveStore::LegacyPath()
{
    return SavePath();
}

FString FSaveStore::SlotPath(const FString& SaveId)
{
    return SlotsDir() / (SaveId + TEXT(".json"));
}

FString FSaveStore::MakeSaveId(const FString& Name)
{
    FString Slug;
    for (TCHAR C : Name)
    {
        if (FChar::IsAlnum(C)) Slug.AppendChar(FChar::ToLower(C));
        else if ((C == ' ' || C == '-' || C == '_') && !Slug.EndsWith(TEXT("-"))) Slug.AppendChar('-');
    }
    Slug.TrimCharInline('-', nullptr);
    if (Slug.IsEmpty()) Slug = TEXT("traveler");
    if (Slug.Len() > 20) Slug.LeftInline(20);
    const FDateTime Now = FDateTime::UtcNow();
    return FString::Printf(TEXT("%s-%04d%02d%02d-%02d%02d%02d"),
        *Slug, Now.GetYear(), Now.GetMonth(), Now.GetDay(), Now.GetHour(), Now.GetMinute(), Now.GetSecond());
}

FString FSaveStore::FormatPlayTime(int32 Seconds)
{
    Seconds = FMath::Max(0, Seconds);
    const int32 Hours = Seconds / 3600;
    const int32 Mins = (Seconds % 3600) / 60;
    if (Hours > 0) return FString::Printf(TEXT("%dh %02dm"), Hours, Mins);
    if (Mins > 0) return FString::Printf(TEXT("%dm"), Mins);
    return TEXT("< 1m");
}

FString FSaveStore::FormatSavedTime(const FString& UtcIso, const FDateTime& Fallback)
{
    FDateTime Dt;
    if (UtcIso.IsEmpty() || !FDateTime::ParseIso8601(*UtcIso, Dt)) Dt = Fallback;
    if (Dt == FDateTime::MinValue()) return TEXT("Saved");
    // Display in local wall time cleanly.
    const FTimespan Offset = FDateTime::Now() - FDateTime::UtcNow();
    const FDateTime Local = Dt + Offset;
    static const TCHAR* Months[] = {
        TEXT("Jan"), TEXT("Feb"), TEXT("Mar"), TEXT("Apr"), TEXT("May"), TEXT("Jun"),
        TEXT("Jul"), TEXT("Aug"), TEXT("Sep"), TEXT("Oct"), TEXT("Nov"), TEXT("Dec")
    };
    const int32 M = FMath::Clamp(Local.GetMonth() - 1, 0, 11);
    return FString::Printf(TEXT("%s %d, %04d  %02d:%02d"),
        Months[M], Local.GetDay(), Local.GetYear(), Local.GetHour(), Local.GetMinute());
}

FString FSaveStore::ChapterSummary(int32 Step)
{
    if (Step <= 0) return TEXT("Long Wharf Arrival");
    if (Step == 1) return TEXT("The Black Cloak");
    if (Step == 2) return TEXT("Warrant at Customs");
    if (Step == 3) return TEXT("Past the Watch");
    if (Step == 4) return TEXT("Crown & Anchor");
    if (Step == 5) return TEXT("King Street Press");
    return TEXT("Boston Chapter Complete");
}

static FString NormalizeEpisode(const FString& Raw)
{
    if (Raw.IsEmpty() || Raw.StartsWith(TEXT("Episode 1")))
        return TEXT("Episode 1 - \u00C2mes Perdues");
    return Raw;
}

static bool TrySummarize(const FString& Path, bool bLegacy, const FSheet& ValidatorTemplate, FSaveSlotSummary& Out)
{
    FSheet Check = ValidatorTemplate;
    FPartnerRecord Rec;
    if (!Read(Path, Rec)) return false;
    Check.P = Rec;
    if (!Check.Valid()) return false;

    Out.FilePath = Path;
    Out.Legacy = bLegacy;
    Out.SaveId = Rec.SaveId.IsEmpty() ? FPaths::GetBaseFilename(Path) : Rec.SaveId;
    Out.Name = Rec.Name;
    Out.Species = Rec.Species;
    Out.CharacterClass = Rec.CharacterClass;
    Out.Background = Rec.Background;
    Out.Episode = NormalizeEpisode(Rec.Episode);
    Out.MapId = Rec.MapId.IsEmpty() ? TEXT("BostonChapter") : Rec.MapId;
    Out.LocationName = Rec.LocationName.IsEmpty() ? TEXT("Long Wharf") : Rec.LocationName;
    Out.SavedAtUtc = Rec.SavedAtUtc;
    Out.ChapterStep = Rec.ChapterStep;
    Out.PlaySeconds = Rec.PlaySeconds;

    FDateTime Parsed;
    if (!Rec.SavedAtUtc.IsEmpty() && FDateTime::ParseIso8601(*Rec.SavedAtUtc, Parsed))
        Out.Timestamp = Parsed;
    else
        Out.Timestamp = IFileManager::Get().GetTimeStamp(*Path);
    return true;
}

TArray<FSaveSlotSummary> FSaveStore::Scan(const FSheet& ValidatorTemplate)
{
    TArray<FSaveSlotSummary> Results;
    TSet<FString> SeenIds;
    auto& Files = IFileManager::Get();

    const FString Dir = SlotsDir();
    TArray<FString> Found;
    Files.FindFiles(Found, *(Dir / TEXT("*.json")), true, false);
    for (const FString& File : Found)
    {
        FSaveSlotSummary Summary;
        if (TrySummarize(Dir / File, false, ValidatorTemplate, Summary))
        {
            SeenIds.Add(Summary.SaveId);
            Results.Add(MoveTemp(Summary));
        }
    }

    // Detect legacy single-slot Partner.json if not already represented in Slots.
    if (!IsIsolatedTest())
    {
        const FString Legacy = LegacyPath();
        if (Files.FileExists(*Legacy))
        {
            FSaveSlotSummary Summary;
            if (TrySummarize(Legacy, true, ValidatorTemplate, Summary) && !SeenIds.Contains(Summary.SaveId))
                Results.Add(MoveTemp(Summary));
        }
    }

    Results.Sort([](const FSaveSlotSummary& A, const FSaveSlotSummary& B)
    {
        return A.Timestamp > B.Timestamp;
    });
    return Results;
}

bool FSaveStore::LoadSlot(const FString& FilePath, FSheet& OutSheet)
{
    const FPartnerRecord Prev = OutSheet.P;
    FPartnerRecord Rec;
    if (!Read(FilePath, Rec)) return false;
    OutSheet.P = Rec;
    if (!OutSheet.Valid())
    {
        OutSheet.P = Prev;
        return false;
    }
    if (OutSheet.P.SaveId.IsEmpty())
        OutSheet.P.SaveId = FPaths::GetBaseFilename(FilePath);
    OutSheet.P.Episode = NormalizeEpisode(OutSheet.P.Episode);
    if (OutSheet.P.MapId.IsEmpty())
        OutSheet.P.MapId = TEXT("BostonChapter");
    return true;
}

bool FSaveStore::SaveSlot(FSheet& Sheet, const FString& LocationName, int32 ExtraPlaySeconds)
{
    if (!Sheet.Valid()) return false;
    if (Sheet.P.SaveId.IsEmpty()) Sheet.P.SaveId = MakeSaveId(Sheet.P.Name);
    Sheet.P.Episode = NormalizeEpisode(Sheet.P.Episode);
    if (Sheet.P.MapId.IsEmpty()) Sheet.P.MapId = TEXT("BostonChapter");
    if (!LocationName.IsEmpty()) Sheet.P.LocationName = LocationName;
    Sheet.P.PlaySeconds = FMath::Max(0, Sheet.P.PlaySeconds + FMath::Max(0, ExtraPlaySeconds));
    Sheet.P.SavedAtUtc = FDateTime::UtcNow().ToIso8601();

    FString Out;
    if (!FJsonObjectConverter::UStructToJsonObjectString(Sheet.P, Out)) return false;

    auto WriteAtomic = [&](const FString& Target) -> bool
    {
        auto& Files = IFileManager::Get();
        Files.MakeDirectory(*FPaths::GetPath(Target), true);
        const FString Temp = Target + TEXT(".tmp");
        if (!FFileHelper::SaveStringToFile(Out, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
        return Files.Move(*Target, *Temp, true);
    };

    // Always write the dedicated slot file; keep legacy Partner.json synced in PartnerTest
    // (or when migrating a legacy save) without creating duplicates in Scan().
    const bool SlotOk = WriteAtomic(SlotPath(Sheet.P.SaveId));
    if (FParse::Param(FCommandLine::Get(), TEXT("PartnerTest")))
    {
        return WriteAtomic(SavePath()) && SlotOk;
    }
    return SlotOk;
}

bool FSaveStore::DeleteSlot(const FString& FilePath)
{
    auto& Files = IFileManager::Get();
    if (!Files.FileExists(*FilePath)) return false;
    FPartnerRecord Deleting;
    const bool HadRec = Read(FilePath, Deleting);
    const bool Removed = Files.Delete(*FilePath, false, true, true);
    // If legacy Partner.json holds the exact same SaveId, remove it so the deleted slot stays gone.
    if (Removed && HadRec && !Deleting.SaveId.IsEmpty() && !IsIsolatedTest())
    {
        const FString Legacy = LegacyPath();
        FPartnerRecord LegacyRec;
        if (Files.FileExists(*Legacy) && Read(Legacy, LegacyRec) && LegacyRec.SaveId == Deleting.SaveId)
            Files.Delete(*Legacy, false, true, true);
    }
    return Removed;
}
}
