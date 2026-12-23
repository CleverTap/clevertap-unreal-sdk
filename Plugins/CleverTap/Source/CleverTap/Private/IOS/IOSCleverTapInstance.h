// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapInstance.h"
#include "IOSCleverTapInstance.generated.h"

@class CleverTapSDKListener;
@class CleverTap;
@class CTVar;
@class NSDictionary;
@class NSString;
@class NSURL;
@class UIApplication;

/**
 * The IOS implementation of UCleverTapInstance
 */
UCLASS(NotBlueprintable)
class CLEVERTAP_API UIOSCleverTapInstance : public UCleverTapInstance {
  ~UIOSCleverTapInstance();

public:
  GENERATED_BODY()

  static UIOSCleverTapInstance *
  CreateFromNativeInstance(CleverTap *NativeInstance);

  static void HandleWillPresentNotification(NSDictionary *UserInfo);
  // The SetForegroundPushMode choice, or ConfigMode (from bIOSPresentPushNotificationsInForeground) if none was made.
  static ECleverTapForegroundPushMode GetForegroundPushMode(ECleverTapForegroundPushMode ConfigMode);
  static void HandleDidReceiveNotificationResponse(NSDictionary *UserInfo);
  static void HandleRemoteNotificationToken(NSData *DeviceToken);

  void CachePushPermissionStatus(bool bIsGranted);
  void HandleInAppNotificationButtonClicked(
      const FCleverTapProperties &ButtonProperties);
  void
  HandleInAppNotificationDismissed(const FCleverTapProperties &Extras,
                                   const FCleverTapProperties &ActionExtras);
  void HandleInAppNotificationShown(const FCleverTapProperties &Notification);
  void HandlePushNotificationTapped(const FCleverTapProperties &Extras);
  bool HandleUrl(FString Url, ECleverTapChannel Channel);
  void SetPushToken(const TArray<uint8> &Token);
  void HandleInboxInitialized(bool bSuccess);
  void HandleInboxItemClicked(const FString &MessageJson, int32 ContentPageIndex,
                              int32 ButtonIndex);
  static bool IsValidInstance(const UIOSCleverTapInstance *Instance);
  bool ShouldShowInAppNotification(const FCleverTapProperties &Extras) const;

  // <UCleverTapInstance>
  FString GetCleverTapId() override;

  void OnUserLogin(const FCleverTapProperties &Profile) override;
  void OnUserLoginWithCleverTapId(const FCleverTapProperties &Profile,
                                  const FString &CleverTapId) override;

  void PushProfile(const FCleverTapProperties &Profile) override;
  TOptional<FCleverTapPropertyValue> GetProperty(const FString &Key) override;
  void DecrementIntValue(const FString &Key, int Amount) override;
  void DecrementFloatValue(const FString &Key, float Amount) override;
  void IncrementIntValue(const FString &Key, int Amount) override;
  void IncrementFloatValue(const FString &Key, float Amount) override;
  void AddMultiValueForKey(const FString &Key, const FString &Value) override;
  void AddMultiValuesForKey(const FString &Key,
                            const TArray<FString> &Values) override;
  void RemoveMultiValueForKey(const FString &Key,
                              const FString &Value) override;
  void RemoveMultiValuesForKey(const FString &Key,
                               const TArray<FString> &Values) override;
  void RemoveValueForKey(const FString &Key) override;
  void SetMultiValuesForKey(const FString &Key,
                            const TArray<FString> Values) override;

  void PushEvent(const FString &EventName) override;
  void
  PushEventWithProperties(const FString &EventName,
                          const FCleverTapProperties &EventProperties) override;
  void PushChargedEvent(const FCleverTapProperties &ChargeDetails,
                        const TArray<FCleverTapProperties> &Items) override;

  ECleverTapPushPermissionStatus GetPushPermissionStatus() override;
  void PromptForPushPermission(bool bFallbackToSettings) override;
  void PromptForPushPermissionWithAlertPrimer(
      const FCleverTapPushPrimerAlertConfig &PushPrimerAlertConfig) override;
  void PromptForPushPermissionWithHalfInterstitialPrimer(
      const FCleverTapPushPrimerHalfInterstitialConfig
          &PushPrimerHalfInterstitialConfig) override;
  void EnableOnPushNotificationClicked() override;

  void EnableOnOpenUrl() override;
  void RegisterCleverTapUrlHandler(
      TUniqueFunction<bool(FString, ECleverTapChannel)> UrlHandler) override;

  void RegisterInAppNotificationFilter(
      TUniqueFunction<bool(const FCleverTapProperties &)> Filter) override;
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

  void Unmute() override;
  void DismissPipInApp() override;
  void RecordDisplayUnitClickedEventForID(const FString& UnitID) override;
  void SetOffline(bool bIsOffline) override;
  void SetOptOut(bool bIsOptingOut) override;
  void SetNetworkInformationRecording(bool bEnableCollection) override;
  void SetLocale(const FString& Locale) override;

  bool
  LocalizeAndroidNotificationChannel(const FString &ChannelID,
                                     const FText &ChannelName,
                                     const FText &ChannelDescription) override;
  bool LocalizeAndroidNotificationChannelGroup(const FString &GroupID,
                                               const FText &GroupName) override;
  void SetApplicationIconBadgeNumber(int32 Number) override;
  void SetForegroundPushMode(ECleverTapForegroundPushMode Mode) override;
  void GetActiveNotificationCount(TUniqueFunction<void(int32)> OnResult) override;
  // </UCleverTapInstance>
	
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

protected:
	FString GetAllInboxMessagesJson() override;
	FString GetUnreadInboxMessagesJson() override;
	FString GetInboxMessageJsonForId(const FString& MessageId) override;

private:
  bool IsRegisteredForPushNotificationClicked() const;
  void SetIsRegisteredForPushNotificationClicked();
  bool IsOpenURLEnabled() const;
  void SetOpenURLEnabled();
  void HandleOnOpenURL(UIApplication *App, NSURL *URL, NSString *Source,
                       id Annotation);
	
private:
  mutable FCriticalSection CriticalSection;
  CleverTap *NativeInstance{};
  CleverTapSDKListener *SDKListener{};
  TArray<FString> OpenURLQueue;
  FDelegateHandle OnURLOpenHandle;
  FDelegateHandle OnPushTokenHandle;
  TUniqueFunction<bool(FString, ECleverTapChannel)> UrlHandler;
  TUniqueFunction<bool(const FCleverTapProperties &)> InAppNotificationFilter;
  TAtomic<uint8> PushPermissionStatus{};
  TAtomic<uint8> StateFlags{};
	
  static TArray<UIOSCleverTapInstance *> AllInstances;
  NSMutableDictionary<NSString*, CTVar*>* Variables;
  TAtomic<bool> bVariablesChangedRegistered{false};
  // FetchInApps() callbacks waiting for the SDK (game thread only). The SDK keeps one block, so all are answered together.
  TArray<TUniqueFunction<void(bool)>> PendingInAppsFetched;
  bool bInboxUpdatedBlockRegistered = false;
};
