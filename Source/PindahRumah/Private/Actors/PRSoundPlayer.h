#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"

#include "PRSim/PRSynth.h"

#include "PRSoundPlayer.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundWaveProcedural;

// Memutar suara prosedural PRSim lewat mesin audio Unreal, lengkap dengan atenuasi spasial.
// Untuk memakai rekaman asli, cukup ganti isi Play() dengan aset SoundWave/MetaSound per PRSim::SoundId.
UCLASS()
class UPRSoundPlayer : public UActorComponent
{
    GENERATED_BODY()

public:
    UPRSoundPlayer();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    void Play(PRSim::SoundId Id, const FVector& Location, float Intensity);
    void PlayUI(PRSim::SoundId Id, float Intensity);
    void SetAmbient(const PRSim::AmbientParams& Params);

private:
    static constexpr int32 VoiceCount = 20;
    static constexpr int32 VariantCount = 3;

    struct FVoice
    {
        double FreeAt = 0.0;
    };
    // Dimiliki bersama dengan thread audio, yang bisa masih memintanya sesaat setelah komponen ini hilang.
    struct FAmbientSource
    {
        void Fill(USoundWaveProcedural* Wave, int32 SamplesNeeded);
        FCriticalSection Lock;
        PRSim::AmbientParams Params;
        PRSim::AmbientSynth Synth; // hanya disentuh thread audio
    };
    void Start(PRSim::SoundId Id, const FVector& Location, float Intensity, bool bSpatial);
    const TArray<int16>& GetPcm(PRSim::SoundId Id, int32 Variant);

    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Players;
    UPROPERTY() TObjectPtr<UAudioComponent> AmbientPlayer;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> AmbientWave;
    UPROPERTY() TObjectPtr<USoundAttenuation> Attenuation;

    TArray<FVoice> Voices;
    TMap<int32, TArray<int16>> Cache;
    TSharedRef<FAmbientSource, ESPMode::ThreadSafe> Ambient = MakeShared<FAmbientSource, ESPMode::ThreadSafe>();
    int32 Counter = 0;
};
