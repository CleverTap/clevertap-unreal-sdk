// Copyright CleverTap All Rights Reserved.
#include "CleverTapInboxParser.h"

#include "CleverTapLog.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace CleverTapSDK { namespace Inbox {

namespace {

using FJsonObjectPtr = TSharedPtr<FJsonObject>;

// The native SDKs aren't strict about types (numbers sometimes arrive as strings and vice versa),
// so every accessor accepts both.

FString GetString(const FJsonObjectPtr& Obj, const FString& Field)
{
	if (!Obj.IsValid())
	{
		return FString{};
	}
	const TSharedPtr<FJsonValue> Value = Obj->TryGetField(Field);
	if (!Value.IsValid() || Value->IsNull())
	{
		return FString{};
	}
	switch (Value->Type)
	{
		case EJson::String:
			return Value->AsString();
		case EJson::Number:
		{
			const double Number = Value->AsNumber();
			return FMath::IsNearlyEqual(Number, FMath::RoundToDouble(Number))
				? FString::Printf(TEXT("%lld"), static_cast<int64>(Number))
				: FString::SanitizeFloat(Number);
		}
		case EJson::Boolean:
			return Value->AsBool() ? TEXT("true") : TEXT("false");
		default:
			return FString{};
	}
}

int64 GetInt64(const FJsonObjectPtr& Obj, const FString& Field)
{
	if (!Obj.IsValid())
	{
		return 0;
	}
	const TSharedPtr<FJsonValue> Value = Obj->TryGetField(Field);
	if (!Value.IsValid())
	{
		return 0;
	}
	if (Value->Type == EJson::Number)
	{
		return static_cast<int64>(Value->AsNumber());
	}
	if (Value->Type == EJson::String)
	{
		return FCString::Atoi64(*Value->AsString());
	}
	return 0;
}

bool GetBool(const FJsonObjectPtr& Obj, const FString& Field)
{
	if (!Obj.IsValid())
	{
		return false;
	}
	const TSharedPtr<FJsonValue> Value = Obj->TryGetField(Field);
	if (!Value.IsValid())
	{
		return false;
	}
	switch (Value->Type)
	{
		case EJson::Boolean:
			return Value->AsBool();
		case EJson::Number:
			return Value->AsNumber() != 0.0;
		case EJson::String:
			return Value->AsString().ToBool();
		default:
			return false;
	}
}

FJsonObjectPtr GetObject(const FJsonObjectPtr& Obj, const FString& Field)
{
	const TSharedPtr<FJsonObject>* Result = nullptr;
	if (Obj.IsValid() && Obj->TryGetObjectField(Field, Result) && Result)
	{
		return *Result;
	}
	return nullptr;
}

const TArray<TSharedPtr<FJsonValue>>* GetArray(const FJsonObjectPtr& Obj, const FString& Field)
{
	const TArray<TSharedPtr<FJsonValue>>* Result = nullptr;
	if (Obj.IsValid() && Obj->TryGetArrayField(Field, Result))
	{
		return Result;
	}
	return nullptr;
}

FString PlatformUrl(const FString& AndroidUrl, const FString& IOSUrl)
{
#if PLATFORM_IOS
	return IOSUrl.IsEmpty() ? AndroidUrl : IOSUrl;
#else
	return AndroidUrl.IsEmpty() ? IOSUrl : AndroidUrl;
#endif
}

// "url": { "android": { "text": "..." }, "ios": { "text": "..." } }
void ParseUrl(const FJsonObjectPtr& UrlObj, FString& OutAndroid, FString& OutIOS)
{
	OutAndroid = GetString(GetObject(UrlObj, TEXT("android")), TEXT("text"));
	OutIOS = GetString(GetObject(UrlObj, TEXT("ios")), TEXT("text"));
}

FCleverTapInboxText ParseText(const FJsonObjectPtr& Obj)
{
	FCleverTapInboxText Text;
	Text.Text = GetString(Obj, TEXT("text"));
	Text.Color = GetString(Obj, TEXT("color"));
	return Text;
}

FCleverTapInboxMedia ParseMedia(const FJsonObjectPtr& Obj)
{
	FCleverTapInboxMedia Media;
	Media.Url = GetString(Obj, TEXT("url"));
	Media.Key = GetString(Obj, TEXT("key"));
	Media.ContentType = GetString(Obj, TEXT("content_type"));
	return Media;
}

FCleverTapInboxLink ParseLink(const FJsonObjectPtr& Obj)
{
	FCleverTapInboxLink Link;
	Link.Type = GetString(Obj, TEXT("type"));
	Link.Text = GetString(Obj, TEXT("text"));
	Link.Color = GetString(Obj, TEXT("color"));
	Link.BackgroundColor = GetString(Obj, TEXT("bg"));
	Link.CopyText = GetString(GetObject(Obj, TEXT("copyText")), TEXT("text"));
	ParseUrl(GetObject(Obj, TEXT("url")), Link.AndroidUrl, Link.IOSUrl);
	Link.Url = PlatformUrl(Link.AndroidUrl, Link.IOSUrl);
	if (const FJsonObjectPtr KeyValues = GetObject(Obj, TEXT("kv")))
	{
		for (const auto& Pair : KeyValues->Values)
		{
			Link.KeyValues.Add(Pair.Key, GetString(KeyValues, Pair.Key));
		}
	}
	return Link;
}

FCleverTapInboxContent ParseContent(const FJsonObjectPtr& Obj)
{
	FCleverTapInboxContent Content;
	Content.Key = GetInt64(Obj, TEXT("key"));
	Content.Title = ParseText(GetObject(Obj, TEXT("title")));
	Content.Message = ParseText(GetObject(Obj, TEXT("message")));
	Content.Media = ParseMedia(GetObject(Obj, TEXT("media")));
	Content.Icon = ParseMedia(GetObject(Obj, TEXT("icon")));

	const FJsonObjectPtr Action = GetObject(Obj, TEXT("action"));
	Content.bHasUrl = GetBool(Action, TEXT("hasUrl"));
	Content.bHasLinks = GetBool(Action, TEXT("hasLinks"));
	ParseUrl(GetObject(Action, TEXT("url")), Content.AndroidActionUrl, Content.IOSActionUrl);
	Content.ActionUrl = PlatformUrl(Content.AndroidActionUrl, Content.IOSActionUrl);
	if (const auto* Links = GetArray(Action, TEXT("links")))
	{
		for (const TSharedPtr<FJsonValue>& LinkValue : *Links)
		{
			const TSharedPtr<FJsonObject>* LinkObj = nullptr;
			if (LinkValue.IsValid() && LinkValue->TryGetObject(LinkObj) && LinkObj)
			{
				Content.Links.Add(ParseLink(*LinkObj));
			}
		}
	}
	return Content;
}

bool ParseMessageObject(const FJsonObjectPtr& Root, const FString& Json, FCleverTapInboxMessage& Out)
{
	if (!Root.IsValid())
	{
		return false;
	}
	Out = FCleverTapInboxMessage{};
	Out.JsonPayload = Json;
	Out.MessageId = GetString(Root, TEXT("id"));
	if (Out.MessageId.IsEmpty())
	{
		Out.MessageId = GetString(Root, TEXT("_id"));
	}
	Out.CampaignId = GetString(Root, TEXT("wzrk_id"));
	Out.bIsRead = GetBool(Root, TEXT("isRead"));
	Out.Date = GetInt64(Root, TEXT("date"));
	Out.Expires = GetInt64(Root, TEXT("wzrk_ttl"));

	const FJsonObjectPtr Msg = GetObject(Root, TEXT("msg"));
	Out.Type = GetString(Msg, TEXT("type"));
	Out.BackgroundColor = GetString(Msg, TEXT("bg"));
	Out.Orientation = GetString(Msg, TEXT("orientation"));
	Out.bEnableTags = GetBool(Msg, TEXT("enableTags"));

	if (const auto* Tags = GetArray(Msg, TEXT("tags")))
	{
		for (const TSharedPtr<FJsonValue>& Tag : *Tags)
		{
			FString TagString;
			if (Tag.IsValid() && Tag->TryGetString(TagString) && !TagString.IsEmpty())
			{
				Out.Tags.Add(TagString);
			}
		}
	}

	// "custom_kv": [ { "key": "...", "value": { "text": "..." } } ]
	if (const auto* CustomKV = GetArray(Msg, TEXT("custom_kv")))
	{
		for (const TSharedPtr<FJsonValue>& Entry : *CustomKV)
		{
			const TSharedPtr<FJsonObject>* EntryObj = nullptr;
			if (Entry.IsValid() && Entry->TryGetObject(EntryObj) && EntryObj)
			{
				const FString Key = GetString(*EntryObj, TEXT("key"));
				if (!Key.IsEmpty())
				{
					Out.CustomData.Add(Key, GetString(GetObject(*EntryObj, TEXT("value")), TEXT("text")));
				}
			}
		}
	}

	if (const auto* Contents = GetArray(Msg, TEXT("content")))
	{
		for (const TSharedPtr<FJsonValue>& ContentValue : *Contents)
		{
			const TSharedPtr<FJsonObject>* ContentObj = nullptr;
			if (ContentValue.IsValid() && ContentValue->TryGetObject(ContentObj) && ContentObj)
			{
				Out.Contents.Add(ParseContent(*ContentObj));
			}
		}
	}
	return true;
}

FString ToJsonString(const FJsonObjectPtr& Obj)
{
	FString Result;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Result);
	FJsonSerializer::Serialize(Obj.ToSharedRef(), Writer);
	return Result;
}

} // namespace

bool ParseMessage(const FString& Json, FCleverTapInboxMessage& OutMessage)
{
	FJsonObjectPtr Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (Json.IsEmpty() || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}
	return ParseMessageObject(Root, Json, OutMessage);
}

TArray<FCleverTapInboxMessage> ParseMessages(const FString& JsonArray)
{
	TArray<FCleverTapInboxMessage> Messages;
	TArray<TSharedPtr<FJsonValue>> Values;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonArray);
	if (JsonArray.IsEmpty() || !FJsonSerializer::Deserialize(Reader, Values))
	{
		if (!JsonArray.IsEmpty())
		{
			UE_LOG(LogCleverTap, Warning, TEXT("App Inbox: couldn't parse the message list JSON"));
		}
		return Messages;
	}
	for (const TSharedPtr<FJsonValue>& Value : Values)
	{
		const TSharedPtr<FJsonObject>* Obj = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Obj) && Obj)
		{
			FCleverTapInboxMessage Message;
			if (ParseMessageObject(*Obj, ToJsonString(*Obj), Message))
			{
				Messages.Add(MoveTemp(Message));
			}
		}
	}
	return Messages;
}

FString StyleConfigToJson(const FCleverTapInboxStyleConfig& Config)
{
	const FJsonObjectPtr Obj = MakeShared<FJsonObject>();
	auto SetText = [&Obj](const TCHAR* Field, const FString& Value) {
		if (!Value.IsEmpty())
		{
			Obj->SetStringField(Field, Value);
		}
	};
	auto SetColor = [&Obj](const TCHAR* Field, bool bOverride, const FLinearColor& Color) {
		if (bOverride)
		{
			Obj->SetStringField(Field, FCleverTapInboxStyleConfig::ToHex(Color));
		}
	};
	// Keys match the Android bridge (UECleverTapInbox.showAppInbox) and Unity's CleverTapInboxStyleConfig.ToDictionary().
	SetText(TEXT("navBarTitle"), Config.NavBarTitle);
	SetColor(TEXT("navBarTitleColor"), Config.bOverrideNavBarTitleColor, Config.NavBarTitleColor);
	SetColor(TEXT("navBarColor"), Config.bOverrideNavBarColor, Config.NavBarColor);
	SetColor(TEXT("inboxBackgroundColor"), Config.bOverrideBackgroundColor, Config.BackgroundColor);
	SetColor(TEXT("backButtonColor"), Config.bOverrideBackButtonColor, Config.BackButtonColor);
	SetText(TEXT("firstTabTitle"), Config.FirstTabTitle);
	SetColor(TEXT("selectedTabColor"), Config.bOverrideSelectedTabTextColor, Config.SelectedTabTextColor);
	SetColor(TEXT("unselectedTabColor"), Config.bOverrideUnselectedTabTextColor, Config.UnselectedTabTextColor);
	SetColor(TEXT("selectedTabIndicatorColor"), Config.bOverrideSelectedTabIndicatorColor, Config.SelectedTabIndicatorColor);
	SetColor(TEXT("tabBackgroundColor"), Config.bOverrideTabBackgroundColor, Config.TabBackgroundColor);
	SetText(TEXT("noMessageText"), Config.NoMessageText);
	SetColor(TEXT("noMessageTextColor"), Config.bOverrideNoMessageTextColor, Config.NoMessageTextColor);
	if (Config.Tabs.Num() > 0)
	{
		TArray<TSharedPtr<FJsonValue>> Tabs;
		for (const FString& Tab : Config.Tabs)
		{
			if (!Tab.IsEmpty())
			{
				Tabs.Add(MakeShared<FJsonValueString>(Tab));
			}
		}
		Obj->SetArrayField(TEXT("tabs"), Tabs);
	}
	return ToJsonString(Obj);
}

}} // namespace CleverTapSDK::Inbox
