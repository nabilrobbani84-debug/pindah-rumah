#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class APRGameState;
class APRPlayerController;
class SBox;
class SEditableTextBox;
class UPRGameInstance;

enum class EPRPage : uint8 { None, Loading, Main, Multiplayer, Lobby, Pause, Settings, Results };

// Semua halaman menu. APRPlayerController memilih halaman utama; Multiplayer dan Settings dibuka dari dalam.
class SPRMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPRMenu) {}
        SLATE_ARGUMENT(TWeakObjectPtr<APRPlayerController>, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void ShowPage(EPRPage Page);
    virtual bool SupportsKeyboardFocus() const override { return true; }

private:
    using FAction = TFunction<void()>;
    using FCondition = TFunction<bool()>;

    void Open(EPRPage Page);
    const APRGameState* State() const;
    UPRGameInstance* Game() const;

    TSharedRef<SWidget> Button(const FString& Key, FAction Action, FCondition Enabled = nullptr);
    TSharedRef<SWidget> Toggle(const FString& Key, FCondition Value, TFunction<void(bool)> Change, FCondition Enabled = nullptr);
    TSharedRef<SWidget> SliderRow(const FString& Key, TFunction<float()> Value, TFunction<void(float)> Change, float Min, float Max);
    TSharedRef<SWidget> Title(const FString& Key, int32 Size);
    TSharedRef<SWidget> Panel(TSharedRef<SWidget> Content, float Width);

    TSharedRef<SWidget> BuildMain();
    TSharedRef<SWidget> BuildMultiplayer();
    TSharedRef<SWidget> BuildLobby();
    TSharedRef<SWidget> BuildLobbySlot(int32 Slot);
    TSharedRef<SWidget> BuildPause();
    TSharedRef<SWidget> BuildSettings();
    TSharedRef<SWidget> BuildResults();
    TSharedRef<SWidget> BuildLoading();

    TWeakObjectPtr<APRPlayerController> Controller;
    TSharedPtr<SBox> Holder;
    TSharedPtr<SEditableTextBox> AddressBox;
    EPRPage Base = EPRPage::None;
};
