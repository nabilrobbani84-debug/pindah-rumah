#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

#include "Framework/PRNetTypes.h"
#include "PRSim/PRBots.h"
#include "PRSim/PRMatch.h"

#include "PRMatchComponent.generated.h"

class APRCharacter;
class APRGameState;

// Menjalankan PRSim::MatchSim di server dengan langkah tetap 60 Hz dan menerbitkan hasilnya.
// Hidup pada GameMode, jadi tidak pernah ada di klien.
UCLASS()
class UPRMatchComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    static constexpr double StepSeconds = 1.0 / 60.0;
    static constexpr int32 PublishEvery = 3; // 20 Hz

    UPRMatchComponent();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // Rumah berdiri di titik awal tanpa simulasi, untuk latar menu dan lobi.
    void ShowIdle();
    void BeginMatch(uint64 Seed, float Difficulty);
    void StopMatch();
    void AddSlot(int32 Slot, PRSim::PlayerRole Role, bool bBot);
    void RemoveSlot(int32 Slot);
    void SetBot(int32 Slot, bool bBot);
    void SetPawn(int32 Slot, APRCharacter* Pawn);

    void SetInput(int32 Slot, const FPRInput& Input);
    void RequestGrab(int32 Slot, int32 Grip);
    void RequestRelease(int32 Slot);
    void RequestCallout(int32 Slot);

    bool IsRunning() const { return bRunning; }
    bool IsBot(int32 Slot) const { return Controls.IsValidIndex(Slot) && Controls[Slot].bBot; }
    const PRSim::MatchSim* GetSim() const { return Sim.Get(); }

private:
    struct FControl
    {
        PRSim::PlayerInput Input;
        TUniquePtr<PRSim::Bot> Bot;
        TWeakObjectPtr<APRCharacter> Pawn;
        double LastInput = 0.0;
        bool bBot = false;
    };

    void StepOnce();
    void CollectCues();
    void SyncPawnsToSim();
    void SyncPawnsFromSim();
    APRGameState* GetPRGameState() const;

    TUniquePtr<PRSim::MatchSim> Sim;
    TArray<FControl> Controls;
    TArray<FPRCue> Important;
    TArray<FPRCue> Effects;
    double Accumulator = 0.0;
    double Clock = 0.0;
    int32 SincePublish = 0;
    uint8 MatchId = 0;
    bool bRunning = false;
};
