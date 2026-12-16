// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "CleverTapInbox.generated.h"

/**
 * Look of the native App Inbox screen opened by UCleverTapInstance::ShowAppInbox() (same fields as Unity's
 * CleverTapInboxStyleConfig).
 *
 * Set only what you want to change; anything left unset keeps CleverTap's default. Texts: leave empty. Colors: each
 * has a bOverride... switch (the tick box next to the color in the editor); the color is used only when it's on.
 * Colors are sent without alpha. Fields marked "Android only" have no iOS equivalent and are ignored there.
 *
 * C++:
 *   FCleverTapInboxStyleConfig Style;
 *   Style.NavBarTitle = TEXT("Inbox");
 *   Style.SetNavBarColor(FColor(0x12, 0x12, 0x12));
 */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxStyleConfig
{
	GENERATED_BODY()

	/** Title shown in the navigation bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString NavBarTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideNavBarTitleColor = false;

	/** Color of the navigation bar title (iOS: also the bar buttons). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideNavBarTitleColor"))
	FLinearColor NavBarTitleColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideNavBarColor = false;

	/** Background color of the navigation bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideNavBarColor"))
	FLinearColor NavBarColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideBackgroundColor = false;

	/** Background color of the inbox screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideBackgroundColor"))
	FLinearColor BackgroundColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideBackButtonColor = false;

	/** Color of the back button. Android only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideBackButtonColor"))
	FLinearColor BackButtonColor = FLinearColor::White;

	/**
	 * Message tags to show as tabs, for example "Offers" and "Rewards" (CleverTap uses at most 2). A first tab with all
	 * messages is added before them. Without tags the inbox has no tabs.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	TArray<FString> Tabs;

	/** Title of the first tab, which lists all messages. Only used when Tabs is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString FirstTabTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideSelectedTabTextColor = false;

	/** Text color of the selected tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideSelectedTabTextColor"))
	FLinearColor SelectedTabTextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideUnselectedTabTextColor = false;

	/** Text color of the tabs that are not selected. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideUnselectedTabTextColor"))
	FLinearColor UnselectedTabTextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideSelectedTabIndicatorColor = false;

	/** Highlight of the selected tab: the indicator line under it on Android, its background on iOS. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideSelectedTabIndicatorColor"))
	FLinearColor SelectedTabIndicatorColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideTabBackgroundColor = false;

	/** Background color of the tab bar. Android only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideTabBackgroundColor"))
	FLinearColor TabBackgroundColor = FLinearColor::White;

	/** Text shown when there are no messages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString NoMessageText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (InlineEditConditionToggle))
	bool bOverrideNoMessageTextColor = false;

	/** Color of the text shown when there are no messages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox", meta = (EditCondition = "bOverrideNoMessageTextColor"))
	FLinearColor NoMessageTextColor = FLinearColor::White;

	// C++ setters: set the color and switch its override on. An FColor is read as sRGB, like Unity's Color32.
	FCleverTapInboxStyleConfig& SetNavBarTitleColor(const FLinearColor& Color) { return Set(NavBarTitleColor, bOverrideNavBarTitleColor, Color); }
	FCleverTapInboxStyleConfig& SetNavBarColor(const FLinearColor& Color) { return Set(NavBarColor, bOverrideNavBarColor, Color); }
	FCleverTapInboxStyleConfig& SetBackgroundColor(const FLinearColor& Color) { return Set(BackgroundColor, bOverrideBackgroundColor, Color); }
	FCleverTapInboxStyleConfig& SetBackButtonColor(const FLinearColor& Color) { return Set(BackButtonColor, bOverrideBackButtonColor, Color); }
	FCleverTapInboxStyleConfig& SetSelectedTabTextColor(const FLinearColor& Color) { return Set(SelectedTabTextColor, bOverrideSelectedTabTextColor, Color); }
	FCleverTapInboxStyleConfig& SetUnselectedTabTextColor(const FLinearColor& Color) { return Set(UnselectedTabTextColor, bOverrideUnselectedTabTextColor, Color); }
	FCleverTapInboxStyleConfig& SetSelectedTabIndicatorColor(const FLinearColor& Color) { return Set(SelectedTabIndicatorColor, bOverrideSelectedTabIndicatorColor, Color); }
	FCleverTapInboxStyleConfig& SetTabBackgroundColor(const FLinearColor& Color) { return Set(TabBackgroundColor, bOverrideTabBackgroundColor, Color); }
	FCleverTapInboxStyleConfig& SetNoMessageTextColor(const FLinearColor& Color) { return Set(NoMessageTextColor, bOverrideNoMessageTextColor, Color); }

	/** "#RRGGBB" (sRGB, alpha dropped) for a color, as both native SDKs expect. */
	static FString ToHex(const FLinearColor& Color)
	{
		const FColor C = Color.ToFColor(true);
		return FString::Printf(TEXT("#%02X%02X%02X"), C.R, C.G, C.B);
	}

private:
	FCleverTapInboxStyleConfig& Set(FLinearColor& Field, bool& bOverride, const FLinearColor& Color)
	{
		Field = Color;
		bOverride = true;
		return *this;
	}
};

/** A text with its color, as set in the CleverTap dashboard. */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxText
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Text;

	/** Hex color, e.g. "#000000". */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Color;
};

/** An image, GIF, video, audio clip or icon attached to an inbox message. */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxMedia
{
	GENERATED_BODY()

	/** Download URL. Empty if the message has no media. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Url;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Key;

	/** MIME type, e.g. "image/jpeg", "image/gif", "video/mp4", "audio/mp3". */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString ContentType;
};

/** A button ("link") on an inbox message. */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxLink
{
	GENERATED_BODY()

	/** "url" (open Url), "copy" (copy CopyText to the clipboard) or "kv" (custom KeyValues for the game). */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Type;

	/** Button label. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Text;

	/** Label color. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Color;

	/** Button fill color. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString BackgroundColor;

	/** Text to copy, for "copy" links. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString CopyText;

	/** URL for the platform the game runs on (Android or iOS), for "url" links. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Url;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString AndroidUrl;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString IOSUrl;

	/** Custom key/value pairs, for "kv" links. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	TMap<FString, FString> KeyValues;
};

/**
 * One page of an inbox message. Simple and icon messages have one; carousels have one per slide.
 */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxContent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	int64 Key = 0;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FCleverTapInboxText Title;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FCleverTapInboxText Message;

	/** Main image/GIF/video/audio. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FCleverTapInboxMedia Media;

	/** Icon, for "message-icon" messages. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FCleverTapInboxMedia Icon;

	/** True if tapping the message itself opens ActionUrl. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	bool bHasUrl = false;

	/** True if the message has buttons (Links). */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	bool bHasLinks = false;

	/** URL opened when the message is tapped, for the platform the game runs on. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString ActionUrl;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString AndroidActionUrl;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString IOSActionUrl;

	/** Buttons on this page. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	TArray<FCleverTapInboxLink> Links;
};

/**
 * An App Inbox message, parsed from the native SDK's message JSON (same fields as Unity's CleverTapInboxMessage).
 */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString MessageId;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString CampaignId;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	bool bIsRead = false;

	/** Delivery time, Unix seconds. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	int64 Date = 0;

	/** Expiry time, Unix seconds; 0 = never expires. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	int64 Expires = 0;

	/** "simple", "message-icon", "carousel" or "carousel-image". */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Type;

	/** Background color of the message. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString BackgroundColor;

	/** "p" (portrait) or "l" (landscape) media. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString Orientation;

	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	bool bEnableTags = false;

	/** Filter tags, used by the inbox tabs. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	TArray<FString> Tags;

	/** Custom key/value pairs set on the message in the dashboard. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	TMap<FString, FString> CustomData;

	/** Pages of the message: one for simple/icon messages, one per slide for carousels. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	TArray<FCleverTapInboxContent> Contents;

	/** The full message JSON from the native SDK, for fields this struct doesn't cover. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|AppInbox")
	FString JsonPayload;

	/** True if this holds a message (MessageId isn't empty). */
	bool IsValid() const { return !MessageId.IsEmpty(); }
};
