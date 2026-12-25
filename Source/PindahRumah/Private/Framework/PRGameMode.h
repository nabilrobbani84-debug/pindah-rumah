#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "PRSim/PRSession.h"

#include "PRGameMode.generated.h"

class APRCharacter;
class APRGameState;
class APRPlayerController;
class UPRMatchComponent;

// Keanggotaan sesi dan alur menu -> lobi -> pertandingan -> hasil. Simulasinya ada di UPRMatchComponent.
UCLASS()
class APRGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    static constexpr int32 BotTeamSize = 5;

    APRGameMode();

    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // Permintaan pemain dari APRPlayerController; semuanya divalidasi PRSim::Session.
    void SelectCharacter(const APRPlayerController* Player, int32 Character);
    void SetWantsGuard(const APRPlayerController* Player, bool bWants);
    void SetReady(const APRPlayerController* Player, bool bReady);
    void SetFillBots(const APRPlayerController* Player, bool bFill);
    void SetTier(const APRPlayerController* Player, int32 Tier);
    void RequestStart(const APRPlayerController* Player);
    void RequestLobby(const APRPlayerController* Player);
    void SetAutopilot(const APRPlayerController* Player, bool bAuto);

    UPRMatchComponent* GetMatch() const { return Match; }

private:
    static int32 SlotOf(const AController* Controller);
    bool IsHost(const APRPlayerController* Player) const;
    APRPlayerController* FindController(int32 Slot) const;
    APRGameState* GetPRGameState() const;
    void StartMatch();
    void FinishMatch();
    void GiveHumanPawn(APlayerController* Controller, int32 Slot);
    void EnsureBotPawns();
    void SyncState();

    UPROPERTY()
    TObjectPtr<UPRMatchComponent> Match;

    PRSim::Session Lobby;
    bool bMenuWorld = false;
    bool bPractice = false;
    double FinishDelay = -1.0;
    int32 AutoStartPlayers = 0;
};
