//
//  ExcludedAppsWindowController.h
//  OpenKey
//

#import <Cocoa/Cocoa.h>

NS_ASSUME_NONNULL_BEGIN

@interface ExcludedAppsWindowController : NSWindowController <NSTableViewDataSource, NSTableViewDelegate>

- (void)reloadData;

@end

NS_ASSUME_NONNULL_END
