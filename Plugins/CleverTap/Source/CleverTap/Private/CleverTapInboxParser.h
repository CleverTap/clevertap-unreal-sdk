// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapInbox.h"

namespace CleverTapSDK { namespace Inbox {

/** Parses one message JSON object (as returned by the native SDKs). Returns false if it isn't a JSON object. */
bool ParseMessage(const FString& Json, FCleverTapInboxMessage& OutMessage);

/** Parses a JSON array of message objects. Entries that fail to parse are skipped. */
TArray<FCleverTapInboxMessage> ParseMessages(const FString& JsonArray);

/** Converts a style config to the JSON object the Android bridge reads (only non-empty fields). */
FString StyleConfigToJson(const FCleverTapInboxStyleConfig& Config);

}} // namespace CleverTapSDK::Inbox
