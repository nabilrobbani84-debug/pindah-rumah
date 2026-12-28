#include "Framework/PRPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Framework/PRCameraManager.h"
#include "Framework/PRGameMode.h"
#include "Framework/PRGameState.h"
#include "Framework/PRGameUserSettings.h"
#include "Framework/PRInputConfig.h"
#include "Framework/PRMatchComponent.h"
#include "Framework/PRPlayerState.h"
#include "PRCommon.h"
#include "UI/SPRHud.h"
#include "UI/SPRMenu.h"

APRPlayerController::APRPlayerController()
{
    PlayerCameraManagerClass = APRCameraManager::StaticClass();
    // Kamera diatur penuh oleh APRCameraManager, bukan oleh pawn yang sedang dikendalikan.
    bAutoManageActiveCameraTarget = false;
}

void APRPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) { return; }
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        Hud = SNew(SPRHud).Controller(this);
        Menu = SNew(SPRMenu).Controller(this);
        Viewport->AddViewportWidgetContent(Hud.ToSharedRef(), 5);
        Viewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
    }
    SetControlRotation(FRotator(-18.0, 0.0, 0.0));
}

void APRPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        if (Hud) { Viewport->RemoveViewportWidgetContent(Hud.ToSharedRef()); }
        if (Menu) { Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef()); }
    }
    Hud.Reset();
    Menu.Reset();
    Super::EndPlay(Reason);
}

void APRPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!Input)
    {
        Input = NewObject<UPRInputConfig>(this);
        Input->Build();
    }
    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
    {
        Subsystem->AddMappingContext(Input->Context, 0);
    }
    if (UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent))
    {
        const UInputAction* Polled[] = {Input->Move, Input->Look, Input->LookStick, Input->Lift, Input->Turn, Input->Brace, Input->Interact, Input->Push};
        for (const UInputAction* Action : Polled) { Enhanced->BindActionValue(Action); }
        Enhanced->BindAction(Input->Interact, ETriggerEvent::Started, this, &APRPlayerController::OnInteract);
        Enhanced->BindAction(Input->Callout, ETriggerEvent::Started, this, &APRPlayerController::OnCallout);
        Enhanced->BindAction(Input->Lift, ETriggerEvent::Started, this, &APRPlayerController::OnLift);
        Enhanced->BindAction(Input->Lower, ETriggerEvent::Started, this, &APRPlayerController::OnLower);
        Enhanced->BindAction(Input->Pause, ETriggerEvent::Started, this, &APRPlayerController::OnPause);
    }
    else { UE_LOG(LogPindahRumah, Error, TEXT("Enhanced Input belum aktif; periksa Config/DefaultInput.ini")); }
}

APRGameState* APRPlayerController::GetPRGameState() const { return GetWorld() ? GetWorld()->GetGameState<APRGameState>() : nullptr; }

int32 APRPlayerController::GetSlot() const
{
    const APRPlayerState* State = GetPlayerState<APRPlayerState>();
    return State ? State->Slot : -1;
}

bool APRPlayerController::IsHost() const
{
    const APRGameState* State = GetPRGameState();
    return State && State->Slots.IsValidIndex(GetSlot()) && State->Slots[GetSlot()].bHost;
}

const PRSim::NetPlayer* APRPlayerController::GetMyView() const
{
    const APRGameState* State = GetPRGameState();
    const int32 Slot = GetSlot();
    if (!State || !State->HasView() || Slot < 0 || (State->Stage != EPRStage::Match && State->Stage != EPRStage::Results)) { return nullptr; }
    const PRSim::NetPlayer& Mine = State->GetView().Players[Slot];
    return Mine.bActive ? &Mine : nullptr;
}

const PRSim::NetGrip* APRPlayerController::GetMyGrip() const
{
    if (!GetMyView()) { return nullptr; }
    for (const PRSim::NetGrip& Grip : GetPRGameState()->GetView().Grips) { if (Grip.PlayerId == GetSlot()) { return &Grip; } }
    return nullptr;
}

void APRPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (!IsLocalController()) { return; }
    UpdateMenu();
    UpdateLook(DeltaTime);
    UpdateGameplayInput(DeltaTime);
#if !UE_BUILD_SHIPPING
    UpdateAutomation(DeltaTime);
#endif
}

void APRPlayerController::UpdateMenu()
{
    const APRGameState* State = GetPRGameState();
    EPRPage Page = EPRPage::Loading;
    if (State)
    {
        switch (State->Stage)
        {
        case EPRStage::Menu: Page = EPRPage::Main; break;
        case EPRStage::Lobby:
        case EPRStage::Countdown: Page = GetSlot() >= 0 ? EPRPage::Lobby : EPRPage::Loading; break;
        case EPRStage::Match: Page = bPauseMenu ? EPRPage::Pause : EPRPage::None; break;
        case EPRStage::Results: Page = EPRPage::Results; break;
        }
        if (State->Stage != EPRStage::Match) { bPauseMenu = false; }
    }
    if (static_cast<int32>(Page) == ShownPage || !Menu) { return; }
    ShownPage = static_cast<int32>(Page);
    Menu->ShowPage(Page);
    const bool bMenu = Page != EPRPage::None;
    SetShowMouseCursor(bMenu);
    if (bMenu)
    {
        FInputModeGameAndUI Mode;
        Mode.SetWidgetToFocus(Menu);
        SetInputMode(Mode);
    }
    else { SetInputMode(FInputModeGameOnly()); }
}

void APRPlayerController::UpdateLook(float DeltaTime)
{
    const UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
    if (!Enhanced || !Input || ShownPage != static_cast<int32>(EPRPage::None)) { return; }
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    const float Sensitivity = Settings ? Settings->LookSensitivity : 1.0f;
    const FVector2D Mouse = Enhanced->GetBoundActionValue(Input->Look).Get<FVector2D>() * 1.6f * Sensitivity;
    const FVector2D Stick = Enhanced->GetBoundActionValue(Input->LookStick).Get<FVector2D>() * 150.0f * DeltaTime * Sensitivity;
    FRotator Rotation = GetControlRotation();
    Rotation.Yaw += Mouse.X + Stick.X;
    Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + Mouse.Y + Stick.Y, -65.0, 20.0);
    SetControlRotation(Rotation);
}

void APRPlayerController::FindNearbyGrip()
{
    NearbyGrip = -1;
    const PRSim::NetPlayer* Me = GetMyView();
    if (!Me || Me->Mode != PRSim::PlayerMode::Free || Me->Role != PRSim::PlayerRole::Carrier || !GetPawn()) { return; }
    const PRSim::Snapshot& View = GetPRGameState()->GetView();
    const PRSim::Vec3 Here = PR::ToM(GetPawn()->GetActorLocation());
    double Best = 1.5; // sedikit di bawah batas server supaya permintaan tidak ditolak karena latensi
    for (int32 I = 0; I < PRSim::kGripCount; ++I)
    {
        if (View.Grips[I].PlayerId >= 0) { continue; }
        const PRSim::Vec3 Grip = View.Pos + View.Rot.Rotate(PRSim::HouseCarryingSystem::GripLocal(I, PRSim::CarryTuning()));
        const double Distance = (Grip - Here).Length2D();
        if (!GetPRGameState()->GetViewLevel().HasFooting(Grip)) { continue; }
        if (Distance < Best) { Best = Distance; NearbyGrip = I; }
    }
}

void APRPlayerController::UpdateGameplayInput(float DeltaTime)
{
    FindNearbyGrip();
    const UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
    const PRSim::NetPlayer* Me = GetMyView();
    if (!Enhanced || !Input || !Me || GetPRGameState()->Stage != EPRStage::Match) { bLifted = false; return; }
    // Memegang rumah yang sedang terangkat berarti langsung ikut menahannya.
    const bool bCarrying = Me->Mode == PRSim::PlayerMode::Carrying;
    if (!bCarrying) { bLifted = false; }
    else if (!bWasCarrying && GetPRGameState()->GetView().Balance != PRSim::BalanceState::Resting) { bLifted = true; }
    bWasCarrying = bCarrying;

    const bool bBlocked = ShownPage != static_cast<int32>(EPRPage::None);
    FVector2D Stick = bBlocked ? FVector2D::ZeroVector : Enhanced->GetBoundActionValue(Input->Move).Get<FVector2D>();
    if (Stick.SizeSquared() > 1.0) { Stick.Normalize(); }
    const bool bBrace = !bBlocked && Enhanced->GetBoundActionValue(Input->Brace).Get<bool>();
    const FRotationMatrix Yaw(FRotator(0.0, GetControlRotation().Yaw, 0.0));
    const FVector World = Yaw.GetUnitAxis(EAxis::X) * Stick.Y + Yaw.GetUnitAxis(EAxis::Y) * Stick.X;

    if (Me->Mode == PRSim::PlayerMode::Free && GetPawn())
    {
        // Berlari secara bawaan; tahan kuda-kuda untuk berjalan pelan.
        GetPawn()->AddMovementInput(World, bBrace ? 0.45f : 1.0f);
    }

    // Kamera penjaga ikut berputar bersama rumah, jadi arah ini sudah berada di ruang lokal rumah bagi penjaga.
    const PRSim::Vec3 Move(World.X, World.Y, 0.0);
    // Ketukan dorong yang singkat ditahan sebentar supaya tidak hilang di antara dua paket.
    PushHold = !bBlocked && Enhanced->GetBoundActionValue(Input->Push).Get<bool>() ? 0.12f : FMath::Max(0.0f, PushHold - DeltaTime);
    FPRInput Now;
    Now.MoveX = static_cast<int8>(FMath::RoundToInt(FMath::Clamp(Move.X, -1.0, 1.0) * 127.0));
    Now.MoveY = static_cast<int8>(FMath::RoundToInt(FMath::Clamp(Move.Y, -1.0, 1.0) * 127.0));
    const bool bLiftHeld = !bBlocked && Enhanced->GetBoundActionValue(Input->Lift).Get<bool>();
    Now.Lift = bLiftHeld ? 127 : bLifted ? 0 : -127;
    const float Turn = bBlocked ? 0.0f : Enhanced->GetBoundActionValue(Input->Turn).Get<float>();
    Now.Flags = static_cast<uint8>((bBrace ? 1 : 0) | (!bBlocked && Enhanced->GetBoundActionValue(Input->Interact).Get<bool>() ? 2 : 0) | (PushHold > 0.0f ? 4 : 0) | (Turn < -0.3f ? 8 : Turn > 0.3f ? 16 : 0));

    SendTimer -= DeltaTime;
    const bool bEdge = Now.Flags != LastSent.Flags || Now.Lift != LastSent.Lift;
    if (SendTimer <= 0.0f || bEdge)
    {
        SendTimer = 1.0f / 30.0f;
        LastSent = Now;
        ServerSendInput(Now);
    }
}

void APRPlayerController::OnInteract()
{
    const PRSim::NetPlayer* Me = GetMyView();
    if (!Me || ShownPage != static_cast<int32>(EPRPage::None) || GetPRGameState()->GetView().Phase == PRSim::MatchPhase::Broken) { return; }
    if (Me->Mode == PRSim::PlayerMode::Carrying) { ServerRelease(); }
    else if (NearbyGrip >= 0) { ServerGrab(static_cast<uint8>(NearbyGrip)); }
}
void APRPlayerController::OnCallout() { if (GetMyView() && !bPauseMenu) { ServerCallout(); } }
void APRPlayerController::OnLift() { bLifted = GetMyView() && GetMyView()->Mode == PRSim::PlayerMode::Carrying; }
void APRPlayerController::OnLower() { bLifted = false; }
void APRPlayerController::OnPause()
{
    const APRGameState* State = GetPRGameState();
    if (State && State->Stage == EPRStage::Match) { bPauseMenu = !bPauseMenu; }
}

void APRPlayerController::UpdateAutomation(float DeltaTime)
{
    // -PRAuto: klien uji yang siap sendiri lalu dikemudikan bot. Jaringan, dekode, dan tampilannya tetap asli.
    static const bool bAuto = FParse::Param(FCommandLine::Get(), TEXT("PRAuto"));
    const APRGameState* State = GetPRGameState();
    if (!bAuto || !State) { return; }
    AutoTimer -= DeltaTime;
    if (AutoTimer > 0.0f) { return; }
    AutoTimer = 1.0f;
    const int32 Slot = GetSlot();
    if (State->Stage == EPRStage::Lobby && State->Slots.IsValidIndex(Slot) && !State->Slots[Slot].bReady) { ServerSetReady(true); }
    if (State->Stage == EPRStage::Match && State->Slots.IsValidIndex(Slot) && !State->Slots[Slot].bBot) { ServerSetAutopilot(true); }
    if (State->Stage == EPRStage::Results && !bAutoLogged)
    {
        bAutoLogged = true;
        UE_LOG(LogPindahRumah, Display, TEXT("PR_CLIENT_RESULT slot=%d total=%d bintang=%d ekstrapolasi=%d ping=%.0f"), Slot, State->Score.Total, State->Score.Stars,
            State->GetExtrapolations(), PlayerState ? PlayerState->GetPingInMilliseconds() : 0.0f);
    }
}

// --- Sisi server. Tiap permintaan diperiksa lagi oleh PRSim::Session atau PRSim::MatchSim. ---

void APRPlayerController::ServerSelectCharacter_Implementation(uint8 Look) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->SelectCharacter(this, Look); } }
void APRPlayerController::ServerSetWantsGuard_Implementation(bool bWants) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->SetWantsGuard(this, bWants); } }
void APRPlayerController::ServerSetReady_Implementation(bool bReady) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->SetReady(this, bReady); } }
void APRPlayerController::ServerSetFillBots_Implementation(bool bFill) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->SetFillBots(this, bFill); } }
void APRPlayerController::ServerSetTier_Implementation(uint8 Tier) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->SetTier(this, Tier); } }
void APRPlayerController::ServerRequestStart_Implementation() { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->RequestStart(this); } }
void APRPlayerController::ServerRequestLobby_Implementation() { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->RequestLobby(this); } }
void APRPlayerController::ServerSetAutopilot_Implementation(bool bAuto) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->SetAutopilot(this, bAuto); } }
void APRPlayerController::ServerGrab_Implementation(uint8 Grip) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->GetMatch()->RequestGrab(GetSlot(), Grip); } }
void APRPlayerController::ServerRelease_Implementation() { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->GetMatch()->RequestRelease(GetSlot()); } }
void APRPlayerController::ServerCallout_Implementation() { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->GetMatch()->RequestCallout(GetSlot()); } }
void APRPlayerController::ServerSendInput_Implementation(const FPRInput& Packet) { if (APRGameMode* Mode = GetWorld()->GetAuthGameMode<APRGameMode>()) { Mode->GetMatch()->SetInput(GetSlot(), Packet); } }
