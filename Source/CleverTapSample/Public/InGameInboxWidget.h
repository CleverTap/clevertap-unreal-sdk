// Copyright CleverTap All Rights Reserved.
#pragma once

#include "Blueprint/UserWidget.h"
#include "CleverTapInbox.h"
#include "CoreMinimal.h"
#include "InGameInboxWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UScrollBox;
class USizeBox;
class UTextBlock;
class UTexture2DDynamic;
class UVerticalBox;
class UInGameInboxWidget;

/** What a button in the in-game inbox does. */
UENUM()
enum class EInGameInboxAction : uint8
{
	Close,
	ShowAll,
	ShowUnread,
	Read,
	Delete,
	CallToAction,
	PrevPage,
	NextPage,
	Link,
	CloseDetail,
};

/**
 * One button's click target. UButton::OnClicked has no parameters, so each button gets a small object that knows
 * which message (and link) it belongs to.
 */
UCLASS()
class CLEVERTAPSAMPLE_API UInGameInboxButtonTarget : public UObject
{
	GENERATED_BODY()

public:
	TWeakObjectPtr<UInGameInboxWidget> Owner;
	EInGameInboxAction Action = EInGameInboxAction::Close;
	FString MessageId;
	int32 LinkIndex = INDEX_NONE;

	UFUNCTION()
	void HandleClicked();
};

/** Receives a downloaded image and puts it into its UImage. */
UCLASS()
class CLEVERTAPSAMPLE_API UInGameInboxImageTarget : public UObject
{
	GENERATED_BODY()

public:
	TWeakObjectPtr<UInGameInboxWidget> Owner;
	FString Url;
	TWeakObjectPtr<UImage> Image;
	TWeakObjectPtr<USizeBox> Box;

	UFUNCTION()
	void HandleDownloaded(UTexture2DDynamic* Texture);

	UFUNCTION()
	void HandleFailed(UTexture2DDynamic* Texture);
};

/**
 * An App Inbox drawn with Unreal UI (UMG), built from UCleverTapInstance::GetAllInboxMessages().
 * Port of Unity's CTExample "Show Unity App Inbox" (CTExample/Assets/Scripts/AppInbox/): same list, filters, buttons
 * and analytics calls. Android and iOS only (the Editor has no inbox messages).
 *
 * The whole layout is created in C++ (RebuildWidget), so no widget asset is needed. Open it with Show().
 */
UCLASS()
class CLEVERTAPSAMPLE_API UInGameInboxWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Adds the inbox to the viewport above the sample menu (only one at a time). */
	static UInGameInboxWidget* Show(UWorld* World);

	/**
	 * The sample's inbox look (same values as Unity's CTExample AppInbox.InboxStyle). Used by the native inbox
	 * ("Show App Inbox") and by this widget, which colours itself from it so the look can be checked in the Editor.
	 */
	static FCleverTapInboxStyleConfig SampleInboxStyle();

	void HandleAction(EInGameInboxAction Action, const FString& MessageId, int32 LinkIndex);
	void CacheImage(const FString& Url, UTexture2DDynamic* Texture);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandleMessagesUpdated();

	void Refresh();
	void AddMessageCard(const FCleverTapInboxMessage& Message);
	void ShowDetail(const FCleverTapInboxMessage& Message, const FCleverTapInboxContent& Content);
	void ReadMessage(const FString& MessageId);
	UButton* MakeButton(const FString& Label, EInGameInboxAction Action, const FString& MessageId = FString{},
		int32 LinkIndex = INDEX_NONE, const FString& BackgroundHex = FString{}, const FString& TextHex = FString{});
	UTextBlock* MakeText(const FString& Text, int32 Size, const FLinearColor& Color, bool bWrap = false);
	void AddImage(UVerticalBox* Parent, const FString& Url, float Height);
	const FCleverTapInboxMessage* FindMessage(const FString& MessageId) const;
	int32 CurrentPage(const FCleverTapInboxMessage& Message) const;
	void ApplyStyle();
	void HighlightTab(UButton* Selected, UTextBlock* SelectedText, UButton* Other, UTextBlock* OtherText);

	UPROPERTY()
	TObjectPtr<UTextBlock> TotalText;

	UPROPERTY()
	TObjectPtr<UTextBlock> UnreadText;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY()
	TObjectPtr<UScrollBox> MessageList;

	UPROPERTY()
	TObjectPtr<UBorder> Panel;

	UPROPERTY()
	TObjectPtr<UBorder> ListBackground;

	UPROPERTY()
	TObjectPtr<UBorder> Footer;

	UPROPERTY()
	TObjectPtr<UButton> AllButton;

	UPROPERTY()
	TObjectPtr<UButton> UnreadButton;

	FCleverTapInboxStyleConfig Style;

	/** Message detail popup (Unity's MessageView): title, message and tags. */
	UPROPERTY()
	TObjectPtr<UBorder> DetailPanel;

	UPROPERTY()
	TObjectPtr<UTextBlock> DetailTitle;

	UPROPERTY()
	TObjectPtr<UTextBlock> DetailMessage;

	UPROPERTY()
	TObjectPtr<UTextBlock> DetailTags;

	/** Keeps the click targets of the current cards alive (rebuilt on every refresh). */
	UPROPERTY()
	TArray<TObjectPtr<UObject>> Targets;

	/** Keeps the click targets of the fixed buttons (Close, Messages, Unread, detail Close) alive. Refresh never clears it. */
	UPROPERTY()
	TArray<TObjectPtr<UObject>> PermanentTargets;

	/** Keeps image download targets alive until their download ends, even across refreshes. */
	UPROPERTY()
	TArray<TObjectPtr<UObject>> ImageTargets;

	/** Images already downloaded while this inbox is open, by URL. */
	UPROPERTY()
	TMap<FString, TObjectPtr<UTexture2DDynamic>> ImageCache;

	TArray<FCleverTapInboxMessage> Messages;
	TMap<FString, int32> CarouselPages;

	/** Deletes / reads done here that the SDK (which works asynchronously) may not report yet. */
	TSet<FString> PendingDeletes;
	TSet<FString> PendingReads;
	bool bShowUnreadOnly = false;
};
