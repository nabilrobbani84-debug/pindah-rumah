#include "Framework/PRGameUserSettings.h"

#include "Engine/Engine.h"

UPRGameUserSettings* UPRGameUserSettings::Get()
{
    return GEngine ? Cast<UPRGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UPRGameUserSettings::SetToDefaults()
{
    Super::SetToDefaults();
    // Identitas dan sesi terakhir sengaja tidak dihapus saat pemain mengembalikan setelan ke bawaan.
    bColorSafe = false;
    bSoundCaptions = true;
    bTutorial = true;
    CameraMotion = 1.0f;
    HudScale = 1.0f;
    MasterVolume = 0.8f;
    MusicVolume = 0.5f;
    LookSensitivity = 1.0f;
}
