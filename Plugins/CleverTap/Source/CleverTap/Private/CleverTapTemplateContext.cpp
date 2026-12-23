// Copyright CleverTap All Rights Reserved.
#include "CleverTapTemplateContext.h"

#include "CleverTapInstance.h"
#include "CleverTapLog.h"

bool UCleverTapTemplateContext::IsActive() const
{
	const UCleverTapInstance* Inst = Instance.Get();
	return Inst && Inst->ActiveTemplateContexts.FindRef(TemplateName) == this;
}

void UCleverTapTemplateContext::SetPresented()
{
	if (!IsActive())
	{
		UE_LOG(LogCleverTap, Warning, TEXT("SetPresented: custom template '%s' is not active"), *TemplateName);
		return;
	}
	Instance->CustomTemplateSetPresented(TemplateName);
}

void UCleverTapTemplateContext::SetDismissed()
{
	if (!IsActive())
	{
		UE_LOG(LogCleverTap, Warning, TEXT("SetDismissed: custom template '%s' is not active"), *TemplateName);
		return;
	}
	UCleverTapInstance* Inst = Instance.Get();
	Inst->ActiveTemplateContexts.Remove(TemplateName);
	Inst->CustomTemplateSetDismissed(TemplateName);
}

void UCleverTapTemplateContext::TriggerAction(const FString& ArgName)
{
	if (IsActive())
	{
		Instance->CustomTemplateTriggerAction(TemplateName, ArgName);
	}
}

FString UCleverTapTemplateContext::GetString(const FString& ArgName, const FString& DefaultValue)
{
	return IsActive() ? Instance->CustomTemplateGetString(TemplateName, ArgName).Get(DefaultValue) : DefaultValue;
}

bool UCleverTapTemplateContext::GetBool(const FString& ArgName, bool DefaultValue)
{
	return IsActive() ? Instance->CustomTemplateGetBool(TemplateName, ArgName).Get(DefaultValue) : DefaultValue;
}

int32 UCleverTapTemplateContext::GetInt(const FString& ArgName, int32 DefaultValue)
{
	return static_cast<int32>(GetInt64(ArgName, DefaultValue));
}

int64 UCleverTapTemplateContext::GetInt64(const FString& ArgName, int64 DefaultValue)
{
	return IsActive() ? Instance->CustomTemplateGetInt64(TemplateName, ArgName).Get(DefaultValue) : DefaultValue;
}

float UCleverTapTemplateContext::GetFloat(const FString& ArgName, float DefaultValue)
{
	return static_cast<float>(GetDouble(ArgName, DefaultValue));
}

double UCleverTapTemplateContext::GetDouble(const FString& ArgName, double DefaultValue)
{
	return IsActive() ? Instance->CustomTemplateGetDouble(TemplateName, ArgName).Get(DefaultValue) : DefaultValue;
}

FCleverTapProperties UCleverTapTemplateContext::GetDictionary(const FString& ArgName)
{
	return IsActive() ? Instance->CustomTemplateGetDictionary(TemplateName, ArgName) : FCleverTapProperties{};
}

FString UCleverTapTemplateContext::GetFile(const FString& ArgName)
{
	return IsActive() ? Instance->CustomTemplateGetFile(TemplateName, ArgName).Get(FString{}) : FString{};
}

FString UCleverTapTemplateContext::Describe()
{
	const FString Native = IsActive() ? Instance->CustomTemplateDescribe(TemplateName) : FString{};
	return Native.IsEmpty() ? FString::Printf(TEXT("%s '%s'"), bIsFunction ? TEXT("Function") : TEXT("Template"),
								  *TemplateName)
							: Native;
}
