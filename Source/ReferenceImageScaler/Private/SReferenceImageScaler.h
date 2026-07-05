#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Engine/Texture2D.h"

// ---------------------------------------------------------------------------
// SImageInteractionPanel
//   Left panel: displays the reference texture and handles two-point placement.
//   Points are stored as normalised UV coordinates (0-1).
// ---------------------------------------------------------------------------
class SImageInteractionPanel : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SImageInteractionPanel, SCompoundWidget)

public:
	DECLARE_DELEGATE_TwoParams(FOnPointsChanged, FVector2D /*PointA*/, FVector2D /*PointB*/);

	SLATE_BEGIN_ARGS(SImageInteractionPanel)
		: _Texture(nullptr)
		, _bLockHorizontal(false)
		, _bLockVertical(false)
	{}
		SLATE_ARGUMENT(UTexture2D*, Texture)
		SLATE_ARGUMENT(bool, bLockHorizontal)
		SLATE_ARGUMENT(bool, bLockVertical)
		SLATE_EVENT(FOnPointsChanged, OnPointsChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SImageInteractionPanel();

	void SetTexture(UTexture2D* InTexture);
	void SetAxisLock(bool bHorizontal, bool bVertical);
	void ResetPoints();

	FVector2D GetPointA() const { return PointA; }
	FVector2D GetPointB() const { return PointB; }
	bool HasBothPoints() const { return bHasPointA && bHasPointB; }

	// Returns pixel-space distance between the two points (accounts for image aspect).
	float GetPixelDistance() const;
	// Returns normalised distance (used for scale calculation).
	float GetNormalisedDistance() const;

	// SWidget interface
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	                      const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	                      int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual bool SupportsKeyboardFocus() const override { return false; }

private:
	// Coordinate helpers (all use CachedImage* members set during OnPaint).
	FVector2D LocalToNormalised(FVector2D LocalPos) const;
	FVector2D NormalisedToLocal(FVector2D NormPos) const;
	bool IsInImageArea(FVector2D LocalPos) const;
	bool IsNearPoint(FVector2D LocalPos, FVector2D NormPoint) const;

	// Draw helpers.
	void DrawCircle(FSlateWindowElementList& OutDrawElements, int32 LayerId,
	                const FGeometry& Geometry, FVector2D CentreLocal,
	                float Radius, FLinearColor Color, float Thickness = 2.0f) const;

	UTexture2D* Texture = nullptr;

	// Point positions in normalised (0-1) image UV space.
	FVector2D PointA = FVector2D(0.25f, 0.5f);
	FVector2D PointB = FVector2D(0.75f, 0.5f);
	bool bHasPointA = false;
	bool bHasPointB = false;

	// -1 = not dragging, 0 = dragging A, 1 = dragging B
	int32 DraggingPointIndex = -1;

	bool bLockHorizontal = false;
	bool bLockVertical = false;

	FOnPointsChanged OnPointsChanged;

	// Cached layout computed inside OnPaint (mutable so const OnPaint can write them).
	mutable FVector2D CachedImageOffset = FVector2D::ZeroVector;
	mutable FVector2D CachedImageSize   = FVector2D(400.0f, 400.0f);
};

// ---------------------------------------------------------------------------
// SReferenceImageScaler
//   Main tool window content: image panel on the left, controls on the right.
// ---------------------------------------------------------------------------
class SReferenceImageScaler : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SReferenceImageScaler, SCompoundWidget)

public:
	SLATE_BEGIN_ARGS(SReferenceImageScaler) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	// --- Callbacks ---
	void OnPickTextureFromContentBrowser();
	void OnPointsChanged(FVector2D NewA, FVector2D NewB);
	void OnAxisLockHChanged(ECheckBoxState NewState);
	void OnAxisLockVChanged(ECheckBoxState NewState);
	void OnDistanceValueChanged(float NewVal);
	void OnDistanceValueCommitted(float NewVal, ETextCommit::Type CommitType);
	FReply OnConfirmClicked();
	FReply OnResetPointsClicked();

	// --- State query helpers ---
	bool CanConfirm() const;
	FText GetStatusText() const;
	FSlateColor GetStatusColor() const;
	FText GetPixelDistText() const;
	FText GetNormDistText() const;
	FText GetScalePreviewText() const;
	FText GetPlaneSizeText() const;
	FText GetTextureNameText() const;

	// Returns cm-per-pixel ratio based on the measured segment; 0 if not ready.
	float ComputeCmPerPixel() const;
	// Returns (scaleX, scaleY) accounting for the image's actual aspect ratio.
	FVector2D ComputeRequiredScaleXY() const;

	// --- State ---
	TSharedPtr<SImageInteractionPanel> ImagePanel;
	UTexture2D* SelectedTexture = nullptr;

	float RealWorldDistanceCm = 1000.0f; // default 10 m

	bool bLockHorizontal = false;
	bool bLockVertical   = false;

	// Mirror of last reported points (for display calculations without hitting the panel).
	FVector2D LastPointA = FVector2D(0.25f, 0.5f);
	FVector2D LastPointB = FVector2D(0.75f, 0.5f);
	bool bHasBothPoints  = false;
};
