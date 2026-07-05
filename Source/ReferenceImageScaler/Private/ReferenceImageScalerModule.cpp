#include "ReferenceImageScalerModule.h"
#include "SReferenceImageScaler.h"

#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "ToolMenus.h"
#include "LevelEditor.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "ReferenceImageScaler"

IMPLEMENT_MODULE(FReferenceImageScalerModule, ReferenceImageScaler)

void FReferenceImageScalerModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FReferenceImageScalerModule::RegisterMenus)
	);
}

void FReferenceImageScalerModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (ScalerWindow.IsValid())
	{
		ScalerWindow->RequestDestroyWindow();
		ScalerWindow.Reset();
	}
}

void FReferenceImageScalerModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	const FToolMenuEntry Entry = FToolMenuEntry::InitMenuEntry(
		"OpenReferenceImageScaler",
		LOCTEXT("MenuLabel", "Reference Image Scaler..."),
		LOCTEXT("MenuTooltip", "Open Reference Image Scaler: mark two points on an image, input the real-world distance, and auto-scale the reference plane."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Viewports"),
		FUIAction(FExecuteAction::CreateRaw(this, &FReferenceImageScalerModule::OpenScalerWindow))
	);

	// Add to the Tools menu (always visible)
	{
		UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
		FToolMenuSection& Section = ToolsMenu->FindOrAddSection("ReferenceImageScalerSection");
		Section.AddEntry(Entry);
	}

	// Also add to the play toolbar
	{
		UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
		FToolMenuSection& Section = Toolbar->FindOrAddSection("ReferenceImageScalerSection");
		Section.AddEntry(Entry);
	}
}

void FReferenceImageScalerModule::OpenScalerWindow()
{
	if (ScalerWindow.IsValid())
	{
		ScalerWindow->BringToFront();
		return;
	}

	ScalerWindow = SNew(SWindow)
		.Title(LOCTEXT("WindowTitle", "Reference Image Scaler"))
		.SizingRule(ESizingRule::UserSized)
		.ClientSize(FVector2D(960.0f, 620.0f))
		.MinWidth(720.0f)
		.MinHeight(480.0f)
		[
			SNew(SReferenceImageScaler)
		];

	ScalerWindow->SetOnWindowClosed(FOnWindowClosed::CreateLambda([this](const TSharedRef<SWindow>&)
	{
		ScalerWindow.Reset();
	}));

	FSlateApplication::Get().AddWindow(ScalerWindow.ToSharedRef());
}

#undef LOCTEXT_NAMESPACE
