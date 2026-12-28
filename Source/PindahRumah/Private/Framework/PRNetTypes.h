// Tipe yang direplikasi. Aturannya ada di PRSimCore; di sini hanya bentuk yang dipahami Unreal.
#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"

#include "PRNetTypes.generated.h"

UENUM()
enum class EPRStage : uint8 { Menu, Lobby, Countdown, Match, Results };

// Snapshot terkompresi buatan PRSim::EncodeSnapshot. MatchId membedakan tick dari pertandingan yang berbeda.
USTRUCT()
struct FPRNetSnapshot
{
    GENERATED_BODY()

    static constexpr int32 MaxBytes = 512;

    UPROPERTY()
    uint8 MatchId = 0;

    UPROPERTY()
    TArray<uint8> Bytes;

    bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess);
    bool operator==(const FPRNetSnapshot& Other) const { return MatchId == Other.MatchId && Bytes == Other.Bytes; }
};

template <>
struct TStructOpsTypeTraits<FPRNetSnapshot> : public TStructOpsTypeTraitsBase2<FPRNetSnapshot>
{
    enum
    {
        WithNetSerializer = true,
        WithIdenticalViaEquality = true
    };
};

USTRUCT()
struct FPRLobbySlot
{
    GENERATED_BODY()

    UPROPERTY() bool bUsed = false;
    UPROPERTY() bool bConnected = false;
    UPROPERTY() bool bReady = false;
    UPROPERTY() bool bHost = false;
    UPROPERTY() bool bGuard = false;
    UPROPERTY() bool bBot = false;
    UPROPERTY() uint8 Character = 0;
    UPROPERTY() FString Name;

    bool operator==(const FPRLobbySlot& O) const
    {
        return bUsed == O.bUsed && bConnected == O.bConnected && bReady == O.bReady && bHost == O.bHost && bGuard == O.bGuard && bBot == O.bBot
            && Character == O.Character && Name == O.Name;
    }
};

USTRUCT()
struct FPRScore
{
    GENERATED_BODY()

    UPROPERTY() int32 Time = 0;
    UPROPERTY() int32 House = 0;
    UPROPERTY() int32 Furniture = 0;
    UPROPERTY() int32 Grandma = 0;
    UPROPERTY() int32 Teamwork = 0;
    UPROPERTY() int32 Total = 0;
    UPROPERTY() int32 Stars = 0;
    UPROPERTY() bool bNextUnlocked = false;
    UPROPERTY() float Seconds = 0.0f;
};

// Kejadian sesaat (PRSim::Cue) untuk audio, VFX, dan spanduk HUD.
USTRUCT()
struct FPRCue
{
    GENERATED_BODY()

    UPROPERTY() uint8 Type = 0;
    UPROPERTY() int8 A = 0;
    UPROPERTY() int8 B = 0;
    UPROPERTY() float Value = 0.0f;
    UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
};

// Keadaan input, bukan kejadian: paket yang hilang ditutup paket berikutnya.
USTRUCT()
struct FPRInput
{
    GENERATED_BODY()

    UPROPERTY() int8 MoveX = 0;
    UPROPERTY() int8 MoveY = 0;
    UPROPERTY() int8 Lift = 0;
    UPROPERTY() uint8 Flags = 0; // 1 kuda-kuda, 2 interaksi, 4 dorong, 8 putar kiri, 16 putar kanan
};
