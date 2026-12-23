// Copyright CleverTap All Rights Reserved.
#include "CleverTapInstance.h"

#include "Async/Async.h"
#include "CleverTapInboxParser.h"
#include "CleverTapLog.h"
#include "CleverTapUtilities.h"

FString UCleverTapInstance::GetPropertyAsString(const FString& Key, const FString& DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet())
	{
		return MaybeValue.GetValue().ToString();
	}
	else
	{
		return DefaultValue;
	}
}

bool UCleverTapInstance::GetBoolProperty(const FString& Key, bool DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<bool>())
	{
		return MaybeValue.GetValue().Get<bool>();
	}
	else
	{
		return DefaultValue;
	}
}

FCleverTapDate UCleverTapInstance::GetDateProperty(const FString& Key, const FCleverTapDate& DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() == false)
	{
		return DefaultValue;
	}

	if (MaybeValue.GetValue().IsType<FCleverTapDate>())
	{
		return MaybeValue.GetValue().Get<FCleverTapDate>();
	}
	else if (MaybeValue.GetValue().IsType<int64>())
	{
		return FCleverTapDate::MakeFromUnixTimestamp(MaybeValue.GetValue().Get<int64>());
	}
	else if (MaybeValue.GetValue().IsType<int32>())
	{
		return FCleverTapDate::MakeFromUnixTimestamp(int64(MaybeValue.GetValue().Get<int32>()));
	}
	else
	{
		return DefaultValue;
	}
}

double UCleverTapInstance::GetDoubleProperty(const FString& Key, double DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<double>())
	{
		return MaybeValue.GetValue().Get<double>();
	}
	else
	{
		return DefaultValue;
	}
}

float UCleverTapInstance::GetFloatProperty(const FString& Key, float DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<float>())
	{
		return MaybeValue.GetValue().Get<float>();
	}
	else
	{
		return DefaultValue;
	}
}

int32 UCleverTapInstance::GetIntProperty(const FString& Key, int32 DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<int32>())
	{
		return MaybeValue.GetValue().Get<int32>();
	}
	else
	{
		return DefaultValue;
	}
}

int64 UCleverTapInstance::GetInt64Property(const FString& Key, int64 DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<int64>())
	{
		return MaybeValue.GetValue().Get<int64>();
	}
	else
	{
		return DefaultValue;
	}
}

FString UCleverTapInstance::GetStringProperty(const FString& Key, const FString& DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<FString>())
	{
		return MaybeValue.GetValue().Get<FString>();
	}
	else
	{
		return DefaultValue;
	}
}

TArray<FString> UCleverTapInstance::GetStringArrayProperty(const FString& Key, const TArray<FString>& DefaultValue)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() && MaybeValue.GetValue().IsType<TArray<FString>>())
	{
		return MaybeValue.GetValue().Get<TArray<FString>>();
	}
	else
	{
		return DefaultValue;
	}
}

bool UCleverTapInstance::HasProperty(const FString& Key)
{
	return GetProperty(Key).IsSet();
}

bool UCleverTapInstance::HasBoolProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<bool>();
}

bool UCleverTapInstance::HasDateProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<FCleverTapDate>();
}

bool UCleverTapInstance::HasDateCompatibleProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	if (MaybeValue.IsSet() == false)
	{
		return false;
	}
	const auto& Value = MaybeValue.GetValue();
	return Value.IsType<FCleverTapDate>() || Value.IsType<int64>() || Value.IsType<int32>();
}

bool UCleverTapInstance::HasDoubleProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<double>();
}

bool UCleverTapInstance::HasFloatProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<float>();
}

bool UCleverTapInstance::HasIntProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<int32>();
}

bool UCleverTapInstance::HasInt64Property(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<int64>();
}

bool UCleverTapInstance::HasStringProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<FString>();
}

bool UCleverTapInstance::HasStringArrayProperty(const FString& Key)
{
	auto MaybeValue = GetProperty(Key);
	return MaybeValue.IsSet() && MaybeValue.GetValue().IsType<TArray<FString>>();
}

void UCleverTapInstance::ApplyProfileToObject(UObject* Target)
{
	if (IsValid(Target) == false)
	{
		UE_LOG(
			LogCleverTap, Warning, TEXT("UCleverTapInstance::ApplyProfileToObject: Invalid Target UObject instance!"));
		return;
	}

	ApplyProfileToStruct(Target->GetClass(), Target);
}

void UCleverTapInstance::ApplyProfileToStruct(const UStruct* StructDef, void* TargetStructInstance)
{
	check(StructDef);
	check(TargetStructInstance);
	for (TFieldIterator<FProperty> It(StructDef); It; ++It)
	{
		FProperty* Property = *It;
		if (FCleverTapProperties::ShouldSkipProperty(Property))
		{
			// this property has been excluded from load/apply
			continue;
		}

		auto MaybeValue = GetProperty(Property->GetName());
		if (MaybeValue.IsSet() == false)
		{
			// the user profile doesn't have this property
			continue;
		}

		ApplyCleverTapPropertyValueToStruct(MaybeValue.GetValue(), StructDef, Property, TargetStructInstance);
	}
}

// App Inbox: the platforms return the native message JSON; parsing happens here once for both.

TArray<FCleverTapInboxMessage> UCleverTapInstance::GetAllInboxMessages()
{
	return CleverTapSDK::Inbox::ParseMessages(GetAllInboxMessagesJson());
}

TArray<FCleverTapInboxMessage> UCleverTapInstance::GetUnreadInboxMessages()
{
	return CleverTapSDK::Inbox::ParseMessages(GetUnreadInboxMessagesJson());
}

FCleverTapInboxMessage UCleverTapInstance::GetInboxMessageForId(const FString& MessageId, bool& bFound)
{
	FCleverTapInboxMessage Message;
	bFound = !MessageId.IsEmpty() && CleverTapSDK::Inbox::ParseMessage(GetInboxMessageJsonForId(MessageId), Message)
		&& Message.IsValid();
	if (!bFound)
	{
		Message = FCleverTapInboxMessage{};
	}
	return Message;
}

void UCleverTapInstance::BroadcastInboxItemClicked(const FString& MessageJson, int32 ContentPageIndex, int32 ButtonIndex)
{
	FCleverTapInboxMessage Message;
	if (!CleverTapSDK::Inbox::ParseMessage(MessageJson, Message))
	{
		UE_LOG(LogCleverTap, Warning, TEXT("App Inbox: couldn't parse the clicked message"));
	}
	OnInboxItemClicked.Broadcast(Message, ContentPageIndex, ButtonIndex);
}

UCleverTapTemplateContext* UCleverTapInstance::GetActiveTemplateContext(const FString& TemplateName) const
{
	return ActiveTemplateContexts.FindRef(TemplateName);
}

void UCleverTapInstance::EnableCustomTemplateEvents()
{
	if (!IsInGameThread())
	{
		AsyncTask(ENamedThreads::GameThread, [WeakThis = TWeakObjectPtr<UCleverTapInstance>(this)]() {
			if (UCleverTapInstance* Self = WeakThis.Get())
			{
				Self->EnableCustomTemplateEvents();
			}
		});
		return;
	}

	bCustomTemplateEventsEnabled = true;
	const TArray<TPair<FString, ECleverTapCustomTemplateEvent>> Pending = MoveTemp(PendingCustomTemplateEvents);
	PendingCustomTemplateEvents.Reset();
	for (const TPair<FString, ECleverTapCustomTemplateEvent>& Event : Pending)
	{
		BroadcastCustomTemplateEvent(Event.Key, Event.Value);
	}
}

void UCleverTapInstance::BroadcastCustomTemplateEvent(const FString& TemplateName, ECleverTapCustomTemplateEvent Event)
{
	check(IsInGameThread());
	if (!bCustomTemplateEventsEnabled)
	{
		// At startup the native SDK can present a template before the game has bound its delegates
		PendingCustomTemplateEvents.Emplace(TemplateName, Event);
		return;
	}

	UCleverTapTemplateContext* Context = ActiveTemplateContexts.FindRef(TemplateName);
	if (Event == ECleverTapCustomTemplateEvent::TemplateClose)
	{
		if (Context == nullptr)
		{
			return; // the game dismissed the template while this event was on its way
		}
	}
	else
	{
		// A new presentation always gets a new context; the SDK shows one in-app at a time, so an old context with
		// the same name is no longer valid.
		Context = NewObject<UCleverTapTemplateContext>(this);
		Context->TemplateName = TemplateName;
		Context->bIsFunction = Event == ECleverTapCustomTemplateEvent::FunctionPresent;
		Context->Instance = this;
		ActiveTemplateContexts.Add(TemplateName, Context);
	}

	UE_LOG(LogCleverTap, Log, TEXT("Custom template event %d for '%s'"), static_cast<int32>(Event), *TemplateName);
	switch (Event)
	{
	case ECleverTapCustomTemplateEvent::TemplatePresent:
		OnCustomTemplatePresent.Broadcast(Context);
		break;
	case ECleverTapCustomTemplateEvent::TemplateClose:
		OnCustomTemplateClose.Broadcast(Context);
		break;
	case ECleverTapCustomTemplateEvent::FunctionPresent:
		OnCustomFunctionPresent.Broadcast(Context);
		break;
	}
}
