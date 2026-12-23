# Configuration
## General Configuration
The following values need to be set or added to `Config/DefaultEngine.ini`
```ini
[/Script/CleverTap.CleverTapConfig]
ProjectId= ; Project ID from CleverTap project dashboard -> Settings -> Project
ProjectToken= ; Project Token from CleverTap project dashboard -> Settings -> Project
RegionCode= ; Region found on CleverTap project dashboard -> Settings -> Project
```

## Android Configuration
Change the Android Package name in `Config/DefaultEngine.ini` to your own identifier.
```ini
[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]
PackageName=com.clevertap.android.unreal.sample
```

Follow [these instructions](https://developer.clevertap.com/docs/android-push) to create and register your firebase credentials in the CleverTap dashboard. Copy the generated `google-services.json` to somewhere in your project directory (e.g. `Config`), and ensure `AndroidGoogleServicesJsonPath` points to it.

```ini
[/Script/CleverTap.CleverTapConfig]
AndroidGoogleServicesJsonPath=Config/Android/google-services.json
```

## iOS Configuration
Signing information needs to be set up for the project. See [iOS Quick
Start](https://dev.epicgames.com/documentation/en-us/unreal-engine/ios-quick-start?application_version=4.27) for Unreal
4.27 and
[Provisioning Profiles and Signing Certificates](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-ios-tvos-and-ipados-provisioning-profiles-and-signing-certificates-for-unreal-engine-projects). Ensure that Push Notifications are enabled under your provisioning profile capabilities.
### Engine Patches for iOS
Apply `EnginePatches/iOSSavedRemoteNotifications.patch` so that pushes that launch the app reach CleverTap.

Images, video and push templates in a push don't need an engine patch: see
[Rich push and push templates](../README.md#ios---rich-push-images-gifs-video-and-push-templates).

# Building
## Building for Android
## Building for iOS
For Unreal 4.27 you can reference the [Building Unreal Engine from Source](https://dev.epicgames.com/documentation/en-us/unreal-engine/building-unreal-engine-from-source?application_version=4.27). Additionally the commands used to build this project from the command line are documented here:
```bash
git clone --depth 1 -b 4.27-plus https://github.com/EpicGames/UnrealEngine.git ue4
cd ue4
./Setup.command
./GenerateProjectFiles.command

# Make sure the editor builds correctly from source with your development setup
./Engine/Build/BatchFiles/Mac/Build.sh -Mode=Build UE4Editor ShaderCompileWorker Mac Development
# Test the editor
open ./Engine/Binaries/Mac/UE4Editor.app/

git clone --depth 1 https://github.com/CleverTap/clevertap-unreal-sdk.git CleverTapSample
git checkout -b ue4.27-clevertap
echo "CleverTapSample" >> .gitignore
patch -p1 -u -i ./CleverTapSample/EnginePatches/iOSSavedRemoteNotifications.patch
git commit -m "Unreal 4.27 Changes for CleverTap"
./Engine/Build/BatchFiles/Mac/Build.sh -Mode=Build CleverTapSampleEditor Mac Development

# Make configuration changes either directly
vim ./CleverTapSample/Config/DefaultEngine.ini
# Or through the editor's Project Settings window
open ./Engine/Binaries/Mac/UE4Editor.app/ --args CleverTapSample

# For a development build (C++ sample)
./Engine/Build/BatchFiles/RunUAT.command BuildCookRun -noP4 -utf8output -Project=CleverTapSample -Platform=IOS -targetplatform=IOS -clientconfig=Development -cmdline="/Game/Map_CleverTapCppSample" -compile -build -cook -stage -deploy

# For a development build (Blueprint sample)
./Engine/Build/BatchFiles/RunUAT.command BuildCookRun -noP4 -utf8output -Project=CleverTapSample -Platform=IOS -targetplatform=IOS -clientconfig=Development -cmdline="/Game/Map_CleverTapBlueprintSample" -compile -build -cook -stage -deploy
```
