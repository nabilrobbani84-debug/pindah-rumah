#include "Internationalization/StringTableRegistry.h"
#include "Modules/ModuleManager.h"

#include "Framework/PRGameUserSettings.h"
#include "PRCommon.h"

DEFINE_LOG_CATEGORY(LogPindahRumah);

namespace PR
{
void RegisterStringTables()
{
    LOCTABLE_FROMFILE_GAME("PR_id", "PindahRumah", "Strings/PR_id.csv");
    LOCTABLE_FROMFILE_GAME("PR_en", "PindahRumah", "Strings/PR_en.csv");
}

FText Text(const FString& Key)
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    const bool bEnglish = Settings && Settings->Language == TEXT("en");
    return FText::FromStringTable(bEnglish ? FName(TEXT("PR_en")) : FName(TEXT("PR_id")), Key);
}

static bool UseColorSafe()
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    return Settings && Settings->bColorSafe;
}
FLinearColor GoodColor() { return UseColorSafe() ? FLinearColor(0.10f, 0.45f, 0.85f) : FLinearColor(0.25f, 0.70f, 0.30f); }
FLinearColor WarnColor() { return FLinearColor(0.95f, 0.70f, 0.15f); }
FLinearColor BadColor() { return UseColorSafe() ? FLinearColor(0.80f, 0.35f, 0.05f) : FLinearColor(0.85f, 0.18f, 0.12f); }
}

class FPindahRumahModule final : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override { PR::RegisterStringTables(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FPindahRumahModule, PindahRumah, "PindahRumah");
