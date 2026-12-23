// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapProperties.h"

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CleverTapTemplateContext.generated.h"

class UCleverTapInstance;

/**
 * A custom code in-app template or app function that CleverTap has triggered.
 *
 * Received through UCleverTapInstance::OnCustomTemplatePresent, OnCustomFunctionPresent and OnCustomTemplateClose.
 * The template stays active until SetDismissed() is called; while it is active the getters return the values
 * configured in the campaign (or the defaults from the JSON definition). After SetDismissed() they return the
 * default you pass in.
 *
 * Same API as the Unity SDK's CleverTapTemplateContext. Numbers are returned as the type you ask for.
 */
UCLASS(BlueprintType)
class CLEVERTAP_API UCleverTapTemplateContext : public UObject
{
	GENERATED_BODY()

public:
	/** The template or function name, as in the JSON definition. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|CustomTemplates")
	FString TemplateName;

	/** True for an app function ("type": "function"), false for a template. */
	UPROPERTY(BlueprintReadOnly, Category = "CleverTap|CustomTemplates")
	bool bIsFunction = false;

	/**
	 * Call when the template's UI is visible to the player. Records the in-app as viewed.
	 * Not needed for non-visual functions.
	 */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	void SetPresented();

	/**
	 * Call when the template's UI has been closed. Required for every template and visual function: until it is
	 * called, no other in-app message is shown. The context is no longer active afterwards.
	 */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	void SetDismissed();

	/**
	 * Runs the action configured for an "action" argument (open a URL, close, run a function, ...).
	 * Templates only: does nothing for functions.
	 */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	void TriggerAction(const FString& ArgName);

	/** A "string" argument, or DefaultValue if it is not set or the template is not active. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	FString GetString(const FString& ArgName, const FString& DefaultValue);

	/** A "boolean" argument, or DefaultValue. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	bool GetBool(const FString& ArgName, bool DefaultValue);

	/** A "number" argument as an integer (fractions are dropped), or DefaultValue. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	int32 GetInt(const FString& ArgName, int32 DefaultValue);

	/** A "number" argument as a 64-bit integer, or DefaultValue. */
	int64 GetInt64(const FString& ArgName, int64 DefaultValue);

	/** A "number" argument as a float, or DefaultValue. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	float GetFloat(const FString& ArgName, float DefaultValue);

	/** A "number" argument as a double, or DefaultValue. */
	double GetDouble(const FString& ArgName, double DefaultValue);

	/**
	 * An "object" argument (or a group of arguments named "group.key"). Nested objects are returned with
	 * "group.key" keys. Empty if not set.
	 */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	FCleverTapProperties GetDictionary(const FString& ArgName);

	/** The local path of a downloaded "file" argument, or "" if not set. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	FString GetFile(const FString& ArgName);

	/** True until SetDismissed() is called (or the template is replaced by a new one with the same name). */
	UFUNCTION(BlueprintPure, Category = "CleverTap|CustomTemplates")
	bool IsActive() const;

	/** The native SDK's description of the context (name and argument values), for logging. */
	UFUNCTION(BlueprintCallable, Category = "CleverTap|CustomTemplates")
	FString Describe();

private:
	friend class UCleverTapInstance;

	TWeakObjectPtr<UCleverTapInstance> Instance;
};
