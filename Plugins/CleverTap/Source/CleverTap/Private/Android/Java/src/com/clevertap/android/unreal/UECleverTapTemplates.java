package com.clevertap.android.unreal;

import android.content.Context;
import android.content.res.AssetManager;
import android.util.Log;

import com.clevertap.android.sdk.CleverTapAPI;
import com.clevertap.android.sdk.inapp.customtemplates.CustomTemplateContext;
import com.clevertap.android.sdk.inapp.customtemplates.CustomTemplateException;
import com.clevertap.android.sdk.inapp.customtemplates.FunctionPresenter;
import com.clevertap.android.sdk.inapp.customtemplates.TemplatePresenter;

import java.io.BufferedReader;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

// Custom code in-app templates (templates and app functions) for the Unreal plugin.
//
// The JSON definitions are copied by the UPL from <Project>/CleverTap/CustomTemplates into the APK assets folder
// below, and registered from GameApplication.onCreate, before any CleverTapAPI instance exists (the SDK reads the
// registered templates when an instance is created). Same folder and behaviour as the Unity SDK.
//
// The presenters forward the template name to C++. Until the C++ instance exists, events are queued.
public class UECleverTapTemplates {
    private static final String LOG_TAG = "CleverTap_UE";
    private static final String TEMPLATES_ASSETS_FOLDER = "CleverTapSDK/CustomTemplates";

    // Must match CleverTapSDK::ECustomTemplateEvent in C++.
    private static final int EVENT_TEMPLATE_PRESENT = 0;
    private static final int EVENT_TEMPLATE_CLOSE = 1;
    private static final int EVENT_FUNCTION_PRESENT = 2;

    private static long sNativeInstancePtr = 0;
    private static final List<Object[]> sPendingEvents = new ArrayList<>();

    // Called from GameApplication.onCreate. An invalid definition throws CustomTemplateException and stops the app
    // on purpose (as in the Unity SDK), so a broken template is noticed at the first launch.
    public static void registerCustomTemplates(Context context) {
        try {
            String[] assets = context.getAssets().list(TEMPLATES_ASSETS_FOLDER);
            if (assets == null || assets.length == 0) {
                return;
            }
            TemplatePresenter templatePresenter = new TemplatePresenter() {
                @Override
                public void onPresent(CustomTemplateContext.TemplateContext templateContext) {
                    sendEvent(templateContext.getTemplateName(), EVENT_TEMPLATE_PRESENT);
                }

                @Override
                public void onClose(CustomTemplateContext.TemplateContext templateContext) {
                    sendEvent(templateContext.getTemplateName(), EVENT_TEMPLATE_CLOSE);
                }
            };
            FunctionPresenter functionPresenter =
                    functionContext -> sendEvent(functionContext.getTemplateName(), EVENT_FUNCTION_PRESENT);

            for (String asset : assets) {
                if (!asset.toLowerCase().endsWith(".json")) {
                    continue;
                }
                String json = readAsset(context, TEMPLATES_ASSETS_FOLDER + "/" + asset);
                if (json != null) {
                    CleverTapAPI.registerCustomInAppTemplates(json, templatePresenter, functionPresenter);
                    Log.d(LOG_TAG, "Registered custom templates from " + asset);
                }
            }
        } catch (IOException e) {
            Log.e(LOG_TAG, "Could not read the custom template definitions. Custom templates will not work.", e);
        }
    }

    private static String readAsset(Context context, String asset) {
        AssetManager assetManager = context.getAssets();
        try (BufferedReader reader =
                     new BufferedReader(new InputStreamReader(assetManager.open(asset), StandardCharsets.UTF_8))) {
            StringBuilder builder = new StringBuilder();
            String line;
            while ((line = reader.readLine()) != null) {
                builder.append(line).append('\n');
            }
            return builder.toString();
        } catch (FileNotFoundException e) {
            throw new CustomTemplateException("Template definitions asset not found", e);
        } catch (IOException e) {
            Log.e(LOG_TAG, "Could not read " + asset + ". Custom templates will not work.", e);
            return null;
        }
    }

    // Called by the C++ instance once it exists; sends the events that arrived before it.
    public static void setNativeInstance(long nativeInstancePtr) {
        List<Object[]> pending;
        synchronized (UECleverTapTemplates.class) {
            sNativeInstancePtr = nativeInstancePtr;
            pending = new ArrayList<>(sPendingEvents);
            sPendingEvents.clear();
        }
        for (Object[] event : pending) {
            nativeOnCustomTemplateEvent(nativeInstancePtr, (String) event[0], (Integer) event[1]);
        }
    }

    private static void sendEvent(String templateName, int event) {
        long ptr;
        synchronized (UECleverTapTemplates.class) {
            ptr = sNativeInstancePtr;
            if (ptr == 0) {
                sPendingEvents.add(new Object[]{templateName, event});
                return;
            }
        }
        nativeOnCustomTemplateEvent(ptr, templateName, event);
    }

    // ---- Context calls from C++. Never throw: a JNI exception stops Development builds. ----

    private static CustomTemplateContext context(CleverTapAPI ct, String templateName) {
        CustomTemplateContext context = ct.getActiveContextForTemplate(templateName);
        if (context == null) {
            Log.w(LOG_TAG, "Custom template '" + templateName + "' is not currently active");
        }
        return context;
    }

    public static boolean setPresented(CleverTapAPI ct, String templateName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            if (context == null) return false;
            context.setPresented();
            return true;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "setPresented failed", t);
            return false;
        }
    }

    public static boolean setDismissed(CleverTapAPI ct, String templateName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            if (context == null) return false;
            context.setDismissed();
            return true;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "setDismissed failed", t);
            return false;
        }
    }

    // Only templates have action arguments; for a function this does nothing (same as the Unity SDK).
    public static boolean triggerAction(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            if (!(context instanceof CustomTemplateContext.TemplateContext)) return false;
            ((CustomTemplateContext.TemplateContext) context).triggerActionArgument(argName);
            return true;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "triggerAction failed", t);
            return false;
        }
    }

    public static String getString(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            return context != null ? context.getString(argName) : null;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getString failed", t);
            return null;
        }
    }

    // -1 = not set, 0 = false, 1 = true
    public static int getBoolean(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            Boolean value = context != null ? context.getBoolean(argName) : null;
            return value == null ? -1 : (value ? 1 : 0);
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getBoolean failed", t);
            return -1;
        }
    }

    // The SDK getters only return a value of exactly their own type, and templates defined in JSON store every
    // number as Double, so getLong alone would always return null.
    private static Number number(CustomTemplateContext context, String argName) {
        if (context == null) return null;
        Number value = context.getDouble(argName);
        if (value == null) value = context.getLong(argName);
        if (value == null) value = context.getInt(argName);
        if (value == null) value = context.getFloat(argName);
        return value;
    }

    public static Long getLong(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            Number value = number(context, argName);
            return value != null ? value.longValue() : null;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getLong failed", t);
            return null;
        }
    }

    public static Double getDouble(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            Number value = number(context, argName);
            return value != null ? value.doubleValue() : null;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getDouble failed", t);
            return null;
        }
    }

    public static String getFile(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            return context != null ? context.getFile(argName) : null;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getFile failed", t);
            return null;
        }
    }

    // Nested objects are flattened to "group.key" keys, the same as the iOS side, so C++ gets one flat map.
    public static HashMap<String, Object> getMap(CleverTapAPI ct, String templateName, String argName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            Map<String, Object> map = context != null ? context.getMap(argName) : null;
            if (map == null) return null;
            HashMap<String, Object> flat = new HashMap<>();
            flatten("", map, flat);
            return flat;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "getMap failed", t);
            return null;
        }
    }

    @SuppressWarnings("unchecked")
    private static void flatten(String prefix, Map<String, Object> map, HashMap<String, Object> out) {
        for (Map.Entry<String, Object> entry : map.entrySet()) {
            String key = prefix + entry.getKey();
            Object value = entry.getValue();
            if (value instanceof Map) {
                flatten(key + ".", (Map<String, Object>) value, out);
            } else if (value != null) {
                out.put(key, value);
            }
        }
    }

    public static String contextToString(CleverTapAPI ct, String templateName) {
        try {
            CustomTemplateContext context = context(ct, templateName);
            return context != null ? context.toString() : null;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "contextToString failed", t);
            return null;
        }
    }

    public static boolean syncCustomTemplates(CleverTapAPI ct) {
        try {
            ct.syncRegisteredInAppTemplates();
            return true;
        } catch (Throwable t) {
            Log.e(LOG_TAG, "syncCustomTemplates failed", t);
            return false;
        }
    }

    private static native void nativeOnCustomTemplateEvent(long nativeInstancePtr, String templateName, int event);
}
