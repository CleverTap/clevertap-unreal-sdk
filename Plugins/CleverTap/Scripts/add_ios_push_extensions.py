#!/usr/bin/env python3
"""Adds CleverTap's iOS push extensions to a packaged Unreal game.

    python3 add_ios_push_extensions.py MyGame.ipa

Run it on a Mac after packaging. Unreal can't build app extensions, and it signs everything inside the app with the
app's own entitlements, so the extensions have to be added after Unreal has signed the package. The script
  1. builds the two extensions with Xcode's command line tools,
  2. puts them into the app and signs them with the certificate the app is already signed with,
  3. signs the app again and writes the .ipa back.
The bundle ID, versions, signing identity and CleverTap account all come from the package.
"""

import argparse
import contextlib
import ctypes
import datetime
import hashlib
import os
import plistlib
import shutil
import subprocess
import sys
import tempfile

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
IOS_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "Source", "ThirdParty", "IOS"))
SOURCES = os.path.join(IOS_DIR, "Extensions")
MIN_IOS = "15.0"  # required by CleverTap's extension libraries

SERVICE = "CleverTapNotificationService"
CONTENT = "CleverTapNotificationContent"
CONTENT_CATEGORY = "CTNotification"  # CleverTap push templates are sent with this category
EXTENSION_POINTS = {
    SERVICE: "com.apple.usernotifications.service",
    CONTENT: "com.apple.usernotifications.content-extension",
}
PROFILE_DIRS = [
    "~/Library/MobileDevice/Provisioning Profiles",
    "~/Library/Developer/Xcode/UserData/Provisioning Profiles",  # Xcode 16 and later
]


class Failure(Exception):
    pass


@contextlib.contextmanager
def temporary_folder(prefix, parent=None):
    """A folder that is deleted afterwards. If that fails it is only a warning, so it can't turn a finished package into an error."""
    folder = tempfile.TemporaryDirectory(prefix=prefix, dir=parent)
    try:
        yield folder.name
    finally:
        try:
            folder.cleanup()
        except OSError as error:
            print("Warning: can't delete the temporary folder %s (%s). You can delete it yourself." % (folder.name, error), file=sys.stderr)


def run(*cmd, **kwargs):
    result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **kwargs)
    if result.returncode != 0:
        raise Failure("%s failed:\n%s" % (os.path.basename(cmd[0]), (result.stderr or result.stdout).decode(errors="replace")))
    return result.stdout


def read_plist(path):
    with open(path, "rb") as f:
        return plistlib.load(f)


def write_plist(path, data):
    with open(path, "wb") as f:
        plistlib.dump(data, f)


def version_tuple(version):
    return tuple(int(part) for part in version.split("."))


# --- Signing -------------------------------------------------------------------------------------------------------


def read_profile(path):
    """The profile's bytes and its decoded contents. The same bytes are checked and embedded."""
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as error:
        raise Failure("Can't read the provisioning profile %s: %s" % (path, error.strerror))
    return data, plistlib.loads(run("security", "cms", "-D", input=data))


def profile_kind(profile):
    """Development, ad hoc, enterprise and App Store profiles can't be mixed in one app."""
    return (
        bool(profile["Entitlements"].get("get-task-allow")),
        "ProvisionedDevices" in profile,
        bool(profile.get("ProvisionsAllDevices")),
    )


def signing_certificate(app, tmp):
    """The certificate the app is signed with."""
    prefix = os.path.join(tmp, "cert")
    run("codesign", "-d", "--extract-certificates=" + prefix, app)
    if not os.path.exists(prefix + "0"):
        raise Failure("The app isn't signed. Package it from Unreal with a signing certificate first.")
    with open(prefix + "0", "rb") as f:
        return f.read()


def profile_problem(profile, app_id, app_profile, certificate):
    """Why this profile can't sign app_id, or None if it can."""
    pattern = profile["Entitlements"].get("application-identifier", "")
    if pattern != app_id and not (pattern.endswith("*") and app_id.startswith(pattern[:-1])):
        return "is for %s, not %s" % (pattern, app_id)
    # plistlib returns naive UTC dates
    if profile["ExpirationDate"] < datetime.datetime.now(datetime.timezone.utc).replace(tzinfo=None):
        return "has expired"
    if profile_kind(profile) != profile_kind(app_profile):
        return "isn't the same type (development, ad hoc or App Store) as the app's profile"
    if certificate not in profile.get("DeveloperCertificates", []):
        return "doesn't include the certificate the app is signed with"
    missing = set(app_profile.get("ProvisionedDevices", [])) - set(profile.get("ProvisionedDevices", []))
    if missing:
        # The app could no longer be installed on those devices
        return "is missing %d device(s) that the app's profile includes" % len(missing)
    return None


def find_profile(app_id, app_profile, certificate, explicit):
    if explicit:
        data, profile = read_profile(explicit)
        problem = profile_problem(profile, app_id, app_profile, certificate)
        if problem:
            raise Failure("The provisioning profile %s %s." % (explicit, problem))
        return data, profile

    found = []
    rejected = []
    for folder in map(os.path.expanduser, PROFILE_DIRS):
        for name in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
            if not name.endswith(".mobileprovision"):
                continue
            path = os.path.join(folder, name)
            try:
                data, profile = read_profile(path)
            except Failure:
                continue
            exact = profile["Entitlements"].get("application-identifier") == app_id
            problem = profile_problem(profile, app_id, app_profile, certificate)
            if problem is None:
                found.append((exact, profile["ExpirationDate"], data, profile))
            elif exact:
                rejected.append("\nFound '%s', but it %s." % (profile["Name"], problem))
    if not found:
        bundle_id = app_id.split(".", 1)[1]
        raise Failure(
            "No provisioning profile found for %s.\n"
            "Each extension needs its own. In your Apple Developer account, register the App ID %s, create a profile\n"
            "for it of the same type and with the same certificate and devices as the app's profile (%s), download it\n"
            "and double-click it. For development builds a wildcard (*) profile works too.%s"
            % (bundle_id, bundle_id, app_profile["Name"], "".join(rejected))
        )
    _, _, data, profile = max(found, key=lambda item: item[:2])
    return data, profile


def codesign(path, identity, entitlements=None):
    cmd = ["codesign", "--force", "--sign", identity, "--generate-entitlement-der", "--timestamp=none"]
    if entitlements:
        cmd += ["--entitlements", entitlements]
    run(*cmd, path)


# --- Building the extensions ---------------------------------------------------------------------------------------


def unzip_framework(zip_path, dest):
    run("unzip", "-q", "-o", zip_path, "-x", "__MACOSX/*", "-d", dest)


def compile_extension(output, sources, min_ios, args):
    sdk = run("xcrun", "--sdk", "iphoneos", "--show-sdk-path").decode().strip()
    run(
        "xcrun", "--sdk", "iphoneos", "clang",
        "-target", "arm64-apple-ios" + min_ios, "-isysroot", sdk,
        "-fobjc-arc", "-fmodules", "-fapplication-extension", "-Os",
        "-framework", "Foundation", "-framework", "UserNotifications",
        "-Wl,-e,_NSExtensionMain", "-Wl,-rpath,@executable_path/../../Frameworks",
        *args, *sources, "-o", output
    )  # fmt: skip


def extension_plist(name, app_plist, min_ios):
    plist = {
        "CFBundleDevelopmentRegion": "en",
        "CFBundleDisplayName": name,
        "CFBundleExecutable": name,
        "CFBundleIdentifier": app_plist["CFBundleIdentifier"] + "." + name,
        "CFBundleInfoDictionaryVersion": "6.0",
        "CFBundleName": name,
        "CFBundlePackageType": "XPC!",
        "MinimumOSVersion": min_ios,
        "NSExtension": {
            "NSExtensionPointIdentifier": EXTENSION_POINTS[name],
            "NSExtensionPrincipalClass": name,
        },
    }
    # The App Store requires the same versions as the app. The rest describes the SDK the app was built with.
    for key, value in app_plist.items():
        if key in ("CFBundleShortVersionString", "CFBundleVersion", "CFBundleSupportedPlatforms", "UIDeviceFamily", "BuildMachineOSBuild") or key.startswith("DT"):
            plist[key] = value
    return plist


def build_service_extension(appex, app_plist, min_ios, tmp, record_impressions):
    folder = os.path.join(SOURCES, "CTNotificationService")
    args = ["-I", folder]
    plist = extension_plist(SERVICE, app_plist, min_ios)
    if record_impressions:
        unzip_framework(os.path.join(IOS_DIR, "CleverTapSDK.framework.zip"), tmp)
        args += ["-DRECORD_PUSH_IMPRESSIONS=1", "-F", tmp, "-framework", "CleverTapSDK"]
        # The extension creates its own CleverTap instance, so it needs the account settings too
        plist.update({k: v for k, v in app_plist.items() if k.startswith("CleverTap")})
    sources = [os.path.join(SOURCES, SERVICE + ".m"), os.path.join(folder, "CTNotificationServiceExtension.m")]
    compile_extension(os.path.join(appex, SERVICE), sources, min_ios, args)
    shutil.copy(os.path.join(folder, "PrivacyInfo.xcprivacy"), appex)
    write_plist(os.path.join(appex, "Info.plist"), plist)


def build_content_extension(appex, app_plist, min_ios, tmp, app):
    unzip_framework(os.path.join(SOURCES, "CTNotificationContent.framework.zip"), tmp)
    args = ["-F", tmp, "-framework", "CTNotificationContent", "-framework", "UIKit", "-framework", "UserNotificationsUI"]
    compile_extension(os.path.join(appex, CONTENT), [os.path.join(SOURCES, CONTENT + ".m")], min_ios, args)
    plist = extension_plist(CONTENT, app_plist, min_ios)
    plist["NSExtension"]["NSExtensionAttributes"] = {
        "UNNotificationExtensionCategory": CONTENT_CATEGORY,
        "UNNotificationExtensionUserInteractionEnabled": True,
        "UNNotificationExtensionDefaultContentHidden": True,
        "UNNotificationExtensionInitialContentSizeRatio": 0.1,
    }
    write_plist(os.path.join(appex, "Info.plist"), plist)

    framework = os.path.join(app, "Frameworks", "CTNotificationContent.framework")
    shutil.rmtree(framework, ignore_errors=True)
    shutil.copytree(os.path.join(tmp, "CTNotificationContent.framework"), framework, ignore=shutil.ignore_patterns("Headers", "Modules"))
    return framework


# --- The app -------------------------------------------------------------------------------------------------------


def check_for_other_extensions(plugins, names):
    for name in sorted(os.listdir(plugins)) if os.path.isdir(plugins) else []:
        info = os.path.join(plugins, name, "Info.plist")
        if name[: -len(".appex")] in EXTENSION_POINTS or not os.path.exists(info):
            continue
        extension = read_plist(info).get("NSExtension", {})
        point = extension.get("NSExtensionPointIdentifier")
        if SERVICE in names and point == EXTENSION_POINTS[SERVICE]:
            raise Failure("The app already has a notification service extension (%s). iOS uses only one." % name)
        if CONTENT in names and point == EXTENSION_POINTS[CONTENT]:
            # Several content extensions are fine as long as each push category belongs to one of them
            categories = extension.get("NSExtensionAttributes", {}).get("UNNotificationExtensionCategory", [])
            if CONTENT_CATEGORY in ([categories] if isinstance(categories, str) else categories):
                raise Failure("The app already has an extension for the push category %s (%s)." % (CONTENT_CATEGORY, name))


def process_app(app, options, tmp):
    app_plist = read_plist(os.path.join(app, "Info.plist"))
    bundle_id = app_plist["CFBundleIdentifier"]
    min_ios = max(MIN_IOS, app_plist.get("MinimumOSVersion", MIN_IOS), key=version_tuple)
    names = ([] if options.no_rich_push else [SERVICE]) + ([] if options.no_templates else [CONTENT])
    plugins = os.path.join(app, "PlugIns")
    check_for_other_extensions(plugins, names)

    if options.record_impressions:
        if not app_plist.get("CleverTapAccountID") or not app_plist.get("CleverTapToken"):
            raise Failure("--record-impressions needs ProjectId and ProjectToken in the CleverTap project settings.")
        if app_plist.get("CleverTapUseCustomId"):
            # The extension can't know the player's ID, so the events would go to an error profile
            raise Failure("--record-impressions can't be used with custom CleverTap IDs (bUseCustomCleverTapId=True).")

    certificate = signing_certificate(app, tmp)
    identity = hashlib.sha1(certificate).hexdigest().upper()
    if identity not in run("security", "find-identity", "-v", "-p", "codesigning").decode():
        raise Failure("The certificate the app is signed with isn't in this Mac's keychain (SHA-1 %s)." % identity)
    app_entitlements = plistlib.loads(run("codesign", "-d", "--entitlements", "-", "--xml", app))
    _, app_profile = read_profile(os.path.join(app, "embedded.mobileprovision"))
    prefix = app_entitlements["application-identifier"][: -len(bundle_id)]

    # Find every profile before changing anything
    explicit = {SERVICE: options.service_profile, CONTENT: options.content_profile}
    profiles = {name: find_profile(prefix + bundle_id + "." + name, app_profile, certificate, explicit[name]) for name in names}

    # Remove what an earlier run added
    if os.path.isdir(os.path.join(plugins, CONTENT + ".appex")):
        shutil.rmtree(os.path.join(app, "Frameworks", "CTNotificationContent.framework"), ignore_errors=True)
    for name in EXTENSION_POINTS:
        shutil.rmtree(os.path.join(plugins, name + ".appex"), ignore_errors=True)

    for name in names:
        print("Adding %s (profile: %s)" % (name, profiles[name][1]["Name"]))
        appex = os.path.join(plugins, name + ".appex")
        os.makedirs(appex)
        if name == SERVICE:
            build_service_extension(appex, app_plist, min_ios, tmp, options.record_impressions)
        else:
            codesign(build_content_extension(appex, app_plist, min_ios, tmp, app), identity)
        with open(os.path.join(appex, "embedded.mobileprovision"), "wb") as f:
            f.write(profiles[name][0])

        entitlements = {
            "application-identifier": prefix + bundle_id + "." + name,
            "com.apple.developer.team-identifier": app_entitlements["com.apple.developer.team-identifier"],
            "get-task-allow": bool(app_entitlements.get("get-task-allow")),
        }
        if profiles[name][1]["Entitlements"].get("beta-reports-active"):
            entitlements["beta-reports-active"] = True  # App Store profiles: needed for TestFlight
        entitlements_path = os.path.join(tmp, name + ".entitlements")
        write_plist(entitlements_path, entitlements)
        codesign(appex, identity, entitlements_path)

    print("Signing %s" % os.path.basename(app))
    app_entitlements_path = os.path.join(tmp, "app.entitlements")
    write_plist(app_entitlements_path, app_entitlements)
    codesign(app, identity, app_entitlements_path)
    run("codesign", "--verify", "--deep", "--strict", app)


def process_ipa(ipa, output, options, tmp):
    contents = os.path.join(tmp, "ipa")
    os.makedirs(contents)
    print("Unpacking %s" % os.path.basename(ipa))
    run("unzip", "-q", ipa, "-d", contents)
    payload = os.path.join(contents, "Payload")
    apps = [name for name in os.listdir(payload) if name.endswith(".app")] if os.path.isdir(payload) else []
    if len(apps) != 1:
        raise Failure("%s doesn't contain an app." % ipa)
    process_app(os.path.join(payload, apps[0]), options, tmp)

    print("Writing %s" % output)
    new_ipa = os.path.join(tmp, "new.ipa")
    run("zip", "-q", "-r", "-y", "-X", new_ipa, *sorted(os.listdir(contents)), cwd=contents)
    # Copy next to the target first, so that a failure can't leave a half-written .ipa
    with temporary_folder(".clevertap-push-", os.path.dirname(output)) as staging:
        staged = os.path.join(staging, "new.ipa")
        shutil.copy(new_ipa, staged)
        os.replace(staged, output)


def swap(path1, path2):
    """Exchanges two folders in one step, so that both paths exist at every moment, even if the script is stopped."""
    libc = ctypes.CDLL(None, use_errno=True)
    RENAME_SWAP = 0x00000002  # <sys/stdio.h>
    if libc.renamex_np(os.fsencode(path1), os.fsencode(path2), ctypes.c_uint(RENAME_SWAP)) != 0:
        raise Failure("Can't replace %s: %s. The app wasn't changed." % (path2, os.strerror(ctypes.get_errno())))


def process_app_folder(app, options, tmp):
    """Works on a copy next to the app, so that a failure leaves the original as it was."""
    with temporary_folder(".clevertap-push-", os.path.dirname(app)) as staging:
        staged = os.path.join(staging, os.path.basename(app))
        shutil.copytree(app, staged, symlinks=True)
        process_app(staged, options, tmp)
        swap(staged, app)  # the original is now in the staging folder and is deleted with it


def main():
    parser = argparse.ArgumentParser(
        description="Adds CleverTap's iOS push extensions (images, GIFs, video, push templates) to a packaged Unreal game."
    )
    parser.add_argument("package", help="the packaged .ipa, or an .app folder (replaced when everything has succeeded)")
    parser.add_argument("--output", help="write the new .ipa here instead of replacing the original")
    parser.add_argument("--no-rich-push", action="store_true", help="don't add the extension for images, GIFs and video")
    parser.add_argument("--no-templates", action="store_true", help="don't add the extension for push templates (carousels and so on)")
    parser.add_argument("--record-impressions", action="store_true", help="record a Notification Viewed event when a push arrives")
    parser.add_argument("--service-profile", metavar="FILE", help="provisioning profile for " + SERVICE)
    parser.add_argument("--content-profile", metavar="FILE", help="provisioning profile for " + CONTENT)
    options = parser.parse_args()

    package = os.path.abspath(options.package.rstrip("/"))
    is_app = package.endswith(".app") and os.path.isdir(package)
    if options.no_rich_push and options.no_templates:
        parser.error("nothing to add")
    if options.record_impressions and options.no_rich_push:
        parser.error("--record-impressions needs the rich push extension")
    if not is_app and not (package.endswith(".ipa") and os.path.isfile(package)):
        parser.error("%s isn't an .ipa file or an .app folder" % options.package)
    if is_app and options.output:
        parser.error("--output only works with an .ipa")
    if sys.platform != "darwin":
        parser.error("this needs a Mac with Xcode")

    with temporary_folder("clevertap-push-") as tmp:
        if is_app:
            process_app_folder(package, options, tmp)
        else:
            process_ipa(package, os.path.abspath(options.output or package), options, tmp)
    print("Done")


if __name__ == "__main__":
    try:
        main()
    except Failure as failure:
        sys.exit("Error: %s" % failure)
