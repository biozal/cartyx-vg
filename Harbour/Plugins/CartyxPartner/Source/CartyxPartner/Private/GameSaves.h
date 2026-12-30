#pragma once
#include "PartnerSheet.h"

namespace Crew
{
struct FSaveSlotSummary
{
    FString SaveId;
    FString FilePath;
    FString Name;
    FString Species;
    FString CharacterClass;
    FString Background;
    FString Episode;
    FString MapId;
    FString LocationName;
    FString SavedAtUtc;
    int32 ChapterStep = 0;
    int32 PlaySeconds = 0;
    FDateTime Timestamp = FDateTime::MinValue();
    bool Legacy = false;
};

struct FSaveStore
{
    static FString SlotsDir();
    static FString LegacyPath();
    static FString SlotPath(const FString& SaveId);
    static FString MakeSaveId(const FString& Name);
    static FString FormatPlayTime(int32 Seconds);
    static FString FormatSavedTime(const FString& UtcIso, const FDateTime& Fallback);
    static FString ChapterSummary(int32 Step);

    static TArray<FSaveSlotSummary> Scan(const FSheet& ValidatorTemplate);
    static bool LoadSlot(const FString& FilePath, FSheet& OutSheet);
    static bool SaveSlot(FSheet& Sheet, const FString& LocationName, int32 ExtraPlaySeconds = 0);
    static bool DeleteSlot(const FString& FilePath);
};
}
