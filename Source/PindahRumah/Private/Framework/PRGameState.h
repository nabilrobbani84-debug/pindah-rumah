#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"

#include "Framework/PRNetTypes.h"
#include "PRSim/PRNet.h"

#include "PRGameState.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FPRCueEvent, const FPRCue&);

// Satu-satunya jalur keadaan pertandingan dari server ke layar.
// Semua tampilan (rumah, karakter, HUD, audio) membaca GetView(), di server listen maupun klien.
UCLASS()
class APRGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    APRGameState();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void PostInitializeComponents() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;

    bool HasView() const { return bHasView; }
    const PRSim::Snapshot& GetView() const { return View; }
    // Medan yang sama dengan server, sudah memakai kebasahan dan ayunan jembatan yang sedang ditampilkan.
    const PRSim::LevelMap& GetViewLevel() const { return ViewLevel; }
    double GroundHeight(double X, double Y) const { return ViewLevel.Sample(X, Y).Height; }
    int32 GetExtrapolations() const { return Buffer.Extrapolations(); }

    // Hanya server.
    void PushView(uint8 MatchId, const PRSim::Snapshot& Snapshot);
    void PublishSnapshot(uint8 MatchId, const PRSim::Snapshot& Snapshot);
    void SendCues(const TArray<FPRCue>& Important, const TArray<FPRCue>& Effects);

    FPRCueEvent OnCue;

    UPROPERTY(Replicated)
    TArray<FPRLobbySlot> Slots;

    UPROPERTY(Replicated)
    EPRStage Stage = EPRStage::Menu;

    UPROPERTY(Replicated)
    float Countdown = 0.0f;

    UPROPERTY(Replicated)
    bool bFillBots = false;

    // Tingkat tantangan 1..3 yang dipilih host; yang lebih tinggi terbuka setelah dua bintang.
    UPROPERTY(Replicated)
    uint8 Tier = 1;

    UPROPERTY(Replicated)
    uint8 UnlockedTier = 1;

    UPROPERTY(Replicated)
    FPRScore Score;

private:
    UFUNCTION()
    void OnRep_Snapshot();

    UFUNCTION(NetMulticast, Reliable)
    void MulticastImportant(const TArray<FPRCue>& Cues);

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastEffects(const TArray<FPRCue>& Cues);

    void Broadcast(const TArray<FPRCue>& Cues);

    UPROPERTY(ReplicatedUsing = OnRep_Snapshot)
    FPRNetSnapshot NetSnapshot;

    UPROPERTY(Transient)
    TArray<TObjectPtr<AActor>> LocalStage;

    PRSim::InterpolationBuffer Buffer;
    PRSim::Snapshot View;
    PRSim::LevelMap ViewLevel;
    int32 BufferMatchId = -1;
    bool bHasView = false;
};
