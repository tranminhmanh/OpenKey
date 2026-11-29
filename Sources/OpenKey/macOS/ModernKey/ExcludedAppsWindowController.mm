//
//  ExcludedAppsWindowController.mm
//  OpenKey
//

#import "ExcludedAppsWindowController.h"
#include "Engine.h"

extern "C" {
    void saveSmartSwitchKeyData(void);
}

@implementation ExcludedAppsWindowController {
    NSComboBox *_appComboBox;
    NSTableView *_tableView;
    std::vector<std::string> _bundleIds;
    std::vector<int> _statuses;
}

- (instancetype)init {
    NSRect frame = NSMakeRect(0, 0, 560, 380);
    NSWindow *window = [[NSWindow alloc] initWithContentRect:frame
                                                   styleMask:(NSWindowStyleMaskTitled |
                                                              NSWindowStyleMaskClosable |
                                                              NSWindowStyleMaskMiniaturizable)
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    window.title = @"Danh sách ứng dụng loại trừ - OpenKey";
    window.releasedWhenClosed = NO;

    self = [super initWithWindow:window];
    if (self) {
        [self buildUI];
        [self reloadData];
    }
    return self;
}

- (void)buildUI {
    NSView *content = self.window.contentView;

    NSTextField *label = [NSTextField labelWithString:@"Bundle ID ứng dụng (chọn ứng dụng đang chạy hoặc nhập thủ công):"];
    label.frame = NSMakeRect(16, 346, 528, 18);
    [content addSubview:label];

    _appComboBox = [[NSComboBox alloc] initWithFrame:NSMakeRect(16, 314, 250, 26)];
    _appComboBox.editable = YES;
    _appComboBox.completes = YES;
    _appComboBox.placeholderString = @"com.apple.Terminal";
    [content addSubview:_appComboBox];

    NSButton *btnAddEng = [NSButton buttonWithTitle:@"+ Tắt TV" target:self action:@selector(onAddEnglish:)];
    btnAddEng.frame = NSMakeRect(274, 312, 86, 30);
    [content addSubview:btnAddEng];

    NSButton *btnAddViet = [NSButton buttonWithTitle:@"+ Bật TV" target:self action:@selector(onAddVietnamese:)];
    btnAddViet.frame = NSMakeRect(366, 312, 86, 30);
    [content addSubview:btnAddViet];

    NSButton *btnRemove = [NSButton buttonWithTitle:@"- Xóa" target:self action:@selector(onRemoveSelected:)];
    btnRemove.frame = NSMakeRect(458, 312, 86, 30);
    [content addSubview:btnRemove];

    NSScrollView *scrollView = [[NSScrollView alloc] initWithFrame:NSMakeRect(16, 54, 528, 248)];
    scrollView.hasVerticalScroller = YES;
    scrollView.borderType = NSBezelBorder;

    _tableView = [[NSTableView alloc] initWithFrame:scrollView.bounds];
    _tableView.dataSource = self;
    _tableView.delegate = self;
    _tableView.usesAlternatingRowBackgroundColors = YES;

    NSTableColumn *colApp = [[NSTableColumn alloc] initWithIdentifier:@"AppCol"];
    colApp.title = @"Ứng dụng (Bundle ID)";
    colApp.width = 350;
    [_tableView addTableColumn:colApp];

    NSTableColumn *colMode = [[NSTableColumn alloc] initWithIdentifier:@"ModeCol"];
    colMode.title = @"Chế độ mặc định";
    colMode.width = 160;
    [_tableView addTableColumn:colMode];

    scrollView.documentView = _tableView;
    [content addSubview:scrollView];

    NSButton *btnDefaults = [NSButton buttonWithTitle:@"Thêm mặc định (Terminal, VS Code, Cursor...)"
                                               target:self
                                               action:@selector(onAddDefaults:)];
    btnDefaults.frame = NSMakeRect(16, 14, 300, 30);
    [content addSubview:btnDefaults];

    NSButton *btnClose = [NSButton buttonWithTitle:@"Đóng" target:self action:@selector(onClose:)];
    btnClose.frame = NSMakeRect(464, 14, 80, 30);
    btnClose.keyEquivalent = @"\r";
    [content addSubview:btnClose];
}

- (void)populateRunningApps {
    [_appComboBox removeAllItems];
    NSMutableSet<NSString *> *seen = [NSMutableSet set];
    for (NSRunningApplication *app in [[NSWorkspace sharedWorkspace] runningApplications]) {
        if (app.activationPolicy == NSApplicationActivationPolicyRegular && app.bundleIdentifier.length > 0) {
            if (![seen containsObject:app.bundleIdentifier]) {
                [seen addObject:app.bundleIdentifier];
                [_appComboBox addItemWithObjectValue:app.bundleIdentifier];
            }
        }
    }
}

- (void)reloadData {
    [self populateRunningApps];
    getAllSmartSwitchKey(_bundleIds, _statuses);
    [_tableView reloadData];
}

- (void)addCurrentInputWithLanguage:(int)language {
    NSString *trimmed = [[_appComboBox stringValue] stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    if (trimmed.length == 0) {
        return;
    }
    setAppInputMethodStatus(std::string(trimmed.UTF8String), (language & 0x01) | (vCodeTable << 1));
    saveSmartSwitchKeyData();
    _appComboBox.stringValue = @"";
    [self reloadData];
}

- (void)onAddEnglish:(id)sender {
    [self addCurrentInputWithLanguage:0];
}

- (void)onAddVietnamese:(id)sender {
    [self addCurrentInputWithLanguage:1];
}

- (void)onRemoveSelected:(id)sender {
    NSInteger row = _tableView.selectedRow;
    if (row >= 0 && (size_t)row < _bundleIds.size()) {
        removeAppInputMethodStatus(_bundleIds[row]);
        saveSmartSwitchKeyData();
        [self reloadData];
        return;
    }
    NSString *trimmed = [[_appComboBox stringValue] stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    if (trimmed.length > 0 && removeAppInputMethodStatus(std::string(trimmed.UTF8String))) {
        saveSmartSwitchKeyData();
        _appComboBox.stringValue = @"";
        [self reloadData];
    }
}

- (void)onAddDefaults:(id)sender {
    initDefaultExcludedApps();
    saveSmartSwitchKeyData();
    [self reloadData];
}

- (void)onClose:(id)sender {
    [self.window close];
}

#pragma mark - NSTableViewDataSource / NSTableViewDelegate

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    return (NSInteger)_bundleIds.size();
}

- (nullable NSView *)tableView:(NSTableView *)tableView
            viewForTableColumn:(nullable NSTableColumn *)tableColumn
                           row:(NSInteger)row {
    if (row < 0 || (size_t)row >= _bundleIds.size()) {
        return nil;
    }
    NSString *ident = tableColumn.identifier;
    NSTextField *cell = [tableView makeViewWithIdentifier:ident owner:self];
    if (cell == nil) {
        cell = [NSTextField labelWithString:@""];
        cell.identifier = ident;
        cell.lineBreakMode = NSLineBreakByTruncatingTail;
    }
    if ([ident isEqualToString:@"AppCol"]) {
        cell.stringValue = [NSString stringWithUTF8String:_bundleIds[row].c_str()] ?: @"";
    } else {
        BOOL isViet = (_statuses[row] & 0x01) != 0;
        cell.stringValue = isViet ? @"Tiếng Việt" : @"Tiếng Anh (Loại trừ)";
    }
    return cell;
}

- (void)tableViewSelectionDidChange:(NSNotification *)notification {
    NSInteger row = _tableView.selectedRow;
    if (row >= 0 && (size_t)row < _bundleIds.size()) {
        _appComboBox.stringValue = [NSString stringWithUTF8String:_bundleIds[row].c_str()] ?: @"";
    }
}

@end
