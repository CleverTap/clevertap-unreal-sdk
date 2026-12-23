// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapInbox.h"
#include "CleverTapProperties.h"
#include "CleverTapTemplateContext.h"
#include "GameFramework/HUD.h"
#include "CppDemonstrationHUD.generated.h"

class IViewModelInterface;
class UCppDemonstrationSaveGame;
class UCppMainMenuViewModel;
class UCppLoginPageViewModel;
class UUserWidgetView;

/**
 * States in the simple UI state machine
 */
UENUM()
enum class ECppDemonstrationUIState : uint8
{
	Unknown,
	Login,
	MainMenu,
};

/**
 * C++ demonstration HUD that spawns the sample menu and a controller for it.
 */
UCLASS(config = Engine)
class CLEVERTAPSAMPLE_API ACppDemonstrationHUD : public AHUD
{
	GENERATED_BODY()

public:
	void DeleteSaveState();
	void Login(const FString& Name, const FString& Email, const FString& Phone, const FString& Identity,
		const FString& CustomCleverTapId);

	// <AActor>
	void BeginPlay() override;
	// </AActor>

protected:
	UPROPERTY(config, EditAnywhere, meta = (MetaClass = "UserWidgetView", DisplayName = "CleverTap Sample Menu Class"))
	FSoftClassPath CleverTapMainMenuViewClassName;

	UPROPERTY(
		config, EditAnywhere, meta = (MetaClass = "UserWidgetView", DisplayName = "CleverTap Sample Login Page Class"))
	FSoftClassPath CleverTapLoginPageViewClassName;

private:
	UCppDemonstrationSaveGame& GetOrCreateSaveState();
	void ApplyPrivacySettingsFromSaveState();
	void RestoreLoginFromSaveState();

	UFUNCTION() // For dynamic binding
	void SyncSaveStateToViewModels(TScriptInterface<IViewModelInterface> VM);

	void SetUIState(ECppDemonstrationUIState Value);

	void BeginDisplay_LoginPage();
	void EndDisplay_LoginPage();

	void BeginDisplay_MainMenu();
	void EndDisplay_MainMenu();
	
	UFUNCTION(BlueprintCallable, Category = "CleverTap|Gaming")
	static void CallTypedEvents();
	
	UFUNCTION(BlueprintCallable, Category = "CleverTap|Gaming")
	static void CallSubscriptionEvents();

	UFUNCTION(BlueprintCallable, Category = "CleverTap|System")
	static void CallSetLocale();

	UFUNCTION(BlueprintCallable, Category = "CleverTap|Profile")
	static void CallLoginWithCustomCleverTapId();

	UFUNCTION(BlueprintCallable, Category = "CleverTap|Push")
	static void CallGetActiveNotificationCount();

	/** QA (iOS): each call moves to the next foreground push mode; send a push with the game open to see it. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|Push")
	static void CallCycleForegroundPushMode();

	/** QA: fetches the latest in-app campaigns now and shows whether it worked. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|InApp")
	static void CallFetchInApps();

	/** QA: deletes all downloaded in-app images and files (they are downloaded again when needed). */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|InApp")
	static void CallClearInAppResources();

	/** App Inbox "Initialize" button (Unity CTExample AppInbox.cs). The toast "On CleverTap Inbox Initialize" confirms it. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|AppInbox")
	static void CallInitializeInbox();

	/** App Inbox "Show Inbox" button: the native inbox screen with a sample style. Before Initialize it waits and opens
	 *  once the inbox is ready (same as Unity). */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|AppInbox")
	static void CallShowAppInbox();

	/** App Inbox "Show In-Game Inbox" button (Unity: "Show Unity App Inbox"): the inbox drawn with Unreal UI
	 *  (UInGameInboxWidget). Needs Initialize first. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|AppInbox")
	static void CallShowInGameInbox();

	UFUNCTION() // For dynamic binding
	void HandleInboxInitialized();

	UFUNCTION() // For dynamic binding
	void HandleInboxItemClicked(const FCleverTapInboxMessage& Message, int32 ContentPageIndex, int32 ButtonIndex);

	UFUNCTION() // For dynamic binding
	void HandleInboxButtonClicked(const FCleverTapProperties& CustomExtras);

	/** Custom Templates: uploads the templates in <Project>/CleverTap/CustomTemplates to the dashboard
	 *  (Unity: SyncCustomTemplates button). Development build + test device only. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	static void CallSyncCustomTemplates();

	UFUNCTION() // For dynamic binding
	void HandleCustomTemplatePresent(UCleverTapTemplateContext* Context);

	UFUNCTION() // For dynamic binding
	void HandleCustomTemplateClose(UCleverTapTemplateContext* Context);

	void LocalizeAndroidNotificationChannels();

private:
	UPROPERTY(Transient)
	UCppDemonstrationSaveGame* SaveState;

	UPROPERTY(Transient)
	UCppMainMenuViewModel* MainMenuVM;

	UPROPERTY(Transient)
	UCppLoginPageViewModel* LoginPageVM;

	UPROPERTY(Transient)
	UUserWidgetView* ActiveView;

	UPROPERTY(Transient)
	ECppDemonstrationUIState State;
};
