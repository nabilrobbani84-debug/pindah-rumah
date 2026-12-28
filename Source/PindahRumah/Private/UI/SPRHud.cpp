#include "UI/SPRHud.h"

#include "Camera/PlayerCameraManager.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#include "Framework/PRGameState.h"
#include "Framework/PRPlayerController.h"
#include "PRCommon.h"
#include "UI/PRStyle.h"

int32 SPRBalance::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
    int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
    const APRGameState* State = Controller.IsValid() ? Controller->GetPRGameState() : nullptr;
    if (!State || !State->HasView()) { return LayerId; }
    const PRSim::Snapshot& View = State->GetView();
    const FVector2f Size = AllottedGeometry.GetLocalSize();
    const FVector2f Center = Size * 0.5f;
    const float Radius = FMath::Min(Size.X, Size.Y) * 0.46f;
    const PRSim::CarryTuning Tuning;
    const auto Ring = [&](float R, const FLinearColor& Color, float Thickness)
    {
        TArray<FVector2f> Points;
        for (int32 I = 0; I <= 40; ++I)
        {
            const float Angle = I * UE_TWO_PI / 40.0f;
            Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * R);
        }
        FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Thickness);
    };
    const float Full = static_cast<float>(Tuning.SoftTiltDeg);
    Ring(Radius, PR::BadColor(), 3.0f);
    Ring(Radius * static_cast<float>(Tuning.CriticalTiltDeg) / Full, PR::WarnColor(), 2.0f);
    Ring(Radius * static_cast<float>(Tuning.UnsteadyTiltDeg) / Full, PR::GoodColor(), 2.0f);

    // Kemiringan dinyatakan terhadap arah pandang kamera, jadi "kiri" di layar benar-benar kiri bagi pemain.
    const FVector Up = PR::ToUE(View.Rot).GetUpVector();
    const double Yaw = FMath::DegreesToRadians(Controller->PlayerCameraManager ? Controller->PlayerCameraManager->GetCameraRotation().Yaw : 0.0);
    const double Ahead = Up.X * FMath::Cos(Yaw) + Up.Y * FMath::Sin(Yaw), Right = -Up.X * FMath::Sin(Yaw) + Up.Y * FMath::Cos(Yaw);
    // Sumbu atas condong ke sisi rendah; gelembung udara bergerak ke sisi tinggi.
    FVector2f Offset(static_cast<float>(-Right), static_cast<float>(Ahead));
    Offset *= FMath::RadiansToDegrees(1.0f) / Full * Radius;
    if (Offset.Size() > Radius) { Offset *= Radius / Offset.Size(); }
    const FLinearColor Color = View.Balance == PRSim::BalanceState::Critical ? PR::BadColor() : View.Balance == PRSim::BalanceState::Unsteady ? PR::WarnColor() : PR::GoodColor();
    const FVector2f Dot(20.0f, 20.0f);
    static const FSlateRoundedBoxBrush Bubble(FLinearColor::White, 10.0f);
    FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(Dot, FSlateLayoutTransform(Center + Offset - Dot * 0.5f)), &Bubble, ESlateDrawEffect::None, Color);
    return LayerId + 3;
}

const APRGameState* SPRHud::State() const { return Controller.IsValid() ? Controller->GetPRGameState() : nullptr; }
const PRSim::NetPlayer* SPRHud::Me() const { return Controller.IsValid() ? Controller->GetMyView() : nullptr; }
bool SPRHud::IsPlaying() const { return Me() && State()->Stage == EPRStage::Match; }

TSharedRef<SWidget> SPRHud::BuildMeter(const FString& LabelKey, TFunction<float()> Value)
{
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock).Font(PR::Font(11, true)).ColorAndOpacity(PR::DimColor())
            .Text_Lambda([LabelKey, Value]() { return FText::Format(FText::FromString(TEXT("{0}  {1}")), PR::Text(LabelKey), FText::AsNumber(FMath::RoundToInt(Value() * 100.0f))); })
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 7.0f)
        [
            SNew(SBox).HeightOverride(9.0f).WidthOverride(170.0f)
            [
                SNew(SProgressBar)
                .Percent_Lambda([Value]() { return TOptional<float>(Value()); })
                .FillColorAndOpacity_Lambda([Value]() { const float V = Value(); return FSlateColor(V > 0.6f ? PR::GoodColor() : V > 0.3f ? PR::WarnColor() : PR::BadColor()); })
            ]
        ];
}

TSharedRef<SWidget> SPRHud::BuildObjective()
{
    return SNew(SBorder).BorderImage(PR::PanelBrush()).Padding(FMargin(18.0f, 9.0f)).HAlign(HAlign_Center)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
        [
            SNew(STextBlock).Font(PR::Font(16, true)).ColorAndOpacity(PR::TextColor()).Text(this, &SPRHud::ObjectiveText)
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
        [
            SNew(SBox).HeightOverride(6.0f).WidthOverride(380.0f)
            [
                SNew(SProgressBar).FillColorAndOpacity(PR::WarnColor())
                .Percent_Lambda([this]() { return TOptional<float>(IsPlaying() ? static_cast<float>(FMath::Clamp(State()->GetView().Pos.X / PRSim::GetLevelDef(State()->GetView().Level).GoalX, 0.0, 1.0)) : 0.0f); })
            ]
        ]
    ];
}

TSharedRef<SWidget> SPRHud::BuildTeam()
{
    TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
        [
            SNew(STextBlock).Font(PR::Font(13, true)).ColorAndOpacity(PR::WarnColor()).Text(this, &SPRHud::RoleText)
        ];
    for (int32 Slot = 0; Slot < PRSim::kMaxPlayers; ++Slot)
    {
        Box->AddSlot().AutoHeight().Padding(0.0f, 1.5f)
        [
            SNew(STextBlock).Font(PR::Font(11)).ColorAndOpacity(PR::TextColor())
            .Text_Lambda([this, Slot]() { return TeammateText(Slot); })
            .Visibility_Lambda([this, Slot]() { return IsPlaying() && State()->GetView().Players[Slot].bActive ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
        ];
    }
    return SNew(SBorder).BorderImage(PR::PanelBrush()).Padding(FMargin(14.0f, 10.0f)) [ Box ];
}

TSharedRef<SWidget> SPRHud::BuildStatus()
{
    const auto View = [this]() -> const PRSim::Snapshot* { return IsPlaying() ? &State()->GetView() : nullptr; };
    return SNew(SBorder).BorderImage(PR::PanelBrush()).Padding(FMargin(14.0f, 10.0f))
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 14.0f, 0.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight() [ SNew(SPRBalance).Controller(Controller) ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(STextBlock).Font(PR::Font(12, true)).ColorAndOpacity(PR::TextColor()).Text(this, &SPRHud::BalanceText)
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight() [ BuildMeter(TEXT("Hud.House"), [View]() { return View() ? static_cast<float>(View()->Integrity / 100.0) : 1.0f; }) ]
            + SVerticalBox::Slot().AutoHeight() [ BuildMeter(TEXT("Hud.Grandma"), [View]() { return View() ? static_cast<float>(View()->GrandmaComposure / 100.0) : 1.0f; }) ]
            + SVerticalBox::Slot().AutoHeight() [ BuildMeter(TEXT("Hud.Stamina"), [this]() { const PRSim::NetGrip* Grip = Controller.IsValid() ? Controller->GetMyGrip() : nullptr; return Grip ? static_cast<float>(Grip->Stamina) : 1.0f; }) ]
        ]
    ];
}

void SPRHud::Construct(const FArguments& InArgs)
{
    Controller = InArgs._Controller;
    SetVisibility(EVisibility::HitTestInvisible);
    const auto WhilePlaying = [this]() { return IsPlaying() ? EVisibility::HitTestInvisible : EVisibility::Hidden; };
    ChildSlot
    [
        SNew(SDPIScaler).DPIScale_Lambda([]() { return PR::HudScale(); })
        [
            SNew(SOverlay).Visibility_Lambda(WhilePlaying)
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.0f, 22.0f) [ BuildObjective() ]
            + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24.0f) [ BuildTeam() ]
            + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(24.0f) [ BuildStatus() ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.0f, 104.0f)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(SBorder).BorderImage(PR::PanelBrush()).Padding(FMargin(20.0f, 9.0f))
                    .Visibility_Lambda([this]() { return WarningText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
                    [
                        SNew(STextBlock).Font(PR::Font(20, true)).ColorAndOpacity(PR::WarnColor()).Text(this, &SPRHud::WarningText)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 8.0f)
                [
                    SNew(STextBlock).Font(PR::Font(22, true)).ShadowOffset(FVector2D(1.5, 1.5)).ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f))
                    .ColorAndOpacity_Lambda([this]() { return FSlateColor(NoticeColor); })
                    .Text_Lambda([this]() { return Now < NoticeUntil ? Notice : FText::GetEmpty(); })
                ]
            ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 48.0f)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 8.0f)
                [
                    SNew(STextBlock).Font(PR::Font(12)).ColorAndOpacity(PR::DimColor())
                    .Text_Lambda([this]() { return Now < CaptionUntil ? CaptionText : FText::GetEmpty(); })
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(SBorder).BorderImage(PR::PanelBrush()).Padding(FMargin(20.0f, 10.0f))
                    .Visibility_Lambda([this]() { return PromptText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
                    [
                        SNew(SBox).MaxDesiredWidth(620.0f)
                        [
                            SNew(STextBlock).Font(PR::Font(16)).ColorAndOpacity(PR::TextColor()).AutoWrapText(true).Justification(ETextJustify::Center).Text(this, &SPRHud::PromptText)
                        ]
                    ]
                ]
            ]
        ]
    ];
}

SPRHud::~SPRHud()
{
    if (BoundState.IsValid()) { BoundState->OnCue.Remove(CueHandle); }
}

void SPRHud::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
    SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
    Now = InCurrentTime;
    // GameState klien bisa datang belakangan atau berganti setelah perjalanan level.
    APRGameState* Current = Controller.IsValid() ? Controller->GetPRGameState() : nullptr;
    if (Current == BoundState.Get()) { return; }
    if (BoundState.IsValid()) { BoundState->OnCue.Remove(CueHandle); }
    BoundState = Current;
    if (Current) { CueHandle = Current->OnCue.AddSP(this, &SPRHud::OnCue); }
}

FText SPRHud::ObjectiveText() const
{
    if (!IsPlaying()) { return FText::GetEmpty(); }
    const PRSim::Snapshot& View = State()->GetView();
    if (View.Phase == PRSim::MatchPhase::Finished) { return PR::Text(TEXT("Hud.Arrived")); }
    if (View.Phase == PRSim::MatchPhase::Broken) { return FText::Format(PR::Text(TEXT("Hud.Repairing")), FText::AsPercent(View.Repair)); }
    const FText Where = PR::Text(UTF8_TO_TCHAR(PRSim::LevelMap::SectionKey(View.Where)));
    const FText Left = FText::AsNumber(FMath::Max(0, FMath::RoundToInt32(PRSim::GetLevelDef(State()->GetView().Level).GoalX - View.Pos.X)));
    return FText::Format(PR::Text(TEXT("Hud.Objective")), Where, Left, FText::AsTimespan(FTimespan::FromSeconds(FMath::FloorToDouble(View.Time))));
}

FText SPRHud::BalanceText() const
{
    if (!IsPlaying()) { return FText::GetEmpty(); }
    static const TCHAR* const Keys[] = {TEXT("Balance.Resting"), TEXT("Balance.Stable"), TEXT("Balance.Unsteady"), TEXT("Balance.Critical")};
    return PR::Text(Keys[static_cast<int32>(State()->GetView().Balance)]);
}

FText SPRHud::RoleText() const
{
    if (!IsPlaying()) { return FText::GetEmpty(); }
    return PR::Text(Me()->Role == PRSim::PlayerRole::Guard ? TEXT("Role.Guard") : TEXT("Role.Carrier"));
}

FText SPRHud::TeammateText(int32 Slot) const
{
    if (!IsPlaying() || !State()->Slots.IsValidIndex(Slot)) { return FText::GetEmpty(); }
    const PRSim::Snapshot& View = State()->GetView();
    const PRSim::NetPlayer& Player = View.Players[Slot];
    FText Status;
    switch (Player.Mode)
    {
    case PRSim::PlayerMode::Free: Status = PR::Text(TEXT("Status.Free")); break;
    case PRSim::PlayerMode::Down: Status = PR::Text(TEXT("Status.Down")); break;
    case PRSim::PlayerMode::Inside: Status = PR::Text(TEXT("Status.Inside")); break;
    case PRSim::PlayerMode::Carrying:
        for (const PRSim::NetGrip& Grip : View.Grips)
        {
            if (Grip.PlayerId != Slot) { continue; }
            Status = Grip.Stamina < 0.2 ? PR::Text(TEXT("Status.Tired")) : FText::Format(PR::Text(TEXT("Status.Carrying")), FText::AsPercent(FMath::Min(Grip.Load, 1.0)));
        }
        break;
    }
    const FPRLobbySlot& Lobby = State()->Slots[Slot];
    const FString Marker = Slot == Controller->GetSlot() ? TEXT("> ") : TEXT("   ");
    FText Name = FText::FromString(Marker + Lobby.Name);
    if (Lobby.bBot && !Lobby.Name.StartsWith(TEXT("Bot"))) { Name = FText::Format(PR::Text(TEXT("Status.Away")), Name); }
    return FText::Format(FText::FromString(TEXT("{0}   {1}")), Name, Status);
}

FText SPRHud::WarningText() const
{
    if (!IsPlaying()) { return FText::GetEmpty(); }
    const PRSim::Snapshot& View = State()->GetView();
    if (View.Phase == PRSim::MatchPhase::Broken) { return PR::Text(TEXT("Hud.Collapsed")); }
    if (View.bCallout) { return PR::Text(TEXT("Hud.CalloutOpen")); }
    if (View.Event == PRSim::EventType::None) { return FText::GetEmpty(); }
    return PR::Text(UTF8_TO_TCHAR(PRSim::EventDirector::WarningKey(View.Event)));
}

FText SPRHud::PromptText() const
{
    if (!IsPlaying()) { return FText::GetEmpty(); }
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    const PRSim::NetPlayer* Player = Me();
    if (Player->Mode == PRSim::PlayerMode::Free && Player->Role == PRSim::PlayerRole::Carrier && Controller->GetNearbyGrip() >= 0 && State()->GetView().Phase != PRSim::MatchPhase::Broken)
    {
        return PR::Text(TEXT("Prompt.Grab"));
    }
    if (Settings && !Settings->bTutorial) { return FText::GetEmpty(); }
    const char* Key = PRSim::TutorialKey(State()->GetView(), Controller->GetSlot());
    return Key ? PR::Text(UTF8_TO_TCHAR(Key)) : FText::GetEmpty();
}

void SPRHud::Notify(const FText& Message, const FLinearColor& Color, float Seconds)
{
    Notice = Message;
    NoticeColor = Color;
    NoticeUntil = Now + Seconds;
}

void SPRHud::Caption(const FString& Key)
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    if (Settings && !Settings->bSoundCaptions) { return; }
    CaptionText = PR::Text(Key);
    CaptionUntil = Now + 2.2;
}

void SPRHud::OnCue(const FPRCue& Cue)
{
    using PRSim::CueType;
    const auto PlayerName = [this, &Cue]() { return State() && State()->Slots.IsValidIndex(Cue.A) ? FText::FromString(State()->Slots[Cue.A].Name) : FText::GetEmpty(); };
    switch (static_cast<CueType>(Cue.Type))
    {
    case CueType::CalloutStarted: Notify(FText::Format(PR::Text(TEXT("Notice.Callout")), PlayerName()), PR::WarnColor(), 1.4f); break;
    case CueType::CalloutSuccess: Notify(PR::Text(TEXT("Notice.CalloutSuccess")), PR::GoodColor(), 2.0f); break;
    case CueType::CalloutFailed: Notify(PR::Text(TEXT("Notice.CalloutFailed")), PR::DimColor(), 1.6f); break;
    case CueType::PlayerSlipped: Notify(FText::Format(PR::Text(TEXT("Notice.Slipped")), PlayerName()), PR::BadColor(), 2.0f); break;
    case CueType::PlayerSwept: Notify(FText::Format(PR::Text(TEXT("Notice.Swept")), PlayerName()), PR::BadColor(), 2.0f); break;
    case CueType::CheckpointReset: Notify(PR::Text(TEXT("Notice.Checkpoint")), PR::WarnColor(), 3.0f); break;
    case CueType::SnagReleased: Notify(PR::Text(TEXT("Notice.SnagReleased")), PR::GoodColor(), 2.0f); break;
    case CueType::SectionReached: Notify(PR::Text(UTF8_TO_TCHAR(PRSim::LevelMap::SectionKey(static_cast<PRSim::Section>(FMath::Clamp(static_cast<int32>(Cue.A), 0, PRSim::kSectionCount - 1))))), PR::TextColor(), 2.6f); break;
    case CueType::HouseImpact: Caption(TEXT("Caption.Impact")); break;
    case CueType::Interior:
        switch (static_cast<PRSim::InteriorEventType>(Cue.A))
        {
        case PRSim::InteriorEventType::ItemFell:
            Notify(FText::Format(PR::Text(TEXT("Notice.ItemFell")), PR::Text(UTF8_TO_TCHAR(PRSim::GetItemDef(FMath::Clamp(static_cast<int32>(Cue.B), 0, PRSim::kItemCount - 1)).Key))), PR::WarnColor(), 2.0f);
            Caption(TEXT("Caption.Crash"));
            break;
        case PRSim::InteriorEventType::GrandmaFell: Notify(PR::Text(TEXT("Notice.GrandmaFell")), PR::BadColor(), 2.6f); Caption(TEXT("Caption.GrandmaScream")); break;
        case PRSim::InteriorEventType::GrandmaRescued: Notify(PR::Text(TEXT("Notice.GrandmaRescued")), PR::GoodColor(), 2.0f); break;
        case PRSim::InteriorEventType::GrandmaPraise: Caption(TEXT("Caption.GrandmaPraise")); break;
        case PRSim::InteriorEventType::FireStarted: Notify(PR::Text(TEXT("Notice.Fire")), PR::BadColor(), 2.6f); break;
        case PRSim::InteriorEventType::FireOut: Notify(PR::Text(TEXT("Notice.FireOut")), PR::GoodColor(), 2.0f); break;
        default: break;
        }
        break;
    default: break;
    }
}
