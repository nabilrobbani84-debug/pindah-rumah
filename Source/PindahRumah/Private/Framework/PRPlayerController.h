#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

#include "Framework/PRNetTypes.h"
#include "PRSim/PRNet.h"

#include "PRPlayerController.generated.h"

class APRGameState;
class SPRHud;
class SPRMenu;
class UPRInputConfig;

// Input lokal, RPC ke server, dan pemasangan UI. Tidak mengubah keadaan permainan sendiri.
UCLASS()
class APRPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    APRPlayerController();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual void SetupInputComponent() override;

    // Dipakai HUD, menu, dan kamera.
    APRGameState* GetPRGameState() const;
    int32 GetSlot() const;
    const PRSim::NetPlayer* GetMyView() const; // nullptr di luar pertandingan
    const PRSim::NetGrip* GetMyGrip() const;
    int32 GetNearbyGrip() const { return NearbyGrip; }
    bool IsLifted() const { return bLifted; }
    bool IsHost() const;
    void SetPaused(bool bPause) { bPauseMenu = bPause; }

    UFUNCTION(Server, Reliable) void ServerSelectCharacter(uint8 Look);
    UFUNCTION(Server, Reliable) void ServerSetWantsGuard(bool bWants);
    UFUNCTION(Server, Reliable) void ServerSetReady(bool bReady);
    UFUNCTION(Server, Reliable) void ServerSetFillBots(bool bFill);
    UFUNCTION(Server, Reliable) void ServerSetTier(uint8 Tier);
    UFUNCTION(Server, Reliable) void ServerRequestStart();
    UFUNCTION(Server, Reliable) void ServerRequestLobby();
    UFUNCTION(Server, Reliable) void ServerGrab(uint8 Grip);
    UFUNCTION(Server, Reliable) void ServerRelease();
    UFUNCTION(Server, Reliable) void ServerCallout();
    UFUNCTION(Server, Reliable) void ServerSetAutopilot(bool bAuto);
    UFUNCTION(Server, Unreliable) void ServerSendInput(const FPRInput& Packet);

private:
    void OnInteract();
    void OnCallout();
    void OnLift();
    void OnLower();
    void OnPause();
    void UpdateLook(float DeltaTime);
    void UpdateGameplayInput(float DeltaTime);
    void UpdateMenu();
    void UpdateAutomation(float DeltaTime);
    void FindNearbyGrip();

    UPROPERTY()
    TObjectPtr<UPRInputConfig> Input;

    TSharedPtr<SPRHud> Hud;
    TSharedPtr<SPRMenu> Menu;
    FPRInput LastSent;
    float SendTimer = 0.0f;
    float PushHold = 0.0f;
    float AutoTimer = 0.0f;
    int32 NearbyGrip = -1;
    int32 ShownPage = -1;
    bool bLifted = false;
    bool bWasCarrying = false;
    bool bPauseMenu = false;
    bool bAutoLogged = false;
};
