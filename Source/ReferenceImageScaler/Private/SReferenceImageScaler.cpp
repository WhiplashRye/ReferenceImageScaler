#include "SReferenceImageScaler.h"

// Required for UE 5.x Slate widget type registration.
SLATE_IMPLEMENT_WIDGET(SImageInteractionPanel)
void SImageInteractionPanel::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer) {}

SLATE_IMPLEMENT_WIDGET(SReferenceImageScaler)
void SReferenceImageScaler::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer) {}

#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/Texture2D.h"
#include "Editor.h"
#include "GameFramework/Actor.h"
#include "Engine/Selection.h"

#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "ReferenceImageScaler"

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

// UE Plane basic shape is 100 x 100 cm at scale (1,1,1).
static constexpr float DefaultPlaneSizeCm = 100.0f;
// Drag-handle hit radius in local pixels.
static constexpr float PointHitRadiusPx = 14.0f;
// Drawn circle radius.
static constexpr float PointDrawRadiusPx = 8.0f;

// ---------------------------------------------------------------------------
// SImageInteractionPanel
// ---------------------------------------------------------------------------

void SImageInteractionPanel::Construct(const FArguments& InArgs)
{
	Texture          = InArgs._Texture;
	bLockHorizontal  = InArgs._bLockHorizontal;
	bLockVertical    = InArgs._bLockVertical;
	OnPointsChanged  = InArgs._OnPointsChanged;

	// SCompoundWidget requires ChildSlot to be set up.
	ChildSlot
	[
		SNullWidget::NullWidget
	];

	if (Texture && IsValid(Texture))
	{
		SetTexture(Texture);
	}
}

SImageInteractionPanel::~SImageInteractionPanel()
{
}

void SImageInteractionPanel::SetTexture(UTexture2D* InTexture)
{
	Texture = InTexture;
}

void SImageInteractionPanel::SetAxisLock(bool bHorizontal, bool bVertical)
{
	bLockHorizontal = bHorizontal;
	bLockVertical   = bVertical;

	if (bHasPointA && bHasPointB)
	{
		if (bLockHorizontal) PointB.Y = PointA.Y;
		if (bLockVertical)   PointB.X = PointA.X;
		OnPointsChanged.ExecuteIfBound(PointA, PointB);
	}
}

void SImageInteractionPanel::ResetPoints()
{
	bHasPointA         = false;
	bHasPointB         = false;
	DraggingPointIndex = -1;
	OnPointsChanged.ExecuteIfBound(PointA, PointB);
}

float SImageInteractionPanel::GetPixelDistance() const
{
	if (!bHasPointA || !bHasPointB || !Texture) return 0.0f;

	const float W = static_cast<float>(Texture->GetSizeX());
	const float H = static_cast<float>(Texture->GetSizeY());

	const FVector2D PixelDelta(
		(PointB.X - PointA.X) * W,
		(PointB.Y - PointA.Y) * H
	);
	return PixelDelta.Size();
}

float SImageInteractionPanel::GetNormalisedDistance() const
{
	if (!bHasPointA || !bHasPointB) return 0.0f;
	return (PointB - PointA).Size();
}

// --- Coordinate helpers ---------------------------------------------------

FVector2D SImageInteractionPanel::LocalToNormalised(FVector2D LocalPos) const
{
	if (CachedImageSize.X <= 0.0f || CachedImageSize.Y <= 0.0f)
		return FVector2D::ZeroVector;

	return (LocalPos - CachedImageOffset) / CachedImageSize;
}

FVector2D SImageInteractionPanel::NormalisedToLocal(FVector2D NormPos) const
{
	return CachedImageOffset + NormPos * CachedImageSize;
}

bool SImageInteractionPanel::IsInImageArea(FVector2D LocalPos) const
{
	return LocalPos.X >= CachedImageOffset.X
		&& LocalPos.X <= CachedImageOffset.X + CachedImageSize.X
		&& LocalPos.Y >= CachedImageOffset.Y
		&& LocalPos.Y <= CachedImageOffset.Y + CachedImageSize.Y;
}

bool SImageInteractionPanel::IsNearPoint(FVector2D LocalPos, FVector2D NormPoint) const
{
	return (LocalPos - NormalisedToLocal(NormPoint)).Size() < PointHitRadiusPx;
}

// --- Mouse events ---------------------------------------------------------

FReply SImageInteractionPanel::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		ResetPoints();
		return FReply::Handled();
	}

	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
		return FReply::Unhandled();

	if (!Texture || !IsValid(Texture))
		return FReply::Unhandled();

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());

	if (!IsInImageArea(LocalPos))
		return FReply::Unhandled();

	// Try to start dragging an existing point first.
	if (bHasPointA && IsNearPoint(LocalPos, PointA))
	{
		DraggingPointIndex = 0;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	if (bHasPointB && IsNearPoint(LocalPos, PointB))
	{
		DraggingPointIndex = 1;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	// Otherwise place the next point.
	const FVector2D NormPos = LocalToNormalised(LocalPos);

	if (!bHasPointA)
	{
		PointA     = NormPos;
		bHasPointA = true;
		OnPointsChanged.ExecuteIfBound(PointA, PointB);
		return FReply::Handled();
	}

	if (!bHasPointB)
	{
		FVector2D Constrained = NormPos;
		if (bLockHorizontal) Constrained.Y = PointA.Y;
		if (bLockVertical)   Constrained.X = PointA.X;
		PointB     = Constrained;
		bHasPointB = true;
		OnPointsChanged.ExecuteIfBound(PointA, PointB);
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply SImageInteractionPanel::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && DraggingPointIndex >= 0)
	{
		DraggingPointIndex = -1;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply SImageInteractionPanel::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (DraggingPointIndex < 0)
		return FReply::Unhandled();

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	FVector2D NormPos = LocalToNormalised(LocalPos);

	NormPos.X = FMath::Clamp(NormPos.X, 0.0f, 1.0f);
	NormPos.Y = FMath::Clamp(NormPos.Y, 0.0f, 1.0f);

	if (DraggingPointIndex == 0)
	{
		PointA = NormPos;
		if (bHasPointB)
		{
			if (bLockHorizontal) PointB.Y = PointA.Y;
			if (bLockVertical)   PointB.X = PointA.X;
		}
	}
	else
	{
		if (bLockHorizontal) NormPos.Y = PointA.Y;
		if (bLockVertical)   NormPos.X = PointA.X;
		PointB = NormPos;
	}

	OnPointsChanged.ExecuteIfBound(PointA, PointB);
	return FReply::Handled();
}

FCursorReply SImageInteractionPanel::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	if (DraggingPointIndex >= 0)
		return FCursorReply::Cursor(EMouseCursor::GrabHandClosed);

	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(CursorEvent.GetScreenSpacePosition());
	if (IsInImageArea(LocalPos))
	{
		if ((bHasPointA && IsNearPoint(LocalPos, PointA)) ||
		    (bHasPointB && IsNearPoint(LocalPos, PointB)))
		{
			return FCursorReply::Cursor(EMouseCursor::GrabHand);
		}
		if (!bHasPointA || !bHasPointB)
			return FCursorReply::Cursor(EMouseCursor::Crosshairs);
	}
	return FCursorReply::Unhandled();
}

// --- Drawing helpers -------------------------------------------------------

void SImageInteractionPanel::DrawCircle(FSlateWindowElementList& OutDrawElements, int32 LayerId,
                                        const FGeometry& Geometry, FVector2D CentreLocal,
                                        float Radius, FLinearColor Color, float Thickness) const
{
	const int32 Segments = 20;
	TArray<FVector2D> Points;
	Points.Reserve(Segments + 1);

	for (int32 i = 0; i <= Segments; i++)
	{
		const float Angle = 2.0f * PI * static_cast<float>(i) / static_cast<float>(Segments);
		Points.Add(CentreLocal + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
	}

	FSlateDrawElement::MakeLines(
		OutDrawElements, LayerId,
		Geometry.ToPaintGeometry(),
		Points,
		ESlateDrawEffect::None,
		Color,
		true,
		Thickness
	);
}

// --- OnPaint ---------------------------------------------------------------

int32 SImageInteractionPanel::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
                                      const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
                                      int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D WidgetSize = AllottedGeometry.GetLocalSize();

	// Background
	{
		static const FSlateBrush* BlackBrush = FCoreStyle::Get().GetBrush("BlackBrush");
		FSlateDrawElement::MakeBox(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(),
			BlackBrush,
			ESlateDrawEffect::None,
			FLinearColor(0.05f, 0.05f, 0.05f, 1.0f)
		);
	}
	LayerId++;

	// Image (letterbox / pillarbox)
	if (Texture && IsValid(Texture))
	{
		const float TexW = static_cast<float>(Texture->GetSizeX());
		const float TexH = static_cast<float>(Texture->GetSizeY());

		if (TexW > 0.0f && TexH > 0.0f)
		{
			const float TexAspect    = TexW / TexH;
			const float WidgetAspect = WidgetSize.X / FMath::Max(WidgetSize.Y, 1.0f);

			FVector2D DrawSize   = WidgetSize;
			FVector2D DrawOffset = FVector2D::ZeroVector;

			if (WidgetAspect > TexAspect)
			{
				DrawSize.X   = WidgetSize.Y * TexAspect;
				DrawOffset.X = (WidgetSize.X - DrawSize.X) * 0.5f;
			}
			else
			{
				DrawSize.Y   = WidgetSize.X / TexAspect;
				DrawOffset.Y = (WidgetSize.Y - DrawSize.Y) * 0.5f;
			}

			CachedImageOffset = DrawOffset;
			CachedImageSize   = DrawSize;

			// Build the brush locally each frame — avoids Slate memory layout issues
			// when FSlateBrush is stored as a widget member variable.
			FSlateBrush LocalBrush;
			LocalBrush.SetResourceObject(Texture);
			LocalBrush.ImageSize = FVector2D(TexW, TexH);

			FSlateDrawElement::MakeBox(
				OutDrawElements, LayerId,
				AllottedGeometry.ToPaintGeometry(DrawSize, FSlateLayoutTransform(DrawOffset)),
				&LocalBrush,
				ESlateDrawEffect::None,
				FLinearColor::White
			);
		}
	}
	else
	{
		FSlateDrawElement::MakeText(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(),
			FText::FromString(TEXT("<-- Select a Texture2D in Content Browser, then click Import")),
			FCoreStyle::Get().GetFontStyle("NormalText"),
			ESlateDrawEffect::None,
			FLinearColor(0.5f, 0.5f, 0.5f, 1.0f)
		);
	}
	LayerId++;

	// Instruction hint
	if (!bHasPointA || !bHasPointB)
	{
		const FString Hint = bHasPointA
			? TEXT("Click to place point B  (Right-click to reset)")
			: TEXT("Click to place point A");

		FSlateDrawElement::MakeText(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(
				FVector2D(WidgetSize.X, 24.0f),
				FSlateLayoutTransform(FVector2D(0.0f, WidgetSize.Y - 28.0f))
			),
			FText::FromString(Hint),
			FCoreStyle::Get().GetFontStyle("SmallText"),
			ESlateDrawEffect::None,
			FLinearColor(0.8f, 0.8f, 0.2f, 0.9f)
		);
	}
	LayerId++;

	// Line between points
	if (bHasPointA && bHasPointB)
	{
		const FVector2D LocalA = NormalisedToLocal(PointA);
		const FVector2D LocalB = NormalisedToLocal(PointB);

		TArray<FVector2D> LinePoints = { LocalA, LocalB };
		FSlateDrawElement::MakeLines(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(),
			LinePoints,
			ESlateDrawEffect::None,
			FLinearColor(1.0f, 0.9f, 0.0f, 1.0f),
			true,
			2.0f
		);
	}
	LayerId++;

	// Point A marker
	if (bHasPointA)
	{
		const FVector2D LocalA = NormalisedToLocal(PointA);
		const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeBox(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(
				FVector2D(6.0f, 6.0f),
				FSlateLayoutTransform(LocalA - FVector2D(3.0f, 3.0f))
			),
			WhiteBrush, ESlateDrawEffect::None,
			FLinearColor(0.0f, 0.7f, 1.0f, 1.0f)
		);
		LayerId++;
		DrawCircle(OutDrawElements, LayerId, AllottedGeometry, LocalA, PointDrawRadiusPx,
		           FLinearColor(0.0f, 0.7f, 1.0f, 1.0f), 2.0f);
		LayerId++;
		FSlateDrawElement::MakeText(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(
				FVector2D(20.0f, 18.0f),
				FSlateLayoutTransform(LocalA + FVector2D(PointDrawRadiusPx + 2.0f, -9.0f))
			),
			FText::FromString(TEXT("A")),
			FCoreStyle::Get().GetFontStyle("SmallText"),
			ESlateDrawEffect::None,
			FLinearColor(0.0f, 0.7f, 1.0f, 1.0f)
		);
		LayerId++;
	}

	// Point B marker
	if (bHasPointB)
	{
		const FVector2D LocalB = NormalisedToLocal(PointB);
		const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeBox(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(
				FVector2D(6.0f, 6.0f),
				FSlateLayoutTransform(LocalB - FVector2D(3.0f, 3.0f))
			),
			WhiteBrush, ESlateDrawEffect::None,
			FLinearColor(1.0f, 0.4f, 0.0f, 1.0f)
		);
		LayerId++;
		DrawCircle(OutDrawElements, LayerId, AllottedGeometry, LocalB, PointDrawRadiusPx,
		           FLinearColor(1.0f, 0.4f, 0.0f, 1.0f), 2.0f);
		LayerId++;
		FSlateDrawElement::MakeText(
			OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(
				FVector2D(20.0f, 18.0f),
				FSlateLayoutTransform(LocalB + FVector2D(PointDrawRadiusPx + 2.0f, -9.0f))
			),
			FText::FromString(TEXT("B")),
			FCoreStyle::Get().GetFontStyle("SmallText"),
			ESlateDrawEffect::None,
			FLinearColor(1.0f, 0.4f, 0.0f, 1.0f)
		);
		LayerId++;
	}

	return LayerId;
}

FVector2D SImageInteractionPanel::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(400.0f, 400.0f);
}

// ===========================================================================
// SReferenceImageScaler
// ===========================================================================

void SReferenceImageScaler::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(4.0f)
		[
			SNew(SSplitter)
			.Orientation(Orient_Horizontal)
			.ResizeMode(ESplitterResizeMode::Fill)

			// Left: image interaction panel
			+ SSplitter::Slot()
			.Value(0.65f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("ToolPanel.DarkGroupBorder"))
				.Padding(2.0f)
				[
					SAssignNew(ImagePanel, SImageInteractionPanel)
					.bLockHorizontal(false)
					.bLockVertical(false)
					.OnPointsChanged(
						SImageInteractionPanel::FOnPointsChanged::CreateRaw(
							this, &SReferenceImageScaler::OnPointsChanged))
				]
			]

			// Right: controls
			+ SSplitter::Slot()
			.Value(0.35f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
				.Padding(FMargin(8.0f))
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SNew(SVerticalBox)

						// Section: texture
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SectionTexture", "Reference Texture"))
							.Font(FAppStyle::GetFontStyle("NormalText.Important"))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
						[
							SNew(STextBlock)
							.Text_Raw(this, &SReferenceImageScaler::GetTextureNameText)
							.ColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(SButton)
							.Text(LOCTEXT("PickBtn", "Import Selected Texture from Content Browser"))
							.ToolTipText(LOCTEXT("PickBtnTip", "First select a Texture2D in Content Browser, then click this button."))
							.HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateLambda([this]() -> FReply
							{
								OnPickTextureFromContentBrowser();
								return FReply::Handled();
							}))
						]

						// Section: axis lock
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SectionAxis", "Axis Lock"))
							.Font(FAppStyle::GetFontStyle("NormalText.Important"))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
						[
							SNew(SCheckBox)
							.IsChecked_Lambda([this]() { return bLockHorizontal ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
							.OnCheckStateChanged_Raw(this, &SReferenceImageScaler::OnAxisLockHChanged)
							[
								SNew(STextBlock).Text(LOCTEXT("LockH", "Horizontal (A and B share same Y)"))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(SCheckBox)
							.IsChecked_Lambda([this]() { return bLockVertical ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
							.OnCheckStateChanged_Raw(this, &SReferenceImageScaler::OnAxisLockVChanged)
							[
								SNew(STextBlock).Text(LOCTEXT("LockV", "Vertical (A and B share same X)"))
							]
						]

						// Section: measurements
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SectionMeasure", "Measurement"))
							.Font(FAppStyle::GetFontStyle("NormalText.Important"))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text(LOCTEXT("LblPx", "Pixel distance:")) ]
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text_Raw(this, &SReferenceImageScaler::GetPixelDistText) ]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text(LOCTEXT("LblNorm", "Normalised distance:")) ]
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text_Raw(this, &SReferenceImageScaler::GetNormDistText) ]
						]

						// Section: target distance
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SectionDist", "Target Real-World Length (cm)"))
							.Font(FAppStyle::GetFontStyle("NormalText.Important"))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
						[
							SNew(SNumericEntryBox<float>)
							.Value_Lambda([this]() -> TOptional<float> { return RealWorldDistanceCm; })
							.OnValueChanged_Raw(this, &SReferenceImageScaler::OnDistanceValueChanged)
							.OnValueCommitted_Raw(this, &SReferenceImageScaler::OnDistanceValueCommitted)
							.MinValue(0.1f)
							.AllowSpin(true)
							.Delta(10.0f)
							.MinDesiredValueWidth(80.0f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("DistHint", "1000 cm = 10 m  (UE default unit: cm)"))
							.Font(FCoreStyle::Get().GetFontStyle("SmallText"))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
						]

						// Section: preview
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("SectionPreview", "Scale Preview"))
							.Font(FAppStyle::GetFontStyle("NormalText.Important"))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text(LOCTEXT("LblScale", "Required scale:")) ]
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text_Raw(this, &SReferenceImageScaler::GetScalePreviewText) ]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text(LOCTEXT("LblPlaneSize", "Plane size:")) ]
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[ SNew(STextBlock).Text_Raw(this, &SReferenceImageScaler::GetPlaneSizeText) ]
						]

						// Divider
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
						[
							SNew(SSeparator)
						]

						// Buttons
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
						[
							SNew(SButton)
							.Text(LOCTEXT("ConfirmBtn", "Apply to Selected Actor"))
							.HAlign(HAlign_Center)
							.IsEnabled_Raw(this, &SReferenceImageScaler::CanConfirm)
							.ButtonColorAndOpacity(FLinearColor(0.1f, 0.4f, 0.1f, 1.0f))
							.OnClicked_Raw(this, &SReferenceImageScaler::OnConfirmClicked)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
						[
							SNew(SButton)
							.Text(LOCTEXT("ResetBtn", "Reset Points"))
							.HAlign(HAlign_Center)
							.OnClicked_Raw(this, &SReferenceImageScaler::OnResetPointsClicked)
						]

						// Status
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBorder)
							.BorderImage(FAppStyle::GetBrush("ToolPanel.DarkGroupBorder"))
							.Padding(FMargin(6.0f))
							[
								SNew(STextBlock)
								.Text_Raw(this, &SReferenceImageScaler::GetStatusText)
								.ColorAndOpacity_Raw(this, &SReferenceImageScaler::GetStatusColor)
								.AutoWrapText(true)
							]
						]

						// Usage hint
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("UsageHint",
								"How to use:\n"
								"1. Select a Texture2D in Content Browser, click Import\n"
								"2. Left-click image to place point A, then point B\n"
								"3. Both points can be dragged to adjust\n"
								"4. Right-click image to reset points\n"
								"5. Enter the real-world length for the A-B segment\n"
								"6. Select the reference plane Actor in the viewport\n"
								"7. Click Apply (supports Ctrl+Z undo)\n\n"
								"Note: designed for 100x100 cm basic plane mesh\n"
								"(/Engine/BasicShapes/Plane)"
							))
							.Font(FCoreStyle::Get().GetFontStyle("SmallText"))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.45f, 0.45f, 0.45f)))
							.AutoWrapText(true)
						]
					]
				]
			]
		]
	];
}

// ---------------------------------------------------------------------------
// Callbacks
// ---------------------------------------------------------------------------

void SReferenceImageScaler::OnPickTextureFromContentBrowser()
{
	FContentBrowserModule& CBModule =
		FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	IContentBrowserSingleton& CB = CBModule.Get();

	TArray<FAssetData> SelectedAssets;
	CB.GetSelectedAssets(SelectedAssets);

	for (const FAssetData& Asset : SelectedAssets)
	{
		if (UTexture2D* Tex = Cast<UTexture2D>(Asset.GetAsset()))
		{
			SelectedTexture = Tex;
			ImagePanel->SetTexture(Tex);
			ImagePanel->ResetPoints();
			bHasBothPoints = false;
			return;
		}
	}
}

void SReferenceImageScaler::OnPointsChanged(FVector2D NewA, FVector2D NewB)
{
	LastPointA     = NewA;
	LastPointB     = NewB;
	bHasBothPoints = ImagePanel.IsValid() && ImagePanel->HasBothPoints();
}

void SReferenceImageScaler::OnAxisLockHChanged(ECheckBoxState NewState)
{
	bLockHorizontal = (NewState == ECheckBoxState::Checked);
	if (bLockHorizontal)
	{
		bLockVertical = false;
	}
	if (ImagePanel.IsValid())
	{
		ImagePanel->SetAxisLock(bLockHorizontal, bLockVertical);
	}
}

void SReferenceImageScaler::OnAxisLockVChanged(ECheckBoxState NewState)
{
	bLockVertical = (NewState == ECheckBoxState::Checked);
	if (bLockVertical)
	{
		bLockHorizontal = false;
	}
	if (ImagePanel.IsValid())
	{
		ImagePanel->SetAxisLock(bLockHorizontal, bLockVertical);
	}
}

void SReferenceImageScaler::OnDistanceValueChanged(float NewVal)
{
	RealWorldDistanceCm = FMath::Max(0.1f, NewVal);
}

void SReferenceImageScaler::OnDistanceValueCommitted(float NewVal, ETextCommit::Type)
{
	RealWorldDistanceCm = FMath::Max(0.1f, NewVal);
}

FReply SReferenceImageScaler::OnConfirmClicked()
{
	if (!CanConfirm()) return FReply::Handled();

	USelection* Selection = GEditor->GetSelectedActors();
	if (!Selection || Selection->Num() == 0)
	{
		return FReply::Handled();
	}

	AActor* TargetActor = Cast<AActor>(Selection->GetSelectedObject(0));
	if (!TargetActor || !IsValid(TargetActor))
	{
		return FReply::Handled();
	}

	const FVector2D ScaleXY = ComputeRequiredScaleXY();
	if (ScaleXY.X <= 0.0f || ScaleXY.Y <= 0.0f)
	{
		return FReply::Handled();
	}

	GEditor->BeginTransaction(LOCTEXT("TransactionScaleRefPlane", "Scale Reference Image Plane"));
	TargetActor->Modify();
	const FVector CurrentScale = TargetActor->GetActorScale3D();
	// X and Y scale differ when the image is not square, so the plane matches the image's aspect ratio.
	TargetActor->SetActorScale3D(FVector(ScaleXY.X, ScaleXY.Y, CurrentScale.Z));
	GEditor->EndTransaction();

	return FReply::Handled();
}

FReply SReferenceImageScaler::OnResetPointsClicked()
{
	if (ImagePanel.IsValid())
	{
		ImagePanel->ResetPoints();
	}
	bHasBothPoints = false;
	return FReply::Handled();
}

// ---------------------------------------------------------------------------
// State helpers
// ---------------------------------------------------------------------------

float SReferenceImageScaler::ComputeCmPerPixel() const
{
	if (!ImagePanel.IsValid() || !SelectedTexture) return 0.0f;
	const float PixelDist = ImagePanel->GetPixelDistance();
	if (PixelDist < SMALL_NUMBER || RealWorldDistanceCm < SMALL_NUMBER) return 0.0f;
	return RealWorldDistanceCm / PixelDist;
}

FVector2D SReferenceImageScaler::ComputeRequiredScaleXY() const
{
	const float CmPP = ComputeCmPerPixel();
	if (CmPP <= 0.0f || !SelectedTexture) return FVector2D::ZeroVector;

	const float W = static_cast<float>(SelectedTexture->GetSizeX());
	const float H = static_cast<float>(SelectedTexture->GetSizeY());
	return FVector2D(CmPP * W / DefaultPlaneSizeCm, CmPP * H / DefaultPlaneSizeCm);
}

bool SReferenceImageScaler::CanConfirm() const
{
	if (!SelectedTexture) return false;
	if (!bHasBothPoints)  return false;
	if (RealWorldDistanceCm < SMALL_NUMBER) return false;
	if (ComputeCmPerPixel() <= 0.0f) return false;

	USelection* Selection = GEditor ? GEditor->GetSelectedActors() : nullptr;
	return Selection && Selection->Num() > 0;
}

FText SReferenceImageScaler::GetStatusText() const
{
	if (!SelectedTexture)
		return LOCTEXT("Status_NoTex", "Step 1: Select a Texture2D in Content Browser, then click Import.");

	if (!bHasBothPoints)
		return LOCTEXT("Status_NoPoints", "Step 2: Click on the image to place points A and B.");

	const float PixelDist = ImagePanel.IsValid() ? ImagePanel->GetPixelDistance() : 0.0f;
	if (PixelDist < SMALL_NUMBER)
		return LOCTEXT("Status_SamePoint", "Warning: Points A and B are at the same position. Please move one.");

	if (RealWorldDistanceCm < SMALL_NUMBER)
		return LOCTEXT("Status_ZeroDist", "Warning: Target length cannot be zero.");

	USelection* Sel = GEditor ? GEditor->GetSelectedActors() : nullptr;
	if (!Sel || Sel->Num() == 0)
		return LOCTEXT("Status_NoActor", "Step 6: Select the reference plane Actor in the viewport, then click Apply.");

	return LOCTEXT("Status_Ready", "Ready - click Apply to scale the selected Actor.");
}

FSlateColor SReferenceImageScaler::GetStatusColor() const
{
	const FString Str = GetStatusText().ToString();
	if (Str.StartsWith(TEXT("Warning")))
		return FSlateColor(FLinearColor(1.0f, 0.6f, 0.1f));
	if (Str.StartsWith(TEXT("Ready")))
		return FSlateColor(FLinearColor(0.3f, 1.0f, 0.3f));
	return FSlateColor(FLinearColor(0.75f, 0.75f, 0.75f));
}

FText SReferenceImageScaler::GetPixelDistText() const
{
	if (!ImagePanel.IsValid() || !bHasBothPoints) return FText::FromString(TEXT("--"));
	return FText::FromString(FString::Printf(TEXT("%.1f px"), ImagePanel->GetPixelDistance()));
}

FText SReferenceImageScaler::GetNormDistText() const
{
	if (!ImagePanel.IsValid() || !bHasBothPoints) return FText::FromString(TEXT("--"));
	return FText::FromString(FString::Printf(TEXT("%.4f"), ImagePanel->GetNormalisedDistance()));
}

FText SReferenceImageScaler::GetScalePreviewText() const
{
	if (!bHasBothPoints) return FText::FromString(TEXT("--"));
	const FVector2D S = ComputeRequiredScaleXY();
	if (S.X <= 0.0f) return FText::FromString(TEXT("--"));
	if (FMath::IsNearlyEqual(S.X, S.Y, 0.01f))
		return FText::FromString(FString::Printf(TEXT("%.2f x"), S.X));
	return FText::FromString(FString::Printf(TEXT("X=%.2f  Y=%.2f"), S.X, S.Y));
}

FText SReferenceImageScaler::GetPlaneSizeText() const
{
	if (!bHasBothPoints) return FText::FromString(TEXT("--"));
	const FVector2D S = ComputeRequiredScaleXY();
	if (S.X <= 0.0f) return FText::FromString(TEXT("--"));
	const float W = S.X * DefaultPlaneSizeCm;
	const float H = S.Y * DefaultPlaneSizeCm;
	if (W >= 100.0f || H >= 100.0f)
		return FText::FromString(FString::Printf(TEXT("%.1f x %.1f cm  (%.2f x %.2f m)"), W, H, W / 100.0f, H / 100.0f));
	return FText::FromString(FString::Printf(TEXT("%.1f x %.1f cm"), W, H));
}

FText SReferenceImageScaler::GetTextureNameText() const
{
	if (!SelectedTexture) return LOCTEXT("NoTex", "(no texture selected)");
	return FText::FromString(SelectedTexture->GetName());
}

#undef LOCTEXT_NAMESPACE
