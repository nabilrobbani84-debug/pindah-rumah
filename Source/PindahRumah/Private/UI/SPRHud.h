#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

#include "Framework/PRNetTypes.h"
#include "PRSim/PRNet.h"

class APRGameState;
class APRPlayerController;
class SVerticalBox;

// Waterpas rumah: gelembung bergerak ke sisi yang lebih tinggi, cincin menandai batas aman dan kritis.
class SPRBalance : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPRBalance) {}
        SLATE_ARGUMENT(TWeakObjectPtr<APRPlayerController>, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs) { Controller = InArgs._Controller; }
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
        int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(132.0, 132.0); }

private:
    TWeakObjectPtr<APRPlayerController> Controller;
};

// HUD permainan. Seluruh isinya dibaca dari GameState tiap frame; tidak ada keadaan permainan yang disimpan di sini.
class SPRHud : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPRHud) {}
        SLATE_ARGUMENT(TWeakObjectPtr<APRPlayerController>, Controller)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual ~SPRHud() override;
    virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
    const APRGameState* State() const;
    const PRSim::NetPlayer* Me() const;
    bool IsPlaying() const;
    void OnCue(const FPRCue& Cue);
    void Notify(const FText& Message, const FLinearColor& Color, float Seconds);
    void Caption(const FString& Key);

    TSharedRef<SWidget> BuildObjective();
    TSharedRef<SWidget> BuildTeam();
    TSharedRef<SWidget> BuildStatus();
    TSharedRef<SWidget> BuildMeter(const FString& LabelKey, TFunction<float()> Value);

    FText ObjectiveText() const;
    FText BalanceText() const;
    FText PromptText() const;
    FText WarningText() const;
    FText RoleText() const;
    FText TeammateText(int32 Slot) const;

    TWeakObjectPtr<APRPlayerController> Controller;
    TWeakObjectPtr<APRGameState> BoundState;
    FText Notice;
    FLinearColor NoticeColor = FLinearColor::White;
    double NoticeUntil = 0.0;
    FText CaptionText;
    double CaptionUntil = 0.0;
    double Now = 0.0;
    FDelegateHandle CueHandle;
};
