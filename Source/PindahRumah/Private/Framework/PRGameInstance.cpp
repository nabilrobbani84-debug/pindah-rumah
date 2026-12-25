#include "Framework/PRGameInstance.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"

#include "Framework/PRGameUserSettings.h"
#include "PRCommon.h"

namespace
{
const TCHAR* const kMapName = TEXT("/Engine/Maps/Entry");
}

void UPRGameInstance::Init()
{
    Super::Init();
    if (GEngine)
    {
        GEngine->OnNetworkFailure().AddUObject(this, &UPRGameInstance::OnNetworkFailure);
        GEngine->OnTravelFailure().AddUObject(this, &UPRGameInstance::OnTravelFailure);
    }
}

void UPRGameInstance::Shutdown()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    Super::Shutdown();
}

FString UPRGameInstance::HexEncode(const FString& Value)
{
    const FTCHARToUTF8 Utf8(*Value);
    return BytesToHex(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
}

FString UPRGameInstance::HexDecode(const FString& Value)
{
    if (Value.Len() % 2 != 0 || Value.Len() > 512) { return FString(); }
    for (const TCHAR Ch : Value) { if (!FChar::IsHexDigit(Ch)) { return FString(); } }
    TArray<uint8> Bytes;
    Bytes.SetNumZeroed(Value.Len() / 2 + 1);
    HexToBytes(Value, Bytes.GetData());
    return FString(UTF8_TO_TCHAR(reinterpret_cast<const char*>(Bytes.GetData())));
}

FString UPRGameInstance::MakePlayerOptions(const FString& Name, const FString& Token)
{
    return FString::Printf(TEXT("?PRName=%s?PRToken=%s"), *HexEncode(Name), *Token);
}

FString UPRGameInstance::FreshToken()
{
    FString Token;
    if (!FParse::Value(FCommandLine::Get(), TEXT("PRToken="), Token)) { Token = FGuid::NewGuid().ToString(EGuidFormats::Digits); }
    if (UPRGameUserSettings* Settings = UPRGameUserSettings::Get())
    {
        Settings->LastToken = Token;
        Settings->SaveSettings();
    }
    return Token;
}

void UPRGameInstance::Travel(const FString& Url)
{
    LastError = FText::GetEmpty();
    if (APlayerController* PC = GetFirstLocalPlayerController()) { PC->ClientTravel(Url, TRAVEL_Absolute); }
}

void UPRGameInstance::HostGame()
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    Travel(FString(kMapName) + TEXT("?listen") + MakePlayerOptions(Settings ? Settings->PlayerName : FString(), FreshToken()));
}

void UPRGameInstance::PracticeGame()
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    Travel(FString(kMapName) + TEXT("?PRPractice") + MakePlayerOptions(Settings ? Settings->PlayerName : FString(), FreshToken()));
}

void UPRGameInstance::JoinGame(const FString& Address)
{
    const FString Clean = Address.TrimStartAndEnd();
    // Alamat dari kotak teks tidak boleh menyelipkan opsi URL sendiri.
    if (Clean.IsEmpty() || Clean.Contains(TEXT("?")) || Clean.Contains(TEXT("/")) || Clean.Contains(TEXT(" ")))
    {
        LastError = PR::Text(TEXT("Error.BadAddress"));
        return;
    }
    UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    if (Settings) { Settings->LastServer = Clean; }
    Travel(Clean + MakePlayerOptions(Settings ? Settings->PlayerName : FString(), FreshToken()));
}

void UPRGameInstance::RejoinGame()
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    if (Settings && !Settings->LastServer.IsEmpty() && !Settings->LastToken.IsEmpty())
    {
        Travel(Settings->LastServer + MakePlayerOptions(Settings->PlayerName, Settings->LastToken));
    }
}

void UPRGameInstance::LeaveGame()
{
    ReturnToMainMenu();
}

void UPRGameInstance::OnNetworkFailure(UWorld* World, UNetDriver*, ENetworkFailure::Type Type, const FString& Error)
{
    UE_LOG(LogPindahRumah, Warning, TEXT("Jaringan gagal (%s): %s"), ENetworkFailure::ToString(Type), *Error);
    // Di host, ini hanya berarti satu pemain terputus; sesinya tetap berjalan.
    const bool bLostPeer = Type == ENetworkFailure::ConnectionLost || Type == ENetworkFailure::ConnectionTimeout;
    if (bLostPeer && World && World->GetNetMode() != NM_Client) { return; }
    // Server mengirim kunci teks (Error.*); selain itu tampilkan pesan umum.
    LastError = PR::Text(Error.StartsWith(TEXT("Error.")) ? Error : FString(TEXT("Error.Network")));
}

void UPRGameInstance::OnTravelFailure(UWorld*, ETravelFailure::Type Type, const FString& Error)
{
    UE_LOG(LogPindahRumah, Warning, TEXT("Perpindahan level gagal (%s): %s"), ETravelFailure::ToString(Type), *Error);
    LastError = PR::Text(TEXT("Error.Travel"));
}
