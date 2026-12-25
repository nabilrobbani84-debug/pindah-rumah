#include "Actors/PRSoundPlayer.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeLock.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

#include "Framework/PRGameUserSettings.h"
#include "PRCommon.h"

UPRSoundPlayer::UPRSoundPlayer() { PrimaryComponentTick.bCanEverTick = true; }

void UPRSoundPlayer::BeginPlay()
{
    Super::BeginPlay();
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true;
    Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(350.0);
    Attenuation->Attenuation.FalloffDistance = 3500.0f;

    Voices.SetNum(VoiceCount);
    for (int32 I = 0; I < VoiceCount; ++I)
    {
        UAudioComponent* Player = NewObject<UAudioComponent>(GetOwner());
        Player->bAutoActivate = false;
        Player->bAutoDestroy = false;
        Player->AttenuationSettings = Attenuation;
        Player->SetupAttachment(GetOwner()->GetRootComponent());
        Player->RegisterComponent();
        Players.Add(Player);
    }

    AmbientWave = NewObject<USoundWaveProcedural>(this);
    AmbientWave->SetSampleRate(PRSim::kSampleRate);
    AmbientWave->NumChannels = 1;
    AmbientWave->Duration = INDEFINITELY_LOOPING_DURATION;
    AmbientWave->SoundGroup = SOUNDGROUP_Default;
    AmbientWave->bLooping = false;
    AmbientWave->OnSoundWaveProceduralUnderflow = FOnSoundWaveProceduralUnderflow::CreateUObject(this, &UPRSoundPlayer::FillAmbient);
    AmbientPlayer = NewObject<UAudioComponent>(GetOwner());
    AmbientPlayer->bAutoActivate = false;
    AmbientPlayer->bAllowSpatialization = false;
    AmbientPlayer->bIsUISound = true;
    AmbientPlayer->SetupAttachment(GetOwner()->GetRootComponent());
    AmbientPlayer->RegisterComponent();
    AmbientPlayer->SetSound(AmbientWave);
    AmbientPlayer->Play();
}

void UPRSoundPlayer::EndPlay(const EEndPlayReason::Type Reason)
{
    if (AmbientPlayer) { AmbientPlayer->Stop(); }
    if (AmbientWave) { AmbientWave->OnSoundWaveProceduralUnderflow.Unbind(); }
    for (UAudioComponent* Player : Players) { if (Player) { Player->Stop(); } }
    Super::EndPlay(Reason);
}

void UPRSoundPlayer::SetAmbient(const PRSim::AmbientParams& Params)
{
    FScopeLock Lock(&AmbientLock);
    Ambient = Params;
}

void UPRSoundPlayer::FillAmbient(USoundWaveProcedural* Wave, int32 SamplesNeeded)
{
    // Dipanggil dari thread audio: hanya Synth (milik thread ini) dan salinan parameter yang disentuh.
    PRSim::AmbientParams Params;
    {
        FScopeLock Lock(&AmbientLock);
        Params = Ambient;
    }
    const int32 Count = FMath::Clamp(SamplesNeeded, 1024, 8192);
    TArray<float> Samples;
    Samples.SetNumUninitialized(Count);
    Synth.Render(Samples.GetData(), Count, Params);
    TArray<int16> Pcm;
    Pcm.SetNumUninitialized(Count);
    for (int32 I = 0; I < Count; ++I) { Pcm[I] = static_cast<int16>(FMath::Clamp(Samples[I], -1.0f, 1.0f) * 32767.0f); }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * static_cast<int32>(sizeof(int16)));
}

const TArray<int16>& UPRSoundPlayer::GetPcm(PRSim::SoundId Id, int32 Variant)
{
    const int32 Key = static_cast<int32>(Id) * VariantCount + Variant;
    if (const TArray<int16>* Found = Cache.Find(Key)) { return *Found; }
    const std::vector<float> Samples = PRSim::RenderSound(Id, 1.0, static_cast<std::uint64_t>(Variant) + 1);
    TArray<int16>& Pcm = Cache.Add(Key);
    Pcm.Reserve(static_cast<int32>(Samples.size()));
    for (const float Sample : Samples) { Pcm.Add(static_cast<int16>(Sample * 32767.0f)); }
    return Pcm;
}

void UPRSoundPlayer::Start(PRSim::SoundId Id, const FVector& Location, float Intensity, bool bSpatial)
{
    if (Players.Num() == 0 || Intensity <= 0.01f) { return; }
    const double Now = GetWorld()->GetRealTimeSeconds();
    // Pakai suara yang sudah selesai; bila semua sibuk, korbankan yang paling cepat selesai.
    int32 Pick = 0;
    for (int32 I = 1; I < Voices.Num(); ++I) { if (Voices[I].FreeAt < Voices[Pick].FreeAt) { Pick = I; } }
    const TArray<int16>& Pcm = GetPcm(Id, ++Counter % VariantCount);
    const float Length = static_cast<float>(Pcm.Num()) / PRSim::kSampleRate;

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(PRSim::kSampleRate);
    Wave->NumChannels = 1;
    Wave->Duration = INDEFINITELY_LOOPING_DURATION;
    Wave->SoundGroup = SOUNDGROUP_Effects;
    Wave->bLooping = false;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * static_cast<int32>(sizeof(int16)));

    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    UAudioComponent* Player = Players[Pick];
    Player->Stop();
    Player->bAllowSpatialization = bSpatial;
    Player->bIsUISound = !bSpatial;
    Player->SetWorldLocation(Location);
    Player->SetSound(Wave);
    Player->SetPitchMultiplier(FMath::FRandRange(0.94f, 1.06f));
    Player->SetVolumeMultiplier(FMath::Clamp(Intensity, 0.0f, 1.0f) * (Settings ? Settings->MasterVolume : 0.8f));
    Player->Play();
    Voices[Pick].FreeAt = Now + Length + 0.1;
}

void UPRSoundPlayer::Play(PRSim::SoundId Id, const FVector& Location, float Intensity) { Start(Id, Location, Intensity, true); }
void UPRSoundPlayer::PlayUI(PRSim::SoundId Id, float Intensity) { Start(Id, FVector::ZeroVector, Intensity, false); }

void UPRSoundPlayer::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    // Gelombang prosedural tidak berhenti sendiri setelah antreannya habis.
    const double Now = GetWorld()->GetRealTimeSeconds();
    for (int32 I = 0; I < Voices.Num(); ++I)
    {
        if (Voices[I].FreeAt > 0.0 && Now >= Voices[I].FreeAt)
        {
            Voices[I].FreeAt = 0.0;
            Players[I]->Stop();
        }
    }
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    if (AmbientPlayer && Settings) { AmbientPlayer->SetVolumeMultiplier(FMath::Max(Settings->MasterVolume, 0.001f) * 0.7f); }
}
