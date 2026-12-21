// Copyright CleverTap All Rights Reserved.
#include "InGameInboxWidget.h"

#include "Blueprint/AsyncTaskDownloadImage.h"
#include "Blueprint/WidgetTree.h"
#include "CleverTapInstance.h"
#include "CleverTapSample.h"
#include "CleverTapSubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Engine.h"
#include "Engine/Texture2DDynamic.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformApplicationMisc.h"

// Behaviour follows Unity's CTExample App Inbox (Inbox.cs, MessageItem.cs, InboxLink.cs, MessageView.cs):
// - "Read":    opens the message detail, records Notification Clicked, then Notification Viewed + mark read.
// - Open URL:  (Unity's call-to-action) records Notification Viewed + mark read, then opens the URL.
// - Links:     url opens the link, copy copies the text, kv shows the key/value pairs. No events (same as Unity).
// - "Messages" / "Unread" filters, counts header, "No Messages" status, refresh on OnInboxMessagesUpdated.
// Deliberate differences: carousel paging works for every multi-page message (Unity only pages type "carousel", so
// "carousel-image" messages are stuck on page 1 there), and only http(s)/app deep links are opened.

namespace
{
const FLinearColor PanelColor(0.06f, 0.07f, 0.09f, 0.97f);
const FLinearColor DimColor(0.f, 0.f, 0.f, 0.6f);
const FLinearColor CardColor(1.f, 1.f, 1.f, 1.f);
const FLinearColor HeaderTextColor(1.f, 1.f, 1.f, 1.f);
const FLinearColor DarkTextColor(0.08f, 0.08f, 0.08f, 1.f);
const FLinearColor MutedTextColor(0.45f, 0.45f, 0.48f, 1.f);
const FLinearColor UnreadDotColor(0.86f, 0.15f, 0.15f, 1.f);
const FLinearColor ButtonColor(0.20f, 0.42f, 0.85f, 1.f);

TWeakObjectPtr<UInGameInboxWidget> OpenInbox;

UCleverTapInstance* GetCleverTap()
{
	UCleverTapSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UCleverTapSubsystem>() : nullptr;
	return Subsystem && Subsystem->IsSharedInstanceInitialized() ? &Subsystem->SharedInstance() : nullptr;
}

// Dashboard colors are "#RRGGBB" (sometimes "#AARRGGBB"); fall back when empty or invalid.
FLinearColor ColorFromHex(const FString& Hex, const FLinearColor& Fallback)
{
	FString Digits = Hex.TrimStartAndEnd();
	Digits.RemoveFromStart(TEXT("#"));
	if (Digits.Len() == 8)
	{
		Digits = Digits.Mid(2) + Digits.Left(2); // AARRGGBB -> RRGGBBAA, the order FColor::FromHex reads
	}
	if (Digits.Len() != 6 && Digits.Len() != 8)
	{
		return Fallback;
	}
	for (TCHAR Char : Digits)
	{
		if (!FChar::IsHexDigit(Char))
		{
			return Fallback;
		}
	}
	return FLinearColor(FColor::FromHex(Digits));
}

// Same wording as Unity's MessageItem.GetTimeAgo
FString TimeAgo(int64 UnixSeconds)
{
	if (UnixSeconds <= 0)
	{
		return TEXT("Unknown time");
	}
	const FDateTime Delivered = FDateTime::FromUnixTimestamp(UnixSeconds);
	const FTimespan Age = FDateTime::UtcNow() - Delivered;
	if (Age.GetTotalSeconds() < 60.0)
	{
		return TEXT("Just now");
	}
	if (Age.GetTotalMinutes() < 60.0)
	{
		return FString::Printf(TEXT("%d mins ago"), FMath::FloorToInt(Age.GetTotalMinutes()));
	}
	if (Age.GetTotalHours() < 24.0)
	{
		return FString::Printf(TEXT("%d hours ago"), FMath::FloorToInt(Age.GetTotalHours()));
	}
	if (Age.GetTotalDays() < 7.0)
	{
		return FString::Printf(TEXT("%d days ago"), FMath::FloorToInt(Age.GetTotalDays()));
	}
	return Delivered.ToFormattedString(TEXT("%b %d, %Y")); // e.g. Apr 18, 2025
}

void ShowToast(const FString& Message)
{
	UE_LOG(LogCleverTapSample, Display, TEXT("[InGameInbox] %s"), *Message);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, Message);
	}
}

// Message URLs come from the CleverTap dashboard. Open web links and app deep links only, never local files or
// script/data URLs.
void OpenMessageUrl(const FString& Url)
{
	const FString Trimmed = Url.TrimStartAndEnd();
	FString Scheme;
	FString Rest;
	if (Trimmed.IsEmpty() || !Trimmed.Split(TEXT(":"), &Scheme, &Rest) || Scheme.IsEmpty())
	{
		ShowToast(FString::Printf(TEXT("Not a valid URL: %s"), *Trimmed));
		return;
	}
	Scheme.ToLowerInline();
	static const TCHAR* BlockedSchemes[] = { TEXT("file"), TEXT("javascript"), TEXT("data"), TEXT("content"), TEXT("intent") };
	for (const TCHAR* Blocked : BlockedSchemes)
	{
		if (Scheme == Blocked)
		{
			ShowToast(FString::Printf(TEXT("Blocked URL scheme \"%s\""), *Scheme));
			return;
		}
	}
	FPlatformProcess::LaunchURL(*Trimmed, nullptr, nullptr);
}

template <typename SlotType>
void PadSlot(SlotType* Slot, float Left, float Top, float Right, float Bottom)
{
	if (Slot)
	{
		Slot->SetPadding(FMargin(Left, Top, Right, Bottom));
	}
}
} // namespace

//
// Click / image targets
//

void UInGameInboxButtonTarget::HandleClicked()
{
	if (UInGameInboxWidget* Widget = Owner.Get())
	{
		Widget->HandleAction(Action, MessageId, LinkIndex);
	}
}

void UInGameInboxImageTarget::HandleDownloaded(UTexture2DDynamic* Texture)
{
	if (UInGameInboxWidget* Widget = Owner.Get())
	{
		Widget->CacheImage(Url, Texture);
	}
	if (UImage* Img = Image.Get())
	{
		Img->SetBrushFromTextureDynamic(Texture);
		Img->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UInGameInboxImageTarget::HandleFailed(UTexture2DDynamic* Texture)
{
	// Hide the space reserved for the image (Unity hides the image object).
	if (USizeBox* SizeBox = Box.Get())
	{
		SizeBox->SetVisibility(ESlateVisibility::Collapsed);
	}
}

//
// Widget
//

UInGameInboxWidget* UInGameInboxWidget::Show(UWorld* World)
{
	if (UInGameInboxWidget* Existing = OpenInbox.Get())
	{
		if (Existing->IsInViewport())
		{
			return Existing; // already open
		}
	}
	APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[InGameInbox] No player controller; can't show the inbox"));
		return nullptr;
	}
	UInGameInboxWidget* Widget = CreateWidget<UInGameInboxWidget>(PlayerController, UInGameInboxWidget::StaticClass());
	if (Widget)
	{
		Widget->AddToViewport(100); // above the sample menu
		OpenInbox = Widget;
	}
	return Widget;
}

TSharedRef<SWidget> UInGameInboxWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("InboxRoot"));
		WidgetTree->RootWidget = Root;

		Style = SampleInboxStyle();

		// Main panel
		Panel = WidgetTree->ConstructWidget<UBorder>();
		Panel->SetBrushColor(PanelColor);
		Panel->SetPadding(FMargin(24.f, 48.f, 24.f, 24.f));
		UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
		PanelSlot->SetHorizontalAlignment(HAlign_Fill);
		PanelSlot->SetVerticalAlignment(VAlign_Fill);

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Panel->SetContent(Column);

		// Header (Unity: "Total Messages" / "Unread Messages"), plus Close
		UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
		Column->AddChildToVerticalBox(Header);
		UVerticalBox* Counts = WidgetTree->ConstructWidget<UVerticalBox>();
		Header->AddChildToHorizontalBox(Counts)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TotalText = MakeText(FString{}, 22, HeaderTextColor);
		UnreadText = MakeText(FString{}, 18, MutedTextColor);
		Counts->AddChildToVerticalBox(TotalText);
		Counts->AddChildToVerticalBox(UnreadText);
		Header->AddChildToHorizontalBox(MakeButton(TEXT("Close"), EInGameInboxAction::Close))
			->SetVerticalAlignment(VAlign_Center);

		// Status (Unity: "No Messages") and the message list
		StatusText = MakeText(FString{}, 18, MutedTextColor);
		PadSlot(Column->AddChildToVerticalBox(StatusText), 0.f, 12.f, 0.f, 0.f);
		ListBackground = WidgetTree->ConstructWidget<UBorder>();
		ListBackground->SetBrushColor(FLinearColor::Transparent);
		ListBackground->SetPadding(FMargin(8.f));
		UVerticalBoxSlot* ListSlot = Column->AddChildToVerticalBox(ListBackground);
		ListSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		PadSlot(ListSlot, 0.f, 12.f, 0.f, 12.f);
		MessageList = WidgetTree->ConstructWidget<UScrollBox>();
		ListBackground->SetContent(MessageList);

		// Footer (Unity: "Messages" / "Unread"), styled as the tab bar
		Footer = WidgetTree->ConstructWidget<UBorder>();
		Footer->SetBrushColor(FLinearColor::Transparent);
		Footer->SetPadding(FMargin(4.f));
		Column->AddChildToVerticalBox(Footer);
		UHorizontalBox* FooterRow = WidgetTree->ConstructWidget<UHorizontalBox>();
		Footer->SetContent(FooterRow);
		AllButton = MakeButton(TEXT("Messages"), EInGameInboxAction::ShowAll);
		UHorizontalBoxSlot* AllSlot = FooterRow->AddChildToHorizontalBox(AllButton);
		AllSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		PadSlot(AllSlot, 0, 0, 8, 0);
		UnreadButton = MakeButton(TEXT("Unread"), EInGameInboxAction::ShowUnread);
		FooterRow->AddChildToHorizontalBox(UnreadButton)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

		// Detail popup (Unity's MessageView), hidden until "Read"
		DetailPanel = WidgetTree->ConstructWidget<UBorder>();
		DetailPanel->SetBrushColor(DimColor);
		DetailPanel->SetPadding(FMargin(32.f));
		DetailPanel->SetHorizontalAlignment(HAlign_Fill);
		DetailPanel->SetVerticalAlignment(VAlign_Center);
		DetailPanel->SetVisibility(ESlateVisibility::Collapsed);
		UOverlaySlot* DetailSlot = Root->AddChildToOverlay(DetailPanel);
		DetailSlot->SetHorizontalAlignment(HAlign_Fill);
		DetailSlot->SetVerticalAlignment(VAlign_Fill);

		UBorder* DetailCard = WidgetTree->ConstructWidget<UBorder>();
		DetailCard->SetBrushColor(CardColor);
		DetailCard->SetPadding(FMargin(20.f));
		DetailPanel->SetContent(DetailCard);
		UVerticalBox* DetailColumn = WidgetTree->ConstructWidget<UVerticalBox>();
		DetailCard->SetContent(DetailColumn);
		DetailTitle = MakeText(FString{}, 24, DarkTextColor, true);
		DetailMessage = MakeText(FString{}, 18, DarkTextColor, true);
		DetailTags = MakeText(FString{}, 16, MutedTextColor, true);
		DetailColumn->AddChildToVerticalBox(DetailTitle);
		PadSlot(DetailColumn->AddChildToVerticalBox(DetailMessage), 0.f, 8.f, 0.f, 8.f);
		DetailColumn->AddChildToVerticalBox(DetailTags);
		UVerticalBoxSlot* CloseSlot =
			DetailColumn->AddChildToVerticalBox(MakeButton(TEXT("Close"), EInGameInboxAction::CloseDetail));
		CloseSlot->SetHorizontalAlignment(HAlign_Right);
		PadSlot(CloseSlot, 0.f, 12.f, 0.f, 0.f);

		ApplyStyle();

		// The buttons built above live as long as the widget; Refresh() only clears the card targets.
		PermanentTargets = MoveTemp(Targets);
		Targets.Reset();
	}
	return Super::RebuildWidget();
}

void UInGameInboxWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UCleverTapInstance* CleverTap = GetCleverTap())
	{
		CleverTap->OnInboxMessagesUpdated.AddUniqueDynamic(this, &UInGameInboxWidget::HandleMessagesUpdated);
	}
	Refresh();
}

void UInGameInboxWidget::NativeDestruct()
{
	if (UCleverTapInstance* CleverTap = GetCleverTap())
	{
		CleverTap->OnInboxMessagesUpdated.RemoveDynamic(this, &UInGameInboxWidget::HandleMessagesUpdated);
	}
	Super::NativeDestruct();
}

void UInGameInboxWidget::HandleMessagesUpdated()
{
	Refresh();
}

void UInGameInboxWidget::Refresh()
{
	UCleverTapInstance* CleverTap = GetCleverTap();
	// Always read the full list so local deletes/reads can be reconciled with what the SDK reports.
	TArray<FCleverTapInboxMessage> All = CleverTap ? CleverTap->GetAllInboxMessages() : TArray<FCleverTapInboxMessage>{};

	// Forget pending deletes the SDK has finished, and pending reads the SDK now reports as read.
	TSet<FString> StillPresent;
	for (const FCleverTapInboxMessage& M : All)
	{
		StillPresent.Add(M.MessageId);
		if (M.bIsRead)
		{
			PendingReads.Remove(M.MessageId);
		}
	}
	for (auto It = PendingDeletes.CreateIterator(); It; ++It)
	{
		if (!StillPresent.Contains(*It))
		{
			It.RemoveCurrent();
		}
	}

	int32 Total = 0;
	int32 Unread = 0;
	Messages.Reset();
	for (FCleverTapInboxMessage& M : All)
	{
		if (PendingDeletes.Contains(M.MessageId))
		{
			continue;
		}
		M.bIsRead = M.bIsRead || PendingReads.Contains(M.MessageId);
		++Total;
		Unread += M.bIsRead ? 0 : 1;
		if (!bShowUnreadOnly || !M.bIsRead)
		{
			Messages.Add(M);
		}
	}
	if (TotalText)
	{
		TotalText->SetText(FText::FromString(FString::Printf(TEXT("Total Messages: %d"), Total)));
	}
	if (UnreadText)
	{
		UnreadText->SetText(FText::FromString(FString::Printf(TEXT("Unread Messages: %d"), Unread)));
	}
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(Style.NoMessageText.IsEmpty() ? TEXT("No Messages") : Style.NoMessageText));
		StatusText->SetVisibility(Messages.Num() == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (MessageList)
	{
		MessageList->ClearChildren();
		Targets.Reset();
		for (const FCleverTapInboxMessage& Message : Messages)
		{
			AddMessageCard(Message);
		}
	}
}

int32 UInGameInboxWidget::CurrentPage(const FCleverTapInboxMessage& Message) const
{
	return FMath::Clamp(CarouselPages.FindRef(Message.MessageId), 0, FMath::Max(Message.Contents.Num() - 1, 0));
}

void UInGameInboxWidget::AddMessageCard(const FCleverTapInboxMessage& Message)
{
	if (Message.Contents.Num() == 0)
	{
		UE_LOG(LogCleverTapSample, Warning, TEXT("[InGameInbox] Message %s has no content"), *Message.MessageId);
		return;
	}

	const FCleverTapInboxContent& Content = Message.Contents[CurrentPage(Message)];
	const bool bIsMessageIcon = Message.Type == TEXT("message-icon");
	const bool bHasPages = Message.Contents.Num() > 1;

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
	Card->SetBrushColor(ColorFromHex(Message.BackgroundColor, CardColor));
	Card->SetPadding(FMargin(16.f));
	PadSlot(Cast<UScrollBoxSlot>(MessageList->AddChild(Card)), 0.f, 0.f, 0.f, 12.f);

	UVerticalBox* Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Card->SetContent(Body);

	// Top row: unread indicator, icon (message-icon messages), title, delivery time
	UHorizontalBox* TopRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Body->AddChildToVerticalBox(TopRow);
	if (!Message.bIsRead)
	{
		PadSlot(TopRow->AddChildToHorizontalBox(MakeText(TEXT("●"), 18, UnreadDotColor)), 0, 0, 8, 0);
	}
	if (bIsMessageIcon && !Content.Icon.Url.IsEmpty())
	{
		UVerticalBox* IconHolder = WidgetTree->ConstructWidget<UVerticalBox>();
		PadSlot(TopRow->AddChildToHorizontalBox(IconHolder), 0, 0, 10, 0);
		AddImage(IconHolder, Content.Icon.Url, 48.f);
	}
	TopRow->AddChildToHorizontalBox(MakeText(Content.Title.Text, 22, ColorFromHex(Content.Title.Color, DarkTextColor), true))
		->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TopRow->AddChildToHorizontalBox(MakeText(TimeAgo(Message.Date), 14, MutedTextColor));

	PadSlot(Body->AddChildToVerticalBox(
				MakeText(Content.Message.Text, 18, ColorFromHex(Content.Message.Color, DarkTextColor), true)),
		0.f, 6.f, 0.f, 6.f);

	// Main image (GIFs show their first frame; video/audio aren't played, same as Unity's sample)
	if (!Content.Media.Url.IsEmpty() && Content.Media.ContentType.StartsWith(TEXT("image")))
	{
		AddImage(Body, Content.Media.Url, 180.f);
	}

	// Links (buttons set in the dashboard)
	if (Content.bHasLinks && Content.Links.Num() > 0)
	{
		UHorizontalBox* Links = WidgetTree->ConstructWidget<UHorizontalBox>();
		PadSlot(Body->AddChildToVerticalBox(Links), 0.f, 8.f, 0.f, 0.f);
		for (int32 LinkIndex = 0; LinkIndex < Content.Links.Num(); ++LinkIndex)
		{
			const FCleverTapInboxLink& Link = Content.Links[LinkIndex];
			PadSlot(Links->AddChildToHorizontalBox(MakeButton(Link.Text, EInGameInboxAction::Link, Message.MessageId,
						LinkIndex, Link.BackgroundColor, Link.Color)),
				0, 0, 8, 0);
		}
	}

	// Actions: carousel paging, call to action (open URL), Read, Delete
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>();
	PadSlot(Body->AddChildToVerticalBox(Actions), 0.f, 10.f, 0.f, 0.f);
	if (bHasPages)
	{
		PadSlot(Actions->AddChildToHorizontalBox(MakeButton(TEXT("<"), EInGameInboxAction::PrevPage, Message.MessageId)),
			0, 0, 6, 0);
		UHorizontalBoxSlot* PageSlot = Actions->AddChildToHorizontalBox(MakeText(
			FString::Printf(TEXT("%d / %d"), CurrentPage(Message) + 1, Message.Contents.Num()), 16, MutedTextColor));
		PageSlot->SetVerticalAlignment(VAlign_Center);
		PadSlot(PageSlot, 0, 0, 6, 0);
		PadSlot(Actions->AddChildToHorizontalBox(MakeButton(TEXT(">"), EInGameInboxAction::NextPage, Message.MessageId)),
			0, 0, 16, 0);
	}
	if (Content.bHasUrl && !Content.ActionUrl.IsEmpty())
	{
		PadSlot(Actions->AddChildToHorizontalBox(
					MakeButton(TEXT("Open"), EInGameInboxAction::CallToAction, Message.MessageId)),
			0, 0, 8, 0);
	}
	PadSlot(Actions->AddChildToHorizontalBox(MakeButton(TEXT("Read"), EInGameInboxAction::Read, Message.MessageId)), 0,
		0, 8, 0);
	Actions->AddChildToHorizontalBox(MakeButton(TEXT("Delete"), EInGameInboxAction::Delete, Message.MessageId));
}

// Unity: Inbox.OnMessageRead -> RecordInboxNotificationViewedEventForID + MarkReadInboxMessageForID
void UInGameInboxWidget::ReadMessage(const FString& MessageId)
{
	PendingReads.Add(MessageId); // Unity hides the unread indicator at once
	if (UCleverTapInstance* CleverTap = GetCleverTap())
	{
		CleverTap->RecordInboxNotificationViewedEventForID(MessageId);
		CleverTap->MarkReadInboxMessageForID(MessageId); // OnInboxMessagesUpdated -> Refresh()
	}
}

// Unity: MessageView.Initialize (title, message, "Message Tag(s) : ...")
void UInGameInboxWidget::ShowDetail(const FCleverTapInboxMessage& Message, const FCleverTapInboxContent& Content)
{
	DetailTitle->SetText(FText::FromString(Content.Title.Text));
	DetailMessage->SetText(FText::FromString(Content.Message.Text));
	if (Message.Tags.Num() > 0)
	{
		DetailTags->SetText(FText::FromString(FString::Printf(TEXT("%s : %s"),
			Message.Tags.Num() == 1 ? TEXT("Message Tag") : TEXT("Message Tags"), *FString::Join(Message.Tags, TEXT(",")))));
		DetailTags->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		DetailTags->SetVisibility(ESlateVisibility::Collapsed);
	}
	DetailPanel->SetVisibility(ESlateVisibility::Visible);
}

void UInGameInboxWidget::HandleAction(EInGameInboxAction Action, const FString& MessageId, int32 LinkIndex)
{
	UCleverTapInstance* CleverTap = GetCleverTap();
	// Copy: a refresh during this handler replaces the Messages array.
	const FCleverTapInboxMessage* Found = FindMessage(MessageId);
	const FCleverTapInboxMessage Message = Found ? *Found : FCleverTapInboxMessage{};
	const bool bHasMessage = Found != nullptr && Message.Contents.Num() > 0;
	const int32 Page = bHasMessage ? CurrentPage(Message) : 0;

	switch (Action)
	{
		case EInGameInboxAction::Close:
			RemoveFromParent();
			return;

		case EInGameInboxAction::CloseDetail:
			DetailPanel->SetVisibility(ESlateVisibility::Collapsed);
			return;

		case EInGameInboxAction::ShowAll:
		case EInGameInboxAction::ShowUnread:
			bShowUnreadOnly = Action == EInGameInboxAction::ShowUnread;
			ApplyStyle(); // re-highlight the footer "tab"
			Refresh();
			return;

		case EInGameInboxAction::Read:
			// Unity MessageItem.OnReadButtonClick: show detail, record Clicked, then Viewed + mark read
			if (bHasMessage && CleverTap)
			{
				ShowDetail(Message, Message.Contents[Page]);
				CleverTap->RecordInboxNotificationClickedEventForID(MessageId);
				ReadMessage(MessageId);
				Refresh();
			}
			return;

		case EInGameInboxAction::Delete:
			if (CleverTap)
			{
				CleverTap->DeleteInboxMessageForID(MessageId);
			}
			CarouselPages.Remove(MessageId);
			PendingDeletes.Add(MessageId); // Unity removes the item at once; the SDK deletes asynchronously
			Refresh();
			return;

		case EInGameInboxAction::PrevPage:
		case EInGameInboxAction::NextPage:
			if (bHasMessage && Message.Contents.Num() > 1)
			{
				const int32 Count = Message.Contents.Num();
				const int32 Step = Action == EInGameInboxAction::NextPage ? 1 : -1;
				CarouselPages.Add(MessageId, (Page + Step + Count) % Count);
				Refresh();
			}
			return;

		case EInGameInboxAction::CallToAction:
			// Unity MessageItem.OnCallToAction: Viewed + mark read, then open the URL for this platform
			if (bHasMessage && !Message.Contents[Page].ActionUrl.IsEmpty())
			{
				ReadMessage(MessageId);
				Refresh();
				OpenMessageUrl(Message.Contents[Page].ActionUrl);
			}
			return;

		case EInGameInboxAction::Link:
		{
			if (!bHasMessage || !Message.Contents[Page].Links.IsValidIndex(LinkIndex))
			{
				return;
			}
			// Unity InboxLink.OnLinkClick
			const FCleverTapInboxLink& Link = Message.Contents[Page].Links[LinkIndex];
			if (Link.Type == TEXT("url"))
			{
				if (!Link.Url.IsEmpty())
				{
					OpenMessageUrl(Link.Url);
				}
			}
			else if (Link.Type == TEXT("copy"))
			{
				FPlatformApplicationMisc::ClipboardCopy(*Link.CopyText);
				ShowToast(FString::Printf(TEXT("Copied: %s"), *Link.CopyText));
			}
			else if (Link.Type == TEXT("kv"))
			{
				TArray<FString> Pairs;
				for (const auto& Pair : Link.KeyValues)
				{
					Pairs.Add(FString::Printf(TEXT("Key: %s, Value: %s"), *Pair.Key, *Pair.Value));
				}
				ShowToast(FString::Join(Pairs, TEXT("\n")));
			}
			else
			{
				ShowToast(TEXT("Unknown link type"));
			}
			return;
		}
	}
}

const FCleverTapInboxMessage* UInGameInboxWidget::FindMessage(const FString& MessageId) const
{
	return Messages.FindByPredicate([&MessageId](const FCleverTapInboxMessage& M) { return M.MessageId == MessageId; });
}

UTextBlock* UInGameInboxWidget::MakeText(const FString& Text, int32 Size, const FLinearColor& Color, bool bWrap)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	Block->SetText(FText::FromString(Text));
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = Size;
	Block->SetFont(Font);
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetAutoWrapText(bWrap);
	return Block;
}

UButton* UInGameInboxWidget::MakeButton(const FString& Label, EInGameInboxAction Action, const FString& MessageId,
	int32 LinkIndex, const FString& BackgroundHex, const FString& TextHex)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	Button->SetBackgroundColor(ColorFromHex(BackgroundHex, ButtonColor));
	UTextBlock* Text = MakeText(Label, 18, ColorFromHex(TextHex, HeaderTextColor));
	Text->SetJustification(ETextJustify::Center);
	Button->AddChild(Text);

	UInGameInboxButtonTarget* Target = NewObject<UInGameInboxButtonTarget>(this);
	Target->Owner = this;
	Target->Action = Action;
	Target->MessageId = MessageId;
	Target->LinkIndex = LinkIndex;
	Button->OnClicked.AddDynamic(Target, &UInGameInboxButtonTarget::HandleClicked);
	Targets.Add(Target);
	return Button;
}

void UInGameInboxWidget::AddImage(UVerticalBox* Parent, const FString& Url, float Height)
{
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetHeightOverride(Height);
	if (Height < 100.f)
	{
		Box->SetWidthOverride(Height); // icons are square
	}
	UImage* Image = WidgetTree->ConstructWidget<UImage>();
	Box->AddChild(Image);
	PadSlot(Parent->AddChildToVerticalBox(Box), 0.f, 4.f, 0.f, 4.f);

	// Already downloaded while this inbox is open (Unity caches images on disk; this sample keeps them in memory)
	if (const TObjectPtr<UTexture2DDynamic>* Cached = ImageCache.Find(Url))
	{
		Image->SetBrushFromTextureDynamic(*Cached);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		return;
	}
	Image->SetVisibility(ESlateVisibility::Hidden); // until the download finishes

	UInGameInboxImageTarget* Target = NewObject<UInGameInboxImageTarget>(this);
	Target->Owner = this;
	Target->Url = Url;
	Target->Image = Image;
	Target->Box = Box;
	ImageTargets.Add(Target);

	UAsyncTaskDownloadImage* Task = UAsyncTaskDownloadImage::DownloadImage(Url);
	Task->OnSuccess.AddDynamic(Target, &UInGameInboxImageTarget::HandleDownloaded);
	Task->OnFail.AddDynamic(Target, &UInGameInboxImageTarget::HandleFailed);
}

void UInGameInboxWidget::CacheImage(const FString& Url, UTexture2DDynamic* Texture)
{
	if (Texture)
	{
		ImageCache.Add(Url, Texture);
	}
}

FCleverTapInboxStyleConfig UInGameInboxWidget::SampleInboxStyle()
{
	// Same values as Unity's CTExample AppInbox.InboxStyle
	FCleverTapInboxStyleConfig Result;
	Result.NavBarTitle = TEXT("My App Inbox");
	Result.SetNavBarTitleColor(FColor(0xE5, 0x39, 0x35)); // red
	Result.SetNavBarColor(FColor(0x12, 0x12, 0x12)); // black
	Result.SetBackgroundColor(FColor(0x3A, 0x3A, 0x3A)); // dark grey
	Result.SetBackButtonColor(FColor(0xE5, 0x39, 0x35)); // red
	Result.Tabs = { TEXT("Offers"), TEXT("Promotions") };
	Result.FirstTabTitle = TEXT("All");
	Result.SetTabBackgroundColor(FColor(0x12, 0x12, 0x12)); // black
	Result.SetSelectedTabTextColor(FColor::White);
	Result.SetUnselectedTabTextColor(FColor(0x9E, 0x9E, 0x9E)); // grey
	Result.SetSelectedTabIndicatorColor(FColor(0x1E, 0x88, 0xE5)); // blue
	Result.NoMessageText = TEXT("No messages yet");
	Result.SetNoMessageTextColor(FColor(0xBD, 0xBD, 0xBD)); // light grey
	return Result;
}

// Unity Inbox.ApplyStyle: colour this UMG inbox from the same style the native inbox gets. The footer buttons act as
// the tabs. Unset colours keep the widget's own defaults.
void UInGameInboxWidget::ApplyStyle()
{
	if (Panel && Style.bOverrideNavBarColor)
	{
		Panel->SetBrushColor(Style.NavBarColor);
	}
	if (ListBackground && Style.bOverrideBackgroundColor)
	{
		ListBackground->SetBrushColor(Style.BackgroundColor);
	}
	if (Footer && Style.bOverrideTabBackgroundColor)
	{
		Footer->SetBrushColor(Style.TabBackgroundColor);
	}
	if (Style.bOverrideNavBarTitleColor)
	{
		if (TotalText)
		{
			TotalText->SetColorAndOpacity(FSlateColor(Style.NavBarTitleColor));
		}
		if (UnreadText)
		{
			UnreadText->SetColorAndOpacity(FSlateColor(Style.NavBarTitleColor));
		}
	}
	if (StatusText && Style.bOverrideNoMessageTextColor)
	{
		StatusText->SetColorAndOpacity(FSlateColor(Style.NoMessageTextColor));
	}
	UTextBlock* AllText = AllButton ? Cast<UTextBlock>(AllButton->GetChildAt(0)) : nullptr;
	UTextBlock* UnreadLabel = UnreadButton ? Cast<UTextBlock>(UnreadButton->GetChildAt(0)) : nullptr;
	if (bShowUnreadOnly)
	{
		HighlightTab(UnreadButton, UnreadLabel, AllButton, AllText);
	}
	else
	{
		HighlightTab(AllButton, AllText, UnreadButton, UnreadLabel);
	}
}

void UInGameInboxWidget::HighlightTab(UButton* Selected, UTextBlock* SelectedText, UButton* Other, UTextBlock* OtherText)
{
	if (Selected && Style.bOverrideSelectedTabIndicatorColor)
	{
		Selected->SetBackgroundColor(Style.SelectedTabIndicatorColor);
	}
	if (SelectedText && Style.bOverrideSelectedTabTextColor)
	{
		SelectedText->SetColorAndOpacity(FSlateColor(Style.SelectedTabTextColor));
	}
	if (Other && Style.bOverrideTabBackgroundColor)
	{
		Other->SetBackgroundColor(Style.TabBackgroundColor);
	}
	if (OtherText && Style.bOverrideUnselectedTabTextColor)
	{
		OtherText->SetColorAndOpacity(FSlateColor(Style.UnselectedTabTextColor));
	}
}
