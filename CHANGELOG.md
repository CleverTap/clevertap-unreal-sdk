# Changelog
==========

## [1.5.0] - 2026-12-23

### Updated
- Android CleverTap SDK upgraded from **8.5.0** to **9.0.1** ([changelog](https://github.com/CleverTap/clevertap-android-sdk/blob/master/docs/CTCORECHANGELOG.md)).
- iOS CleverTap SDK upgraded from **7.9.0** to **7.9.2** ([changelog](https://github.com/CleverTap/clevertap-ios-sdk/blob/master/CHANGELOG.md)).
- Android push-templates upgraded from **2.0.0** to **2.8.0**. It adds the `android.permission.POST_PROMOTED_NOTIFICATIONS` permission to the merged manifest (used by Live Update templates on Android 16).
- **Breaking (Android):** CleverTap Android SDK 9.0.0 no longer supports ExoPlayer. Audio and video In-Apps and App Inbox messages need AndroidX Media3 (`androidx.media3:media3-exoplayer`, `media3-exoplayer-hls`, `media3-ui`). Without it, audio/video In-Apps are not shown and audio/video inbox messages are deleted from the device. The three lines are in `CleverTap_Android_UPL.xml`, commented out; uncomment them to turn Media3 on. The old ExoPlayer lines and ProGuard rules were removed.
- **Breaking (iOS):** the CleverTap iOS SDK now needs iOS 15.0 or higher (from 7.9.1). UE 5.2 projects already default to iOS 15.
- **Change (Android):** In-Apps still waiting to be shown when a session ends are no longer shown in the next session (Android SDK 9.0.1, same as iOS). For example, In-Apps queued while `SuspendInAppNotifications()` was on are dropped when the game is started again.

### Added
- `SetApplicationIconBadgeNumber(Number)` — sets the app icon badge number on iOS (`0` clears it), using `UNUserNotificationCenter setBadgeCount:` on iOS 16+ and `applicationIconBadgeNumber` on iOS 15. iOS only; no-op on Android and in the Editor. Blueprint category `CleverTap|Push`.
- `GetActiveNotificationCount(OnResult)` — gets how many of the app's notifications are currently shown in the notification tray (Android) or Notification Center (iOS), so games can build their own badge or unread indicator (on Android, e.g. with a launcher badge library). The count is delivered later on the game thread; group summaries aren't counted on Android; always 0 in the Editor. C++ (lambda) and Blueprint (`CleverTap|Push`, event pin).
- **App Inbox** (Android and iOS): `InitializeInbox()`, `FetchInbox()`, `ShowAppInbox(StyleConfig)` / `DismissAppInbox()` for the native inbox screen, `GetInboxMessageCount()` / `GetInboxMessageUnreadCount()`, `GetAllInboxMessages()` / `GetUnreadInboxMessages()` / `GetInboxMessageForId()` (typed `FCleverTapInboxMessage` structs, for building your own inbox UI), `MarkRead...` / `Delete...ForID(s)`, `RecordInboxNotificationViewed/ClickedEventForID()`, and the delegates `OnInboxInitialized`, `OnInboxMessagesUpdated`, `OnInboxFetched`, `OnInboxItemClicked`, `OnInboxButtonClicked`. The native inbox's look is set with the typed `FCleverTapInboxStyleConfig` (same fields as Unity's `CleverTapInboxStyleConfig`: texts, tabs, and colors that are only sent when switched on). C++ and Blueprint (`CleverTap|AppInbox`). The sample app has an inbox drawn with UMG (`UInGameInboxWidget`).
- `FetchInApps(OnResult)` and `ClearInAppResources(bExpiredOnly)`: fetch the latest in-app campaigns now (the result is passed to `OnResult` on the game thread), and delete downloaded in-app images and files (all of them, or only those of expired in-apps). C++ (lambda) and Blueprint (`CleverTap|InApp`). Android and iOS; in the Editor the fetch reports `false`.
- `SetForegroundPushMode(Mode)` (iOS): choose at runtime what happens when a push arrives while the game is open: `ShowBanner`, `OpenImmediately` (the behaviour with `bIOSPresentPushNotificationsInForeground=False`) or `NotificationCenterOnly`, which shows no banner, plays no sound and opens nothing, and leaves the push in Notification Center. Use it to keep pushes from interrupting a match. Overrides `bIOSPresentPushNotificationsInForeground` until the app restarts. No-op on Android and in the Editor. Blueprint category `CleverTap|Push`.
- **Custom code in-app templates** (Android and iOS, same as the Unity SDK): define templates and app functions in JSON files in `<Project>/CleverTap/CustomTemplates/`; the plugin packages them and registers them with the native SDK at launch. `OnCustomTemplatePresent`, `OnCustomFunctionPresent` and `OnCustomTemplateClose` hand the game a `UCleverTapTemplateContext` (argument getters, `SetPresented()`, `SetDismissed()`, `TriggerAction()`), and `SyncCustomTemplates()` uploads the definitions to the dashboard. C++ and Blueprint (`CleverTap|CustomTemplates`).
- **Rich push and push templates on iOS**, without engine changes: run `Plugins/CleverTap/Scripts/add_ios_push_extensions.py` on the packaged `.ipa`. It builds and signs a Notification Service Extension (images, GIFs, video; `CTNotificationService` 1.0.0) and a Notification Content Extension (carousels and other CleverTap templates; `CTNotificationContent` 2.0.1), and can record push impressions (`--record-impressions`). This replaces the `UE4.27_ExtensionSupport.patch` instructions in the README.
- iOS: fixed the broken `include/` header links of the bundled `CTNotificationService` extension sources, so the headers are now included in the plugin package.
- Android: the plugin now adds `com.google.android.material:material:1.12.0` to the Gradle build, which the native App Inbox screen needs (it was only added when using a local SDK `.aar`).
- The plugin now registers itself with the native SDKs as `Unreal` with its version (`setLibrary` + `setCustomSdkVersion`, e.g. `"Unreal":10500` for 1.5.0), so CleverTap can see which Unreal plugin version sends each request. Nothing to call; the version comes from `CleverTap.uplugin`.

### Fixed
- iOS, `bIOSPresentPushNotificationsInForeground=True`: a push that arrived while the game was open was shown as a banner but also handled as tapped at once (its deep link opened and a Notification Clicked event was recorded), and again when the player tapped the banner. It is now handled only when tapped. The banner now also plays the push's sound and sets the badge, like a background push.
- The plugin wrote player data (profiles, events, push and in-app payloads, CleverTap IDs, deep links) to the device log in development builds, and in Shipping builds with logging turned on. The log now shows `<hidden>` instead. To see the values while debugging, set `LogCleverTap=Verbose` (see the README).
- Android: reading a profile property, event, push or in-app payload that is a map left Java references behind on the game thread, which added up in long sessions.
- Android: the push service (`FcmMessageListenerService`) is now declared with `android:exported="false"`, so other apps can't start it. Push delivery is not affected: Firebase delivers messages through its own protected receiver.
- Changes made in **Project Settings → Plugins → CleverTap** were not saved to `Config/DefaultEngine.ini` (only to the per-user editor config), so Android and iOS packaging, which reads `DefaultEngine.ini`, never saw them. `UCleverTapConfig` is now `defaultconfig`, so every change there is written to `DefaultEngine.ini`.

### Docs
- README: "Log in with your own CleverTap ID" — how to use your own player ID as the CleverTap ID with `bUseCustomCleverTapId=True` and `OnUserLoginWithCleverTapId()` (both already supported).
- README: "App Icon Badge" — on Android the badge comes from channels with `bShowBadge=True`, and a push can set its own count with the `wzrk_bc` payload key; Android has no API for the app to set a badge number.

## [1.4.0] - 2026-10-28

### Updated
- Android CleverTap SDK upgraded from **8.4.1** to **8.5.0** ([changelog](https://github.com/CleverTap/clevertap-android-sdk/blob/master/docs/CTCORECHANGELOG.md)).
- iOS CleverTap SDK upgraded from **7.8.1** to **7.9.0** ([changelog](https://github.com/CleverTap/clevertap-ios-sdk/blob/master/CHANGELOG.md#version-790-october-15-2026)).

### Added
- `UCleverTapGameEvents` — typed gameplay event helpers that wrap `PushEventWithProperties`: `RecordResourceEvent`, `RecordLevelEvent`, `RecordGameEvent`, `RecordAdEvent` and `RecordErrorEvent`, sent as `GameEvent_Resource`, `GameEvent_Level`, `GameEvent_Design`, `GameEvent_Ad` and `GameEvent_Error`. Callable from C++ and Blueprint (`CleverTap|Gaming`). These are custom events: they count toward your custom event limit and CleverTap doesn't treat them specially.
- `UCleverTapGameEvents::RecordSubscriptionEvent()` — typed subscription lifecycle events (`TrialStarted`, `PaidConversion`, `Renewed`, `Cancelled`, `BillingFailed`, `Expired`, `Restored`, `Refunded`) with optional price, currency and period, sent as `GameEvent_Subscription` (a custom event; it doesn't record revenue like a Charged event). Call it from your own store/IAP callbacks. An empty `ProductId` drops the event and logs a warning.
- `SetLocale(Locale)` — overrides the locale CleverTap reports for the user (default: the device locale), e.g. `"fr_FR"`, so campaigns use the language the player picked in-game. The override is not persisted by the native SDKs: call it at every launch with the saved language and again on each change. Empty strings are ignored.

### Fixed — Android
- **Push templates not rendered with manual initialization**: `PushTemplateNotificationHandler` was only registered when the Android build read `bAutoInitializeSharedInstance=True` from `DefaultEngine.ini`. The C++ default is `True`, but the Android packaging step treats a missing key as `False`, so games that set it to `False` (manual initialization) or left it out of the INI received rich template pushes as plain notifications. The handler is now always registered in `GameApplication.onCreate()`.

## [1.3.0] - 2026-08-12

### Updated
- Android CleverTap SDK upgraded from **8.0.0** to **8.4.1** (local custom-patched AAR replaced with Maven Central release)
- iOS CleverTap SDK upgraded from **7.6.0** to **7.8.1** (framework built from source and bundled)

### Added
- `Unmute()` — resumes event recording and network traffic after the SDK has been muted. Android-only; no-op on iOS and Null/Editor. Added in Android SDK 8.1.0.
- `DismissPipInApp()` — dismisses the currently visible Picture-in-Picture (PIP) in-app notification, freeing the display slot for the next queued in-app. Full implementation on Android (SDK 8.4.1) and iOS (SDK 7.8.1); no-op on Null/Editor.
- `RecordDisplayUnitClickedEventForID(UnitID)` — no-op placeholder for API parity with Android SDK 8.4.1 / iOS SDK 7.8.1. Display Units not yet implemented in the Unreal plugin.
- `PauseSDK()` / `ResumeSDK()` — gaming-context aliases for `SetOffline(true/false)`. Call `PauseSDK()` at the start of latency-sensitive gameplay sequences (boss fights, cutscenes) to prevent SDK network calls from causing frame stutters; call `ResumeSDK()` when the sequence ends to flush queued events. Exposed as Blueprint nodes under `CleverTap|Gaming`.
- `GetVariants()` — returns the active A/B test variants currently assigned to the user as `TArray<TMap<FString,FString>>`. Each entry is a property dictionary for one variant (e.g. `"id"`, `"name"`). Returns an empty array if no variants are active. C++ only (TArray<TMap> is not Blueprint-serializable).

### Fixed — Android
- **Removed local AAR workaround**: The custom-patched `clevertap-android-sdk-8.4.0.aar` has been deleted. The SDK is now consumed from Maven Central (`com.clevertap.android:clevertap-android-sdk:8.4.1`), which includes the fragmentless banner support natively. The `AndroidLocalCleverTapSdkAarPath` config key is still supported for overriding to a local AAR if needed.
- **Fragment-based in-app notifications crashing on `GameActivity`**: Unreal Engine's `GameActivity` does not extend `AppCompatActivity`, causing fragment-based in-app renderers (header, footer) to throw `ClassCastException` at display time. Added `CLEVERTAP_INAPP_FRAGMENTLESS_BANNERS=1` metadata to `AndroidManifest.xml` via UPL to enable the SDK's fragment-free rendering path. Note: campaigns must use **HTML** banner type (not Native) for this path to apply.
- **FileProvider registration**: Added `androidx.core.content.FileProvider` declaration to `AndroidManifest.xml` via UPL, along with a `clevertap_file_provider_paths.xml` resource. Required for sharing private-storage file paths (e.g. PE file variables) on Android 7+.

### Fixed — Sample App
- **Login not persisted across restarts on Android**: `SaveGameToSlot` silently failed on Android 11+ due to scoped storage blocking writes outside the app's `files/` directory. Fixed by bypassing UE's `ISaveGameSystem` — save/load/delete now use `FPlatformMisc::GamePersistentDownloadDir()` (maps to `getExternalFilesDir()`) with `FFileHelper` for direct file I/O.
- **"Delete Login Info" not logging out**: `DeleteSaveState()` deleted the save file but `SyncSaveStateToViewModels` (bound to `OnViewModelChanged`) immediately re-created it when ViewModel changes fired during UI teardown. Fixed by adding `EndDisplay_MainMenu()` which unbinds the delegate before teardown, and calling `SetUIState(Login)` from `DeleteSaveState()` to navigate back to the Login screen.
- **SaveState null crash on first launch**: `CppDemonstrationHUD` now correctly handles a null result from `LoadGameFromSlot` (first launch, no save file) and falls back to the Login state instead of dereferencing a null pointer.
- **PE tab: file variable preview**: Added `OpenPEFileVariable()` to `CleverTapSampleBlueprintFunctionLibrary`. Opens a PE file variable using the OS viewer (QuickLook on iOS, FileProvider intent on Android).

### Internal
- Android: Media3 / ExoPlayer dependency block added as commented-out opt-in. Uncomment in `CleverTap_Android_UPL.xml` if PIP video in-app notifications are needed.

## [1.2.0] - 2026-06-08

### Added — Product Experiences (PE) Variables
Full PE Variables support on Android and iOS, matching the CleverTap Unity SDK's variable type coverage.

**Supported variable types:**
boolean
byte
short
int
long
float
double
String
File
Dictionary

### Fixed — iOS
- `enablePersonalization` is now called during SDK initialisation on iOS. This is required for PE Variables (and the Personalization API in general) to function — without it, variable definitions and fetch calls are silently ignored.

### Internal
- Android: added `androidx.lifecycle:lifecycle-runtime-ktx:2.6.2` and `kotlinx-coroutines-android:1.7.3` to the local-AAR dependency block. SDK 8.0.0 introduced `InAppTimerManager.kt` which uses Kotlin coroutines with lifecycle scope; Gradle does not resolve transitive dependencies for local AARs so these must be declared explicitly. `kotlin-stdlib` is intentionally omitted to prevent DEX method-count overflow (the Unreal build chain already bundles it).

## [1.1.0] - 2026-05-04

### Fixed — iOS push notifications
- **Push permission dialog never appeared**: `PromptForPushPermission` was calling `registerForRemoteNotifications` without first calling `requestAuthorizationWithOptions:`. iOS requires explicit authorization before registration; without it the call is a silent no-op. Now correctly requests authorization and only registers once the user grants permission.
- **Push permission status always showed UNKNOWN**: `GetPushPermissionStatus` was initialized to `Unknown` at startup and never queried the real iOS state. Now queries `getNotificationSettingsWithCompletionHandler:` at init so the returned status is accurate immediately.
- **APNs token never reached CleverTap (dashboard showed "Unsubscribed")**: The plugin had a `SetPushToken` implementation but nothing ever invoked it. Added a swizzle on `application:didRegisterForRemoteNotificationsWithDeviceToken:` in the AppDelegate — the same interception pattern used for other push callbacks — to forward the token directly to CleverTap. Also handles the case where UE 5.x does not implement this method by injecting it outright.
- **Race condition on reinstalls**: On reinstalls where permission was already granted, iOS delivers the APNs token at startup before CleverTap had subscribed to receive it, silently losing the token. Fixed by re-calling `registerForRemoteNotifications` after subscribing, forcing iOS to re-deliver the current token.
- **Silent registration failures**: Added swizzle on `application:didFailToRegisterForRemoteNotificationsWithError:` so any APNs registration failure is logged clearly instead of disappearing silently.
- **Notification swizzles failing when delegate not yet set**: `EnsurePushNotificationMonitoring` read `UNUserNotificationCenter.delegate` to determine which class to swizzle. If the delegate was nil at init time, the `willPresentNotification` and `didReceiveNotificationResponse` swizzles would silently fail. Now falls back to `AppDelegateClass` when nil.

### Added — iOS
- `bIOSAutoRequestPushPermission` config flag (default `false`): when enabled, push notification permission is requested automatically on first launch without requiring an explicit `PromptForPushPermission` call.

### Updated
- Android CleverTap SDK upgraded from 7.4.0 to **8.0.0**
- iOS CleverTap SDK upgraded from 7.2.0 to **7.6.0**

### Internal changes
- Updated temporary local AAR workaround — Android SDK now consumed via Maven Central by default and aar for the htmlBanners
- Plugin version bumped to 1.1.0

## [1.0.0] - 2025-07-17

### Added
- ProGuard/R8 rules support for release builds
- Local AAR override option via `AndroidLocalCleverTapSdkAarPath` for custom SDK builds
- Blueprint support for all CleverTap APIs
- Initial Unreal Engine 5 support
- Custom HTML header & footer in-app notifications on Android

## [0.0.3] - 2025-05-27

### Added
- In-app notification support (iOS and Android)
- `SuspendInAppNotifications`, `ResumeInAppNotifications`, `DiscardInAppNotifications`
- In-app notification delegates and button click callbacks

## [0.0.2] - 2025-05-12

### Added
- Push notification integration for iOS (APNs) and Android (FCM)
- `PromptForPushPermission`, `IsPushPermissionGranted`, `PromptPushPrimer`
- Push notification click callbacks
- iOS engine patch for full notification support when app is closed (`iOSSavedRemoteNotifications.patch`)

## [0.0.1] - 2025-04-10 (initial release)

### Added
- Android CleverTap SDK 7.4.0 (local AAR) and iOS CleverTap SDK 7.2.0
- User profile management (`OnUserLogin`, `PushProfile`, `GetCleverTapID`)
- Event recording (`PushEvent`, `PushChargedEvent`)
- Multi-value profile properties (add, remove, set)
- Increment / decrement numeric profile values
- Offline mode and opt-out controls
- Deep link handling
