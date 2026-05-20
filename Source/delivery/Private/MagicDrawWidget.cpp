#include "MagicDrawWidget.h"

#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"

namespace
{
    struct FDrawPointBounds
    {
        FVector2D Min = FVector2D::ZeroVector;
        FVector2D Max = FVector2D::ZeroVector;

        FVector2D GetSize() const
        {
            return Max - Min;
        }

        float GetMaxDimension() const
        {
            const FVector2D Size = GetSize();
            return FMath::Max(Size.X, Size.Y);
        }
    };

    FDrawPointBounds CalculatePointBounds(const TArray<FVector2D>& Points)
    {
        FDrawPointBounds Bounds;
        if (Points.Num() == 0)
        {
            return Bounds;
        }

        Bounds.Min = Points[0];
        Bounds.Max = Points[0];

        for (const FVector2D& Point : Points)
        {
            Bounds.Min.X = FMath::Min(Bounds.Min.X, Point.X);
            Bounds.Min.Y = FMath::Min(Bounds.Min.Y, Point.Y);
            Bounds.Max.X = FMath::Max(Bounds.Max.X, Point.X);
            Bounds.Max.Y = FMath::Max(Bounds.Max.Y, Point.Y);
        }

        return Bounds;
    }

    float CalculatePathLength(const TArray<FVector2D>& Points)
    {
        float Length = 0.0f;

        for (int32 Index = 1; Index < Points.Num(); ++Index)
        {
            Length += FVector2D::Distance(Points[Index - 1], Points[Index]);
        }

        return Length;
    }

    float CalculatePolygonArea(const TArray<FVector2D>& Points)
    {
        if (Points.Num() < 3)
        {
            return 0.0f;
        }

        float Area = 0.0f;

        for (int32 Index = 0; Index < Points.Num(); ++Index)
        {
            const FVector2D& CurrentPoint = Points[Index];
            const FVector2D& NextPoint = Points[(Index + 1) % Points.Num()];
            Area += CurrentPoint.X * NextPoint.Y - NextPoint.X * CurrentPoint.Y;
        }

        return FMath::Abs(Area) * 0.5f;
    }

    float CalculateDistanceToSegment(const FVector2D& Point, const FVector2D& SegmentStart, const FVector2D& SegmentEnd)
    {
        const FVector2D Segment = SegmentEnd - SegmentStart;
        const float SegmentLengthSquared = Segment.SizeSquared();

        if (SegmentLengthSquared <= UE_SMALL_NUMBER)
        {
            return FVector2D::Distance(Point, SegmentStart);
        }

        const float Alpha = FMath::Clamp(FVector2D::DotProduct(Point - SegmentStart, Segment) / SegmentLengthSquared, 0.0f, 1.0f);
        const FVector2D ClosestPoint = SegmentStart + Segment * Alpha;

        return FVector2D::Distance(Point, ClosestPoint);
    }

    void SimplifyPointsRecursive(
        const TArray<FVector2D>& SourcePoints,
        int32 StartIndex,
        int32 EndIndex,
        float Tolerance,
        TArray<FVector2D>& OutPoints
    )
    {
        if (EndIndex <= StartIndex + 1)
        {
            return;
        }

        float MaxDistance = 0.0f;
        int32 MaxDistanceIndex = StartIndex;

        for (int32 Index = StartIndex + 1; Index < EndIndex; ++Index)
        {
            const float Distance = CalculateDistanceToSegment(
                SourcePoints[Index],
                SourcePoints[StartIndex],
                SourcePoints[EndIndex]
            );

            if (Distance > MaxDistance)
            {
                MaxDistance = Distance;
                MaxDistanceIndex = Index;
            }
        }

        if (MaxDistance <= Tolerance)
        {
            return;
        }

        SimplifyPointsRecursive(SourcePoints, StartIndex, MaxDistanceIndex, Tolerance, OutPoints);
        OutPoints.Add(SourcePoints[MaxDistanceIndex]);
        SimplifyPointsRecursive(SourcePoints, MaxDistanceIndex, EndIndex, Tolerance, OutPoints);
    }

    TArray<FVector2D> SimplifyDrawPoints(const TArray<FVector2D>& SourcePoints, float Tolerance)
    {
        TArray<FVector2D> SimplifiedPoints;

        if (SourcePoints.Num() == 0)
        {
            return SimplifiedPoints;
        }

        SimplifiedPoints.Add(SourcePoints[0]);
        SimplifyPointsRecursive(SourcePoints, 0, SourcePoints.Num() - 1, Tolerance, SimplifiedPoints);

        if (SourcePoints.Num() > 1)
        {
            SimplifiedPoints.Add(SourcePoints.Last());
        }

        return SimplifiedPoints;
    }

    int32 CountMeaningfulCorners(const TArray<FVector2D>& Points, bool bIsClosedShape)
    {
        if (Points.Num() < 3)
        {
            return 0;
        }

        int32 CornerCount = 0;
        const int32 PointCount = Points.Num();
        const int32 StartIndex = bIsClosedShape ? 0 : 1;
        const int32 EndIndex = bIsClosedShape ? PointCount : PointCount - 1;

        for (int32 Index = StartIndex; Index < EndIndex; ++Index)
        {
            const FVector2D& PreviousPoint = Points[(Index - 1 + PointCount) % PointCount];
            const FVector2D& CurrentPoint = Points[Index % PointCount];
            const FVector2D& NextPoint = Points[(Index + 1) % PointCount];

            const FVector2D PreviousDirection = (CurrentPoint - PreviousPoint).GetSafeNormal();
            const FVector2D NextDirection = (NextPoint - CurrentPoint).GetSafeNormal();

            if (PreviousDirection.IsNearlyZero() || NextDirection.IsNearlyZero())
            {
                continue;
            }

            const float Dot = FVector2D::DotProduct(PreviousDirection, NextDirection);
            const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.0f, 1.0f)));

            if (AngleDegrees >= 35.0f)
            {
                ++CornerCount;
            }
        }

        return CornerCount;
    }
}

UMagicDrawWidget::UMagicDrawWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bIsFocusable = false;
}

void UMagicDrawWidget::ClearDrawPoints()
{
    DrawPoints.Reset();
    Invalidate(EInvalidateWidgetReason::Paint);
}

const TArray<FVector2D>& UMagicDrawWidget::GetDrawPoints() const
{
    return DrawPoints;
}

int32 UMagicDrawWidget::NativePaint(
    const FPaintArgs& Args,
    const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect,
    FSlateWindowElementList& OutDrawElements,
    int32 LayerId,
    const FWidgetStyle& InWidgetStyle,
    bool bParentEnabled
) const
{
    const int32 CurrentLayerId = Super::NativePaint(
        Args,
        AllottedGeometry,
        MyCullingRect,
        OutDrawElements,
        LayerId,
        InWidgetStyle,
        bParentEnabled
    );

    if (DrawPoints.Num() < 2)
    {
        return CurrentLayerId;
    }

    FSlateDrawElement::MakeLines(
        OutDrawElements,
        CurrentLayerId + 1,
        AllottedGeometry.ToPaintGeometry(),
        DrawPoints,
        ESlateDrawEffect::None,
        LineColor,
        true,
        LineThickness
    );

    return CurrentLayerId + 1;
}

FReply UMagicDrawWidget::NativeOnMouseButtonDown(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent
)
{
    if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
    {
        return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
    }

    bIsDrawing = true;
    ClearDrawPoints();
    AddDrawPoint(InGeometry, InMouseEvent);

    return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply UMagicDrawWidget::NativeOnMouseMove(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent
)
{
    if (!bIsDrawing)
    {
        return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
    }

    AddDrawPoint(InGeometry, InMouseEvent);

    return FReply::Handled();
}

FReply UMagicDrawWidget::NativeOnMouseButtonUp(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent
)
{
    if (!bIsDrawing || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
    {
        return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
    }

    AddDrawPoint(InGeometry, InMouseEvent);
    bIsDrawing = false;

    return FReply::Handled().ReleaseMouseCapture();
}

void UMagicDrawWidget::AddDrawPoint(
    const FGeometry& Geometry,
    const FPointerEvent& MouseEvent
)
{
    const FVector2D LocalPosition =
        Geometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());

    if (DrawPoints.Num() > 0)
    {
        const float Distance = FVector2D::Distance(DrawPoints.Last(), LocalPosition);

        if (Distance < MinPointDistance)
        {
            return;
        }
    }

    DrawPoints.Add(LocalPosition);
    Invalidate(EInvalidateWidgetReason::Paint);
}

FString UMagicDrawWidget::AnalyzeDrawShape() const
{
    if (DrawPoints.Num() < 6)
    {
        return TEXT("Too Few Points");
    }

    const FDrawPointBounds Bounds = CalculatePointBounds(DrawPoints);
    const FVector2D Size = Bounds.GetSize();
    const float Width = Size.X;
    const float Height = Size.Y;
    const float MaxDimension = Bounds.GetMaxDimension();

    if (MaxDimension < 30.0f)
    {
        return TEXT("Too Small");
    }

    const float StartEndDistance = FVector2D::Distance(DrawPoints[0], DrawPoints.Last());
    const float CloseThreshold = MaxDimension * 0.28f;
    const bool bIsClosedShape = StartEndDistance <= CloseThreshold;
    const float TotalLength = CalculatePathLength(DrawPoints);
    const float DirectDistance = FVector2D::Distance(DrawPoints[0], DrawPoints.Last());

    if (!bIsClosedShape && DirectDistance > 0.0f)
    {
        const float Straightness = DirectDistance / FMath::Max(TotalLength, 1.0f);
        const float AspectRatio = Width / FMath::Max(Height, 1.0f);

        if (Straightness >= 0.88f || AspectRatio > 4.0f || AspectRatio < 0.25f)
        {
            return TEXT("Line");
        }
    }

    const float SimplifyTolerance = FMath::Clamp(MaxDimension * 0.08f, 8.0f, 28.0f);
    TArray<FVector2D> SimplifiedPoints = SimplifyDrawPoints(DrawPoints, SimplifyTolerance);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("Magic Draw Analyze: Raw=%d Simplified=%d Closed=%s Length=%.1f StartEnd=%.1f"),
        DrawPoints.Num(),
        SimplifiedPoints.Num(),
        bIsClosedShape ? TEXT("true") : TEXT("false"),
        TotalLength,
        StartEndDistance
    );

    if (bIsClosedShape)
    {
        if (SimplifiedPoints.Num() > 1 && FVector2D::Distance(SimplifiedPoints[0], SimplifiedPoints.Last()) <= CloseThreshold)
        {
            SimplifiedPoints.RemoveAt(SimplifiedPoints.Num() - 1);
        }

        const float Area = CalculatePolygonArea(DrawPoints);
        const float ClosedPerimeter = TotalLength + StartEndDistance;
        const float Circularity = ClosedPerimeter > UE_SMALL_NUMBER
            ? 4.0f * UE_PI * Area / FMath::Square(ClosedPerimeter)
            : 0.0f;
        const int32 CornerCount = CountMeaningfulCorners(SimplifiedPoints, true);

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Magic Draw Closed: Area=%.1f Circularity=%.2f Corners=%d"),
            Area,
            Circularity,
            CornerCount
        );

        if (Circularity >= 0.62f && CornerCount >= 5)
        {
            return TEXT("Circle");
        }

        if (CornerCount == 3 || SimplifiedPoints.Num() == 3)
        {
            return TEXT("Triangle");
        }

        if (CornerCount == 4 || SimplifiedPoints.Num() == 4)
        {
            return TEXT("Rectangle");
        }

        if (Circularity >= 0.50f)
        {
            return TEXT("Circle");
        }

        return TEXT("Closed Magic Circle");
    }

    const int32 CornerCount = CountMeaningfulCorners(SimplifiedPoints, false);
    const float DetourRatio = DirectDistance > 0.0f ? TotalLength / DirectDistance : 0.0f;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("Magic Draw Open: Corners=%d DetourRatio=%.2f"),
        CornerCount,
        DetourRatio
    );

    if (CornerCount >= 2 && DetourRatio >= 1.20f)
    {
        return TEXT("Lightning");
    }

    const float AspectRatio = Width / FMath::Max(Height, 1.0f);

    if (AspectRatio > 3.0f || AspectRatio < 0.33f)
    {
        return TEXT("Line");
    }

    return TEXT("Unknown Shape");
}

EMagicSpellType UMagicDrawWidget::AnalyzeMagicSpell() const
{
    const FString ShapeName = AnalyzeDrawShape();

    UE_LOG(LogTemp, Warning, TEXT("Detected Shape: %s"), *ShapeName);

    if (ShapeName == TEXT("Circle"))
    {
        return EMagicSpellType::Fire;
    }

    if (ShapeName == TEXT("Lightning"))
    {
        return EMagicSpellType::Lightning;
    }

    if (ShapeName == TEXT("Triangle"))
    {
        return EMagicSpellType::Water;
    }

    if (ShapeName == TEXT("Closed Magic Circle"))
    {
        return EMagicSpellType::Fire;
    }

    if (ShapeName == TEXT("Unknown Shape"))
    {
        return EMagicSpellType::Fire;
    }

    return EMagicSpellType::None;
}
