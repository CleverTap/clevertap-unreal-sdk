// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "CleverTapInbox.generated.h"

/**
 * Look of the native App Inbox screen opened by UCleverTapInstance::ShowAppInbox().
 *
 * Leave a field empty to keep the SDK default. Colors are hex strings such as "#FF0000".
 * Fields marked "Android only" have no iOS equivalent and are ignored there.
 */
USTRUCT(BlueprintType)
struct CLEVERTAP_API FCleverTapInboxStyleConfig
{
	GENERATED_BODY()

	/** Title shown in the navigation bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString Title;

	/** Navigation bar background color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString NavBarColor;

	/** Navigation bar title color (iOS: also the bar button color). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString NavBarTitleColor;

	/** Background color of the inbox. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString BackgroundColor;

	/** Back button color. Android only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString BackButtonColor;

	/**
	 * Message tags to show as tabs (at most 2), in addition to the first "All" tab.
	 * Only messages with a matching tag appear under each tab.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	TArray<FString> Tabs;

	/** Title of the first tab (default "ALL"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString FirstTabTitle;

	/** Text color of the selected tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString SelectedTabColor;

	/** Text color of the tabs that aren't selected. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString UnselectedTabColor;

	/** Android: color of the line under the selected tab. iOS: background color of the selected tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString SelectedTabIndicatorColor;

	/** Background color of the tab bar. Android only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString TabBackgroundColor;

	/** Text shown when there are no messages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString NoMessageText;

	/** Color of the text shown when there are no messages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CleverTap|AppInbox")
	FString NoMessageTextColor;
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
