#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Widgets/SCompoundWidget.h"

/** An area that follows one finger, or the mouse. Several can be held at once. */
class SVBTouchArea : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SVBTouchArea) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_EVENT(FSimpleDelegate, OnPressed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	bool IsHeld() const { return bHeld; }

	/** From -1 to 1 on each axis, with Y up. Zero when not held. */
	FVector2D GetDirection() const { return bHeld ? Direction : FVector2D::ZeroVector; }

	void Release();

	virtual FReply OnTouchStarted(const FGeometry& Geometry, const FPointerEvent& Event) override { return Press(Geometry, Event); }
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override { return Press(Geometry, Event); }
	virtual FReply OnTouchMoved(const FGeometry& Geometry, const FPointerEvent& Event) override { return Move(Geometry, Event); }
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override { return Move(Geometry, Event); }
	virtual FReply OnTouchEnded(const FGeometry& Geometry, const FPointerEvent& Event) override { return End(Event); }
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override { return End(Event); }
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override { Release(); }

private:
	FReply Press(const FGeometry& Geometry, const FPointerEvent& Event);
	FReply Move(const FGeometry& Geometry, const FPointerEvent& Event);
	FReply End(const FPointerEvent& Event);
	void SetDirection(const FGeometry& Geometry, const FPointerEvent& Event);

	FSimpleDelegate OnPressed;
	FVector2D Direction = FVector2D::ZeroVector;
	uint32 Pointer = 0;
	bool bHeld = false;
};
