// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapInstance.h"

#include "Android/AndroidApplication.h"
#include "AndroidCleverTapInstance.generated.h"

/**
 * The Android implementation of UCleverTapInstance
 */
UCLASS(NotBlueprintable)
class CLEVERTAP_API UAndroidCleverTapInstance : public UCleverTapInstance
{
	GENERATED_BODY()

	// Most execution happens on the main game thread, but JNI callbacks can come from arbitrary threads.
	// This critical section is used to co-ordinate access to the set of instances and their InAppNotificationFilters.
	static FCriticalSection CriticalSection;
	static TSet<UAndroidCleverTapInstance*> Instances;

	// per-instance data
	jobject JavaCleverTapInstance;
	bool bEnableOnPushNotificationClicked = false;
	TOptional<FCleverTapProperties> BufferedPushNotificationPayload;
	TMap<int64, TUniqueFunction<void(bool)>> PendingInAppsFetched; // FetchInApps() callbacks by request ID
	int64 NextInAppsFetchId = 0;
	TUniqueFunction<bool(const FCleverTapProperties&)> InAppNotificationFilter = [](const FCleverTapProperties&) {
		return true;
	};

	void Initialize(JNIEnv* Env, jobject JavaCleverTapInstanceIn);
	~UAndroidCleverTapInstance();

public:
	/* Creates a new UAndroidCleverTapInstance to wrap the provided Java CleverTapSDK instance
	 */
	static UAndroidCleverTapInstance* Create(JNIEnv* Env, jobject JavaCleverTapInstanceIn);

	/** Converts a raw NativeInstancePtr to either a valid FAndroidCleverTapInstance* or a nullptr.
	 */
	static UAndroidCleverTapInstance* CheckedInstancePtr(jlong NativeInstancePtr);

	/** Returns true if the given Instance currently exists. */
	static bool IsValid(const UAndroidCleverTapInstance* Instance) { return Instances.Contains(Instance); }

	// Notification Handlers
	// =====================================
	static void BroadcastOnPushPermissionResponse(jlong NativeInstancePtr, bool bGranted);
	static void BroadcastOnPushNotificationClicked(
		jlong NativeInstancePtr, const FCleverTapProperties& NotificationProperties);
	void BroadcastOnPushNotificationClicked(const FCleverTapProperties& NotificationProperties);

	static bool BeforeShowInAppNotification(jlong NativeInstancePtr, const FCleverTapProperties& Extras);
	static void BroadcastOnInAppNotificationShown(jlong NativeInstancePtr, const FCleverTapProperties& Payload);
	static void BroadcastOnInAppNotificationDismissed(
		jlong NativeInstancePtr, const FCleverTapProperties& Extras, const FCleverTapProperties& ActionExtras);
	static void BroadcastOnInAppNotificationButtonClicked(
		jlong NativeInstancePtr, const FCleverTapProperties& ButtonProperties);

	static void BroadcastOnOpenUrl(const FString& Url);

	// UCleverTapInstance Methods
	// =====================================
	FString GetCleverTapId() override;

	void OnUserLogin(const FCleverTapProperties& Profile) override;
	void OnUserLoginWithCleverTapId(const FCleverTapProperties& Profile, const FString& CleverTapId) override;

	void PushProfile(const FCleverTapProperties& Profile) override;

	void PushEvent(const FString& EventName) override;
	void PushEventWithProperties(const FString& EventName, const FCleverTapProperties& Actions) override;
	void PushChargedEvent(
		const FCleverTapProperties& ChargeDetails, const TArray<FCleverTapProperties>& Items) override;

	TOptional<FCleverTapPropertyValue> GetProperty(const FString& Key) override;

	void DecrementIntValue(const FString& Key, int Amount) override;
	void DecrementFloatValue(const FString& Key, float Amount) override;

	void IncrementIntValue(const FString& Key, int Amount) override;
	void IncrementFloatValue(const FString& Key, float Amount) override;

	void AddMultiValueForKey(const FString& Key, const FString& Value) override;
	void AddMultiValuesForKey(const FString& Key, const TArray<FString>& Values) override;
	void RemoveMultiValueForKey(const FString& Key, const FString& Value) override;
	void RemoveMultiValuesForKey(const FString& Key, const TArray<FString>& Values) override;
	void RemoveValueForKey(const FString& Key) override;
	void SetMultiValuesForKey(const FString& Key, const TArray<FString> Values) override;

	ECleverTapPushPermissionStatus GetPushPermissionStatus() override;
	void PromptForPushPermission(bool bFallbackToSettings) override;
	void PromptForPushPermissionWithAlertPrimer(const FCleverTapPushPrimerAlertConfig& PushPrimerAlertConfig) override;
	void PromptForPushPermissionWithHalfInterstitialPrimer(
		const FCleverTapPushPrimerHalfInterstitialConfig& PushPrimerHalfInterstitialConfig) override;

	void EnableOnPushNotificationClicked() override;
	void EnableOnOpenUrl() override;

	bool LocalizeAndroidNotificationChannel(
		const FString& ChannelID, const FText& ChannelName, const FText& ChannelDescription) override;

	bool LocalizeAndroidNotificationChannelGroup(const FString& GroupID, const FText& GroupName) override;
	void SetApplicationIconBadgeNumber(int32 Number) override;
	void SetForegroundPushMode(ECleverTapForegroundPushMode Mode) override;
	void GetActiveNotificationCount(TUniqueFunction<void(int32)> OnResult) override;

	void RegisterCleverTapUrlHandler(TUniqueFunction<bool(FString, ECleverTapChannel)> UrlHandler) override;

	void RegisterInAppNotificationFilter(TUniqueFunction<bool(const FCleverTapProperties&)> Filter) override;

	void DiscardInAppNotifications() override;
	void ResumeInAppNotifications() override;
	void SuspendInAppNotifications() override;
	void FetchInApps(TUniqueFunction<void(bool)> OnResult) override;
	void ClearInAppResources(bool bExpiredOnly) override;
	void SyncCustomTemplates(bool bIsProduction) override;
	void CustomTemplateSetPresented(const FString& TemplateName) override;
	void CustomTemplateSetDismissed(const FString& TemplateName) override;
	void CustomTemplateTriggerAction(const FString& TemplateName, const FString& ArgName) override;
	TOptional<FString> CustomTemplateGetString(const FString& TemplateName, const FString& ArgName) override;
	TOptional<bool> CustomTemplateGetBool(const FString& TemplateName, const FString& ArgName) override;
	TOptional<int64> CustomTemplateGetInt64(const FString& TemplateName, const FString& ArgName) override;
	TOptional<double> CustomTemplateGetDouble(const FString& TemplateName, const FString& ArgName) override;
	FCleverTapProperties CustomTemplateGetDictionary(const FString& TemplateName, const FString& ArgName) override;
	TOptional<FString> CustomTemplateGetFile(const FString& TemplateName, const FString& ArgName) override;
	FString CustomTemplateDescribe(const FString& TemplateName) override;
	static void BroadcastOnInAppsFetched(jlong NativeInstancePtr, int64 RequestId, bool bSuccess);

	void Unmute() override;
	void DismissPipInApp() override;
	void RecordDisplayUnitClickedEventForID(const FString& UnitID) override;
	void SetOffline(bool bIsOffline) override;
	void SetOptOut(bool bIsOptingOut) override;
	void SetNetworkInformationRecording(bool bEnableCollection) override;
	void SetLocale(const FString& Locale) override;

	void InitializeInbox() override;
	void FetchInbox() override;
	void ShowAppInbox(const FCleverTapInboxStyleConfig& StyleConfig) override;
	void DismissAppInbox() override;
	int32 GetInboxMessageCount() override;
	int32 GetInboxMessageUnreadCount() override;
	void DeleteInboxMessageForID(const FString& MessageId) override;
	void DeleteInboxMessagesForIDs(const TArray<FString>& MessageIds) override;
	void MarkReadInboxMessageForID(const FString& MessageId) override;
	void MarkReadInboxMessagesForIDs(const TArray<FString>& MessageIds) override;
	void RecordInboxNotificationViewedEventForID(const FString& MessageId) override;
	void RecordInboxNotificationClickedEventForID(const FString& MessageId) override;

	// App Inbox callbacks from Java (any thread); they hop to the game thread.
	static void BroadcastOnInboxInitialized(jlong NativeInstancePtr);
	static void BroadcastOnInboxMessagesUpdated(jlong NativeInstancePtr);
	static void BroadcastOnInboxFetched(jlong NativeInstancePtr, bool bSuccess);
	static void BroadcastOnInboxButtonClicked(jlong NativeInstancePtr, const FCleverTapProperties& CustomExtras);
	static void BroadcastOnInboxItemClicked(
		jlong NativeInstancePtr, const FString& MessageJson, int32 ContentPageIndex, int32 ButtonIndex);
	
	//Product Experience

	void DefineStringVariable(const FString& Name, const FString& DefaultValue) override;
	void DefineIntVariable(const FString& Name, int32 DefaultValue) override;
	void DefineInt64Variable(const FString& Name, int64 DefaultValue) override;
	void DefineFloatVariable(const FString& Name, float DefaultValue) override;
	void DefineDoubleVariable(const FString& Name, double DefaultValue) override;
	void DefineBoolVariable(const FString& Name, bool DefaultValue) override;
	void DefineStringMapVariable(const FString& Name, const TMap<FString, FString>& DefaultValue) override;
	void DefineFileVariable(const FString& Name) override;
	void FetchVariables() override;
	void SyncVariables() override;
	FString GetStringVariable(const FString& Name, const FString& DefaultValue) const override;
	int32 GetIntVariable(const FString& Name, int32 DefaultValue) const override;
	int64 GetInt64Variable(const FString& Name, int64 DefaultValue) const override;
	float GetFloatVariable(const FString& Name, float DefaultValue) const override;
	double GetDoubleVariable(const FString& Name, double DefaultValue) const override;
	bool GetBoolVariable(const FString& Name, bool DefaultValue) const override;
	TMap<FString, FString> GetStringMapVariable(const FString& Name, const TMap<FString, FString>& DefaultValue) const override;
	FString GetFileVariablePath(const FString& Name) const override;
	TArray<TMap<FString, FString>> GetVariants() override;

protected:
	FString GetAllInboxMessagesJson() override;
	FString GetUnreadInboxMessagesJson() override;
	FString GetInboxMessageJsonForId(const FString& MessageId) override;

public:

	// Called from JNI callbacks (Java calls back into C++)
	static void BroadcastOnVariablesFetched(jlong NativeInstancePtr, bool bSuccess);
	static void BroadcastOnVariablesChanged(jlong NativeInstancePtr);
};
