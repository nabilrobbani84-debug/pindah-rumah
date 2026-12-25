#include "Framework/PRPlayerState.h"

#include "Net/UnrealNetwork.h"

void APRPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APRPlayerState, Slot);
}
