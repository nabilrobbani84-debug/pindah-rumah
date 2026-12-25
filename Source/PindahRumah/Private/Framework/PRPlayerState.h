#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"

#include "PRPlayerState.generated.h"

UCLASS()
class APRPlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Indeks slot sesi 0..7, sama dengan Id pemain di PRSim::MatchSim. -1 selama di menu.
    UPROPERTY(Replicated)
    int8 Slot = -1;
};
