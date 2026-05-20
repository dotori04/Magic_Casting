#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Input/Reply.h"
#include "MagicSpellTypes.h"
#include "MagicDrawWidget.generated.h"


UCLASS()
class DELIVERY_API UMagicDrawWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UMagicDrawWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category = "Magic Draw")
    void ClearDrawPoints();

    UFUNCTION(BlueprintCallable, Category = "Magic Draw")
    const TArray<FVector2D>& GetDrawPoints() const;

    UFUNCTION(BlueprintCallable, Category = "Magic Draw")
    FString AnalyzeDrawShape() const;

    UFUNCTION(BlueprintCallable, Category = "Magic Draw")
    EMagicSpellType AnalyzeMagicSpell() const;



protected:
    virtual int32 NativePaint(
        const FPaintArgs& Args,
        const FGeometry& AllottedGeometry,
        const FSlateRect& MyCullingRect,
        FSlateWindowElementList& OutDrawElements,
        int32 LayerId,
        const FWidgetStyle& InWidgetStyle,
        bool bParentEnabled
    ) const override;

    virtual FReply NativeOnMouseButtonDown(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

    virtual FReply NativeOnMouseMove(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

    virtual FReply NativeOnMouseButtonUp(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

private:
    void AddDrawPoint(const FGeometry& Geometry, const FPointerEvent& MouseEvent);

private:
    UPROPERTY(EditAnywhere, Category = "Magic Draw")
    FLinearColor LineColor = FLinearColor(0.2f, 0.75f, 1.0f, 1.0f);

    UPROPERTY(EditAnywhere, Category = "Magic Draw")
    float LineThickness = 6.0f;

    UPROPERTY(EditAnywhere, Category = "Magic Draw")
    float MinPointDistance = 4.0f;

    UPROPERTY()
    TArray<FVector2D> DrawPoints;

    bool bIsDrawing = false;
};
