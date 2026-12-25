#include "VBTouchArea.h"

void SVBTouchArea::Construct(const FArguments& InArgs)
{
	OnPressed = InArgs._OnPressed;
	ChildSlot[InArgs._Content.Widget];
}

void SVBTouchArea::Release()
{
	bHeld = false;
	Direction = FVector2D::ZeroVector;
}

FReply SVBTouchArea::Press(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (bHeld)
	{
		return FReply::Handled(); // A second finger on the same control does nothing.
	}
	bHeld = true;
	Pointer = Event.GetPointerIndex();
	SetDirection(Geometry, Event);
	OnPressed.ExecuteIfBound();
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SVBTouchArea::Move(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bHeld || Event.GetPointerIndex() != Pointer)
	{
		return FReply::Unhandled();
	}
	SetDirection(Geometry, Event);
	return FReply::Handled();
}

FReply SVBTouchArea::End(const FPointerEvent& Event)
{
	if (Event.GetPointerIndex() != Pointer)
	{
		return FReply::Unhandled();
	}
	Release();
	return FReply::Handled().ReleaseMouseCapture();
}

void SVBTouchArea::SetDirection(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2D Half = FVector2D(Geometry.GetLocalSize()) * 0.5;
	const FVector2D Local = FVector2D(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) - Half;
	Direction = FVector2D(Local.X / FMath::Max(1.0, Half.X), -Local.Y / FMath::Max(1.0, Half.Y)).GetClampedToMaxSize(1.0);
}
