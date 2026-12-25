#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"

#include "PRGameUserSettings.generated.h"

// Setelan pemain yang disimpan ke GameUserSettings.ini, termasuk aksesibilitas.
UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class UPRGameUserSettings : public UGameUserSettings
{
    GENERATED_BODY()

public:
    static UPRGameUserSettings* Get();
    virtual void SetToDefaults() override;

    UPROPERTY(config)
    FString Language = TEXT("id");

    UPROPERTY(config)
    FString PlayerName = TEXT("Pemain");

    UPROPERTY(config)
    FString LastServer;

    // Tanda pengenal sesi terakhir, supaya pemain yang terputus bisa kembali ke slotnya.
    UPROPERTY(config)
    FString LastToken;

    // Kemajuan: tantangan tertinggi yang sudah terbuka di komputer host ini.
    UPROPERTY(config)
    int32 UnlockedTier = 1;

    UPROPERTY(config)
    bool bColorSafe = false;

    UPROPERTY(config)
    bool bSoundCaptions = true;

    UPROPERTY(config)
    bool bTutorial = true;

    // 0 mematikan guncangan dan kemiringan kamera.
    UPROPERTY(config)
    float CameraMotion = 1.0f;

    UPROPERTY(config)
    float HudScale = 1.0f;

    UPROPERTY(config)
    float MasterVolume = 0.8f;

    UPROPERTY(config)
    float MusicVolume = 0.5f;

    UPROPERTY(config)
    float LookSensitivity = 1.0f;
};
