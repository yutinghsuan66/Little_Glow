#include "LGDotCursorWidget.h"
#include "Components/Image.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"

void ULGDotCursorWidget::NativeConstruct()
{
    Super::NativeConstruct();
    Points.Reset();
    TrailImages.Reset();
    bHasPosition = false;
    for (int32 Index = 0; Index < 48; ++Index)
    {
        if (UImage* Image = Cast<UImage>(GetWidgetFromName(FName(*FString::Printf(TEXT("TrailDot_%02d"), Index)))))
        {
            Image->SetRenderOpacity(0.0f);
            TrailImages.Add(Image);
        }
    }
    SetVisibility(ESlateVisibility::HitTestInvisible);
    ForceVolatile(true);
}

void ULGDotCursorWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    if (!FSlateApplication::IsInitialized()) return;
    
    const double Now = FPlatformTime::Seconds();
    const FVector2D Current = FSlateApplication::Get().GetCursorPos();
    const float Scale = FMath::Max(0.01f, Geometry.GetAccumulatedLayoutTransform().GetScale());
    if (!bHasPosition || Now - LastTickTime > 0.15 || FVector2D::Distance(Current, LastPosition) > 1000.0 * Scale)
    {
        Points.Reset();
        LastPosition = Current;
        bHasPosition = true;
    }
    const FVector2D Delta = Current - LastPosition;
    const double Distance = Delta.Size();
    const double Spacing = FMath::Max(1.0f, TrailSpacing) * Scale;
    if (Distance >= Spacing)
    {
        const int32 Count = FMath::Min(TrailImages.Num(), FMath::FloorToInt(Distance / Spacing));
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const double Fraction = double(Index + 1) / Count;
            Points.Add({LastPosition + Delta * Fraction, FMath::Lerp(LastTickTime, Now, Fraction)});
        }
        LastPosition = Current;
    }
    const double Duration = FMath::Max(0.05f, TrailDuration);
    Points.RemoveAll([Now, Duration](const FTrailPoint& Point) { return Now - Point.Time >= Duration; });
    if (Points.Num() > TrailImages.Num()) Points.RemoveAt(0, Points.Num() - TrailImages.Num());
    for (int32 Index = 0; Index < TrailImages.Num(); ++Index)
    {
        UImage* Image = TrailImages[Index];
        if (Index >= Points.Num()) { Image->SetRenderOpacity(0.0f); continue; }
        const FTrailPoint& Point = Points[Index];
        const float Life = FMath::Clamp(float(1.0 - (Now - Point.Time) / Duration), 0.0f, 1.0f);
        Image->SetRenderTranslation((Point.Position - Current) / Scale);
        Image->SetRenderScale(FVector2D(FMath::Lerp(0.25f, 0.8f, Life)));
        Image->SetRenderOpacity(TrailOpacity * Life * Life);
    }
    LastTickTime = Now;
}
