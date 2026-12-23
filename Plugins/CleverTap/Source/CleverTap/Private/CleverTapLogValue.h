// Copyright CleverTap All Rights Reserved.
#pragma once

#include "CleverTapLog.h"
#include "CleverTapProperties.h"

namespace CleverTapSDK {

// Player data for a log line: profiles, events, push payloads, deep links and so on. The device log can end up in bug
// reports and crash reports, so the data is only written when the LogCleverTap category is set to Verbose.

inline FString LogValue(const FString& Value)
{
	return UE_LOG_ACTIVE(LogCleverTap, Verbose) ? Value : FString(TEXT("<hidden>"));
}

template <typename T>
FString LogValue(const T& Value)
{
	return UE_LOG_ACTIVE(LogCleverTap, Verbose) ? ToDebugString(Value) : FString(TEXT("<hidden>"));
}

} // namespace CleverTapSDK
