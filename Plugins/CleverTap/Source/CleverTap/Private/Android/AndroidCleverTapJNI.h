// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapInstanceConfig.h"
#include "CleverTapLogLevel.h"
#include "CleverTapProperties.h"
#include "CleverTapPushPrimerConfig.h"

#include "Android/AndroidApplication.h"

namespace CleverTapSDK { namespace Android { namespace JNI {

jclass GetCleverTapAPIClass(JNIEnv* Env);
void SetDefaultConfig(JNIEnv* Env, const FCleverTapInstanceConfig& Config);

jobject GetDefaultInstance(JNIEnv* Env);
jobject GetDefaultInstance(JNIEnv* Env, const FString& CleverTapId);
void RegisterUnrealSdk(JNIEnv* Env, jobject CleverTapInstance);

const char* CleverTapLogLevelJavaName(ECleverTapLogLevel LogLevel);
bool SetDebugLevel(JNIEnv* Env, ECleverTapLogLevel Level);

bool LocalizeNotificationChannel(
	JNIEnv* Env, const FString& ChannelId, const FText& ChannelName, const FText& Description);

bool LocalizeNotificationChannelGroup(JNIEnv* Env, const FString& GroupId, const FText& GroupName);
int32 GetActiveNotificationCount(JNIEnv* Env);

jobject CreateUECleverTapListener(JNIEnv* Env, jobject CleverTapInstance, void* NativeInstance);
void RegisterPushPermissionResponseListener(JNIEnv* Env, jobject CleverTapInstance, jobject ListenerInstance);
void SetPushNotificationClickedListener(JNIEnv* Env, jobject CleverTapInstance, jobject ListenerInstance);
void SetInAppNotificationListener(JNIEnv* Env, jobject CleverTapInstance, jobject ListenerInstance);
void SetInAppNotificationButtonListener(JNIEnv* Env, jobject CleverTapInstance, jobject ListenerInstance);

void DiscardInAppNotifications(JNIEnv* Env, jobject CleverTapInstance);
void ResumeInAppNotifications(JNIEnv* Env, jobject CleverTapInstance);
void SuspendInAppNotifications(JNIEnv* Env, jobject CleverTapInstance);
bool FetchInApps(JNIEnv* Env, jobject CleverTapInstance, jlong NativeInstancePtr, jlong RequestId);
void ClearInAppResources(JNIEnv* Env, jobject CleverTapInstance, bool bExpiredOnly);

// Custom code templates (UECleverTapTemplates.java). All are safe for an inactive template name.
void SetCustomTemplatesNativeInstance(JNIEnv* Env, jlong NativeInstancePtr);
void SyncCustomTemplates(JNIEnv* Env, jobject CleverTapInstance);
void CustomTemplateSetPresented(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName);
void CustomTemplateSetDismissed(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName);
void CustomTemplateTriggerAction(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
TOptional<FString> CustomTemplateGetString(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
TOptional<bool> CustomTemplateGetBool(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
TOptional<int64> CustomTemplateGetInt64(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
TOptional<double> CustomTemplateGetDouble(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
FCleverTapProperties CustomTemplateGetDictionary(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
TOptional<FString> CustomTemplateGetFile(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName, const FString& ArgName);
FString CustomTemplateDescribe(JNIEnv* Env, jobject CleverTapInstance, const FString& TemplateName);

FString GetCleverTapID(JNIEnv* Env, jobject CleverTapInstance);

void OnUserLogin(JNIEnv* Env, jobject CleverTapInstance, jobject Profile);
void OnUserLogin(JNIEnv* Env, jobject CleverTapInstance, jobject Profile, const FString& CleverTapID);
void PushProfile(JNIEnv* Env, jobject CleverTapInstance, jobject Profile);

void PushEvent(JNIEnv* Env, jobject CleverTapInstance, const FString& EventName);
void PushEvent(JNIEnv* Env, jobject CleverTapInstance, const FString& EventName, jobject Actions);
void PushChargedEvent(JNIEnv* Env, jobject CleverTapInstance, jobject Actions, jobject Items);

jobject GetProperty(JNIEnv* Env, jobject CleverTapInstance, const FString& Key);

void DecrementValue(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, int Amount);
void DecrementValue(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, double Amount);

void IncrementValue(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, int Amount);
void IncrementValue(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, double Amount);

void AddMultiValueForKey(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, const FString& Value);
void AddMultiValuesForKey(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, const TArray<FString>& Values);
void RemoveMultiValueForKey(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, const FString& Value);
void RemoveMultiValuesForKey(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, const TArray<FString>& Values);
void RemoveValueForKey(JNIEnv* Env, jobject CleverTapInstance, const FString& Key);
void SetMultiValuesForKey(JNIEnv* Env, jobject CleverTapInstance, const FString& Key, const TArray<FString> Values);

bool IsPushPermissionGranted(JNIEnv* Env, jobject CleverTapInstance);
void PromptForPushPermission(JNIEnv* Env, jobject CleverTapInstance, bool bFallbackToSettings);

jobject CreatePushPrimerConfigJSON(JNIEnv* Env, const FCleverTapPushPrimerAlertConfig& PushPrimerAlertConfig);
jobject CreatePushPrimerConfigJSON(
	JNIEnv* Env, const FCleverTapPushPrimerHalfInterstitialConfig& PushPrimerHalfInterstitialConfig);
void PromptPushPrimer(JNIEnv* Env, jobject CleverTapInstance, jobject PrimerConfigJSON);

void Unmute(JNIEnv* Env, jobject CleverTapInstance);
void DismissPipInApp(JNIEnv* Env, jobject CleverTapInstance);
void SetOffline(JNIEnv* Env, jobject CleverTapInstance, bool bIsOffline);
void SetOptOut(JNIEnv* Env, jobject CleverTapInstance, bool bIsOptingOut);
void EnableDeviceNetworkInfoReporting(JNIEnv* Env, jobject CleverTapInstance, bool bEnableCollection);
void SetLocale(JNIEnv* Env, jobject CleverTapInstance, const FString& Locale);

void EnableIntentNotifications(JNIEnv* Env);

// App Inbox
void RegisterInboxListeners(JNIEnv* Env, jobject CleverTapInstance, jlong NativeInstancePtr);
void InitializeInbox(JNIEnv* Env, jobject CleverTapInstance);
bool FetchInbox(JNIEnv* Env, jobject CleverTapInstance, jlong NativeInstancePtr);
void ShowAppInbox(JNIEnv* Env, jobject CleverTapInstance, const FString& StyleConfigJson);
void DismissAppInbox(JNIEnv* Env, jobject CleverTapInstance);
int32 GetInboxMessageCount(JNIEnv* Env, jobject CleverTapInstance);
int32 GetInboxMessageUnreadCount(JNIEnv* Env, jobject CleverTapInstance);
FString GetAllInboxMessagesJson(JNIEnv* Env, jobject CleverTapInstance);
FString GetUnreadInboxMessagesJson(JNIEnv* Env, jobject CleverTapInstance);
FString GetInboxMessageJsonForId(JNIEnv* Env, jobject CleverTapInstance, const FString& MessageId);
void DeleteInboxMessage(JNIEnv* Env, jobject CleverTapInstance, const FString& MessageId);
void DeleteInboxMessagesForIDs(JNIEnv* Env, jobject CleverTapInstance, const TArray<FString>& MessageIds);
void MarkReadInboxMessage(JNIEnv* Env, jobject CleverTapInstance, const FString& MessageId);
void MarkReadInboxMessagesForIDs(JNIEnv* Env, jobject CleverTapInstance, const TArray<FString>& MessageIds);
void PushInboxNotificationViewedEvent(JNIEnv* Env, jobject CleverTapInstance, const FString& MessageId);
void PushInboxNotificationClickedEvent(JNIEnv* Env, jobject CleverTapInstance, const FString& MessageId);

// Product Experiences (Variables)
void DefineStringVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, const FString& DefaultValue);
void DefineIntVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, int32 DefaultValue);
void DefineInt64Variable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, int64 DefaultValue);
void DefineFloatVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, float DefaultValue);
void DefineDoubleVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, double DefaultValue);
void DefineBoolVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, bool DefaultValue);
void DefineStringMapVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, const TMap<FString, FString>& DefaultValue);
void DefineFileVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name);
void FetchVariables(JNIEnv* Env, jobject CleverTapInstance, jlong NativeInstancePtr);
void SyncVariables(JNIEnv* Env, jobject CleverTapInstance);
FString GetStringVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, const FString& DefaultValue);
int32 GetIntVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, int32 DefaultValue);
int64 GetInt64Variable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, int64 DefaultValue);
float GetFloatVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, float DefaultValue);
double GetDoubleVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, double DefaultValue);
bool GetBoolVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, bool DefaultValue);
TMap<FString, FString> GetStringMapVariable(JNIEnv* Env, jobject CleverTapInstance, const FString& Name, const TMap<FString, FString>& DefaultValue);
FString GetFileVariablePath(JNIEnv* Env, jobject CleverTapInstance, const FString& Name);
TArray<TMap<FString, FString>> GetVariants(JNIEnv* Env, jobject CleverTapInstance);

}}} // namespace CleverTapSDK::Android::JNI
