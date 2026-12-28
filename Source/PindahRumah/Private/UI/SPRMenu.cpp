#include "UI/SPRMenu.h"

#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#include "Actors/PRAmbience.h"
#include "Framework/PRGameInstance.h"
#include "Framework/PRGameState.h"
#include "Framework/PRPlayerController.h"
#include "PRCommon.h"
#include "PRSim/PRSession.h"
#include "UI/PRStyle.h"

const APRGameState* SPRMenu::State() const { return Controller.IsValid() ? Controller->GetPRGameState() : nullptr; }
UPRGameInstance* SPRMenu::Game() const { return Controller.IsValid() ? Controller->GetGameInstance<UPRGameInstance>() : nullptr; }

void SPRMenu::Construct(const FArguments& InArgs)
{
    Controller = InArgs._Controller;
    SetVisibility(EVisibility::SelfHitTestInvisible);
    ChildSlot
    [
        SNew(SDPIScaler).DPIScale_Lambda([]() { return PR::HudScale(); }).Visibility(EVisibility::SelfHitTestInvisible)
        [
            SAssignNew(Holder, SBox).HAlign(HAlign_Fill).VAlign(VAlign_Fill).Visibility(EVisibility::SelfHitTestInvisible)
        ]
    ];
}

void SPRMenu::ShowPage(EPRPage Page)
{
    Base = Page;
    Open(Page);
}

void SPRMenu::Open(EPRPage Page)
{
    TSharedRef<SWidget> Content = SNullWidget::NullWidget;
    switch (Page)
    {
    case EPRPage::Loading: Content = BuildLoading(); break;
    case EPRPage::Main: Content = BuildMain(); break;
    case EPRPage::Multiplayer: Content = BuildMultiplayer(); break;
    case EPRPage::Lobby: Content = BuildLobby(); break;
    case EPRPage::Pause: Content = BuildPause(); break;
    case EPRPage::Settings: Content = BuildSettings(); break;
    case EPRPage::Results: Content = BuildResults(); break;
    default: break;
    }
    Holder->SetContent(Content);
}

TSharedRef<SWidget> SPRMenu::Title(const FString& Key, int32 Size)
{
    return SNew(STextBlock).Font(PR::Font(Size, true)).ColorAndOpacity(PR::TextColor()).Text_Lambda([Key]() { return PR::Text(Key); });
}

TSharedRef<SWidget> SPRMenu::Panel(TSharedRef<SWidget> Content, float Width)
{
    return SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(70.0f, 30.0f))
    [
        SNew(SBox).WidthOverride(Width)
        [
            SNew(SBorder).BorderImage(PR::PanelBrush()).Padding(FMargin(30.0f, 26.0f)) [ Content ]
        ]
    ];
}

TSharedRef<SWidget> SPRMenu::Button(const FString& Key, FAction Action, FCondition Enabled)
{
    return SNew(SBox).Padding(FMargin(0.0f, 4.0f))
    [
        SNew(SButton).ButtonStyle(PR::ButtonStyle()).HAlign(HAlign_Center)
        .IsEnabled_Lambda([Enabled]() { return !Enabled || Enabled(); })
        .OnClicked_Lambda([this, Action]()
        {
            APRAmbience::PlayUISound(Controller.IsValid() ? Controller->GetWorld() : nullptr, true);
            Action();
            return FReply::Handled();
        })
        [
            SNew(STextBlock).Font(PR::Font(15, true)).ColorAndOpacity(PR::TextColor()).Text_Lambda([Key]() { return PR::Text(Key); })
        ]
    ];
}

TSharedRef<SWidget> SPRMenu::Toggle(const FString& Key, FCondition Value, TFunction<void(bool)> Change, FCondition Enabled)
{
    return SNew(SBox).Padding(FMargin(0.0f, 5.0f))
    [
        SNew(SCheckBox)
        .IsEnabled_Lambda([Enabled]() { return !Enabled || Enabled(); })
        .IsChecked_Lambda([Value]() { return Value() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
        .OnCheckStateChanged_Lambda([Change](ECheckBoxState NewState) { Change(NewState == ECheckBoxState::Checked); })
        [
            SNew(STextBlock).Font(PR::Font(13)).ColorAndOpacity(PR::TextColor()).Margin(FMargin(8.0f, 0.0f)).Text_Lambda([Key]() { return PR::Text(Key); })
        ]
    ];
}

TSharedRef<SWidget> SPRMenu::SliderRow(const FString& Key, TFunction<float()> Value, TFunction<void(float)> Change, float Min, float Max)
{
    return SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(0.48f).VAlign(VAlign_Center)
        [
            SNew(STextBlock).Font(PR::Font(13)).ColorAndOpacity(PR::TextColor()).Text_Lambda([Key]() { return PR::Text(Key); })
        ]
        + SHorizontalBox::Slot().FillWidth(0.40f).VAlign(VAlign_Center).Padding(0.0f, 7.0f)
        [
            SNew(SSlider).MinValue(Min).MaxValue(Max).StepSize((Max - Min) / 20.0f).Value_Lambda([Value]() { return Value(); }).OnValueChanged_Lambda([Change](float New) { Change(New); })
        ]
        + SHorizontalBox::Slot().FillWidth(0.12f).VAlign(VAlign_Center).HAlign(HAlign_Right)
        [
            SNew(STextBlock).Font(PR::Font(12)).ColorAndOpacity(PR::DimColor()).Text_Lambda([Value]() { return FText::AsNumber(FMath::RoundToInt(Value() * 100.0f)); })
        ];
}

TSharedRef<SWidget> SPRMenu::BuildLoading()
{
    return SNew(SBorder).BorderImage(PR::WhiteBrush()).BorderBackgroundColor(FLinearColor(0.03f, 0.02f, 0.015f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Title(TEXT("Menu.Loading"), 28) ]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 14.0f)
        [
            SNew(STextBlock).Font(PR::Font(14)).ColorAndOpacity(PR::DimColor()).Text(PR::Text(FString::Printf(TEXT("Tip.%d"), FMath::RandRange(0, 3))))
        ]
    ];
}

TSharedRef<SWidget> SPRMenu::BuildMain()
{
    return Panel(SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ Title(TEXT("Game.Title"), 40) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 20.0f)
        [
            SNew(STextBlock).Font(PR::Font(13)).ColorAndOpacity(PR::WarnColor()).AutoWrapText(true).Text_Lambda([]() { return PR::Text(TEXT("Game.Tagline")); })
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock).Font(PR::Font(13, true)).ColorAndOpacity(PR::BadColor()).AutoWrapText(true)
            .Text_Lambda([this]() { return Game() ? Game()->LastError : FText::GetEmpty(); })
        ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Multiplayer"), [this]() { Open(EPRPage::Multiplayer); }) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Practice"), [this]() { if (Game()) { Game()->PracticeGame(); } }) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Settings"), [this]() { Open(EPRPage::Settings); }) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Quit"), [this]() { if (Controller.IsValid()) { UKismetSystemLibrary::QuitGame(Controller.Get(), Controller.Get(), EQuitPreference::Quit, false); } }) ],
        430.0f);
}

TSharedRef<SWidget> SPRMenu::BuildMultiplayer()
{
    UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    return Panel(SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f) [ Title(TEXT("Menu.Multiplayer"), 28) ]
        + SVerticalBox::Slot().AutoHeight() [ Title(TEXT("Menu.PlayerName"), 12) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 12.0f)
        [
            SNew(SEditableTextBox).Font(PR::Font(15)).Text(FText::FromString(Settings ? Settings->PlayerName : FString()))
            .OnTextCommitted_Lambda([](const FText& Text, ETextCommit::Type)
            {
                UPRGameUserSettings* Saved = UPRGameUserSettings::Get();
                const FString Name = Text.ToString().TrimStartAndEnd().Left(20);
                if (Saved && !Name.IsEmpty()) { Saved->PlayerName = Name; Saved->SaveSettings(); }
            })
        ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Host"), [this]() { if (Game()) { Game()->HostGame(); } }) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 14.0f, 0.0f, 0.0f) [ Title(TEXT("Menu.Address"), 12) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
        [
            SAssignNew(AddressBox, SEditableTextBox).Font(PR::Font(15)).HintText(FText::FromString(TEXT("192.168.1.10:7777")))
            .Text(FText::FromString(Settings ? Settings->LastServer : FString()))
        ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Join"), [this]() { if (Game() && AddressBox) { Game()->JoinGame(AddressBox->GetText().ToString()); } }) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            Button(TEXT("Menu.Rejoin"), [this]() { if (Game()) { Game()->RejoinGame(); } },
                []() { const UPRGameUserSettings* Saved = UPRGameUserSettings::Get(); return Saved && !Saved->LastServer.IsEmpty() && !Saved->LastToken.IsEmpty(); })
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock).Font(PR::Font(13, true)).ColorAndOpacity(PR::BadColor()).AutoWrapText(true).Text_Lambda([this]() { return Game() ? Game()->LastError : FText::GetEmpty(); })
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f) [ Button(TEXT("Menu.Back"), [this]() { Open(Base); }) ],
        460.0f);
}

TSharedRef<SWidget> SPRMenu::BuildLobbySlot(int32 Slot)
{
    const auto Get = [this, Slot]() -> const FPRLobbySlot* { const APRGameState* S = State(); return S && S->Slots.IsValidIndex(Slot) && S->Slots[Slot].bUsed ? &S->Slots[Slot] : nullptr; };
    return SNew(SBox).Padding(FMargin(0.0f, 3.0f))
    [
        SNew(SBorder).BorderImage(PR::CardBrush()).Padding(FMargin(12.0f, 7.0f))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(0.42f)
            [
                SNew(STextBlock).Font(PR::Font(14, true))
                .ColorAndOpacity_Lambda([Get]() { return FSlateColor(Get() ? PR::TextColor() : PR::DimColor()); })
                .Text_Lambda([Get]()
                {
                    const FPRLobbySlot* Info = Get();
                    if (!Info) { return PR::Text(TEXT("Lobby.Empty")); }
                    return Info->bHost ? FText::Format(PR::Text(TEXT("Lobby.HostName")), FText::FromString(Info->Name)) : FText::FromString(Info->Name);
                })
            ]
            + SHorizontalBox::Slot().FillWidth(0.28f)
            [
                SNew(STextBlock).Font(PR::Font(13)).ColorAndOpacity(PR::DimColor())
                .Text_Lambda([Get]() { return Get() ? PR::Text(FString::Printf(TEXT("Character.%d"), Get()->Character)) : FText::GetEmpty(); })
            ]
            + SHorizontalBox::Slot().FillWidth(0.30f)
            [
                SNew(STextBlock).Font(PR::Font(13))
                .ColorAndOpacity_Lambda([Get]() { return FSlateColor(Get() && Get()->bReady ? PR::GoodColor() : PR::WarnColor()); })
                .Text_Lambda([Get]()
                {
                    if (!Get()) { return FText::GetEmpty(); }
                    const FText Ready = PR::Text(Get()->bReady ? TEXT("Lobby.Ready") : TEXT("Lobby.NotReady"));
                    return Get()->bGuard ? FText::Format(PR::Text(TEXT("Lobby.WantsGuard")), Ready) : Ready;
                })
            ]
        ]
    ];
}

TSharedRef<SWidget> SPRMenu::BuildLobby()
{
    const auto Mine = [this]() -> const FPRLobbySlot* { const APRGameState* S = State(); const int32 Slot = Controller.IsValid() ? Controller->GetSlot() : -1; return S && S->Slots.IsValidIndex(Slot) ? &S->Slots[Slot] : nullptr; };
    const auto IsHost = [this]() { return Controller.IsValid() && Controller->IsHost(); };
    const auto NotReady = [Mine]() { return Mine() && !Mine()->bReady; };
    TSharedRef<SVerticalBox> Slots = SNew(SVerticalBox);
    for (int32 I = 0; I < PRSim::kMaxPlayers; ++I) { Slots->AddSlot().AutoHeight() [ BuildLobbySlot(I) ]; }

    TSharedRef<SHorizontalBox> Characters = SNew(SHorizontalBox);
    for (int32 I = 0; I < PRSim::kStarterCharacters; ++I)
    {
        const auto Taken = [this, I]() { const APRGameState* S = State(); return S && S->Slots.ContainsByPredicate([I](const FPRLobbySlot& Slot) { return Slot.bUsed && Slot.Character == I; }); };
        Characters->AddSlot().FillWidth(1.0f).Padding(2.0f)
        [
            SNew(SButton).ButtonStyle(PR::ButtonStyle()).ContentPadding(FMargin(-12.0f, 0.0f)).HAlign(HAlign_Center)
            .IsEnabled_Lambda([NotReady, Taken]() { return NotReady() && !Taken(); })
            .OnClicked_Lambda([this, I]() { if (Controller.IsValid()) { Controller->ServerSelectCharacter(static_cast<uint8>(I)); } return FReply::Handled(); })
            [
                SNew(STextBlock).Font(PR::Font(10)).ColorAndOpacity(PR::TextColor()).Text(PR::Text(FString::Printf(TEXT("Character.%d"), I)))
            ]
        ];
    }
    TSharedRef<SHorizontalBox> Tiers = SNew(SHorizontalBox);
    for (int32 I = 1; I <= 3; ++I)
    {
        Tiers->AddSlot().FillWidth(1.0f).Padding(2.0f)
        [
            SNew(SButton).ButtonStyle(PR::ButtonStyle()).HAlign(HAlign_Center)
            .IsEnabled_Lambda([this, IsHost, I]() { return IsHost() && State() && State()->Stage == EPRStage::Lobby && State()->UnlockedTier >= I; })
            .OnClicked_Lambda([this, I]() { if (Controller.IsValid()) { Controller->ServerSetTier(static_cast<uint8>(I)); } return FReply::Handled(); })
            [
                SNew(STextBlock).Font(PR::Font(12, true))
                .ColorAndOpacity_Lambda([this, I]() { return FSlateColor(State() && State()->Tier == I ? PR::WarnColor() : PR::DimColor()); })
                .Text(PR::Text(FString::Printf(TEXT("Tier.%d"), I)))
            ]
        ];
    }

    return Panel(SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ Title(TEXT("Lobby.Title"), 26) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 10.0f)
        [
            SNew(STextBlock).Font(PR::Font(13)).ColorAndOpacity(PR::WarnColor()).AutoWrapText(true)
            .Text_Lambda([this]()
            {
                const APRGameState* S = State();
                if (!S) { return FText::GetEmpty(); }
                if (S->Stage == EPRStage::Countdown) { return FText::Format(PR::Text(TEXT("Lobby.Countdown")), FText::AsNumber(FMath::RoundToInt(S->Countdown))); }
                int32 Count = 0;
                for (const FPRLobbySlot& Slot : S->Slots) { Count += Slot.bUsed ? 1 : 0; }
                if (Count < PRSim::kMinPlayers && !S->bFillBots) { return FText::Format(PR::Text(TEXT("Lobby.NeedPlayers")), FText::AsNumber(PRSim::kMinPlayers - Count)); }
                return PR::Text(TEXT("Lobby.Hint"));
            })
        ]
        + SVerticalBox::Slot().AutoHeight() [ Slots ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 2.0f) [ Title(TEXT("Lobby.Character"), 12) ]
        + SVerticalBox::Slot().AutoHeight() [ Characters ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 2.0f) [ Title(TEXT("Lobby.Tier"), 12) ]
        + SVerticalBox::Slot().AutoHeight() [ Tiers ]
        + SVerticalBox::Slot().AutoHeight() [ Toggle(TEXT("Lobby.GuardToggle"), [Mine]() { return Mine() && Mine()->bGuard; }, [this](bool bOn) { if (Controller.IsValid()) { Controller->ServerSetWantsGuard(bOn); } }) ]
        + SVerticalBox::Slot().AutoHeight() [ Toggle(TEXT("Lobby.Bots"), [this]() { return State() && State()->bFillBots; }, [this](bool bOn) { if (Controller.IsValid()) { Controller->ServerSetFillBots(bOn); } }, IsHost) ]
        + SVerticalBox::Slot().AutoHeight() [ Toggle(TEXT("Lobby.ReadyToggle"), [Mine]() { return Mine() && Mine()->bReady; }, [this](bool bOn) { if (Controller.IsValid()) { Controller->ServerSetReady(bOn); } }) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Lobby.Start"), [this]() { if (Controller.IsValid()) { Controller->ServerRequestStart(); } }, IsHost) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Leave"), [this]() { if (Game()) { Game()->LeaveGame(); } }) ],
        640.0f);
}

TSharedRef<SWidget> SPRMenu::BuildPause()
{
    return Panel(SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ Title(TEXT("Menu.Pause"), 28) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 14.0f)
        [
            SNew(STextBlock).Font(PR::Font(12)).ColorAndOpacity(PR::DimColor()).AutoWrapText(true).Text(PR::Text(TEXT("Menu.PauseNote")))
        ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Resume"), [this]() { if (Controller.IsValid()) { Controller->SetPaused(false); } }) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Settings"), [this]() { Open(EPRPage::Settings); }) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Leave"), [this]() { if (Game()) { Game()->LeaveGame(); } }) ],
        420.0f);
}

TSharedRef<SWidget> SPRMenu::BuildSettings()
{
    // Setiap perubahan langsung terasa; penyimpanan ke berkas terjadi saat halaman ditutup.
    const auto Get = []() { return UPRGameUserSettings::Get(); };
    TSharedRef<SHorizontalBox> Quality = SNew(SHorizontalBox);
    static const TCHAR* const Names[] = {TEXT("Settings.Low"), TEXT("Settings.Medium"), TEXT("Settings.High")};
    for (int32 I = 0; I < 3; ++I)
    {
        Quality->AddSlot().FillWidth(1.0f).Padding(2.0f)
        [
            SNew(SButton).ButtonStyle(PR::ButtonStyle()).HAlign(HAlign_Center)
            .OnClicked_Lambda([Get, I]() { if (UPRGameUserSettings* S = Get()) { S->SetOverallScalabilityLevel(I); S->ApplyNonResolutionSettings(); } return FReply::Handled(); })
            [
                SNew(STextBlock).Font(PR::Font(12, true)).Text(PR::Text(Names[I]))
                .ColorAndOpacity_Lambda([Get, I]() { return FSlateColor(Get() && Get()->GetOverallScalabilityLevel() == I ? PR::WarnColor() : PR::DimColor()); })
            ]
        ];
    }
    const auto Slide = [this, Get](const TCHAR* Key, float UPRGameUserSettings::* Field, float Min, float Max)
    {
        return SliderRow(Key, [Get, Field]() { return Get() ? Get()->*Field : 0.0f; }, [Get, Field](float Value) { if (Get()) { Get()->*Field = Value; } }, Min, Max);
    };
    const auto Check = [this, Get](const TCHAR* Key, bool UPRGameUserSettings::* Field)
    {
        return Toggle(Key, [Get, Field]() { return Get() && Get()->*Field; }, [Get, Field](bool bOn) { if (Get()) { Get()->*Field = bOn; } });
    };
    return Panel(SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f) [ Title(TEXT("Menu.Settings"), 28) ]
        + SVerticalBox::Slot().AutoHeight() [ Title(TEXT("Settings.Quality"), 12) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f) [ Quality ]
        + SVerticalBox::Slot().AutoHeight() [ Slide(TEXT("Settings.Volume"), &UPRGameUserSettings::MasterVolume, 0.0f, 1.0f) ]
        + SVerticalBox::Slot().AutoHeight() [ Slide(TEXT("Settings.Music"), &UPRGameUserSettings::MusicVolume, 0.0f, 1.0f) ]
        + SVerticalBox::Slot().AutoHeight() [ Slide(TEXT("Settings.Look"), &UPRGameUserSettings::LookSensitivity, 0.2f, 3.0f) ]
        + SVerticalBox::Slot().AutoHeight() [ Slide(TEXT("Settings.HudScale"), &UPRGameUserSettings::HudScale, 0.75f, 1.6f) ]
        + SVerticalBox::Slot().AutoHeight() [ Slide(TEXT("Settings.CameraMotion"), &UPRGameUserSettings::CameraMotion, 0.0f, 1.0f) ]
        + SVerticalBox::Slot().AutoHeight() [ Check(TEXT("Settings.ColorSafe"), &UPRGameUserSettings::bColorSafe) ]
        + SVerticalBox::Slot().AutoHeight() [ Check(TEXT("Settings.Captions"), &UPRGameUserSettings::bSoundCaptions) ]
        + SVerticalBox::Slot().AutoHeight() [ Check(TEXT("Settings.Tutorial"), &UPRGameUserSettings::bTutorial) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            Toggle(TEXT("Settings.English"), [Get]() { return Get() && Get()->Language == TEXT("en"); }, [Get](bool bOn) { if (Get()) { Get()->Language = bOn ? TEXT("en") : TEXT("id"); } })
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f) [ Button(TEXT("Menu.Back"), [this, Get]() { if (Get()) { Get()->SaveSettings(); } Open(Base); }) ],
        520.0f);
}

TSharedRef<SWidget> SPRMenu::BuildResults()
{
    const auto Row = [this](const TCHAR* Key, int32 FPRScore::* Field)
    {
        return SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 3.0f) [ SNew(STextBlock).Font(PR::Font(15)).ColorAndOpacity(PR::TextColor()).Text(PR::Text(Key)) ]
            + SHorizontalBox::Slot().AutoWidth() [ SNew(STextBlock).Font(PR::Font(15, true)).ColorAndOpacity(PR::TextColor()).Text_Lambda([this, Field]() { return FText::AsNumber(State() ? State()->Score.*Field : 0); }) ];
    };
    const auto IsHost = [this]() { return Controller.IsValid() && Controller->IsHost(); };
    return Panel(SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight() [ Title(TEXT("Results.Title"), 28) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 12.0f)
        [
            SNew(STextBlock).Font(PR::Font(22, true)).ColorAndOpacity(PR::WarnColor())
            .Text_Lambda([this]() { const int32 Stars = State() ? State()->Score.Stars : 0; return FText::Format(PR::Text(TEXT("Results.Stars")), FText::AsNumber(Stars), FText::AsTimespan(FTimespan::FromSeconds(State() ? FMath::FloorToDouble(State()->Score.Seconds) : 0.0))); })
        ]
        + SVerticalBox::Slot().AutoHeight() [ Row(TEXT("Results.Time"), &FPRScore::Time) ]
        + SVerticalBox::Slot().AutoHeight() [ Row(TEXT("Results.House"), &FPRScore::House) ]
        + SVerticalBox::Slot().AutoHeight() [ Row(TEXT("Results.Furniture"), &FPRScore::Furniture) ]
        + SVerticalBox::Slot().AutoHeight() [ Row(TEXT("Results.Grandma"), &FPRScore::Grandma) ]
        + SVerticalBox::Slot().AutoHeight() [ Row(TEXT("Results.Teamwork"), &FPRScore::Teamwork) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f) [ Row(TEXT("Results.Total"), &FPRScore::Total) ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock).Font(PR::Font(14, true)).AutoWrapText(true)
            .ColorAndOpacity_Lambda([this]() { return FSlateColor(State() && State()->Score.bNextUnlocked ? PR::GoodColor() : PR::DimColor()); })
            .Text_Lambda([this]() { return PR::Text(State() && State()->Score.bNextUnlocked ? TEXT("Results.Unlocked") : TEXT("Results.TryAgain")); })
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f) [ Button(TEXT("Results.Lobby"), [this]() { if (Controller.IsValid()) { Controller->ServerRequestLobby(); } }, IsHost) ]
        + SVerticalBox::Slot().AutoHeight() [ Button(TEXT("Menu.Leave"), [this]() { if (Game()) { Game()->LeaveGame(); } }) ],
        480.0f);
}
