// Notification Service Extension: downloads the push image, GIF, video or audio and attaches it to the notification.
// Built and added to the app by Plugins/CleverTap/Scripts/add_ios_push_extensions.py.

#import "CTNotificationServiceExtension.h"
#if RECORD_PUSH_IMPRESSIONS
#import <CleverTapSDK/CleverTap.h>
#endif

@interface CleverTapNotificationService : CTNotificationServiceExtension
@end

@implementation CleverTapNotificationService

- (void)didReceiveNotificationRequest:(UNNotificationRequest*)request
				   withContentHandler:(void (^)(UNNotificationContent* _Nonnull))contentHandler
{
#if RECORD_PUSH_IMPRESSIONS
	// Records the Notification Viewed event for this push
	[[CleverTap sharedInstance] recordNotificationViewedEventWithData:request.content.userInfo];
#endif
	[super didReceiveNotificationRequest:request withContentHandler:contentHandler];
}

@end
