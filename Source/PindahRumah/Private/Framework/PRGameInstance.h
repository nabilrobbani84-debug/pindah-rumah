#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/GameInstance.h"

#include "PRGameInstance.generated.h"

class UNetDriver;

// Hal yang bertahan antar-level: membuka, bergabung, sambung ulang, dan pesan kegagalan jaringan.
UCLASS()
class UPRGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void Shutdown() override;

    void HostGame();
    void PracticeGame();
    void JoinGame(const FString& Address);
    void RejoinGame();
    void LeaveGame();

    // Opsi URL milik pemain lokal: nama (hex UTF-8) dan token sesi.
    static FString MakePlayerOptions(const FString& Name, const FString& Token);
    static FString HexEncode(const FString& Value);
    static FString HexDecode(const FString& Value);

    FText LastError;

private:
    void OnNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error);
    void OnTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
    void Travel(const FString& Url);
    FString FreshToken();
};
