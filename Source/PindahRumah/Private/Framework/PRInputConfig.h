#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "PRInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

// Aksi dan pemetaan Enhanced Input dibuat lewat C++, jadi proyek berjalan tanpa aset .uasset buatan tangan.
UCLASS()
class UPRInputConfig : public UObject
{
    GENERATED_BODY()

public:
    void Build();

    UPROPERTY() TObjectPtr<UInputMappingContext> Context;
    UPROPERTY() TObjectPtr<UInputAction> Move;
    UPROPERTY() TObjectPtr<UInputAction> Look;
    UPROPERTY() TObjectPtr<UInputAction> LookStick;
    UPROPERTY() TObjectPtr<UInputAction> Lift;
    UPROPERTY() TObjectPtr<UInputAction> Lower;
    UPROPERTY() TObjectPtr<UInputAction> Turn;
    UPROPERTY() TObjectPtr<UInputAction> Brace;
    UPROPERTY() TObjectPtr<UInputAction> Interact;
    UPROPERTY() TObjectPtr<UInputAction> Push;
    UPROPERTY() TObjectPtr<UInputAction> Callout;
    UPROPERTY() TObjectPtr<UInputAction> Pause;
};
