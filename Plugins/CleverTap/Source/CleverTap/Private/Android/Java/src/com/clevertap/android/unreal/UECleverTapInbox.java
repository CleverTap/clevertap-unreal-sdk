package com.clevertap.android.unreal;

import android.text.TextUtils;
import android.util.Log;

import com.clevertap.android.sdk.CTInboxListener;
import com.clevertap.android.sdk.CTInboxStyleConfig;
import com.clevertap.android.sdk.CleverTapAPI;
import com.clevertap.android.sdk.FetchInboxCallback;
import com.clevertap.android.sdk.InboxMessageButtonListener;
import com.clevertap.android.sdk.InboxMessageListener;
import com.clevertap.android.sdk.inbox.CTInboxMessage;

import java.util.ArrayList;
import java.util.HashMap;

import org.json.JSONArray;
import org.json.JSONObject;

// App Inbox helpers for the Unreal plugin.
// Messages are handed to C++ as JSON strings; the C++ side parses them into FCleverTapInboxMessage.
public class UECleverTapInbox {
    private static final String LOG_TAG = "CleverTap_UE";

    // Registers the inbox listeners for one native (C++) instance. Called once when the instance is created.
    public static void registerListeners(CleverTapAPI ct, long nativeInstancePtr) {
        InboxListener listener = new InboxListener(nativeInstancePtr);
        ct.setCTNotificationInboxListener(listener);
        ct.setInboxMessageButtonListener(listener);
        ct.setCTInboxMessageListener(listener);
    }

    // Returns false if the fetch could not be started; the caller then reports OnInboxFetched(false) itself.
    public static boolean fetchInbox(CleverTapAPI ct, final long nativeInstancePtr) {
        try {
            ct.fetchInbox(new FetchInboxCallback() {
                @Override
                public void onInboxFetched(boolean success) {
                    nativeOnInboxFetched(nativeInstancePtr, success);
                }
            });
            return true;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "fetchInbox failed", t);
            return false;
        }
    }

    // styleJson: the keys written by CleverTapSDK::Inbox::StyleConfigToJson (same keys as Unity). Empty = defaults.
    public static void showAppInbox(CleverTapAPI ct, String styleJson) {
        try {
            if (TextUtils.isEmpty(styleJson) || "{}".equals(styleJson)) {
                ct.showAppInbox();
                return;
            }
            JSONObject o = new JSONObject(styleJson);
            CTInboxStyleConfig c = new CTInboxStyleConfig();
            if (o.has("navBarTitle")) c.setNavBarTitle(o.getString("navBarTitle"));
            if (o.has("navBarColor")) c.setNavBarColor(o.getString("navBarColor"));
            if (o.has("navBarTitleColor")) c.setNavBarTitleColor(o.getString("navBarTitleColor"));
            if (o.has("inboxBackgroundColor")) c.setInboxBackgroundColor(o.getString("inboxBackgroundColor"));
            if (o.has("backButtonColor")) c.setBackButtonColor(o.getString("backButtonColor"));
            if (o.has("firstTabTitle")) c.setFirstTabTitle(o.getString("firstTabTitle"));
            if (o.has("selectedTabColor")) c.setSelectedTabColor(o.getString("selectedTabColor"));
            if (o.has("unselectedTabColor")) c.setUnselectedTabColor(o.getString("unselectedTabColor"));
            if (o.has("selectedTabIndicatorColor")) c.setSelectedTabIndicatorColor(o.getString("selectedTabIndicatorColor"));
            if (o.has("tabBackgroundColor")) c.setTabBackgroundColor(o.getString("tabBackgroundColor"));
            if (o.has("noMessageText")) c.setNoMessageViewText(o.getString("noMessageText"));
            if (o.has("noMessageTextColor")) c.setNoMessageViewTextColor(o.getString("noMessageTextColor"));
            if (o.has("tabs")) {
                JSONArray tabsJson = o.getJSONArray("tabs");
                ArrayList<String> tabs = new ArrayList<>();
                for (int i = 0; i < tabsJson.length(); i++) {
                    tabs.add(tabsJson.getString(i));
                }
                c.setTabs(tabs);
            }
            ct.showAppInbox(c);
        } catch (Throwable t) {
            Log.e(LOG_TAG, "showAppInbox: invalid style config, showing the default inbox", t);
            ct.showAppInbox();
        }
    }

    // The SDK throws IllegalStateException when no inbox is open; that's not an error for the game.
    public static void dismissAppInbox(CleverTapAPI ct) {
        try {
            ct.dismissAppInbox();
        } catch (Throwable t) {
            Log.d(LOG_TAG, "dismissAppInbox: no App Inbox is open");
        }
    }

    // The SDK's pushInboxNotificationViewed/ClickedEvent dereference the message without a null check, so an unknown
    // or already-deleted ID would throw a NullPointerException. Check first, and never let it reach C++.
    public static void recordInboxNotificationEvent(CleverTapAPI ct, String messageId, boolean clicked) {
        try {
            if (ct.getInboxMessageForId(messageId) == null) {
                Log.w(LOG_TAG, "Inbox message not found, " + (clicked ? "clicked" : "viewed") + " event not recorded: "
                        + messageId);
                return;
            }
            if (clicked) {
                ct.pushInboxNotificationClickedEvent(messageId);
            } else {
                ct.pushInboxNotificationViewedEvent(messageId);
            }
        } catch (Throwable t) {
            Log.e(LOG_TAG, "Recording the inbox " + (clicked ? "clicked" : "viewed") + " event failed", t);
        }
    }

    public static String getAllInboxMessagesJson(CleverTapAPI ct) {
        try {
            return toJsonArray(ct.getAllInboxMessages());
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getAllInboxMessages failed", t);
            return "[]";
        }
    }

    public static String getUnreadInboxMessagesJson(CleverTapAPI ct) {
        try {
            return toJsonArray(ct.getUnreadInboxMessages());
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getUnreadInboxMessages failed", t);
            return "[]";
        }
    }

    // Returns "" for an unknown ID (the SDK returns null; Unity's bridge throws a NullPointerException here).
    public static String getInboxMessageJsonForId(CleverTapAPI ct, String messageId) {
        try {
            JSONObject json = toJson(ct.getInboxMessageForId(messageId));
            return json != null ? json.toString() : "";
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getInboxMessageForId failed", t);
            return "";
        }
    }

    private static String toJsonArray(ArrayList<CTInboxMessage> messages) {
        JSONArray array = new JSONArray();
        if (messages != null) {
            for (CTInboxMessage message : messages) {
                JSONObject json = toJson(message);
                if (json != null) {
                    array.put(json);
                }
            }
        }
        return array.toString();
    }

    // The message data JSON, with "id" and "isRead" taken from the live message so they're always current.
    private static JSONObject toJson(CTInboxMessage message) {
        if (message == null || message.getData() == null) {
            return null;
        }
        try {
            JSONObject json = new JSONObject(message.getData().toString());
            json.put("id", message.getMessageId());
            json.put("isRead", message.isRead());
            return json;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "Couldn't convert inbox message to JSON", t);
            return null;
        }
    }

    private static class InboxListener implements CTInboxListener, InboxMessageButtonListener, InboxMessageListener {
        private final long nativeInstancePtr;

        InboxListener(long nativeInstancePtr) {
            this.nativeInstancePtr = nativeInstancePtr;
        }

        @Override
        public void inboxDidInitialize() {
            nativeOnInboxInitialized(nativeInstancePtr);
        }

        @Override
        public void inboxMessagesDidUpdate() {
            nativeOnInboxMessagesUpdated(nativeInstancePtr);
        }

        @Override
        public void onInboxButtonClick(HashMap<String, String> payload) {
            nativeOnInboxButtonClick(nativeInstancePtr, payload != null ? payload : new HashMap<String, String>());
        }

        @Override
        public void onInboxItemClicked(CTInboxMessage message, int contentPageIndex, int buttonIndex) {
            JSONObject json = toJson(message);
            nativeOnInboxItemClicked(nativeInstancePtr, json != null ? json.toString() : "", contentPageIndex,
                    buttonIndex);
        }
    }

    // Implemented in AndroidCleverTapInstance.cpp
    private static native void nativeOnInboxInitialized(long nativeInstancePtr);
    private static native void nativeOnInboxMessagesUpdated(long nativeInstancePtr);
    private static native void nativeOnInboxFetched(long nativeInstancePtr, boolean success);
    private static native void nativeOnInboxButtonClick(long nativeInstancePtr, Object payload);
    private static native void nativeOnInboxItemClicked(long nativeInstancePtr, String messageJson,
            int contentPageIndex, int buttonIndex);
}
