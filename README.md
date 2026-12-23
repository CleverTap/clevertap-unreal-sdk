# Plugin Integration

## Getting the Plugin

### Option A — Download from GitHub Releases (Recommended)
1. Go to the [Releases page](https://github.com/CleverTap/clevertap-unreal-sdk/releases) and download `CleverTap-UnrealPlugin-v*.*.*.zip`.
2. Extract the zip — it contains a single `CleverTap` folder.
3. Copy the `CleverTap` folder into your Unreal project's `Plugins/` directory (create it if it doesn't exist).

### Option B — Clone the Repository
Clone the sample application repository into a temporary folder to get access to the CleverTap Unreal plugin.
```bash
git clone --depth 1 https://github.com/CleverTap/clevertap-unreal-sdk.git
```
Copy the `clevertap-unreal-sdk\Plugins\CleverTap` folder to your Unreal project's `Plugins/` directory.
## Integration
### Generic Integration
Add the following to the `Plugins` section of your Unreal project's `.uproject` file.
```json
{
	"Plugins": [
		{
			"Name": "CleverTap",
			"Enabled": true
		}
	]
}
```
### C++ Integration
Add the following to the C++ gameplay module's `PrivateDependencyModuleNames` property in each `*.Target.cs` file's class constructor.
```csharp
PrivateDependencyModuleNames.Add("CleverTap");
```
If you use any of the public CleverTap types in your module's public types then you should add it to the `PublicDependencyModuleNames` property instead.
## Configuration
In your project's `Config\DefaultEngine.ini` file add the following block at the end.
```ini
[/Script/CleverTap.CleverTapConfig]
ProjectId= ;Add your project Id here. This is found on your project's CleverTap dashboard
ProjectToken= ;Add your project token here. This is found on your project's CleverTap dashboard
RegionCode= ;Reference https://developer.clevertap.com/docs/idc#ios to determine what region code string to put here
```
Alternatively you can edit the Plugin's settings in the UE4Editor.

## Initialization
By default, with `bAutoInitializeSharedInstance` set to `true` in `Config\DefaultEngine.ini`, the `UCleverTapSubsystem`
will automatically initialize the CleverTap SDK and the default shared instance. It is recommended not to set this to
`false` as it is only currently partially supported on iOS.

## Encryption of PII Data
PII data is stored across the SDK and could be sensitive information. 
You can enable encryption for PII data such as Email, Identity, Name, and Phone.
Currently, two levels of encryption are supported:
- None: All stored data is in plaintext (the default)
- Medium: PII data is encrypted completely

The only way to set the encryption level for the default instance is from `Config/DefaultEngine.ini`:
```ini
[/Script/CleverTap.CleverTapConfig]
EncryptionLevel=Medium
```

Different instances can have different encryption levels. To set an encryption level for an additional instance, set the `EncryptionLevel` field in the `FCleverTapInstanceConfig` used to create it.


## Push Notification Configuration
CleverTap allows you to send push notifications to your applications from our dashboard, once the user has granted permission in response to a call to `PromptForPushPermission()`. 

Each platform requires slightly different setup.

### Android - Configure Firebase Cloud Messaging (FCM)
To use the default CleverTap notification implementation with Firebase:

1. Follow [these instructions](https://developer.clevertap.com/docs/android-push) to create and register your firebase credentials in the CleverTap dashboard.

2. Copy the generated `google-services.json` to somewhere in your project directory (e.g. `Config`).

3. In your project's `Config/DefaultEngine.ini` ensure `bAndroidIntegrateFirebase` is `True` and `AndroidGoogleServicesJsonPath` is the project-relative path to where you copied `google-services.json`. 

```ini
[/Script/CleverTap.CleverTapConfig]
bAndroidIntegrateFirebase=True
AndroidGoogleServicesJsonPath=Config/Android/google-services.json
```

### Android - Configure Push Notification Channels 

Android requires push notifications to be delivered via pre-defined notification channels. These channels let users customize how different types of notifications behave (e.g., sound, vibration, visibility).

Because channels must be registered during Java's `GameApplication.onCreate()` - before Unreal Engine has initialized - they cannot be created dynamically from C++. Instead, they must be preconfigured in your project’s `Config/DefaultEngine.ini`.

#### Basic Setup 
Define up to 100 channels in your DefaultEngine.ini. Only the ID field is required - this is the unique identifier for the channel.

```ini
[/Script/CleverTap.CleverTapConfig]
AndroidNotificationChannelSlot1=ID="general" | Name="General" | Description="General Notifications" | Importance=IMPORTANCE_DEFAULT | bShowBadge=True
AndroidNotificationChannelSlot2=ID="news" | Name="News Updates" | Description="Important news and alerts" | Importance=IMPORTANCE_HIGH | bShowBadge=True | Sound="news_alert.wav"
```
Valid Importance values: `IMPORTANCE_NONE`, `IMPORTANCE_MIN`, `IMPORTANCE_LOW`, `IMPORTANCE_DEFAULT`, `IMPORTANCE_HIGH`, `IMPORTANCE_MAX`.

The sound files must be included in the APK's `res/raw`; see the `AndroidSoundsDir` setting for more information.


> [!NOTE]
> - The plugin’s `CleverTap_Android_UPL.xml` reads these entries and injects the required Java into `GameApplication.onCreate()`. Errors in the `ini` syntax will cause the compilation of `GameApplication.java` to fail.
> - The `AndroidNotificationChannelSlot` settings can only be edited directly in your project’s `Config/DefaultEngine.ini`; they are **not** available in the `Project Settings` GUI.

#### App Icon Badge

`bShowBadge` controls the app icon badge on Android: when it is `True`, the launcher shows a badge on the app icon while a notification from that channel is unread. Android has no API for the app to set a badge number. A push can carry its own count instead: the Android SDK reads `wzrk_bc` (badge count) and `wzrk_bi` (badge icon type) from the push payload and applies them to the notification. Whether the launcher shows a number or only a dot depends on the device.

On iOS, set the number directly with `SetApplicationIconBadgeNumber()` (pass `0` to clear it). It is iOS only; on Android and in the Editor it does nothing. It is also available in Blueprint under `CleverTap|Push`.

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.SetApplicationIconBadgeNumber(3); // iOS only
```

#### Get the Number of Notifications in the Tray

Use this to build your own badge, for example an unread indicator in your game's UI, or an app icon badge on Android with a launcher badge library of your choice. It returns how many of your app's notifications are currently shown in the notification tray (Android) or Notification Center (iOS). Notifications the user has opened or dismissed are not counted.

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.GetActiveNotificationCount([](int32 Count)
{
	UE_LOG(LogTemp, Display, TEXT("%d notification(s) in the tray"), Count);
	// e.g. update your badge here
});
```

The result arrives later, on the game thread. In Blueprint, connect an event to the `OnResult` pin of **Get Active Notification Count** (`CleverTap|Push`). It counts all of your app's notifications, not only CleverTap ones. On Android, group summary notifications are not counted. In the Editor the count is always 0. Call it again whenever you need a fresh value, for example when the app comes back to the foreground.

#### Channel Localization 
You can set the channel’s display name and description at runtime using Unreal's localization system. If you use runtime localization, there's no need to specify `Name` or `Description` in the `.ini`.

```ini
[/Script/CleverTap.CleverTapConfig]
AndroidNotificationChannelSlot1=ID="general" | Importance=IMPORTANCE_DEFAULT | bShowBadge=True
AndroidNotificationChannelSlot2=ID="news" | Importance=IMPORTANCE_HIGH | bShowBadge=True
```

##### C++
```c++
UCleverTapSubsystem* CleverTapSys = GEngine->GetEngineSubsystem<UCleverTapSubsystem>();
UCleverTapInstance& CleverTap = CleverTapSys->SharedInstance();
CleverTap.LocalizeAndroidNotificationChannel(TEXT("general"),
        NSLOCTEXT("CleverTapSample", "ChannelName_general", "General"),
        NSLOCTEXT("CleverTapSample", "ChannelDesc_general", "General Notifications"));
```

##### Blueprint
![Calling LocalizeAndroidNotificationChannel in Blueprint](/Docs/Images/BP_LocalizeAndroidNotificationChannel.png)

#### Channel Grouping 
You can define up to 10 notification channel groups to categorize related channels.
Each group is declared in your `.ini`, and channels can reference them using `Group="group_id"`.

```ini
[/Script/CleverTap.CleverTapConfig]
AndroidNotificationChannelGroupSlot1=ID="general" | Name="General"
AndroidNotificationChannelSlot1=ID="general" | Group="general" | Importance=IMPORTANCE_DEFAULT | bShowBadge=True
```

Group names can be localized at runtime, just like channels.
Call `LocalizeAndroidNotificationChannelGroup()` early in startup and again after locale changes.

##### C++
```c++
UCleverTapSubsystem* CleverTapSys = GEngine->GetEngineSubsystem<UCleverTapSubsystem>();
UCleverTapInstance& CleverTap = CleverTapSys->SharedInstance();
CleverTap.LocalizeAndroidNotificationChannelGroup( TEXT("general"), 
        NSLOCTEXT("CleverTapSample", "ChannelGroupName_general", "General"));
```

##### Blueprint
![Calling LocalizeAndroidNotificationChannelGroup in Blueprint](/Docs/Images/BP_LocalizeAndroidNotificationChannelGroup.png)

### Default Android Notification Channel
You can define a specific notification channel that CleverTap will use if the channel provided in the push payload is not registered by your app. This ensures that push notifications are displayed consistently even if the app's notification channels are not set up.

In case the SDK does not find the default channel ID specified in the manifest, it will automatically fall back to using a default channel called `Miscellaneous`. This ensures that push notifications are still delivered, even if no specific default channel is specified in the manifest.

To specify your app’s preferred default channel:
```ini
[/Script/CleverTap.CleverTapConfig]
AndroidDefaultNotificationChannel=general
```

### Android Small Notification Icon
By default, our SDK uses the app's icon for both the notification icon and the notification bar icon; however, since Android 5, all non-alpha channels are ignored while drawing the main notification icon. 

You can supply the project-relative path to an alpha-only png to use instead:
```ini
[/Script/CleverTap.CleverTapConfig]
AndroidSmallNotificationIconPath=Config/Android/sample_small_notification_icon.png
```

Note that the base filename must contain only lowercase letters (`a`-`z`), digits (`0`-`9`), or underscores (`_`).

For more information about the image requirements, see https://developer.clevertap.com/docs/android-push#set-the-small-notification-icon

### Android Sound and Image Resources
Additional Images and Sounds can be included in the APK for direct use by Android & CleverTap.

These are not part of Unreal's regular asset system. They are copied directly into the APK and must follow Android resource rules. Filenames must contain only lowercase letters (`a`-`z`), digits (`0`-`9`), or underscores (`_`).

Android supports .mp3, .ogg, and .wav files for playing custom sounds.

```ini
[/Script/CleverTap.CleverTapConfig]
AndroidImagesDir=Config/Android/Images
AndroidSoundsDir=Config/Android/Sounds
```

### Custom Android Notification Handling
Due to Android’s restriction of allowing only one `FirebaseMessagingService`, it cannot coexist cleanly with other Unreal plugins that declare their own FCM service (e.g. the Unreal Firebase plugin).

If you’re already using another Firebase plugin and also require CleverTap push features, you’ll need to disable the CleverTap Firebase integration with `bAndroidIntegrateFirebase=False`, and replace the other plug-in’s FCM service with a custom multiplexer implemented in Java.

For example:
```java
public class UnifiedMessagingService extends SomeOtherPluginMessagingService {
    @Override
    public void onMessageReceived(RemoteMessage message) {
        if (isCleverTapMessage(message)) {
            new CTFcmMessageHandler().createNotification(getApplicationContext(), message);
        } else {
            // Let the base class handle it
            super.onMessageReceived(message);
        }
    }

    private boolean isCleverTapMessage(RemoteMessage message) {
        Map<String, String> data = message.getData();
        return data != null && data.containsKey("wzrk_pn"); // CleverTap magic key
    }
}
```

For more information, see [Custom Android Push Notification Handling](https://developer.clevertap.com/docs/android-push#custom-android-push-notification-handling) 


### Android OpenUrl Configuration
To handle incoming app links, enable `bIntegrateOpenUrl` and define up to four slot-based URL filters in your project’s `.ini` file.

```ini
[/Script/CleverTap.CleverTapConfig]
bIntegrateOpenUrl=True

; Example Slot1 - catches clevertap-unreal-sample://
DeepLinkSchemeFilterSlot1=clevertap-unreal-sample 

; Example Slot2 - catches clevertap://unreal.com/sample
DeepLinkSchemeFilterSlot2=clevertap
AndroidIntentFilterSlot2_Host=unreal.com
AndroidIntentFilterSlot2_PathPrefix=/sample

; Example Slot3 - catches http://clevertap.com/unreal-sample, 
; but requires digital verification that the app is approved for this domain
; See https://developer.android.com/training/app-links/verify-android-applinks
DeepLinkSchemeFilterSlot3=http
AndroidIntentFilterSlot3_Host=clevertap.com
AndroidIntentFilterSlot3_PathPrefix=/unreal-sample
AndroidIntentFilterSlot3_AutoVerify=True
```

> [!NOTE] Http/Https schemes require digital verification via `assetlinks.json` hosted on the target domain.
> See: https://developer.android.com/training/app-links/verify-android-applinks

You can simulate clicking on a deep link with `adb`:
```
adb shell am start -a android.intent.action.VIEW -d "clevertap-unreal-sample://test/path"
```

Disable OpenUrlActivity integration if you need full control over your app’s deep link handling, and plan to define your own activity with complex intent filters via custom UPL rules. 
If your custom activity forwards the intent to the `GameActivity`, it will still be routed to the `OnOpenURL` delegate.

### iOS OpenUrl Configuration
To handle incoming app links, enable `bIntegrateOpenUrl` and define up to four slot-based URL scheme filters in your project’s `.ini` file.

```ini
[/Script/CleverTap.CleverTapConfig]
bIntegrateOpenUrl=True

; Example Slot1 - catches clevertap-unreal-sample://
DeepLinkSchemeFilterSlot1=clevertap-unreal-sample 

; Example Slot2 - catches clevertap://
DeepLinkSchemeFilterSlot2=clevertap

; Example Slot3 - catches http://
DeepLinkSchemeFilterSlot3=http
```
To further filter the allowed links use the `RegisterCleverTapUrlHandler()` method to register a filter or do custom
URL handling.

### iOS - Configuring Apple Push Notifications (APNs)
1. Follow the [CleverTap guide](https://developer.clevertap.com/docs/push-notifications-ios#step-1-configure-push-notifications) to set up APNs for your app.
2. In your project's `Config/DefaultEngine.ini` ensure `bEnableRemoteNotificationsSupport` is `True` in the `[/Script/IOSRuntimeSettings.IOSRuntimeSettings]` section.
3. If you would like push notifications to appear when your app is in the foreground make sure that `bIOSPresentPushNotificationsInForeground` is set to `True` in the `[/Script/CleverTap.CleverTapConfig]` section of your project's `Config/DefaultEngine.ini`.
4. By default, push permission must be requested manually via `PromptForPushPermission()`. To instead request permission automatically on first launch, set `bIOSAutoRequestPushPermission` to `True`:

```ini
[/Script/CleverTap.CleverTapConfig]
bIOSPresentPushNotificationsInForeground=True
bIOSAutoRequestPushPermission=True
```

#### iOS - Choose what happens when a push arrives during the game
`bIOSPresentPushNotificationsInForeground` sets the default. To change it while the game runs, for example to keep
pushes from interrupting a match, call `SetForegroundPushMode()` (Blueprint: `CleverTap|Push`):

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

// During a match: no banner and no sound; the push waits in Notification Center
CleverTap.SetForegroundPushMode(ECleverTapForegroundPushMode::NotificationCenterOnly);

// Back in the menus: show pushes as a banner, like when the game is in the background
CleverTap.SetForegroundPushMode(ECleverTapForegroundPushMode::ShowBanner);
```

| Mode | What happens |
|------|--------------|
| `ShowBanner` | Banner, sound and badge. Nothing opens until the player taps it. Default when `bIOSPresentPushNotificationsInForeground=True`. |
| `OpenImmediately` | No banner. The push is handled as if it was tapped: its deep link opens and a Notification Clicked event is recorded. Default when the setting is `False`. |
| `NotificationCenterOnly` | No banner, no sound, nothing opens. The player can open the push later from Notification Center. |

The choice lasts until the app is restarted. iOS only; it does nothing on Android and in the Editor.

#### iOS - Rich push (images, GIFs, video) and push templates
iOS needs app extensions to show images and video in a push, or CleverTap push templates such as carousels. Unreal can't build app extensions, so the plugin comes with a script that adds them to your packaged game. No engine changes are needed.

After packaging for iOS, run this on your Mac:
```bash
python3 Plugins/CleverTap/Scripts/add_ios_push_extensions.py path/to/MyGame.ipa
```

It builds the extensions, adds them, and signs the `.ipa` again with the certificate Unreal signed it with. Install or upload that `.ipa` as usual.

| Option | What it does |
|--------|--------------|
| *(none)* | Adds both extensions: `CleverTapNotificationService` (images, GIFs, video, audio) and `CleverTapNotificationContent` (push templates). |
| `--no-rich-push` | Leaves out `CleverTapNotificationService`. |
| `--no-templates` | Leaves out `CleverTapNotificationContent`. |
| `--record-impressions` | Records a Notification Viewed event when a push arrives. |
| `--output FILE` | Writes a new `.ipa` instead of replacing the original. |
| `--service-profile FILE`, `--content-profile FILE` | The provisioning profile for each extension. By default the script picks a matching one from the profiles installed on your Mac. |

Before you ship:
- Run the script after every packaging. **Launch** and **Quick Launch** from the editor install the game without the extensions.
- Each extension needs its own App ID and provisioning profile: `<your bundle ID>.CleverTapNotificationService` and `<your bundle ID>.CleverTapNotificationContent`. The profiles must be of the same type (development, ad hoc or App Store), contain the same certificate and include the same test devices as your game's profile. For development builds, a wildcard (`*`) profile works too.
- The extensions need iOS 15 or higher, and Xcode on the Mac that runs the script.
- The push must have the mutable-content flag for images and video, and the category `CTNotification` for push templates.
- `--record-impressions` can't be used with custom CleverTap IDs (`bUseCustomCleverTapId=True`). The extension runs apart from the game and doesn't know which player is logged in, so when several players share a device, a push may be counted for the wrong one.

#### iOS - Optional Engine changes for Push Notifications that launch the App
On Windows, a patch program equivalent can be installed using winget.
```powershell
winget install GnuWin32.Patch
```

##### iOS Engine Patch - Push Notification Callback Invocation When App is Closed
If you're App isn't in the foreground or background then Unreal will not forward the push notification to CleverTap unless you make engine changes to `Engine/Source/Runtime/ApplicationCore/Private/IOS/IOSAppDelegate.cpp`.  An example of such changes can be found in the `EnginePatches/iOSSavedRemoteNotifications.patch` patch file. This can be applied in the Unreal root directory using the linux patch command.
```bash
UnrealEngine % patch -p1 -u -i /path/to/CleverTapSample/EnginePatches/iOSSavedRemoteNotifications.patch
```

### Enabling OnPushNotificationClicked
After setting up your shared CleverTap instance the `OnPushNotificationClicked` delegate can be enabled by calling `EnableOnPushNotificationClicked()`. On iOS, if the engine patch has been applied for push notifications that launch the app then this can trigger attempting to broadcast the push notification that launched the app. Therefore a delegate listener should be added before calling `EnableOnPushNotificationClicked()`.

#### C++
The CleverTap delegates are dynamic multicast delegates (so Blueprint can bind them too). In C++ bind them with
`AddDynamic` to a `UFUNCTION` on a `UObject`; `AddLambda` doesn't work on them. For example, in your class header:

```c++
UCLASS()
class UMyCleverTapListener : public UObject
{
	GENERATED_BODY()

public:
	void BindCleverTapCallbacks();

private:
	UFUNCTION()
	void HandlePushNotificationClicked(const FCleverTapProperties& NotificationPayload);
};
```

and in the .cpp:

```c++
void UMyCleverTapListener::BindCleverTapCallbacks()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTap.OnPushNotificationClicked.AddDynamic(this, &UMyCleverTapListener::HandlePushNotificationClicked);
	CleverTap.EnableOnPushNotificationClicked();
}

void UMyCleverTapListener::HandlePushNotificationClicked(const FCleverTapProperties& NotificationPayload)
{
	UE_LOG(LogTemp, Log, TEXT("Push notification was tapped"));
}
```

#### Blueprint
![Binding OnPushNotificationClicked in Blueprint](/Docs/Images/BP_OnPushNotificationClicked.png)

## In-App Notifications
In-app notifications are initially suspended. When your callbacks are set up then call
`UCleverTapInstance::ResumeInAppNotifications()` to begin receiving in-app notifications.
In-apps still waiting when the game is closed are not shown in the next session.

**Audio and video (Android):** audio/video In-Apps and App Inbox messages need AndroidX Media3. Uncomment the three
`androidx.media3` lines in `Plugins/CleverTap/Source/CleverTap/CleverTap_Android_UPL.xml`. Without them, audio/video
In-Apps are not shown and audio/video inbox messages are deleted from the device. (CleverTap Android SDK 9.0.0 and
later no longer support ExoPlayer.)

The payload parameters for all in-app notifications callbacks have their nested objects flattened as dot separated keys
in the property map so that the object `{"a": { "b": 3.14 }}` would have a single entry of
`Payload[FString{TEXT("a.b")}] == FCleverTapPropertyValue{ 3.14 }`. 

### Callbacks
#### OnInAppNotificationShown
When an in-app notification is displayed this callback will be invoked with and the notification payload is passed as a
parameter.

##### C++
Bind it with `AddDynamic` to a `UFUNCTION`, like `OnPushNotificationClicked` above. Add the `AddDynamic` line to your
existing `BindCleverTapCallbacks()`; the same applies to the button and dismissal callbacks below.

```c++
// Header (in UMyCleverTapListener): UFUNCTION() void HandleInAppShown(const FCleverTapProperties& Payload);

void UMyCleverTapListener::BindCleverTapCallbacks()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTap.OnInAppNotificationShown.AddDynamic(this, &UMyCleverTapListener::HandleInAppShown);
}

void UMyCleverTapListener::HandleInAppShown(const FCleverTapProperties& Payload)
{
	UE_LOG(LogTemp, Log, TEXT("An in-app notification was shown: %s"), *ToDebugString(Payload));
}
```

##### Blueprint
![Binding OnInAppNotificationShown in Blueprint](/Docs/Images/BP_OnInAppNotificationShown.png)

#### OnInAppNotificationButtonClicked
When the user clicks on an in-app notification button this callback will be invoked with the key/value pairs associated
with that button.

##### C++
```c++
// Header (in UMyCleverTapListener): UFUNCTION() void HandleInAppButtonClicked(const FCleverTapProperties& Payload);

void UMyCleverTapListener::BindCleverTapCallbacks()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTap.OnInAppNotificationButtonClicked.AddDynamic(this, &UMyCleverTapListener::HandleInAppButtonClicked);
}

void UMyCleverTapListener::HandleInAppButtonClicked(const FCleverTapProperties& Payload)
{
	UE_LOG(LogTemp, Log, TEXT("An in-app notification button clicked: %s"), *ToDebugString(Payload));
}
```

##### Blueprint
![Binding OnInAppNotificationButtonClicked in Blueprint](/Docs/Images/BP_OnInAppNotificationButtonClicked.png)

#### OnInAppNotificationDismissed
When an in-app notification is dismissed by the user this callback will be invoked with the notification payload and any
extra key/value pairs specified for the in-app notification in the CleverTap dashboard.
```c++
// Header (in UMyCleverTapListener): UFUNCTION() void HandleInAppDismissed(const FCleverTapProperties& Extras, const FCleverTapProperties& ActionExtras);

void UMyCleverTapListener::BindCleverTapCallbacks()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTap.OnInAppNotificationDismissed.AddDynamic(this, &UMyCleverTapListener::HandleInAppDismissed);
}

void UMyCleverTapListener::HandleInAppDismissed(const FCleverTapProperties& Extras, const FCleverTapProperties& ActionExtras)
{
	UE_LOG(LogTemp, Log, TEXT("An in-app notification was dismissed. Extras: %s, ActionExtras: %s"),
		*ToDebugString(Extras), *ToDebugString(ActionExtras));
}
```

##### Blueprint
![Binding OnInAppNotificationDismissed in Blueprint](/Docs/Images/BP_OnInAppNotificationDismissed.png)

### Suspend, Resume, and Discard In-App Notifications
In-app notifications initially start suspended. If you like to discard any notifications that were queued while they
were suspended then you can invoke `UCleverTapInstance::DiscardInAppNotifications()` to do so. Notifications can be
resumed by calling `UCleverTapInstance::ResumeInAppNotifications()`. Any queued notification that happened while
suspended, and which has not been explicitly discarded, will be presented to the user. If you would like to suspend
notifications again then call `UCleverTapInstance::SuspendInAppNotifications()`.

#### Blueprint
![Calling SuspendInAppNotifications -> DiscardInAppNotifications -> ResumeInAppNotifications in Blueprint](/Docs/Images/BP_SuspendDiscardResume_InAppNotifications.png)

### Dismiss PIP In-App Notification

Picture-in-Picture (PIP) in-app notifications can appear as floating overlays while your game is running. If you need to programmatically dismiss a visible PIP in-app — for example, when starting a cutscene or a critical gameplay sequence — call `DismissPipInApp()`. This frees the in-app display slot, allowing the next queued in-app to appear once the slot is available again.

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.DismissPipInApp();
```

Calling `DismissPipInApp()` when no PIP in-app is currently visible is a no-op.

## App Inbox
App Inbox is a list of messages for each player (news, rewards, offers) that you send from the CleverTap dashboard.
Messages stay in the inbox until the player deletes them or they expire. You can show them in two ways:

- **The native inbox screen**: the CleverTap SDK draws it on top of the game (tabs, carousels, buttons, images).
  One call: `ShowAppInbox()`.
- **Your own inbox UI**: read the messages with `GetAllInboxMessages()` and draw them with UMG, so the inbox looks like
  the rest of your game. The sample app has a complete example: `UInGameInboxWidget`
  (`Source/CleverTapSample/Private/InGameInboxWidget.cpp`).

App Inbox works on Android and iOS. In the Editor there are no messages and the calls do nothing.

### Initialize the inbox
Bind the inbox delegates, then call `InitializeInbox()`. `OnInboxInitialized` fires when the inbox is ready; call the other
inbox functions after that.

```c++
// Header (in UMyCleverTapListener):
//   UFUNCTION() void HandleInboxInitialized();
//   UFUNCTION() void HandleInboxMessagesUpdated();

void UMyCleverTapListener::BindCleverTapCallbacks()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTap.OnInboxInitialized.AddDynamic(this, &UMyCleverTapListener::HandleInboxInitialized);
	CleverTap.OnInboxMessagesUpdated.AddDynamic(this, &UMyCleverTapListener::HandleInboxMessagesUpdated);
	CleverTap.InitializeInbox();
}

void UMyCleverTapListener::HandleInboxInitialized()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	UE_LOG(LogTemp, Log, TEXT("Inbox ready: %d messages, %d unread"),
		CleverTap.GetInboxMessageCount(), CleverTap.GetInboxMessageUnreadCount());
}

void UMyCleverTapListener::HandleInboxMessagesUpdated()
{
	// New messages arrived, or messages were read or deleted: update your unread badge or inbox UI here.
}
```

New messages arrive on their own. To fetch them right away (for example when the player opens the inbox), call
`FetchInbox()`; `OnInboxFetched(bool bSuccess)` fires when it's done.

### Show the native inbox screen
```c++
FCleverTapInboxStyleConfig Style;                       // anything not set keeps CleverTap's default
Style.NavBarTitle = TEXT("Inbox");
Style.SetNavBarColor(FColor(0x12, 0x12, 0x12));         // each Set...Color() also switches that color on
Style.SetNavBarTitleColor(FColor::White);
Style.SetBackgroundColor(FColor(0x3A, 0x3A, 0x3A));
Style.Tabs = { TEXT("Offers"), TEXT("Promotions") };    // message tags shown as tabs (at most 2)
Style.FirstTabTitle = TEXT("All");
Style.NoMessageText = TEXT("No messages yet");

UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.ShowAppInbox(Style);   // pass FCleverTapInboxStyleConfig() for the default look
```

Close it from code with `DismissAppInbox()`.

`FCleverTapInboxStyleConfig` has the same fields as Unity's `CleverTapInboxStyleConfig`. Each color has an on/off switch
(`bOverride...`, the tick box next to the color in Blueprint and the Details panel); the color is only used when it's on.
In C++ the `Set...Color()` helpers set the color and switch it on. An `FColor` is read as sRGB, like Unity's `Color32`.
Colors are sent without alpha.

| Style field | What it sets | Platforms |
|---|---|---|
| `NavBarTitle` | Navigation bar title | Android, iOS |
| `NavBarColor` / `NavBarTitleColor` | Navigation bar background / title color | Android, iOS |
| `BackgroundColor` | Inbox background | Android, iOS |
| `Tabs` / `FirstTabTitle` | Tag tabs (max 2) and the title of the first "all messages" tab | Android, iOS |
| `SelectedTabTextColor` / `UnselectedTabTextColor` | Tab text colors | Android, iOS |
| `SelectedTabIndicatorColor` | Android: line under the selected tab. iOS: background of the selected tab | Android, iOS |
| `NoMessageText` / `NoMessageTextColor` | Text shown when the inbox is empty | Android, iOS |
| `BackButtonColor` | Back button color | Android only |
| `TabBackgroundColor` | Tab bar background | Android only |

When the player taps a message or a button in the native inbox, these delegates fire:
- `OnInboxItemClicked(Message, ContentPageIndex, ButtonIndex)`: `ContentPageIndex` is the carousel page,
  `ButtonIndex` is the tapped button, or `-1` if the message itself was tapped.
- `OnInboxButtonClicked(CustomExtras)`: a button with custom key/value pairs was tapped; the pairs are in
  `CustomExtras`.

The native inbox records "Notification Viewed" and "Notification Clicked" events itself.

### Build your own inbox UI
`GetAllInboxMessages()` and `GetUnreadInboxMessages()` return `FCleverTapInboxMessage` structs (also in Blueprint):

```c++
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
for (const FCleverTapInboxMessage& Message : CleverTap.GetAllInboxMessages())
{
	// Simple and icon messages have one page; carousels have one page per slide.
	const FCleverTapInboxContent& Page = Message.Contents[0];
	UE_LOG(LogTemp, Log, TEXT("%s: %s (read: %d, image: %s, buttons: %d)"), *Message.MessageId,
		*Page.Title.Text, Message.bIsRead, *Page.Media.Url, Page.Links.Num());

	// When your UI shows the message:
	CleverTap.RecordInboxNotificationViewedEventForID(Message.MessageId);
}
```

| `FCleverTapInboxMessage` field | Meaning |
|---|---|
| `MessageId`, `CampaignId` | Message and campaign IDs |
| `bIsRead` | Whether the message was marked read |
| `Date`, `Expires` | Delivery and expiry time, Unix seconds (`Expires` 0 = never) |
| `Type` | `"simple"`, `"message-icon"`, `"carousel"` or `"carousel-image"` |
| `Tags`, `CustomData` | Filter tags, and the custom key/value pairs set in the dashboard |
| `Contents` | Pages: `Title` / `Message` (text + color), `Media` / `Icon` (URL + type), `ActionUrl` (opened when the message is tapped; the URL for the platform the game runs on), `Links` (buttons) |
| `JsonPayload` | The full message JSON from the native SDK |

Each button in `Links` has a `Type`: `"url"` (open `Url`), `"copy"` (copy `CopyText` to the clipboard) or `"kv"` (custom
`KeyValues` for your game to handle).

Your UI is responsible for the analytics the native screen records by itself:
- `RecordInboxNotificationViewedEventForID(MessageId)` when a message is shown.
- `RecordInboxNotificationClickedEventForID(MessageId)` when the message or one of its buttons is tapped.

Other calls: `GetInboxMessageForId(MessageId, bFound)`, `MarkReadInboxMessageForID(MessageId)`,
`MarkReadInboxMessagesForIDs(MessageIds)`, `DeleteInboxMessageForID(MessageId)`, `DeleteInboxMessagesForIDs(MessageIds)`.
Refresh your UI right after marking read or deleting (on Android these calls also fire `OnInboxMessagesUpdated`).

> [!NOTE]
> On Android the native inbox screen needs the `com.google.android.material` library. The plugin adds it to your
> Gradle build automatically.

### Fetch In-Apps and Clear In-App Resources
In-app campaigns are normally fetched when the app starts and when events are recorded. To fetch the latest ones right
away, for example when the player reaches a screen where you want new offers to show, call `FetchInApps()`. The result
arrives later on the game thread:

```c++
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.FetchInApps([](bool bSuccess)
{
	UE_LOG(LogTemp, Log, TEXT("In-apps fetched: %s"), bSuccess ? TEXT("yes") : TEXT("no"));
});
```

CleverTap stores the images and other files that in-app messages use. To free that space, call
`ClearInAppResources(bExpiredOnly)`: `true` deletes only the files of in-apps that have expired, `false` deletes all of
them (they are downloaded again when needed).

```c++
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.ClearInAppResources(true); // only files of expired in-apps
```

Both are available in Blueprint under `CleverTap|InApp` (`FetchInApps` has an `OnResult` event pin). They work on Android
and iOS; in the Editor `FetchInApps()` reports `false` and `ClearInAppResources()` does nothing.

If you call `FetchInApps()` again before the first one answers, both get the same result. While the SDK is offline
(`SetOffline(true)` or `PauseSDK()`), the result comes once it is back online.

## Custom Code In-App Templates
Custom code templates let a campaign trigger UI that your game draws itself (a reward popup, a store offer, a mini
game) instead of a standard CleverTap in-app message. There are two kinds:
- **Templates** show UI and can have `action` arguments (for example a button that opens a URL or runs a function).
- **App functions** can be used as actions. A *visual* function shows UI and waits in the in-app queue like a
  template; a *non-visual* one runs at once and should not show UI.

### Define templates
Put one or more JSON files in **`<YourProject>/CleverTap/CustomTemplates/`**. The plugin packages them (Android: APK
assets; iOS: staged next to the game files) and registers them with the native SDK when the game starts, before the
CleverTap instance is created. The format is the same as the Unity SDK's:

```json
{
  "Reward Popup": {
    "type": "template",
    "arguments": {
      "title": { "type": "string", "value": "You won!" },
      "coins": { "type": "number", "value": 100 },
      "showConfetti": { "type": "boolean", "value": true },
      "style": {
        "type": "object",
        "value": {
          "color": { "type": "string", "value": "#FFD700" }
        }
      },
      "image": { "type": "file" },
      "claimAction": { "type": "action" }
    }
  },
  "Grant Coins": {
    "type": "function",
    "isVisual": false,
    "arguments": {
      "amount": { "type": "number", "value": 50 }
    }
  }
}
```

Argument types: `string`, `number` and `boolean` (they need a default `value`), `object` (a group of those),
`file` (downloaded before the template is shown; no default) and `action` (templates only; no default). Arguments can
also be grouped by name, for example `"style.color"`. Names must be unique across all files.

> [!IMPORTANT]
> The definitions are checked when the game starts. An invalid definition stops the app with an error that explains
> what is wrong, so launch the game after every change.

### Sync templates to the dashboard
Campaigns can only use templates that were uploaded to the dashboard. Mark your device as a test device on the
dashboard, run a **Development** build and call:

```c++
GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance().SyncCustomTemplates();
```

On iOS, `SyncCustomTemplates(true)` also syncs from a Shipping build; don't release such a build.

### Show a template
Bind the delegates before you call `ResumeInAppNotifications()`. Each one gets a `UCleverTapTemplateContext`, which
reads the campaign's values (or your JSON defaults) and reports back to CleverTap. While a template is showing, no other
in-app message is shown, so always call `SetDismissed()` when your UI closes.

```c++
// Header (in UMyCleverTapListener):
//   UFUNCTION() void HandleCustomTemplatePresent(UCleverTapTemplateContext* Context);
//   UFUNCTION() void HandleCustomFunctionPresent(UCleverTapTemplateContext* Context);
//   UFUNCTION() void HandleCustomTemplateClose(UCleverTapTemplateContext* Context);

// Add these lines to your BindCleverTapCallbacks():
void UMyCleverTapListener::BindCleverTapCallbacks()
{
	UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
	CleverTap.OnCustomTemplatePresent.AddDynamic(this, &UMyCleverTapListener::HandleCustomTemplatePresent);
	CleverTap.OnCustomFunctionPresent.AddDynamic(this, &UMyCleverTapListener::HandleCustomFunctionPresent);
	CleverTap.OnCustomTemplateClose.AddDynamic(this, &UMyCleverTapListener::HandleCustomTemplateClose);
}

void UMyCleverTapListener::HandleCustomTemplatePresent(UCleverTapTemplateContext* Context)
{
	if (Context->TemplateName == TEXT("Reward Popup"))
	{
		const FString Title = Context->GetString(TEXT("title"), TEXT(""));
		const int32 Coins = Context->GetInt(TEXT("coins"), 0);
		const FString ImagePath = Context->GetFile(TEXT("image")); // local file, already downloaded
		const FCleverTapProperties Style = Context->GetDictionary(TEXT("style")); // key "color"
		// ... open your popup with these values, then:
		Context->SetPresented();
		// When the player taps Claim: Context->TriggerAction(TEXT("claimAction"));
		// When the popup closes:      Context->SetDismissed();
	}
}

void UMyCleverTapListener::HandleCustomFunctionPresent(UCleverTapTemplateContext* Context)
{
	if (Context->TemplateName == TEXT("Grant Coins"))
	{
		const int32 Amount = Context->GetInt(TEXT("amount"), 0);
		// ... give the coins, then:
		Context->SetDismissed();
	}
}

void UMyCleverTapListener::HandleCustomTemplateClose(UCleverTapTemplateContext* Context)
{
	// A "close" action ran (for example a close button set up in the campaign): close your UI.
	Context->SetDismissed();
}
```

| `UCleverTapTemplateContext` | What it does |
|---|---|
| `TemplateName`, `bIsFunction` | Which template or function this is |
| `GetString`, `GetBool`, `GetInt`, `GetInt64`, `GetFloat`, `GetDouble` | An argument's value, or the default you pass if it isn't set |
| `GetDictionary` | An `object` argument (or a name group) as `FCleverTapProperties`; nested objects get `group.key` keys |
| `GetFile` | Local path of a downloaded `file` argument, `""` if none |
| `SetPresented()` | Call when your UI is visible; records the campaign as viewed |
| `TriggerAction(Name)` | Runs an `action` argument (templates only) |
| `SetDismissed()` | Call when your UI closes; lets the next in-app show. The context is inactive afterwards |
| `IsActive()`, `Describe()` | Whether the context is still active; a text dump of its values for logs |

`GetActiveTemplateContext(Name)` on the instance returns the context of a template that is showing, or null. Everything
is available in Blueprint under `CleverTap|CustomTemplates` (`GetInt64` and `GetDouble` are C++ only). In the Editor
nothing is triggered and `SyncCustomTemplates()` only logs.

## Gaming Performance — PauseSDK / ResumeSDK

During latency-sensitive gameplay sequences (boss fights, loading screens, cutscenes), use `PauseSDK()` to stop CleverTap from uploading events. Events are still recorded locally while paused and will be uploaded when `ResumeSDK()` is called — no data is lost.

Both methods are exposed as Blueprint nodes under the `CleverTap|Gaming` category.

### C++

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

// Before a boss fight / cutscene / loading screen
CleverTap.PauseSDK();

// ... gameplay runs with no SDK network traffic ...

// When the sequence ends — queued events are flushed immediately
CleverTap.ResumeSDK();
```

`PauseSDK()` and `ResumeSDK()` are thin aliases for `SetOffline(true)` and `SetOffline(false)`.

## SDK Control — Unmute

`Unmute()` resumes event recording and network traffic after the CleverTap SDK has been muted server-side (via a dashboard mute operation). This is an Android-only feature; calling it on iOS or in the Editor is a no-op.

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.Unmute();
```

## SDK Control — SetLocale

By default CleverTap reports the device's OS locale for the user, and campaigns use it to pick the language of push and in-app content. If players can choose a language in-game, call `SetLocale()` with that language so campaigns match the game instead of the phone. Use the `language_COUNTRY` format, e.g. `"fr_FR"`. Empty strings are ignored.

The override is **held in memory only** by both native SDKs; after a restart CleverTap falls back to the device locale. Call `SetLocale()` at every launch with the player's saved language (right after the SDK is initialized, before recording events), and again whenever the player changes language.

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

// At startup, with the language your game saved, and on every language change
CleverTap.SetLocale(TEXT("fr_FR"));
```

Exposed in Blueprint under the `CleverTap|System` category.

## Debugging - Player Data in Logs

The plugin's log lines show `<hidden>` in place of player data such as profiles, events, push payloads and deep links. To see the values while debugging, add this to `Config/DefaultEngine.ini`, and remove it before you release:

```ini
[Core.Log]
LogCleverTap=Verbose
```

The native CleverTap SDKs write their own logs. Set how much they log with `DevelopmentLogLevel` and `ShippingLogLevel` in the CleverTap project settings.

## Product Experiences (Variables)

Product Experiences (PE) Variables let you define named, typed variables in your game code and override their values remotely from the CleverTap dashboard — without a code change or resubmission. Typical uses include tuning gameplay parameters, running A/B tests, and toggling features.

### How it works

1. **Define** — register each variable with a name, type, and default value. Call at startup, before `FetchVariables`.
2. **Sync** (development only) — send definitions to the dashboard so operators can see and override them.
3. **Fetch** — pull the current server overrides. Bind `OnVariablesFetched` / `OnVariablesChanged` before calling this.
4. **Get** — read the effective value (server override if available, otherwise the code default).

### Quick Start (C++)

```cpp
UCleverTapInstance& CT = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

// Step 1 — bind delegates before defining so you never miss a callback
CT.OnVariablesFetched.AddDynamic(this, &UMyClass::OnFetched);
CT.OnVariablesChanged.AddDynamic(this, &UMyClass::OnChanged);

// Step 2 — define variables (do this once at startup)
CT.DefineStringVariable(TEXT("welcome_msg"),  TEXT("Hello!"));
CT.DefineIntVariable(TEXT("spawn_count"),     5);
CT.DefineFloatVariable(TEXT("gravity_scale"), 1.0f);
CT.DefineBoolVariable(TEXT("new_ui_enabled"), false);
CT.DefineStringMapVariable(TEXT("theme"),     { {TEXT("bg"), TEXT("#FFFFFF")} });
CT.DefineFileVariable(TEXT("banner_image"));   // path populated after fetch

// Step 3 — sync definitions to dashboard (development builds only)
CT.SyncVariables();

// Step 4 — fetch server overrides (call at startup and/or on demand)
CT.FetchVariables();
```

```cpp
// Step 5 — read values inside OnVariablesChanged (or after OnVariablesFetched fires with bSuccess=true)
void UMyClass::OnChanged()
{
    FString Msg   = CT.GetStringVariable(TEXT("welcome_msg"),  TEXT("Hello!"));
    int32   Count = CT.GetIntVariable(TEXT("spawn_count"),     5);
    float   Grav  = CT.GetFloatVariable(TEXT("gravity_scale"), 1.0f);
    bool    NewUI = CT.GetBoolVariable(TEXT("new_ui_enabled"), false);
}
```

### Supported Variable Types

| Define method | Get method | C++ type |
|---|---|---|
| `DefineStringVariable` | `GetStringVariable` | `FString` |
| `DefineIntVariable` | `GetIntVariable` | `int32` |
| `DefineInt64Variable` | `GetInt64Variable` | `int64` |
| `DefineFloatVariable` | `GetFloatVariable` | `float` |
| `DefineDoubleVariable` | `GetDoubleVariable` | `double` |
| `DefineBoolVariable` | `GetBoolVariable` | `bool` |
| `DefineStringMapVariable` | `GetStringMapVariable` | `TMap<FString,FString>` |
| `DefineFileVariable` | `GetFileVariablePath` | file path (`FString`) |
| `DefineShortVariable` *(convenience)* | `GetIntVariable` | `int32` — clamped to [-32768, 32767] |
| `DefineByteVariable` *(convenience)* | `GetIntVariable` | `int32` — clamped to [0, 255] |


### Delegates

| Delegate | Fires when |
|---|---|
| `OnVariablesFetched(bool bSuccess)` | The `FetchVariables()` HTTP call completes. `bSuccess=false` means timeout or error — local defaults remain. |
| `OnVariablesChanged` | One or more variable values changed (after a successful fetch or server push). |

Always bind delegates **before** calling `FetchVariables()` to avoid missing a callback if values are resolved from cache.

### SyncVariables — requirements

`SyncVariables()` is a **development-only tool**. Two conditions must be met for it to work:

1. **Development build** — both Android and iOS enforce this at runtime. Shipping builds silently no-op.
2. **Test Profile enabled** on the CleverTap dashboard — the server uses this as a backend gate to accept sync requests.

`FetchVariables()` has **no such restrictions** and works in all build configurations including Shipping.

### Notes

- Variables are **immutable after first define** — calling `DefineIntVariable("x", 99)` after `DefineIntVariable("x", 10)` is a no-op. The default is fixed at the first registration.
- `SyncVariables()` sends the definitions to the dashboard. It does **not** clear or override existing server-side values; those must be reset from the dashboard (Product Experiences → Variables).
- **Float precision:** float variables are stored as `double` in the SDK internally. `GetFloatVariable()` casts back to `float` at the JNI boundary (Android), which can introduce minor IEEE 754 noise (e.g. `67.3 → 67.300003f`). Use `GetDoubleVariable()` if you need full precision.
- **File variables:** `GetFileVariablePath()` returns an empty string until `FetchVariables()` has completed and the file has been downloaded. Always check for empty before use.
- **Variable naming:** use unique prefixes to avoid collisions with variables already defined on the same CleverTap account from other sessions or platforms.

For the full reference including all API signatures, dashboard workflow, and common issues, see [Docs/ProductExperiencesVariables.md](Docs/ProductExperiencesVariables.md).

### GetVariants

`GetVariants()` returns the A/B test variants currently active for the user. Each entry in the returned array is a property map for one variant (typically containing keys like `"id"` and `"name"` as set up in the CleverTap dashboard).

```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

TArray<TMap<FString, FString>> Variants = CleverTap.GetVariants();
for (const TMap<FString, FString>& Variant : Variants)
{
    const FString* VariantId = Variant.Find(TEXT("id"));
    UE_LOG(LogTemp, Log, TEXT("Active variant: %s"), VariantId ? **VariantId : TEXT("(no id)"));
}
```

Returns an empty array if no variants are currently assigned to the user. This method is C++ only — `TArray<TMap>` is not Blueprint-serializable.

## User Profiles
### On User Login
The `OnUserLogin()` method can be used when a user is identifier and logs into the app. Upon first login this enriches the
initial "Anonymous" user profile with additional properties such as name, age, and email. See [Updating the User Profile](https://developer.clevertap.com/docs/concepts-user-profiles#updating-the-user-profile) for a list of predefined properties.

#### C++
Wrap `TEXT("...")` string values in `FString(...)`. `FCleverTapPropertyValue` has no `TCHAR*` constructor, so a bare `TEXT("...")` value silently becomes the bool `true`. Plain `"..."` literals and `FString` variables are fine.

```cpp
FCleverTapProperties Profile;
Profile.Map.Add(TEXT("Name"), FString(TEXT("Jack Montana")));    // String
Profile.Map.Add(TEXT("Identity"), 61026032);            // String or Number
Profile.Map.Add(TEXT("Email"), FString(TEXT("jack@gmail.com"))); // Email string
Profile.Map.Add(TEXT("Phone"), FString(TEXT("+14155551234")));   // with country code, starting with +
Profile.Map.Add(TEXT("Gender"), FString(TEXT("M")));             // Can be either M or F
Profile.Map.Add(TEXT("DOB"), FCleverTapDate(1953, 3, 13));

Profile.Map.Add(TEXT("MSG-email"), false);   // Disable email notifications
Profile.Map.Add(TEXT("MSG-push"), true);     // Enable push notifications
Profile.Map.Add(TEXT("MSG-sms"), false);     // Disable SMS notifications
Profile.Map.Add(TEXT("MSG-whatsapp"), true); // Enable WhatsApp notifications

TArray<FString> Stuff;
Stuff.Add(TEXT("bag"));
Stuff.Add(TEXT("shoes"));
Profile.Map.Add(TEXT("MyStuff"), Stuff); // Multi-Value array of string support

UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.OnUserLogin(Profile);
```

#### Blueprint
![Calling OnUserLogin in Blueprint](/Docs/Images/BP_OnUserLogin.png)

#### Log in with your own CleverTap ID

By default CleverTap creates its own ID for each user profile. To use your own ID instead (for example your player account ID), set `bUseCustomCleverTapId=True` in `Config/DefaultEngine.ini`, rebuild the app, and pass the ID when the user logs in:

```ini
[/Script/CleverTap.CleverTapConfig]
bUseCustomCleverTapId=True
```

```cpp
FCleverTapProperties Profile;
Profile.Map.Add(TEXT("Identity"), FString(TEXT("player_123")));

UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.OnUserLoginWithCleverTapId(Profile, TEXT("player_123")); // or CleverTap.OnUserLogin(Profile, TEXT("player_123"))
```

The setting is applied at build time (`CLEVERTAP_USE_CUSTOM_ID` in the AndroidManifest.xml, `CleverTapUseCustomId` in the iOS Info.plist). Without it, the native SDKs ignore the ID and CleverTap keeps creating its own.

The ID must be 1 to 64 characters long and may contain only letters (`A-Z`, `a-z`), digits (`0-9`) and these special characters: `( ) ! : @ $ _ -`. Any other character, including `.` and spaces, makes the ID invalid (so `player@example.com` is not allowed): CleverTap then doesn't create the profile, and no events are logged against it. Check or convert your account IDs before passing them.

The custom ID is only used when CleverTap creates a new profile at that login. It doesn't replace an existing CleverTap ID: if the identity already belongs to a profile, CleverTap switches to that profile and keeps its ID, and turning the setting on in an app update doesn't change the IDs of existing users.

The native SDKs store it with a prefix, so `GetCleverTapId()` returns `__hplayer_123` on Android and `-hplayer_123` on iOS for the ID `player_123`. There is no way to change the CleverTap ID except at login (or when initializing the SDK with `InitializeSharedInstance(CleverTapId)`, if you initialize it manually). In the Editor the call does nothing. `OnUserLoginWithCleverTapId` is also available in Blueprint under `CleverTap|Profile`.

### Updating a User Profile with PushProfile()
The user's profile can be enriched with additional properties at any time using the `PushProfile()` method. This
supports arbitrary single value and multi-value properties like `OnUserLogin()`.

#### C++
```cpp
FCleverTapProperties Profile;
// Update an existing property
Profile.Map.Add(TEXT("MSG-push"), false);

// Add new properties
Profile.Map.Add(TEXT("Tz"), FString(TEXT("Asia/Kolkata")));
Profile.Map.Add(TEXT("Plan Type"), FString(TEXT("Silver")));
Profile.Map.Add(TEXT("Score"), 100);

UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.PushProfile(Profile);
```

#### Blueprint
![Calling PushProfile in Blueprint](/Docs/Images/BP_PushProfile.png)

### Increment or Decrement Scalar Properties
If a given profile property is a `int32`, `int64`, `float`, or `double` then it can be incremented or decremented by an
arbitrary positive value.

#### C++
```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.IncrementValue(TEXT("Score"), 50);
CleverTap.DecrementValue(TEXT("Score"), 100);
CleverTap.IncrementValue(TEXT("Score"), 5.5f);
CleverTap.DecrementValue(TEXT("Score"), 3.14f);
```

#### Blueprint
![Calling IncrementValue or DecrementValue in Blueprint](/Docs/Images/BP_IncrementDecrementValue.png)

## Event Recording
### User Events
User Events can be recorded any time after initialization.

#### C++
```cpp
UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();

// event without properties
CleverTap.PushEvent(TEXT("Event No Props"));

// event with properties
FCleverTapProperties Actions;
Actions.Map.Add("Product Name", "Casio Chronograph Watch");
Actions.Map.Add("Category", "Mens Accessories");
Actions.Map.Add("Price", 59.99);
CleverTap.PushEvent(TEXT("Product viewed"), Actions);
```
Event values can be any type that the `FCleverTapPropertyValue` variant type supports (`int32`, `int64`, `double`, `float`, `bool`, `const ANSICHAR*`, `FString`, or `FCleverTapDate`).

#### Blueprint
![Calling PushEvent in Blueprint](/Docs/Images/BP_PushEvent.png)
![Calling PushEventWithProperties in Blueprint](/Docs/Images/BP_PushEventWithProperties.png)

### Charged Events
Charged events are a special user event to record transaction details of a purchase. Each item in the purchase can be
recorded and enriched with custom properties.

#### C++
```cpp
// charge event
FCleverTapProperties ChargeDetails;
ChargeDetails.Map.Add("Amount", 300);
ChargeDetails.Map.Add("Payment Mode", "Credit card");
ChargeDetails.Map.Add("Charged ID", 24052014);

FCleverTapProperties Item1;
Item1.Map.Add("Product category", "books");
Item1.Map.Add("Book name", "The Millionaire next door");
Item1.Map.Add("Quantity", 1);

FCleverTapProperties Item2;
Item2.Map.Add("Product category", "books");
Item2.Map.Add("Book name", "Achieving inner zen");
Item2.Map.Add("Quantity", 1);

FCleverTapProperties Item3;
Item3.Map.Add("Product category", "books");
Item3.Map.Add("Book name", "Chuck it, let's do it");
Item3.Map.Add("Quantity", 5);

TArray<FCleverTapProperties> Items;
Items.Add(Item1);
Items.Add(Item2);
Items.Add(Item3);

UCleverTapInstance& CleverTap = GEngine->GetEngineSubsystem<UCleverTapSubsystem>()->SharedInstance();
CleverTap.PushChargedEvent(ChargeDetails, Items);
```

#### Blueprint
![Calling PushChargedEvent in Blueprint](/Docs/Images/BP_PushChargedEvent.png)

## Game Events

`UCleverTapGameEvents` provides typed helpers for common gameplay events. Each one wraps `PushEventWithProperties` with a fixed event name and property set, so events are consistent across games and group together in the CleverTap dashboard (all event names start with `GameEvent_`). Optional parameters are left out of the event when you pass their placeholder value (listed with each helper). The helpers are static, callable from C++ and Blueprint (category `CleverTap|Gaming`), and need no reference to the CleverTap instance. Calls made before the SDK is initialized are ignored.

> **Note:** These are custom events, not CleverTap system events. They work like any event you record yourself with `PushEvent` / `PushEventWithProperties`. They show up with your other custom events in the dashboard and count toward your custom event limit. CleverTap doesn't treat them specially: for example, a subscription event doesn't record revenue the way a Charged event (`PushChargedEvent`) does. You can use them in segments, campaigns and reports like any other event.

Include the header in C++:
```cpp
#include "CleverTapGameEvents.h"
```

#### Record a Resource Event

Currency or items earned or spent. Sent as `GameEvent_Resource` with properties `flow`, `currency`, `amount`, `category`, `item`. All properties are always sent.

```cpp
UCleverTapGameEvents::RecordResourceEvent(
    ECleverTapResourceFlow::Earned, TEXT("Gems"), 100.f, TEXT("DailyReward"), TEXT("LoginBonus"));
UCleverTapGameEvents::RecordResourceEvent(
    ECleverTapResourceFlow::Spent, TEXT("Coins"), 250.f, TEXT("Shop"), TEXT("SpeedBoost"));
```

#### Record a Level Event

Level progress: `Started`, `Completed` or `Failed`. Sent as `GameEvent_Level` with `status`, `world` and optional `level`, `stage`, `score`. Pass `TEXT("")` to omit `Level` / `Stage`, and `-1` to omit `Score`.

```cpp
UCleverTapGameEvents::RecordLevelEvent(
    ECleverTapLevelStatus::Started, TEXT("World1"), TEXT("Level3"), TEXT(""), -1);
UCleverTapGameEvents::RecordLevelEvent(
    ECleverTapLevelStatus::Completed, TEXT("World1"), TEXT("Level3"), TEXT(""), 4200);
```

#### Record a Custom Game Event

Any other gameplay moment, with an optional numeric value. Sent as `GameEvent_Design` with `event` and optional `value` (pass `-1.0f` to omit). A `Category:Action:Detail` naming style keeps these easy to filter.

```cpp
UCleverTapGameEvents::RecordGameEvent(TEXT("Chest:Opened:Rare"), 1.f);
```

#### Record an Ad Event

Ad interactions: `Shown`, `Clicked`, `Skipped`, `RewardGranted`. Sent as `GameEvent_Ad` with `action` and optional `format` (`Banner`, `Interstitial`, `RewardedVideo`, `OfferWall`, `Playable`; pass `ECleverTapAdFormat::None` to omit) and `placement` (pass `TEXT("")` to omit).

```cpp
UCleverTapGameEvents::RecordAdEvent(
    ECleverTapAdEvent::RewardGranted, ECleverTapAdFormat::RewardedVideo, TEXT("PostLevel"));
```

#### Record an Error Event

In-game errors, with severity `Low`, `Medium`, `High` or `Critical`. Sent as `GameEvent_Error` with `severity` and `description`.

```cpp
UCleverTapGameEvents::RecordErrorEvent(ECleverTapErrorSeverity::Low, TEXT("Inventory failed to load"));
```

#### Record a Subscription Event

Subscription lifecycle changes: `TrialStarted`, `PaidConversion`, `Renewed`, `Cancelled`, `BillingFailed`, `Expired`, `Restored`, `Refunded`. Sent as `GameEvent_Subscription` with `status`, `product_id` and optional `price` (pass `-1.0f` to omit), `currency` (pass `TEXT("")` to omit) and `period` (`Weekly`, `Monthly`, `Yearly`; pass `ECleverTapSubscriptionPeriod::None` to omit).

`ProductId` is required: an empty value drops the event and logs a `LogCleverTap` warning.

The SDK does not listen to the App Store or Google Play itself. Call this from your own store / IAP callbacks when the subscription state changes.

```cpp
UCleverTapGameEvents::RecordSubscriptionEvent(
    ECleverTapSubscriptionStatus::PaidConversion, TEXT("com.mygame.premium_monthly"),
    4.99f, TEXT("USD"), ECleverTapSubscriptionPeriod::Monthly);

UCleverTapGameEvents::RecordSubscriptionEvent(
    ECleverTapSubscriptionStatus::Cancelled, TEXT("com.mygame.premium_monthly"),
    -1.0f, TEXT(""), ECleverTapSubscriptionPeriod::None);
```
