// Copyright CleverTap All Rights Reserved.
#include "IOS/IOSCleverTapSDK.h"

#include "CleverTapInstanceConfig.h"
#include "CleverTapLogLevel.h"
#include "CleverTapLog.h"
#include "CleverTapSdkVersion.h"
#include "IOS/IOSCleverTapInstance.h"

#include "Async/Async.h"
#include "CleverTapInstance.h"
#include "CleverTapSubsystem.h"
#include "Engine/Engine.h"

#import <CleverTapSDK/CleverTap.h>
#import <CleverTapSDK/CTJsonTemplateProducer.h>
#import <CleverTapSDK/CTTemplateContext.h>
#import <CleverTapSDK/CTTemplatePresenter.h>

// Sends a custom template event to the shared Unreal instance on the game thread.
static void SendCustomTemplateEvent(NSString* TemplateName, ECleverTapCustomTemplateEvent Event)
{
	const FString Name(TemplateName);
	AsyncTask(ENamedThreads::GameThread, [Name, Event]() {
		UCleverTapSubsystem* Sys = GEngine ? GEngine->GetEngineSubsystem<UCleverTapSubsystem>() : nullptr;
		if (Sys && Sys->IsSharedInstanceInitialized())
		{
			Sys->SharedInstance().BroadcastCustomTemplateEvent(Name, Event);
		}
		else
		{
			UE_LOG(LogCleverTap, Warning, TEXT("Custom template '%s' triggered before the CleverTap instance exists"), *Name);
		}
	});
}

// Forwards custom template callbacks to the shared Unreal instance. Also registers the templates staged from
// <Project>/CleverTap/CustomTemplates (see CleverTap.Build.cs).
@interface CleverTapUnrealTemplatePresenter : NSObject <CTTemplatePresenter>
- (instancetype)initWithPresentEvent:(ECleverTapCustomTemplateEvent)presentEvent;
+ (void)deliverPendingEvents;
@end

// Events that arrive before Unreal has created its CleverTap instance, as [template name, event].
// nil until the first one. Guarded by @synchronized on the presenter class.
static NSMutableArray<NSArray*>* PendingTemplateEvents = nil;
static BOOL bUnrealReadyForTemplateEvents = NO;

@implementation CleverTapUnrealTemplatePresenter
{
	ECleverTapCustomTemplateEvent PresentEvent;
}

// The SDK reads registered templates when an instance is created, and it creates the default instance by itself in
// UIApplicationDidFinishLaunching, before Unreal starts. So the templates must be registered at load time. Unreal's
// file system, logging and C++ globals are not available yet: only use Objective-C here.
// An invalid definition raises an exception when the instance is created, on purpose (same as the Unity SDK).
+ (void)load
{
	@autoreleasepool
	{
		// Unreal stages loose files under cookeddata/<project>/ with lowercase paths.
		NSFileManager* Files = [NSFileManager defaultManager];
		NSString* Root = [[[NSBundle mainBundle] bundlePath] stringByAppendingPathComponent:@"cookeddata"];
		CleverTapUnrealTemplatePresenter* TemplatePresenter = [[[CleverTapUnrealTemplatePresenter alloc]
			initWithPresentEvent:ECleverTapCustomTemplateEvent::TemplatePresent] autorelease];
		CleverTapUnrealTemplatePresenter* FunctionPresenter = [[[CleverTapUnrealTemplatePresenter alloc]
			initWithPresentEvent:ECleverTapCustomTemplateEvent::FunctionPresent] autorelease];
		for (NSString* Project in [Files contentsOfDirectoryAtPath:Root error:nil])
		{
			NSString* Dir = [[Root stringByAppendingPathComponent:Project]
				stringByAppendingPathComponent:@"clevertap/customtemplates"];
			for (NSString* File in [Files contentsOfDirectoryAtPath:Dir error:nil])
			{
				if (![[File pathExtension] isEqualToString:@"json"])
				{
					continue;
				}
				NSString* Json = [NSString stringWithContentsOfFile:[Dir stringByAppendingPathComponent:File]
														   encoding:NSUTF8StringEncoding
															  error:nil];
				if (!Json)
				{
					NSLog(@"[CleverTap Unreal] Could not read custom template definitions %@", File);
					continue;
				}
				// The SDK keeps the producers (and they keep the presenters) for the app's lifetime.
				[CleverTap registerCustomInAppTemplates:[[[CTJsonTemplateProducer alloc]
																initWithJson:Json
														   templatePresenter:TemplatePresenter
														   functionPresenter:FunctionPresenter] autorelease]];
				NSLog(@"[CleverTap Unreal] Registered custom templates from %@", File);
			}
		}
	}
}

// Called once Unreal has its CleverTap instance: sends the events that were waiting for it.
+ (void)deliverPendingEvents
{
	@synchronized([CleverTapUnrealTemplatePresenter class])
	{
		bUnrealReadyForTemplateEvents = YES;
		for (NSArray* Pending in PendingTemplateEvents)
		{
			SendCustomTemplateEvent(Pending[0], static_cast<ECleverTapCustomTemplateEvent>([Pending[1] intValue]));
		}
		[PendingTemplateEvents release];
		PendingTemplateEvents = nil;
	}
}

- (instancetype)initWithPresentEvent:(ECleverTapCustomTemplateEvent)presentEvent
{
	if ((self = [super init]))
	{
		PresentEvent = presentEvent;
	}
	return self;
}

- (void)send:(CTTemplateContext*)context event:(ECleverTapCustomTemplateEvent)event
{
	@synchronized([CleverTapUnrealTemplatePresenter class])
	{
		if (!bUnrealReadyForTemplateEvents)
		{
			if (!PendingTemplateEvents)
			{
				PendingTemplateEvents = [[NSMutableArray alloc] init];
			}
			[PendingTemplateEvents addObject:@[ context.templateName, @(static_cast<int>(event)) ]];
			return;
		}
	}
	SendCustomTemplateEvent(context.templateName, event);
}

- (void)onPresent:(CTTemplateContext*)context
{
	[self send:context event:PresentEvent];
}

- (void)onCloseClicked:(CTTemplateContext*)context
{
	[self send:context event:ECleverTapCustomTemplateEvent::TemplateClose];
}
@end

namespace CleverTapSDK { namespace IOS {

static void RegisterUnrealSdk(CleverTap* Instance)
{
	// Name and version go into the "af" header of every request Core sends. Core keeps them in memory only,
	// so this runs on every launch, right after the instance is obtained.
	if (!Instance)
	{
		return;
	}
	NSString* const LibraryName = @CLEVERTAP_UNREAL_SDK_NAME;
	[Instance setLibrary:LibraryName];
	if (CLEVERTAP_UNREAL_SDK_VERSION > 0)
	{
		[Instance setCustomSdkVersion:LibraryName version:CLEVERTAP_UNREAL_SDK_VERSION];
	}
}

void FPlatformSDK::SetLogLevel(ECleverTapLogLevel Level)
{
	int const ObjCLevel = [Level] {
		switch (Level)
		{
			case ECleverTapLogLevel::Off:
				return CleverTapLogOff;
			case ECleverTapLogLevel::Info:
				return CleverTapLogInfo;
			case ECleverTapLogLevel::Debug:
				return CleverTapLogDebug;
			case ECleverTapLogLevel::Verbose:
				return CleverTapLogDebug; // CleverTap IOS doesn't have LogLevel Verbose
			default:
			{
				UE_LOG(LogCleverTap, Error,
					TEXT("Unhandled ECleverTapLogLevel value. Defaulting to ECleverTapLogLevel::Off"));
				return CleverTapLogOff;
			}
			break;
		}
	}();

	[CleverTap setDebugLevel:ObjCLevel];
}

UCleverTapInstance* FPlatformSDK::InitializeSharedInstance(const FCleverTapInstanceConfig& Config)
{
	FPlatformSDK::SetLogLevel(Config.LogLevel);

	NSString* AccountId = Config.ProjectId.GetNSString();
	NSString* Token = Config.ProjectToken.GetNSString();
	NSString* Region = Config.RegionCode.GetNSString();
	[CleverTap setCredentialsWithAccountID:AccountId token:Token region:Region];

	[CleverTap enablePersonalization];
	CleverTap* const SharedInst = [CleverTap sharedInstance];
	RegisterUnrealSdk(SharedInst);
	UCleverTapInstance* const Instance = UIOSCleverTapInstance::CreateFromNativeInstance(SharedInst);
	[CleverTapUnrealTemplatePresenter deliverPendingEvents];
	return Instance;
}

UCleverTapInstance* FPlatformSDK::InitializeSharedInstance(
	const FCleverTapInstanceConfig& Config, const FString& CleverTapId)
{
	FPlatformSDK::SetLogLevel(Config.LogLevel);

	NSString* AccountId = Config.ProjectId.GetNSString();
	NSString* Token = Config.ProjectToken.GetNSString();
	NSString* Region = Config.RegionCode.GetNSString();
	[CleverTap setCredentialsWithAccountID:AccountId token:Token region:Region];

	[CleverTap enablePersonalization];
	CleverTap* const SharedInst = [CleverTap sharedInstanceWithCleverTapID:CleverTapId.GetNSString()];
	RegisterUnrealSdk(SharedInst);
	UCleverTapInstance* const Instance = UIOSCleverTapInstance::CreateFromNativeInstance(SharedInst);
	[CleverTapUnrealTemplatePresenter deliverPendingEvents];
	return Instance;
}

void FPlatformSDK::SetRemoteNotificationToken(UCleverTapInstance& Instance, const TArray<uint8>& Token)
{
	auto& IOSInstance = static_cast<UIOSCleverTapInstance&>(Instance);
	IOSInstance.SetPushToken(Token);
}

}} // namespace CleverTapSDK::IOS
