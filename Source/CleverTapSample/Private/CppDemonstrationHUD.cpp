// Copyright CleverTap All Rights Reserved.
#include "CppDemonstrationHUD.h"

#include "CleverTapSample.h"
#include "CleverTapSubsystem.h"
#include "Containers/Ticker.h"
#include "CppDemonstrationSaveGame.h"
#include "Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "UserWidgetView.h"
#include "ViewModels/CppLoginPageViewModel.h"
#include "ViewModels/CppMainMenuViewModel.h"
#include "ViewModels/CppPrivacyTabViewModel.h"
#include "ViewModels/CppProfileTabViewModel.h"
#include "ViewModels/CppUserProfileViewModel.h"
#include "CleverTapGameEvents.h"
#include "InGameInboxWidget.h"

namespace {
const FString SAVE_GAME_SLOT_NAME = TEXT("CppSaveState");

// On Android, FPaths::ProjectSavedDir() expands to ../../../CleverTapSample/Saved/
// which normalises to a path outside the app's writable files/ directory
// (3 levels above GFilePathBase lands at .../Android/data/{package}/ where
// creating subdirectories is blocked by Android 11+ scoped storage).
// GamePersistentDownloadDir() returns getExternalFilesDir() — always writable.
FString GetSaveFilePath()
{
#if PLATFORM_ANDROID
	return FString(FPlatformMisc::GamePersistentDownloadDir()) / TEXT("SaveGames") / (SAVE_GAME_SLOT_NAME + TEXT(".sav"));
#else
	return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (SAVE_GAME_SLOT_NAME + TEXT(".sav"));
#endif
}

bool SaveGameToFile(UCppDemonstrationSaveGame& SaveGameObj)
{
	TArray<uint8> Data;
	if (!UGameplayStatics::SaveGameToMemory(&SaveGameObj, Data))
	{
		return false;
	}
	const FString FilePath = GetSaveFilePath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), /*Tree=*/true);
	return FFileHelper::SaveArrayToFile(Data, *FilePath);
}

UCppDemonstrationSaveGame* LoadGameFromFile()
{
	const FString FilePath = GetSaveFilePath();
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *FilePath))
	{
		return nullptr;
	}
	return Cast<UCppDemonstrationSaveGame>(UGameplayStatics::LoadGameFromMemory(Data));
}

void DeleteGameFile()
{
	IFileManager::Get().Delete(*GetSaveFilePath());
}

} // namespace

void ACppDemonstrationHUD::BeginPlay()
{
	// Sanity checks
	auto* const CleverTapSys = GEngine->GetEngineSubsystem<UCleverTapSubsystem>();
	check(CleverTapSys != nullptr);
	check(CleverTapSys->IsSharedInstanceInitialized());

	LocalizeAndroidNotificationChannels();

	// App Inbox QA: log the inbox callbacks (the App Inbox tab's Initialize button calls CallInitializeInbox)
	UCleverTapInstance& CleverTapInst = CleverTapSys->SharedInstance();
	CleverTapInst.OnInboxInitialized.AddUniqueDynamic(this, &ACppDemonstrationHUD::HandleInboxInitialized);
	CleverTapInst.OnInboxItemClicked.AddUniqueDynamic(this, &ACppDemonstrationHUD::HandleInboxItemClicked);
	CleverTapInst.OnInboxButtonClicked.AddUniqueDynamic(this, &ACppDemonstrationHUD::HandleInboxButtonClicked);

	// Custom code templates QA: bound before the main menu resumes in-app notifications
	CleverTapInst.OnCustomTemplatePresent.AddUniqueDynamic(this, &ACppDemonstrationHUD::HandleCustomTemplatePresent);
	CleverTapInst.OnCustomFunctionPresent.AddUniqueDynamic(this, &ACppDemonstrationHUD::HandleCustomTemplatePresent);
	CleverTapInst.OnCustomTemplateClose.AddUniqueDynamic(this, &ACppDemonstrationHUD::HandleCustomTemplateClose);

	Super::BeginPlay();

	// Set cursor mode for UI
	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	PlayerOwner->SetInputMode(Mode);
	
	//UE_LOG(LogTemp, Display, TEXT("Hello, World!"));
	
	UE_LOG(LogCleverTapSample, Display, TEXT("[SaveGame] Loading from: %s"), *GetSaveFilePath());
	SaveState = LoadGameFromFile();
	if (SaveState == nullptr)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[SaveGame] Load returned null — no save file on disk."));
		SetUIState(ECppDemonstrationUIState::Login);
	}
	else if (!SaveState->HasLoginData())
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[SaveGame] Save file found but no login data."));
		SetUIState(ECppDemonstrationUIState::Login);
	}
	else
	{
		UE_LOG(LogCleverTapSample, Display, TEXT("[SaveGame] Restoring login state."));
		ApplyPrivacySettingsFromSaveState();
		RestoreLoginFromSaveState();
		SetUIState(ECppDemonstrationUIState::MainMenu);
	}
}

void ACppDemonstrationHUD::DeleteSaveState()
{
	SaveState = nullptr;
	DeleteGameFile();
	SetUIState(ECppDemonstrationUIState::Login);
}

void ACppDemonstrationHUD::Login(const FString& Name, const FString& Email, const FString& Phone,
	const FString& Identity, const FString& CustomCleverTapId)
{
	FCleverTapProperties Profile;
	if (!Name.IsEmpty())
	{
		Profile.Map.Add("Name", Name);
	}

	if (!Email.IsEmpty())
	{
		Profile.Map.Add("Email", Email);
	}

	if (!Phone.IsEmpty())
	{
		Profile.Map.Add("Phone", Phone);
	}

	if (!Identity.IsEmpty())
	{
		Profile.Map.Add("Identity", Identity);
	}

	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	if (CustomCleverTapId.IsEmpty())
	{
		CleverTapInst.OnUserLogin(Profile);
	}
	else
	{
		CleverTapInst.OnUserLoginWithCleverTapId(Profile, CustomCleverTapId);
	}

	UCppDemonstrationSaveGame& Save = GetOrCreateSaveState();
	Save.Name = Name;
	Save.Email = Email;
	Save.Phone = Phone;
	Save.Identity = Identity;
	Save.CustomCleverTapId = CustomCleverTapId;
	const bool bSaved = SaveGameToFile(Save);
	UE_LOG(LogCleverTapSample, Display, TEXT("[SaveGame] Login save %s to %s"),
		bSaved ? TEXT("succeeded") : TEXT("FAILED"), *GetSaveFilePath());

	SetUIState(ECppDemonstrationUIState::MainMenu);
}

UCppDemonstrationSaveGame& ACppDemonstrationHUD::GetOrCreateSaveState()
{
	if (SaveState == nullptr)
	{
		SaveState = Cast<UCppDemonstrationSaveGame>(
			UGameplayStatics::CreateSaveGameObject(UCppDemonstrationSaveGame::StaticClass()));
	}
	return *SaveState;
}

void ACppDemonstrationHUD::ApplyPrivacySettingsFromSaveState()
{
	check(SaveState != nullptr);

	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTapInst.SetOptOut(SaveState->bIsOptOut);
	CleverTapInst.SetOffline(SaveState->bIsOffline);
	CleverTapInst.SetNetworkInformationRecording(!SaveState->bIsNotRecordingNetInfo);
}

void ACppDemonstrationHUD::RestoreLoginFromSaveState()
{
	check(SaveState != nullptr);
	FCleverTapProperties Profile;
	if (!SaveState->Name.IsEmpty())     Profile.Map.Add("Name", SaveState->Name);
	if (!SaveState->Email.IsEmpty())    Profile.Map.Add("Email", SaveState->Email);
	if (!SaveState->Phone.IsEmpty())    Profile.Map.Add("Phone", SaveState->Phone);
	if (!SaveState->Identity.IsEmpty()) Profile.Map.Add("Identity", SaveState->Identity);

	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	if (SaveState->CustomCleverTapId.IsEmpty())
	{
		CleverTapInst.OnUserLogin(Profile);
	}
	else
	{
		CleverTapInst.OnUserLoginWithCleverTapId(Profile, SaveState->CustomCleverTapId);
	}
}

void ACppDemonstrationHUD::SyncSaveStateToViewModels(TScriptInterface<IViewModelInterface> VM)
{
	check(MainMenuVM != nullptr);
	if (SaveState == nullptr)
	{
		return;
	}
	UCppDemonstrationSaveGame& Save = GetOrCreateSaveState();

	auto const Profile = MainMenuVM->GetProfileTab()->GetUserProfile();
	Save.Name = Profile->GetProfileName();
	Save.Email = Profile->GetEmail();
	Save.Phone = Profile->GetPhone();

	auto const Privacy = MainMenuVM->GetPrivacyTab();
	Save.bIsOptOut = Privacy->GetOptOut();
	Save.bIsOffline = Privacy->GetOffline();
	Save.bIsNotRecordingNetInfo = !Privacy->GetNetworkRecording();

	if (!SaveGameToFile(Save))
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[SaveGame] Failed to save state to file."));
	}
}

void ACppDemonstrationHUD::SetUIState(ECppDemonstrationUIState Value)
{
	if (State == Value)
	{
		return;
	}

	switch (State)
	{
		case ECppDemonstrationUIState::Login:
		{
			EndDisplay_LoginPage();
		}
		break;

		case ECppDemonstrationUIState::MainMenu:
		{
			EndDisplay_MainMenu();
		}
		break;

		default:
		{
		}
		break;
	}

	State = Value;

	switch (State)
	{
		case ECppDemonstrationUIState::Login:
		{
			BeginDisplay_LoginPage();
		}
		break;

		case ECppDemonstrationUIState::MainMenu:
		{
			BeginDisplay_MainMenu();
		}
		break;

		default:
		{
			UE_LOG(LogCleverTapSample, Error, TEXT("Invalid transitioned to UI state: %d"), static_cast<uint8>(State));
		}
		break;
	}
}

void ACppDemonstrationHUD::BeginDisplay_LoginPage()
{
	check(ActiveView == nullptr);
	check(LoginPageVM == nullptr);

	UClass* const LoginPageClass = CleverTapLoginPageViewClassName.TryLoadClass<UUserWidgetView>();
	if (LoginPageClass == nullptr)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("Failed to find CleverTap Login Page View Class: %s"),
			*CleverTapLoginPageViewClassName.ToString());
		return;
	}

	auto NewView = CreateWidget<UUserWidgetView>(PlayerOwner, LoginPageClass);
	check(NewView != nullptr);

	LoginPageVM = NewObject<UCppLoginPageViewModel>(this);
	LoginPageVM->Edit([](UCppViewModelBase::MutableContext& Ctx, UCppLoginPageViewModel& VM) {
		VM.SetIdentity(Ctx, TEXT("61026032"));

		VM.GetUserProfile()
			->SetProfileName(Ctx, TEXT("Jack Montana"))
			.SetEmail(Ctx, TEXT("jack@gmail.com"))
			.SetPhone(Ctx, TEXT("+14155551234"));
	});
	LoginPageVM->AttachToView(NewView);

	ActiveView = NewView;
	ActiveView->AddToViewport();

	UE_LOG(LogCleverTapSample, Log, TEXT("Displaying UI: Login Page"));
}

void ACppDemonstrationHUD::EndDisplay_LoginPage()
{
	check(ActiveView != nullptr);
	check(LoginPageVM != nullptr);
	check(LoginPageVM->GetAttachedView() == ActiveView);
	check(MainMenuVM == nullptr || MainMenuVM->GetAttachedView() != ActiveView);

	UE_LOG(LogCleverTapSample, Log, TEXT("Removing UI: Login Page"));
	LoginPageVM->AttachToView(nullptr);
	LoginPageVM = nullptr;

	ActiveView->RemoveFromViewport();
	ActiveView = nullptr;
}

void ACppDemonstrationHUD::BeginDisplay_MainMenu()
{
	check(ActiveView == nullptr);
	check(MainMenuVM == nullptr);

	UClass* const MenuClass = CleverTapMainMenuViewClassName.TryLoadClass<UUserWidgetView>();
	if (MenuClass == nullptr)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("Failed to find CleverTap Menu View Class: %s"),
			*CleverTapMainMenuViewClassName.ToString());
		return;
	}

	auto NewView = CreateWidget<UUserWidgetView>(PlayerOwner, MenuClass);
	check(NewView != nullptr);

	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

	MainMenuVM = NewObject<UCppMainMenuViewModel>(this);
	MainMenuVM->Edit([&CleverTapInst, &Save = GetOrCreateSaveState()](
						 UCppViewModelBase::MutableContext& Ctx, UCppMainMenuViewModel& VM) {
		VM.SetActiveTab(Ctx, EMainMenuTab::Profile);

		auto const UserProfile = VM.GetProfileTab()->GetUserProfile();
		UserProfile->SetCleverTapId(Ctx, CleverTapInst.GetCleverTapId())
			.SetProfileName(Ctx, Save.Name)
			.SetEmail(Ctx, Save.Email)
			.SetPhone(Ctx, Save.Phone);

		VM.GetPrivacyTab()
			->SetOptOut(Ctx, Save.bIsOptOut)
			.SetOffline(Ctx, Save.bIsOffline)
			.SetNetworkRecording(Ctx, !Save.bIsNotRecordingNetInfo);
	});

	MainMenuVM->AttachToView(NewView); 
	MainMenuVM->OnViewModelChanged().AddDynamic(this, &ACppDemonstrationHUD::SyncSaveStateToViewModels);

	ActiveView = NewView;
	ActiveView->AddToViewport();

	// Mark as we're ready to get callbacks for certain clevertap events
	CleverTapInst.EnableOnPushNotificationClicked();
	CleverTapInst.EnableOnOpenUrl();
	CleverTapInst.ResumeInAppNotifications();

	UE_LOG(LogCleverTapSample, Log, TEXT("Displaying UI: Main Menu"));
}

void ACppDemonstrationHUD::EndDisplay_MainMenu()
{
	check(ActiveView != nullptr);
	check(MainMenuVM != nullptr);

	UE_LOG(LogCleverTapSample, Log, TEXT("Removing UI: Main Menu"));
	MainMenuVM->OnViewModelChanged().RemoveDynamic(this, &ACppDemonstrationHUD::SyncSaveStateToViewModels);
	MainMenuVM->AttachToView(nullptr);
	MainMenuVM = nullptr;

	ActiveView->RemoveFromViewport();
	ActiveView = nullptr;
}

void ACppDemonstrationHUD::CallTypedEvents() // static
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Firing 5 typed game events..."));

	UCleverTapGameEvents::RecordResourceEvent(
		ECleverTapResourceFlow::Earned, TEXT("Gems"), 100.f, TEXT("DailyReward"), TEXT("LoginBonus"));
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] GameEvent_Resource fired: flow=Earned currency=Gems amount=100 category=DailyReward item=LoginBonus"));

	UCleverTapGameEvents::RecordLevelEvent(
		ECleverTapLevelStatus::Completed, TEXT("World1"), TEXT("Level3"), TEXT(""), 4200);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] GameEvent_Level fired: status=Completed world=World1 level=Level3 score=4200"));

	UCleverTapGameEvents::RecordGameEvent(TEXT("Chest:Opened:Rare"), 1.f);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] GameEvent_Design fired: event=Chest:Opened:Rare value=1.0"));

	UCleverTapGameEvents::RecordAdEvent(
		ECleverTapAdEvent::RewardGranted, ECleverTapAdFormat::RewardedVideo, TEXT("PostLevel"));
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] GameEvent_Ad fired: action=RewardGranted format=RewardedVideo placement=PostLevel"));

	UCleverTapGameEvents::RecordErrorEvent(
		ECleverTapErrorSeverity::Low, TEXT("Inventory failed to load"));
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] GameEvent_Error fired: severity=Low description=Inventory failed to load"));

	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] All 5 typed game events sent."));
}

void ACppDemonstrationHUD::CallSubscriptionEvents() // static
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Firing 8 subscription lifecycle events..."));

	const FString Product = TEXT("com.clevertap.premium_monthly");

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::TrialStarted, Product, -1.0f, TEXT(""), ECleverTapSubscriptionPeriod::Monthly);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=TrialStarted period=Monthly"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::PaidConversion, Product, 4.99f, TEXT("USD"), ECleverTapSubscriptionPeriod::Monthly);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=PaidConversion price=4.99 currency=USD"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::Renewed, Product, 4.99f, TEXT("USD"), ECleverTapSubscriptionPeriod::Monthly);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=Renewed price=4.99 currency=USD"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::BillingFailed, Product, -1.0f, TEXT(""), ECleverTapSubscriptionPeriod::None);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=BillingFailed"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::Cancelled, Product, -1.0f, TEXT(""), ECleverTapSubscriptionPeriod::None);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=Cancelled"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::Expired, Product, -1.0f, TEXT(""), ECleverTapSubscriptionPeriod::None);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=Expired"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::Restored, Product, -1.0f, TEXT(""), ECleverTapSubscriptionPeriod::Monthly);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=Restored period=Monthly"));

	UCleverTapGameEvents::RecordSubscriptionEvent(
		ECleverTapSubscriptionStatus::Refunded, Product, 4.99f, TEXT("USD"), ECleverTapSubscriptionPeriod::None);
	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] Subscription fired: status=Refunded price=4.99 currency=USD"));

	UE_LOG(LogCleverTapSample, Display, TEXT("[GameEvents] All 8 subscription events sent."));
}

void ACppDemonstrationHUD::CallSetLocale() // static
{
	// Toggles each tap; the follow-up event makes the locale change visible on the dashboard,
	// since SetLocale itself has no on-screen effect.
	static bool bUseFrench = true;
	const FString Locale = bUseFrench ? TEXT("fr_FR") : TEXT("en_US");
	bUseFrench = !bUseFrench;

	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTapInst.SetLocale(Locale);

	FCleverTapProperties Props;
	Props.Map.Add(TEXT("locale_set"), Locale);
	CleverTapInst.PushEventWithProperties(TEXT("Locale Test"), Props);

	UE_LOG(LogCleverTapSample, Display, TEXT("[Locale] SetLocale(%s) called, 'Locale Test' event sent"), *Locale);
}

namespace
{
	// On-screen counterpart of the Unity sample's toast
	void ShowQAMessage(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, Message);
		}
	}
}

// Needs bUseCustomCleverTapId=True in DefaultEngine.ini, otherwise the native SDKs ignore the ID
void ACppDemonstrationHUD::CallLoginWithCustomCleverTapId() // static
{
	// Each tap starts a new login; a check left over from an earlier tap must not report on this one.
	static int32 LoginGeneration = 0;
	const int32 ThisGeneration = ++LoginGeneration;

	const FString CleverTapId = TEXT("player_") + FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8).ToLower();
	FCleverTapProperties Profile;
	Profile.Map.Add(TEXT("Identity"), CleverTapId);

	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTapInst.OnUserLoginWithCleverTapId(Profile, CleverTapId);

	UE_LOG(LogCleverTapSample, Display, TEXT("[CustomId] OnUserLogin with CleverTap ID %s called"), *CleverTapId);
	ShowQAMessage(FString::Printf(TEXT("Logging in as %s"), *CleverTapId));

	// The profile switch is async, so wait before reading the ID back. The native SDKs store a custom ID with a
	// prefix: "__h" on Android, "-h" on iOS.
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([CleverTapId, ThisGeneration](float) {
		if (ThisGeneration != LoginGeneration)
		{
			return false; // a newer login started; its own check will report
		}
		auto& Inst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
		const FString CurrentId = Inst.GetCleverTapId();
		const bool bMatches = CurrentId == CleverTapId || CurrentId == TEXT("__h") + CleverTapId
			|| CurrentId == TEXT("-h") + CleverTapId;
		UE_LOG(LogCleverTapSample, Display, TEXT("[CustomId] GetCleverTapId() = %s (expected %s with optional __h/-h prefix)"),
			*CurrentId, *CleverTapId);
		ShowQAMessage(bMatches ? FString::Printf(TEXT("CleverTap ID is %s"), *CurrentId)
							   : FString::Printf(TEXT("CleverTap ID is %s, not %s"), *CurrentId, *CleverTapId));
		return false; // run once
	}), 2.f);
}

// Send a few pushes and leave them in the tray, then tap; dismiss some and tap again
void ACppDemonstrationHUD::CallGetActiveNotificationCount() // static
{
	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTapInst.GetActiveNotificationCount([](int32 Count) {
		UE_LOG(LogCleverTapSample, Display, TEXT("[NotificationCount] %d notification(s) in the tray"), Count);
		ShowQAMessage(FString::Printf(TEXT("%d notification(s) in the tray"), Count));
	});
}

// Same as Unity's SDKPanel.CallCycleForegroundPushMode: OpenImmediately -> ShowBanner -> NotificationCenterOnly -> ...
void ACppDemonstrationHUD::CallCycleForegroundPushMode() // static
{
	static ECleverTapForegroundPushMode Mode = ECleverTapForegroundPushMode::OpenImmediately;
	Mode = static_cast<ECleverTapForegroundPushMode>((static_cast<uint8>(Mode) + 1) % 3);
	GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance().SetForegroundPushMode(Mode);
	const FString Name = StaticEnum<ECleverTapForegroundPushMode>()->GetNameStringByValue(static_cast<int64>(Mode));
	UE_LOG(LogCleverTapSample, Display, TEXT("[ForegroundPush] Mode set to %s"), *Name);
	ShowQAMessage(FString::Printf(TEXT("Foreground push: %s"), *Name));
}

namespace
{
// App Inbox QA, same flow as Unity's CTExample AppInbox.cs: "Initialize" first; "Show Inbox" before that waits and
// opens when the inbox is ready; "Show In-Game Inbox" (Unity: "Show Unity App Inbox") needs it to be ready.
bool bInboxReady = false;
bool bShowNativeInboxWhenReady = false;

void OpenNativeInbox()
{
	UCleverTapInstance& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	// Same style as Unity's CTExample "Show Inbox" (shared with the in-game inbox)
	const FCleverTapInboxStyleConfig Style = UInGameInboxWidget::SampleInboxStyle();
	UE_LOG(LogCleverTapSample, Display, TEXT("[AppInbox] ShowAppInbox, %d message(s), %d unread"),
		CleverTapInst.GetInboxMessageCount(), CleverTapInst.GetInboxMessageUnreadCount());
	CleverTapInst.ShowAppInbox(Style);
}
} // namespace

void ACppDemonstrationHUD::CallInitializeInbox() // static
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[AppInbox] InitializeInbox"));
	GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance().InitializeInbox();
}

void ACppDemonstrationHUD::CallShowAppInbox() // static
{
	if (!bInboxReady)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[AppInbox] Inbox not initialized."));
		ShowQAMessage(TEXT("Inbox not initialized. Tap Initialize; it opens when ready."));
		bShowNativeInboxWhenReady = true;
		return;
	}
	OpenNativeInbox();
}

void ACppDemonstrationHUD::CallShowInGameInbox() // static
{
#if PLATFORM_ANDROID || PLATFORM_IOS
	if (!bInboxReady)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[AppInbox] Inbox not initialized."));
		ShowQAMessage(TEXT("Inbox not initialized. Tap Initialize first."));
		return;
	}
#endif
	// In the Editor there's no inbox (null instance); the empty inbox still opens so its layout can be checked.
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	UE_LOG(LogCleverTapSample, Display, TEXT("[AppInbox] Showing the in-game inbox"));
	UInGameInboxWidget::Show(World);
}

void ACppDemonstrationHUD::HandleInboxInitialized()
{
	bInboxReady = true;
	UE_LOG(LogCleverTapSample, Display, TEXT("[AppInbox] OnInboxInitialized"));
	ShowQAMessage(TEXT("On CleverTap Inbox Initialize")); // Unity's toast text
	if (bShowNativeInboxWhenReady)
	{
		bShowNativeInboxWhenReady = false;
		OpenNativeInbox();
	}
}

void ACppDemonstrationHUD::HandleInboxItemClicked(
	const FCleverTapInboxMessage& Message, int32 ContentPageIndex, int32 ButtonIndex)
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[AppInbox] OnInboxItemClicked: id=%s page=%d button=%d"), *Message.MessageId,
		ContentPageIndex, ButtonIndex);
	ShowQAMessage(FString::Printf(TEXT("Inbox item clicked (page %d, button %d)"), ContentPageIndex, ButtonIndex));
}

void ACppDemonstrationHUD::HandleInboxButtonClicked(const FCleverTapProperties& CustomExtras)
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[AppInbox] OnInboxButtonClicked: %s"), *ToDebugString(CustomExtras));
	ShowQAMessage(TEXT("Inbox button clicked: ") + ToDebugString(CustomExtras));
}

void ACppDemonstrationHUD::CallFetchInApps() // static
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[InApps] FetchInApps called"));
	GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance().FetchInApps([](bool bSuccess) {
		UE_LOG(LogCleverTapSample, Display, TEXT("[InApps] FetchInApps: %s"), bSuccess ? TEXT("success") : TEXT("failed"));
		ShowQAMessage(FString::Printf(TEXT("In-apps fetched: %s"), bSuccess ? TEXT("success") : TEXT("failed")));
	});
}

void ACppDemonstrationHUD::CallClearInAppResources() // static
{
	GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance().ClearInAppResources(false);
	UE_LOG(LogCleverTapSample, Display, TEXT("[InApps] ClearInAppResources(all) called"));
	ShowQAMessage(TEXT("In-app files cleared"));
}

void ACppDemonstrationHUD::CallSyncCustomTemplates() // static
{
	GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance().SyncCustomTemplates();
	UE_LOG(LogCleverTapSample, Display, TEXT("[CustomTemplates] SyncCustomTemplates called"));
	ShowQAMessage(TEXT("Custom templates synced (check the dashboard)"));
}

// QA stand-in for a game's own popup: show the arguments for 5 seconds, then close. A real game would open its UI,
// call SetPresented() once it is visible and SetDismissed() when the player closes it (or TriggerAction for a button).
void ACppDemonstrationHUD::HandleCustomTemplatePresent(UCleverTapTemplateContext* Context)
{
	if (!Context)
	{
		return;
	}
	const FString Kind = Context->bIsFunction ? TEXT("Custom Function") : TEXT("Custom Template");
	UE_LOG(LogCleverTapSample, Display, TEXT("[CustomTemplates] %s present: %s"), *Kind, *Context->Describe());
	ShowQAMessage(FString::Printf(TEXT("%s: %s"), *Kind, *Context->TemplateName));
	Context->SetPresented();

	TWeakObjectPtr<UCleverTapTemplateContext> WeakContext(Context);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakContext](float) {
		if (UCleverTapTemplateContext* Ctx = WeakContext.Get(); Ctx && Ctx->IsActive())
		{
			UE_LOG(LogCleverTapSample, Display, TEXT("[CustomTemplates] Dismissing %s"), *Ctx->TemplateName);
			Ctx->SetDismissed();
		}
		return false; // one shot
	}), 5.0f);
}

void ACppDemonstrationHUD::HandleCustomTemplateClose(UCleverTapTemplateContext* Context)
{
	if (!Context)
	{
		return;
	}
	UE_LOG(LogCleverTapSample, Display, TEXT("[CustomTemplates] Custom Template close: %s"), *Context->TemplateName);
	Context->SetDismissed();
}

void ACppDemonstrationHUD::LocalizeAndroidNotificationChannels()
{
	// Localize the names and descriptions of the android notification channels & groups
	auto& CleverTapInst = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTapInst.LocalizeAndroidNotificationChannelGroup(
		TEXT("general"), NSLOCTEXT("CleverTapSample", "ChannelGroupName_general", "General"));

	CleverTapInst.LocalizeAndroidNotificationChannelGroup(
		TEXT("system"), NSLOCTEXT("CleverTapSample", "ChannelGroupName_system", "System"));

	CleverTapInst.LocalizeAndroidNotificationChannelGroup(
		TEXT("marketing"), NSLOCTEXT("CleverTapSample", "ChannelGroupName_marketing", "Marketing"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("messages"),
		NSLOCTEXT("CleverTapSample", "ChannelName_messages", "Messages"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_messages", "Chat Messages"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("reminders"),
		NSLOCTEXT("CleverTapSample", "ChannelName_reminders", "Reminders"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_reminders", "Forgotten Something?"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("news"),
		NSLOCTEXT("CleverTapSample", "ChannelName_news", "News"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_news", "Important news and alerts"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("system_alerts"),
		NSLOCTEXT("CleverTapSample", "ChannelName_system_alerts", "System Alerts"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_system_alerts", "Important System Messages"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("updates"),
		NSLOCTEXT("CleverTapSample", "ChannelName_updates", "Updates"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_updates", "New Version Announcments"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("promotions"),
		NSLOCTEXT("CleverTapSample", "ChannelName_promotions", "Promotions"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_promotions", "Special offers"));

	CleverTapInst.LocalizeAndroidNotificationChannel(TEXT("surveys"),
		NSLOCTEXT("CleverTapSample", "ChannelName_surveys", "Surveys"),
		NSLOCTEXT("CleverTapSample", "ChannelDesc_surveys", "Special offers"));
}
