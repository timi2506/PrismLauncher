// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Prism Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "MacLiquidGlass.h"

#include <AppKit/AppKit.h>
#include <QuartzCore/QuartzCore.h>
#import "PrismLiquidGlassSwift-Swift.h"
#include <objc/runtime.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <QAction>
#include <QImage>
#include <QMenu>
#include <QPointer>
#include <QWidget>

static const void* kPrismGlassControllerKey = &kPrismGlassControllerKey;
static const void* kPrismSidebarControllerKey = &kPrismSidebarControllerKey;
static const void* kPrismWindowOverlayKey = &kPrismWindowOverlayKey;

static NSToolbarItemIdentifier const kItemNews = @"prism.news";
static NSToolbarItemIdentifier const kItemHelp = @"prism.help";
static NSToolbarItemIdentifier const kItemFolders = @"prism.folders";
static NSToolbarItemIdentifier const kItemSettings = @"prism.settings";
static NSToolbarItemIdentifier const kItemUpdate = @"prism.update";
static NSToolbarItemIdentifier const kItemCat = @"prism.cat";
static NSToolbarItemIdentifier const kItemAdd = @"prism.add";
static NSToolbarItemIdentifier const kItemInspectorSpacer = @"prism.inspectorSpacer";

static NSToolbarItemIdentifier const kConsoleSidebarSpacer = @"prism.consoleSidebarSpacer";
static NSToolbarItemIdentifier const kConsoleTitle = @"prism.consoleTitle";
static NSToolbarItemIdentifier const kConsoleHelp = @"prism.consoleHelp";
static NSToolbarItemIdentifier const kConsoleStart = @"prism.consoleStart";
static NSToolbarItemIdentifier const kConsoleKill = @"prism.consoleKill";

static NSColor* toNSColor(const QColor& c)
{
    if (!c.isValid()) {
        return nil;
    }
    return [NSColor colorWithSRGBRed:c.redF() green:c.greenF() blue:c.blueF() alpha:c.alphaF()];
}

static NSString* stripMnemonic(const QString& text)
{
    QString out = text;
    out.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    out.remove(QLatin1Char('&'));
    out.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return out.toNSString();
}

static BOOL prismUseLiquidGlass()
{
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 260000
    if (@available(macOS 26.0, *)) {
        const char* forceFallback = std::getenv("PRISM_FORCE_MATERIAL_FALLBACK");
        if (forceFallback && std::strcmp(forceFallback, "1") == 0) {
            return NO;
        }
        return YES;
    }
#endif
    return NO;
}

static NSImage* symbolImage(NSString* name, NSString* fallbackName = nil)
{
    NSImage* img = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    if (!img && fallbackName) {
        img = [NSImage imageWithSystemSymbolName:fallbackName accessibilityDescription:nil];
    }
    if (img) {
        [img setTemplate:YES];
    }
    return img;
}

static NSImage* tintedSymbolImage(NSString* name, NSColor* color, NSString* fallbackName = nil)
{
    NSImage* base = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    if (!base && fallbackName) {
        base = [NSImage imageWithSystemSymbolName:fallbackName accessibilityDescription:nil];
    }
    if (!base) {
        return nil;
    }
    NSImage* tinted = [base copy];
    [tinted lockFocus];
    [color set];
    NSRect rect = NSZeroRect;
    rect.size = tinted.size;
    NSRectFillUsingOperation(rect, NSCompositingOperationSourceAtop);
    [tinted unlockFocus];
    [tinted setTemplate:NO];
    return [tinted autorelease];
}

static NSImage* createAddHexTemplateImage()
{
    NSImage* img = [NSImage imageWithSize:NSMakeSize(18, 18)
                                  flipped:NO
                           drawingHandler:^BOOL(NSRect dstRect) {
                               (void)dstRect;
                               [[NSColor blackColor] setStroke];
                               NSBezierPath* hex = [NSBezierPath bezierPath];
                               hex.lineWidth = 1.5;
                               hex.lineJoinStyle = NSLineJoinStyleRound;
                               const CGFloat cx = 9.0;
                               const CGFloat cy = 9.0;
                               const CGFloat r = 6.8;
                               for (int i = 0; i < 6; ++i) {
                                   const CGFloat angle = (M_PI / 3.0) * i + M_PI / 2.0;
                                   NSPoint pt = NSMakePoint(cx + r * std::cos(angle), cy + r * std::sin(angle));
                                   if (i == 0) {
                                       [hex moveToPoint:pt];
                                   } else {
                                       [hex lineToPoint:pt];
                                   }
                               }
                               [hex closePath];
                               [hex stroke];

                               NSBezierPath* plus = [NSBezierPath bezierPath];
                               plus.lineWidth = 1.5;
                               plus.lineCapStyle = NSLineCapStyleRound;
                               [plus moveToPoint:NSMakePoint(cx - 3.0, cy)];
                               [plus lineToPoint:NSMakePoint(cx + 3.0, cy)];
                               [plus moveToPoint:NSMakePoint(cx, cy - 3.0)];
                               [plus lineToPoint:NSMakePoint(cx, cy + 3.0)];
                               [plus stroke];
                               return YES;
                           }];
    [img setTemplate:YES];
    return img;
}

static NSImage* createKillHexTemplateImage()
{
    NSImage* img = [NSImage imageWithSize:NSMakeSize(16, 16)
                                  flipped:NO
                           drawingHandler:^BOOL(NSRect dstRect) {
                               (void)dstRect;
                               [[NSColor blackColor] setStroke];
                               NSBezierPath* hex = [NSBezierPath bezierPath];
                               hex.lineWidth = 1.5;
                               hex.lineJoinStyle = NSLineJoinStyleRound;
                               const CGFloat cx = 8.0;
                               const CGFloat cy = 8.0;
                               const CGFloat r = 6.0;
                               for (int i = 0; i < 6; ++i) {
                                   const CGFloat angle = (M_PI / 3.0) * i + M_PI / 2.0;
                                   NSPoint pt = NSMakePoint(cx + r * std::cos(angle), cy + r * std::sin(angle));
                                   if (i == 0) {
                                       [hex moveToPoint:pt];
                                   } else {
                                       [hex lineToPoint:pt];
                                   }
                               }
                               [hex closePath];
                               [hex stroke];

                               NSBezierPath* cross = [NSBezierPath bezierPath];
                               cross.lineWidth = 1.5;
                               cross.lineCapStyle = NSLineCapStyleRound;
                               const CGFloat d = 2.3;
                               [cross moveToPoint:NSMakePoint(cx - d, cy - d)];
                               [cross lineToPoint:NSMakePoint(cx + d, cy + d)];
                               [cross moveToPoint:NSMakePoint(cx + d, cy - d)];
                               [cross lineToPoint:NSMakePoint(cx - d, cy + d)];
                               [cross stroke];
                               return YES;
                           }];
    [img setTemplate:YES];
    return img;
}

static NSImage* nsImageFromQPixmap(const QPixmap& pixmap)
{
    if (pixmap.isNull()) {
        return nil;
    }
    QImage qimg = pixmap.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    CGImageRef cg = qimg.toCGImage();
    if (!cg) {
        return nil;
    }
    NSImage* img = [[[NSImage alloc] initWithCGImage:cg size:NSMakeSize(14, 14)] autorelease];
    CGImageRelease(cg);
    return img;
}

@interface PrismMenuActionProxy : NSObject {
   @public
    QPointer<QAction> qtAction;
}
- (void)triggerAction:(id)sender;
@end

@implementation PrismMenuActionProxy
- (void)triggerAction:(id)sender
{
    (void)sender;
    if (qtAction) {
        qtAction->trigger();
    }
}
@end

@interface PrismMenuBridge : NSObject <NSMenuDelegate> {
   @public
    QPointer<QMenu> qtMenu;
}
@property (nonatomic, retain) NSMutableArray* retainedObjects;
@end

@implementation PrismMenuBridge

- (instancetype)initWithQtMenu:(QMenu*)menu
{
    self = [super init];
    if (self) {
        qtMenu = menu;
        _retainedObjects = [[NSMutableArray alloc] init];
    }
    return self;
}

- (void)dealloc
{
    [_retainedObjects release];
    [super dealloc];
}

- (void)populateNSMenu:(NSMenu*)nsMenu fromQtMenu:(QMenu*)qMenu
{
    [nsMenu removeAllItems];
    if (!qMenu) {
        return;
    }

    const QList<QAction*> actions = qMenu->actions();
    for (QAction* act : actions) {
        if (!act || !act->isVisible()) {
            continue;
        }
        if (act->isSeparator()) {
            [nsMenu addItem:[NSMenuItem separatorItem]];
            continue;
        }

        NSString* title = stripMnemonic(act->text());
        NSMenuItem* item = [[[NSMenuItem alloc] initWithTitle:title action:@selector(triggerAction:) keyEquivalent:@""] autorelease];
        item.enabled = act->isEnabled();
        item.state = (act->isCheckable() && act->isChecked()) ? NSControlStateValueOn : NSControlStateValueOff;

        if (QMenu* subQt = act->menu()) {
            NSMenu* subNs = [[[NSMenu alloc] initWithTitle:title] autorelease];
            subNs.autoenablesItems = NO;
            [self populateNSMenu:subNs fromQtMenu:subQt];
            item.submenu = subNs;
            item.action = nil;
        } else {
            PrismMenuActionProxy* proxy = [[[PrismMenuActionProxy alloc] init] autorelease];
            proxy->qtAction = act;
            [self.retainedObjects addObject:proxy];
            item.target = proxy;
        }
        [nsMenu addItem:item];
    }
}

- (void)menuNeedsUpdate:(NSMenu*)menu
{
    [self.retainedObjects removeAllObjects];
    [self populateNSMenu:menu fromQtMenu:qtMenu.data()];
}

@end

@interface PrismPassthroughView : NSView
@property (nonatomic, assign) BOOL flippedCoords;
@end

@implementation PrismPassthroughView
- (BOOL)isFlipped
{
    return self.flippedCoords;
}

- (NSView*)hitTest:(NSPoint)point
{
    (void)point;
    return nil;
}
@end

@interface PrismPassthroughVisualEffectView : NSVisualEffectView
@end

@implementation PrismPassthroughVisualEffectView
- (NSView*)hitTest:(NSPoint)point
{
    (void)point;
    return nil;
}
@end

@interface PrismInteractiveOverlayView : NSView
@end

@implementation PrismInteractiveOverlayView
- (BOOL)isFlipped
{
    return YES;
}

- (NSView*)hitTest:(NSPoint)point
{
    NSPoint pointInSelf = [self convertPoint:point fromView:self.superview];
    if (!NSPointInRect(pointInSelf, self.bounds)) {
        return nil;
    }
    NSArray<NSView*>* subs = self.subviews;
    for (NSInteger i = (NSInteger)subs.count - 1; i >= 0; --i) {
        NSView* sub = subs[(NSUInteger)i];
        if (sub.isHidden) {
            continue;
        }
        NSView* hit = [sub hitTest:pointInSelf];
        if (hit) {
            return hit;
        }
    }
    return nil;
}
@end

@interface PrismNativeButtonEntry : NSObject {
   @public
    std::function<void()> onClick;
}
@property (nonatomic, retain) PrismSwiftGlassHostView* hostView;
@property (nonatomic, retain) PrismMenuBridge* menuBridge;
@property (nonatomic, retain) NSMenu* popupMenu;
@property (nonatomic, assign) BOOL popupMenuAbove;
- (void)handleButtonClick;
@end

@implementation PrismNativeButtonEntry

- (void)dealloc
{
    [_hostView clearAction];
    [_hostView release];
    [_menuBridge release];
    [_popupMenu release];
    [super dealloc];
}

- (void)handleButtonClick
{
    if (self.popupMenu && self.menuBridge && self.hostView) {
        [self.menuBridge menuNeedsUpdate:self.popupMenu];
        NSPoint loc = self.popupMenuAbove
                          ? NSMakePoint(0.0, -6.0)
                          : NSMakePoint(0.0, self.hostView.bounds.size.height + 6.0);
        [self.popupMenu popUpMenuPositioningItem:nil atLocation:loc inView:self.hostView];
        return;
    }
    if (onClick) {
        onClick();
    }
}

@end

@interface PrismSegmentedEntry : NSObject {
   @public
    std::function<void(int)> onSelect;
}
@property (nonatomic, retain) NSSegmentedControl* segmentedControl;
- (void)handleSegmentChange:(id)sender;
@end

@implementation PrismSegmentedEntry

- (void)dealloc
{
    [_segmentedControl release];
    [super dealloc];
}

- (void)handleSegmentChange:(id)sender
{
    (void)sender;
    if (onSelect && self.segmentedControl) {
        onSelect((int)self.segmentedControl.selectedSegment);
    }
}

@end

static PrismSwiftGlassKind toSwiftKind(MacLiquidGlass::NativeButtonKind kind)
{
    switch (kind) {
        case MacLiquidGlass::NativeButtonKind::GlassCircle:
            return PrismSwiftGlassKindCircle;
        case MacLiquidGlass::NativeButtonKind::GlassCapsule:
            return PrismSwiftGlassKindCapsule;
        case MacLiquidGlass::NativeButtonKind::HexGlassProminent:
            return PrismSwiftGlassKindHexProminent;
        case MacLiquidGlass::NativeButtonKind::StandardGlass:
            return PrismSwiftGlassKindStandardButton;
        case MacLiquidGlass::NativeButtonKind::ProminentGlass:
            return PrismSwiftGlassKindProminentButton;
    }
    return PrismSwiftGlassKindStandardButton;
}

static void applySpecsToOverlay(PrismInteractiveOverlayView* overlay,
                                NSMutableDictionary<NSString*, PrismNativeButtonEntry*>* entries,
                                NSMutableDictionary<NSString*, PrismSegmentedEntry*>* segEntries,
                                const QList<MacLiquidGlass::NativeButtonSpec>& buttons,
                                const QList<MacLiquidGlass::NativeSegmentedSpec>& segmentedControls)
{
    if (!overlay || !entries) {
        return;
    }

    NSMutableSet<NSString*>* activeIds = [NSMutableSet setWithCapacity:(NSUInteger)buttons.size()];

    for (const auto& spec : buttons) {
        NSString* key = spec.id.toNSString();
        [activeIds addObject:key];

        if (!spec.visible || spec.rect.isEmpty()) {
            PrismNativeButtonEntry* existing = entries[key];
            if (existing && existing.hostView) {
                existing.hostView.hidden = YES;
            }
            continue;
        }

        NSRect frame = NSMakeRect(spec.rect.x(), spec.rect.y(), spec.rect.width(), spec.rect.height());
        PrismNativeButtonEntry* entry = entries[key];

        if (!entry) {
            entry = [[[PrismNativeButtonEntry alloc] init] autorelease];
            PrismSwiftGlassHostView* host = [[[PrismSwiftGlassHostView alloc] initWithFrame:frame] autorelease];
            [overlay addSubview:host];
            entry.hostView = host;
            entries[key] = entry;
        }

        entry->onClick = spec.onClick;
        entry.popupMenuAbove = spec.popupMenuAbove ? YES : NO;

        if (spec.popupMenu) {
            if (!entry.menuBridge || entry.menuBridge->qtMenu.data() != spec.popupMenu) {
                entry.menuBridge = [[[PrismMenuBridge alloc] initWithQtMenu:spec.popupMenu] autorelease];
            }
            if (!entry.popupMenu) {
                NSMenu* menu = [[[NSMenu alloc] initWithTitle:@""] autorelease];
                menu.autoenablesItems = NO;
                menu.delegate = entry.menuBridge;
                entry.popupMenu = menu;
            } else {
                entry.popupMenu.delegate = entry.menuBridge;
            }
        } else {
            entry.menuBridge = nil;
            entry.popupMenu = nil;
        }

        entry.hostView.hidden = NO;
        entry.hostView.frame = frame;
        entry.hostView.toolTip = spec.toolTip.isEmpty() ? nil : spec.toolTip.toNSString();

        NSImage* customImg = nil;
        NSString* symName = spec.symbolName.toNSString();
        if (spec.symbolName == QStringLiteral("prism.killHex")) {
            customImg = createKillHexTemplateImage();
            symName = @"";
        } else if (spec.symbolName.isEmpty() && !spec.iconPixmap.isNull()) {
            customImg = nsImageFromQPixmap(spec.iconPixmap);
        }

        NSColor* tintCol = spec.tint.isValid() ? toNSColor(spec.tint) : nil;
        NSColor* glyphCol = spec.glyphColor.isValid() ? toNSColor(spec.glyphColor) : nil;

        __block PrismNativeButtonEntry* unsafeEntry = entry;
        [entry.hostView configureWithKind:toSwiftKind(spec.kind)
                                    title:spec.title.toNSString()
                               symbolName:symName
                              customImage:customImg
                                tintColor:tintCol
                               glyphColor:glyphCol
                                  enabled:spec.enabled ? YES : NO
                                   action:^{
                                       if (unsafeEntry) {
                                           [unsafeEntry handleButtonClick];
                                       }
                                   }];
    }

    NSArray<NSString*>* existingKeys = [entries allKeys];
    for (NSString* key in existingKeys) {
        if (![activeIds containsObject:key]) {
            PrismNativeButtonEntry* entry = entries[key];
            if (entry.hostView) {
                [entry.hostView clearAction];
                [entry.hostView removeFromSuperview];
            }
            [entries removeObjectForKey:key];
        }
    }

    if (!segEntries) {
        return;
    }

    NSMutableSet<NSString*>* activeSegIds = [NSMutableSet setWithCapacity:(NSUInteger)segmentedControls.size()];
    for (const auto& spec : segmentedControls) {
        NSString* key = spec.id.toNSString();
        [activeSegIds addObject:key];

        if (!spec.visible || spec.rect.isEmpty() || spec.labels.isEmpty()) {
            PrismSegmentedEntry* existing = segEntries[key];
            if (existing && existing.segmentedControl) {
                existing.segmentedControl.hidden = YES;
            }
            continue;
        }

        PrismSegmentedEntry* entry = segEntries[key];
        if (!entry) {
            entry = [[[PrismSegmentedEntry alloc] init] autorelease];
            NSSegmentedControl* seg = [[[NSSegmentedControl alloc] initWithFrame:NSZeroRect] autorelease];
            seg.trackingMode = NSSegmentSwitchTrackingSelectOne;
            seg.segmentStyle = NSSegmentStyleAutomatic;
            seg.segmentDistribution = NSSegmentDistributionFit;
            seg.controlSize = NSControlSizeRegular;
            seg.focusRingType = NSFocusRingTypeNone;
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 260000
            if (prismUseLiquidGlass()) {
                if (@available(macOS 26.0, *)) {
                    seg.borderShape = NSControlBorderShapeCapsule;
                }
            }
#endif
            seg.target = entry;
            seg.action = @selector(handleSegmentChange:);
            [overlay addSubview:seg];
            entry.segmentedControl = seg;
            segEntries[key] = entry;
        }

        entry->onSelect = spec.onSelect;
        NSSegmentedControl* seg = entry.segmentedControl;
        seg.hidden = NO;

        const NSInteger count = (NSInteger)spec.labels.size();
        if (seg.segmentCount != count) {
            seg.segmentCount = count;
        }
        for (NSInteger i = 0; i < count; ++i) {
            [seg setLabel:spec.labels[i].toNSString() forSegment:i];
            const bool en = (i < spec.enabledSegments.size()) ? spec.enabledSegments[i] : true;
            [seg setEnabled:en ? YES : NO forSegment:i];
        }
        if (spec.selectedIndex >= 0 && spec.selectedIndex < count) {
            seg.selectedSegment = spec.selectedIndex;
        }

        [seg sizeToFit];
        NSSize fitSize = seg.frame.size;
        const CGFloat maxW = std::max<CGFloat>(40.0, (CGFloat)spec.rect.width());
        const CGFloat w = std::min<CGFloat>(fitSize.width + 8.0, maxW);
        const CGFloat h = std::max<CGFloat>(fitSize.height, 26.0);
        const CGFloat x = spec.rect.x() + (spec.rect.width() - w) * 0.5;
        const CGFloat y = spec.rect.y() + (spec.rect.height() - h) * 0.5;
        seg.frame = NSMakeRect(x, y, w, h);
    }

    NSArray<NSString*>* existingSegKeys = [segEntries allKeys];
    for (NSString* key in existingSegKeys) {
        if (![activeSegIds containsObject:key]) {
            PrismSegmentedEntry* entry = segEntries[key];
            if (entry.segmentedControl) {
                [entry.segmentedControl removeFromSuperview];
            }
            [segEntries removeObjectForKey:key];
        }
    }
}

@interface PrismRightClickToolbarButton : NSButton {
   @public
    std::function<void()> onLeftClick;
}
@property (nonatomic, retain) PrismMenuBridge* menuBridge;
@property (nonatomic, retain) NSMenu* launchContextMenu;
@end

@implementation PrismRightClickToolbarButton

- (void)dealloc
{
    [_menuBridge release];
    [_launchContextMenu release];
    [super dealloc];
}

- (void)handleLeftClick:(id)sender
{
    (void)sender;
    if (onLeftClick) {
        onLeftClick();
    }
}

- (void)showLaunchMenuWithEvent:(NSEvent*)event
{
    if (self.launchContextMenu && self.menuBridge) {
        [self.menuBridge menuNeedsUpdate:self.launchContextMenu];
        [NSMenu popUpContextMenu:self.launchContextMenu withEvent:event forView:self];
    }
}

- (void)rightMouseDown:(NSEvent*)event
{
    if (self.isEnabled && self.launchContextMenu) {
        [self showLaunchMenuWithEvent:event];
        return;
    }
    [super rightMouseDown:event];
}

- (void)mouseDown:(NSEvent*)event
{
    if (self.isEnabled && (event.modifierFlags & NSEventModifierFlagControl) != 0 && self.launchContextMenu) {
        [self showLaunchMenuWithEvent:event];
        return;
    }
    [super mouseDown:event];
}

@end

@interface PrismWindowOverlayController : NSObject
@property (nonatomic, assign) NSWindow* window;
@property (nonatomic, retain) PrismInteractiveOverlayView* overlayView;
@property (nonatomic, retain) NSMutableDictionary<NSString*, PrismNativeButtonEntry*>* buttonEntries;
@property (nonatomic, retain) NSMutableDictionary<NSString*, PrismSegmentedEntry*>* segmentedEntries;
@end

@implementation PrismWindowOverlayController

- (instancetype)initWithWindow:(NSWindow*)window
{
    self = [super init];
    if (self) {
        _window = window;
        _buttonEntries = [[NSMutableDictionary alloc] init];
        _segmentedEntries = [[NSMutableDictionary alloc] init];
        [self ensureOverlay];
    }
    return self;
}

- (void)dealloc
{
    [self teardownRestoringWindow:NO];
    [_overlayView release];
    [_buttonEntries release];
    [_segmentedEntries release];
    [super dealloc];
}

- (void)ensureOverlay
{
    NSWindow* window = self.window;
    NSView* contentView = window.contentView;
    if (!window || !contentView) {
        return;
    }
    if (!self.overlayView) {
        PrismInteractiveOverlayView* overlay = [[[PrismInteractiveOverlayView alloc] initWithFrame:contentView.bounds] autorelease];
        overlay.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [contentView addSubview:overlay positioned:NSWindowAbove relativeTo:nil];
        self.overlayView = overlay;
    }
    self.overlayView.frame = contentView.bounds;
}

- (void)updateButtons:(const QList<MacLiquidGlass::NativeButtonSpec>&)buttons
     segmentedControls:(const QList<MacLiquidGlass::NativeSegmentedSpec>&)segmentedControls
{
    [self ensureOverlay];
    applySpecsToOverlay(self.overlayView, self.buttonEntries, self.segmentedEntries, buttons, segmentedControls);
}

- (void)teardownRestoringWindow:(BOOL)restoreWindow
{
    for (PrismNativeButtonEntry* entry in [self.buttonEntries allValues]) {
        if (entry.hostView) {
            [entry.hostView clearAction];
            if (restoreWindow) {
                [entry.hostView removeFromSuperview];
            }
        }
    }
    [self.buttonEntries removeAllObjects];
    for (PrismSegmentedEntry* entry in [self.segmentedEntries allValues]) {
        if (restoreWindow && entry.segmentedControl) {
            [entry.segmentedControl removeFromSuperview];
        }
    }
    [self.segmentedEntries removeAllObjects];
    if (self.overlayView) {
        if (restoreWindow) {
            [self.overlayView removeFromSuperview];
        }
        self.overlayView = nil;
    }
    self.window = nil;
}

@end

@interface PrismSidebarWindowController : NSObject <NSToolbarDelegate, NSToolbarItemValidation> {
   @public
    MacLiquidGlass::ConsoleToolbarCallbacks consoleCallbacks;
}
@property (nonatomic, assign) NSWindow* window;
@property (nonatomic, retain) PrismPassthroughView* backdropView;
@property (nonatomic, retain) PrismPassthroughVisualEffectView* sidebarEffectView;
@property (nonatomic, retain) PrismPassthroughView* sidebarTintView;
@property (nonatomic, retain) PrismPassthroughVisualEffectView* contentEffectView;
@property (nonatomic, retain) PrismPassthroughView* contentTintView;
@property (nonatomic, retain) PrismPassthroughView* dividerView;

@property (nonatomic, retain) NSToolbar* toolbar;
@property (nonatomic, retain) NSTextField* titleField;
@property (nonatomic, retain) NSTextField* subtitleField;
@property (nonatomic, retain) PrismRightClickToolbarButton* startButton;
@property (nonatomic, retain) PrismSwiftGlassHostView* launchMenuBadge;
@property (nonatomic, retain) NSToolbarItem* killItem;
@property (nonatomic, retain) NSLayoutConstraint* sidebarSpacerConstraint;

@property (nonatomic, assign) BOOL isRunning;
@property (nonatomic, assign) BOOL canLaunch;
@property (nonatomic, assign) BOOL canRestart;

@property (nonatomic, assign) NSInteger leftSidebarWidth;
@property (nonatomic, assign) BOOL darkMode;
@property (nonatomic, assign) BOOL originalOpaque;
@property (nonatomic, retain) NSColor* originalBackgroundColor;
@property (nonatomic, assign) NSWindowStyleMask originalStyleMask;
@property (nonatomic, assign) NSWindowTitleVisibility originalTitleVisibility;
@property (nonatomic, assign) BOOL originalTitlebarTransparent;
@property (nonatomic, retain) NSToolbar* originalToolbar;
@property (nonatomic, assign) NSWindowToolbarStyle originalToolbarStyle;
@end

@implementation PrismSidebarWindowController

- (instancetype)initWithWindow:(NSWindow*)window leftSidebarWidth:(NSInteger)width darkMode:(BOOL)darkMode
{
    self = [super init];
    if (self) {
        _window = window;
        _leftSidebarWidth = width;
        _darkMode = darkMode;
        _canLaunch = YES;

        _originalOpaque = window.isOpaque;
        _originalBackgroundColor = [window.backgroundColor retain];
        _originalStyleMask = window.styleMask;
        _originalTitleVisibility = window.titleVisibility;
        _originalTitlebarTransparent = window.titlebarAppearsTransparent;
        _originalToolbar = [window.toolbar retain];
        _originalToolbarStyle = window.toolbarStyle;

        [self setupWindow];
        [self setupBackdrop];

        [[NSNotificationCenter defaultCenter] addObserver:self
                                                 selector:@selector(windowDidResize:)
                                                     name:NSWindowDidResizeNotification
                                                   object:window];
    }
    return self;
}

- (void)dealloc
{
    [self teardownRestoringWindow:NO];
    [_backdropView release];
    [_sidebarEffectView release];
    [_sidebarTintView release];
    [_contentEffectView release];
    [_contentTintView release];
    [_dividerView release];
    [_toolbar release];
    [_titleField release];
    [_subtitleField release];
    [_startButton release];
    [_launchMenuBadge release];
    [_killItem release];
    [_sidebarSpacerConstraint release];
    [_originalBackgroundColor release];
    [_originalToolbar release];
    [super dealloc];
}

- (void)windowDidResize:(NSNotification*)note
{
    (void)note;
    [self layoutBackdrop];
}

- (void)setupWindow
{
    NSWindow* window = self.window;
    if (!window) {
        return;
    }

    window.styleMask |= NSWindowStyleMaskFullSizeContentView;
    window.titlebarAppearsTransparent = YES;
    window.titleVisibility = NSWindowTitleHidden;
    window.titlebarSeparatorStyle = NSTitlebarSeparatorStyleNone;
    window.opaque = NO;
    window.backgroundColor = [NSColor clearColor];
    window.appearance = [NSAppearance appearanceNamed:self.darkMode ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
}

- (void)setupBackdrop
{
    NSWindow* window = self.window;
    NSView* contentView = window.contentView;
    NSView* superview = contentView.superview;
    if (!window || !contentView || !superview) {
        return;
    }

    PrismPassthroughView* backdrop = [[[PrismPassthroughView alloc] initWithFrame:contentView.frame] autorelease];
    backdrop.flippedCoords = YES;
    backdrop.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    backdrop.wantsLayer = YES;
    self.backdropView = backdrop;

    PrismPassthroughVisualEffectView* sideVfx = [[[PrismPassthroughVisualEffectView alloc] initWithFrame:NSZeroRect] autorelease];
    sideVfx.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    sideVfx.material = NSVisualEffectMaterialSidebar;
    sideVfx.state = NSVisualEffectStateActive;
    [backdrop addSubview:sideVfx];
    self.sidebarEffectView = sideVfx;

    PrismPassthroughView* sideTint = [[[PrismPassthroughView alloc] initWithFrame:NSZeroRect] autorelease];
    sideTint.wantsLayer = YES;
    sideTint.layer.backgroundColor = [NSColor colorWithSRGBRed:0.07 green:0.075 blue:0.09 alpha:0.38].CGColor;
    [backdrop addSubview:sideTint];
    self.sidebarTintView = sideTint;

    PrismPassthroughVisualEffectView* contentVfx = [[[PrismPassthroughVisualEffectView alloc] initWithFrame:NSZeroRect] autorelease];
    contentVfx.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    contentVfx.material = NSVisualEffectMaterialUnderWindowBackground;
    contentVfx.state = NSVisualEffectStateActive;
    [backdrop addSubview:contentVfx];
    self.contentEffectView = contentVfx;

    PrismPassthroughView* contentTint = [[[PrismPassthroughView alloc] initWithFrame:NSZeroRect] autorelease];
    contentTint.wantsLayer = YES;
    contentTint.layer.backgroundColor = [NSColor colorWithSRGBRed:0.105 green:0.105 blue:0.115 alpha:0.92].CGColor;
    [backdrop addSubview:contentTint];
    self.contentTintView = contentTint;

    PrismPassthroughView* divider = [[[PrismPassthroughView alloc] initWithFrame:NSZeroRect] autorelease];
    divider.wantsLayer = YES;
    divider.layer.backgroundColor = [NSColor colorWithWhite:1.0 alpha:0.09].CGColor;
    [backdrop addSubview:divider];
    self.dividerView = divider;

    [superview addSubview:backdrop positioned:NSWindowBelow relativeTo:contentView];
    [self layoutBackdrop];
}

- (void)layoutBackdrop
{
    NSWindow* window = self.window;
    NSView* contentView = window.contentView;
    if (!window || !contentView || !self.backdropView) {
        return;
    }

    self.backdropView.frame = contentView.frame;
    NSRect bounds = self.backdropView.bounds;
    CGFloat w = bounds.size.width;
    CGFloat h = bounds.size.height;
    CGFloat sideW = std::min<CGFloat>((CGFloat)self.leftSidebarWidth, w);
    CGFloat rightW = std::max<CGFloat>(0.0, w - sideW);

    NSRect leftRect = NSMakeRect(0, 0, sideW, h);
    NSRect rightRect = NSMakeRect(sideW, 0, rightW, h);

    self.sidebarEffectView.frame = leftRect;
    self.sidebarTintView.frame = leftRect;
    self.contentEffectView.frame = rightRect;
    self.contentTintView.frame = rightRect;
    self.dividerView.frame = NSMakeRect(sideW, 0, 1.0, h);

    if (self.sidebarSpacerConstraint) {
        self.sidebarSpacerConstraint.constant = std::max<CGFloat>(0.0, sideW - 80.0);
    }
}

- (void)configureConsoleToolbarWithCallbacks:(const MacLiquidGlass::ConsoleToolbarCallbacks&)cb
{
    consoleCallbacks = cb;
    NSWindow* window = self.window;
    if (!window) {
        return;
    }

    if (!self.toolbar) {
        NSToolbar* tb = [[[NSToolbar alloc] initWithIdentifier:@"PrismConsoleLiquidGlassToolbar"] autorelease];
        tb.delegate = self;
        tb.displayMode = NSToolbarDisplayModeIconOnly;
        tb.allowsUserCustomization = NO;
        tb.autosavesConfiguration = NO;
        tb.showsBaselineSeparator = NO;
        self.toolbar = tb;
    }

    if (self.startButton) {
        self.startButton.menuBridge = cb.launchMenu ? [[[PrismMenuBridge alloc] initWithQtMenu:cb.launchMenu] autorelease] : nil;
        if (cb.launchMenu && !self.startButton.launchContextMenu) {
            NSMenu* m = [[[NSMenu alloc] initWithTitle:@""] autorelease];
            m.autoenablesItems = NO;
            self.startButton.launchContextMenu = m;
        }
        if (self.startButton.launchContextMenu) {
            self.startButton.launchContextMenu.delegate = self.startButton.menuBridge;
        }
    }

    window.toolbar = self.toolbar;
    window.toolbarStyle = NSWindowToolbarStyleUnified;
}

- (NSArray<NSToolbarItemIdentifier>*)toolbarDefaultItemIdentifiers:(NSToolbar*)toolbar
{
    (void)toolbar;
    return @[
        kConsoleSidebarSpacer,
        kConsoleTitle,
        NSToolbarFlexibleSpaceItemIdentifier,
        kConsoleHelp,
        NSToolbarSpaceItemIdentifier,
        kConsoleStart,
        kConsoleKill,
    ];
}

- (NSArray<NSToolbarItemIdentifier>*)toolbarAllowedItemIdentifiers:(NSToolbar*)toolbar
{
    return [self toolbarDefaultItemIdentifiers:toolbar];
}

- (NSToolbarItem*)toolbar:(NSToolbar*)toolbar
    itemForItemIdentifier:(NSToolbarItemIdentifier)itemIdentifier
    willBeInsertedIntoToolbar:(BOOL)flag
{
    (void)toolbar;
    (void)flag;

    if ([itemIdentifier isEqualToString:kConsoleSidebarSpacer]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = NO;
        CGFloat w = std::max<CGFloat>(0.0, (CGFloat)self.leftSidebarWidth - 80.0);
        PrismPassthroughView* spacer = [[[PrismPassthroughView alloc] initWithFrame:NSMakeRect(0, 0, w, 1)] autorelease];
        spacer.translatesAutoresizingMaskIntoConstraints = NO;
        NSLayoutConstraint* wc = [spacer.widthAnchor constraintEqualToConstant:w];
        wc.active = YES;
        [spacer.heightAnchor constraintEqualToConstant:1.0].active = YES;
        self.sidebarSpacerConstraint = wc;
        item.view = spacer;
        return item;
    }

    if ([itemIdentifier isEqualToString:kConsoleTitle]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = NO;

        NSTextField* titleLbl = [NSTextField labelWithString:@""];
        titleLbl.font = [NSFont systemFontOfSize:13.5 weight:NSFontWeightSemibold];
        titleLbl.textColor = [NSColor colorWithSRGBRed:0.95 green:0.95 blue:0.97 alpha:1.0];
        titleLbl.lineBreakMode = NSLineBreakByTruncatingTail;
        self.titleField = titleLbl;

        NSTextField* subLbl = [NSTextField labelWithString:@""];
        subLbl.font = [NSFont systemFontOfSize:11.0 weight:NSFontWeightRegular];
        subLbl.textColor = [NSColor secondaryLabelColor];
        subLbl.lineBreakMode = NSLineBreakByTruncatingTail;
        self.subtitleField = subLbl;

        NSStackView* stack = [NSStackView stackViewWithViews:@[ titleLbl, subLbl ]];
        stack.orientation = NSUserInterfaceLayoutOrientationVertical;
        stack.alignment = NSLayoutAttributeLeading;
        stack.spacing = 0.0;
        stack.edgeInsets = NSEdgeInsetsMake(0.0, 12.0, 0.0, 0.0);

        item.view = stack;
        return item;
    }

    if ([itemIdentifier isEqualToString:kConsoleHelp]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.label = @"Help";
        item.toolTip = @"Help";
        item.image = symbolImage(@"questionmark.circle");
        item.target = self;
        item.action = @selector(handleConsoleHelp:);
        return item;
    }

    if ([itemIdentifier isEqualToString:kConsoleStart]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = NO;
        item.label = @"Launch";
        item.toolTip = @"Launch (Right-click for options)";

        NSView* container = [[[NSView alloc] initWithFrame:NSMakeRect(0, 0, 40, 38)] autorelease];
        container.translatesAutoresizingMaskIntoConstraints = NO;
        [container.widthAnchor constraintEqualToConstant:40.0].active = YES;
        [container.heightAnchor constraintEqualToConstant:38.0].active = YES;

        PrismRightClickToolbarButton* btn = [[[PrismRightClickToolbarButton alloc] initWithFrame:NSMakeRect(0, 4, 34, 34)] autorelease];
        [btn setButtonType:NSButtonTypeMomentaryPushIn];
        btn.bordered = YES;
        btn.title = @"";
        btn.imagePosition = NSImageOnly;
        btn.controlSize = NSControlSizeLarge;
        btn.focusRingType = NSFocusRingTypeNone;
        btn.image = symbolImage(@"play.fill");
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 260000
        if (prismUseLiquidGlass()) {
            if (@available(macOS 26.0, *)) {
                btn.bezelStyle = NSBezelStyleGlass;
                btn.borderShape = NSControlBorderShapeCircle;
                btn.tintProminence = NSTintProminencePrimary;
                btn.bezelColor = [NSColor colorWithSRGBRed:0.573 green:0.890 blue:0.345 alpha:1.0];
            }
        } else
#endif
        {
            btn.bordered = NO;
            btn.wantsLayer = YES;
            btn.layer.cornerRadius = 17.0;
            btn.layer.masksToBounds = YES;
            btn.layer.backgroundColor = [NSColor colorWithSRGBRed:0.573 green:0.890 blue:0.345 alpha:0.92].CGColor;
            btn.layer.borderWidth = 0.75;
            btn.layer.borderColor = [NSColor colorWithWhite:1.0 alpha:0.26].CGColor;
            btn.contentTintColor = [NSColor colorWithSRGBRed:0.078 green:0.094 blue:0.063 alpha:1.0];
        }
        [container addSubview:btn];

        btn.target = btn;
        btn.action = @selector(handleLeftClick:);
        btn->onLeftClick = [self] {
            if (self.isRunning) {
                if (consoleCallbacks.onRestart) {
                    consoleCallbacks.onRestart();
                }
            } else {
                if (consoleCallbacks.onLaunch) {
                    consoleCallbacks.onLaunch();
                }
            }
        };
        if (consoleCallbacks.launchMenu) {
            btn.menuBridge = [[[PrismMenuBridge alloc] initWithQtMenu:consoleCallbacks.launchMenu] autorelease];
            NSMenu* m = [[[NSMenu alloc] initWithTitle:@""] autorelease];
            m.autoenablesItems = NO;
            m.delegate = btn.menuBridge;
            btn.launchContextMenu = m;
        }
        self.startButton = btn;

        PrismSwiftGlassHostView* badge = [[[PrismSwiftGlassHostView alloc] initWithFrame:NSMakeRect(22, 0, 18, 18)] autorelease];
        badge.toolTip = @"Launch options";
        __block PrismSidebarWindowController* blockSelf = self;
        [badge configureWithKind:PrismSwiftGlassKindCircle
                           title:@""
                      symbolName:@"chevron.down"
                     customImage:nil
                       tintColor:nil
                      glyphColor:[NSColor whiteColor]
                         enabled:YES
                          action:^{
                              [blockSelf openLaunchOptionsMenu];
                          }];
        [container addSubview:badge positioned:NSWindowAbove relativeTo:btn];
        self.launchMenuBadge = badge;

        item.view = container;
        return item;
    }

    if ([itemIdentifier isEqualToString:kConsoleKill]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.label = @"Kill";
        item.toolTip = @"Kill the running instance";
        item.image = createKillHexTemplateImage();
        item.target = self;
        item.action = @selector(handleConsoleKill:);
        self.killItem = item;
        return item;
    }

    return nil;
}

- (BOOL)validateToolbarItem:(NSToolbarItem*)item
{
    if ([item.itemIdentifier isEqualToString:kConsoleKill]) {
        return self.isRunning;
    }
    return YES;
}

- (void)handleConsoleHelp:(id)sender
{
    (void)sender;
    if (consoleCallbacks.onHelp) {
        consoleCallbacks.onHelp();
    }
}

- (void)handleConsoleKill:(id)sender
{
    (void)sender;
    if (consoleCallbacks.onKill) {
        consoleCallbacks.onKill();
    }
}

- (void)openLaunchOptionsMenu
{
    PrismRightClickToolbarButton* startBtn = self.startButton;
    if (startBtn && startBtn.launchContextMenu && startBtn.menuBridge) {
        [startBtn.menuBridge menuNeedsUpdate:startBtn.launchContextMenu];
        [startBtn.launchContextMenu popUpMenuPositioningItem:nil
                                                  atLocation:NSMakePoint(0, -4)
                                                      inView:(startBtn.superview ? startBtn.superview : startBtn)];
    }
}

- (void)updateConsoleInstanceName:(NSString*)instanceName
                         pageName:(NSString*)pageName
                          running:(BOOL)running
                        canLaunch:(BOOL)canLaunch
                       canRestart:(BOOL)canRestart
{
    self.isRunning = running;
    self.canLaunch = canLaunch;
    self.canRestart = canRestart;

    if (self.titleField && instanceName) {
        self.titleField.stringValue = instanceName;
        [self.titleField sizeToFit];
    }
    if (self.subtitleField) {
        self.subtitleField.stringValue = pageName ? pageName : @"";
        self.subtitleField.hidden = (pageName.length == 0);
        [self.subtitleField sizeToFit];
    }
    if (self.startButton) {
        self.startButton.image = symbolImage(running ? @"arrow.clockwise" : @"play.fill");
        const BOOL startEnabled = running ? canRestart : canLaunch;
        self.startButton.enabled = startEnabled;
        if (!prismUseLiquidGlass() && self.startButton.layer) {
            self.startButton.layer.opacity = startEnabled ? 1.0f : 0.45f;
        }
        self.startButton.toolTip = running ? @"Restart the running instance" : @"Launch (Right-click for options)";
    }
    if (self.launchMenuBadge) {
        __block PrismSidebarWindowController* blockSelf = self;
        [self.launchMenuBadge configureWithKind:PrismSwiftGlassKindCircle
                                          title:@""
                                     symbolName:@"chevron.down"
                                    customImage:nil
                                      tintColor:nil
                                     glyphColor:[NSColor whiteColor]
                                        enabled:canLaunch
                                         action:^{
                                             [blockSelf openLaunchOptionsMenu];
                                         }];
    }
    if (self.toolbar) {
        [self.toolbar validateVisibleItems];
    }
}

- (void)teardownRestoringWindow:(BOOL)restoreWindow
{
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    if (self.launchMenuBadge) {
        [self.launchMenuBadge clearAction];
    }
    if (self.toolbar) {
        self.toolbar.delegate = nil;
    }
    if (self.startButton) {
        self.startButton->onLeftClick = nullptr;
        self.startButton.target = nil;
        self.startButton.action = nil;
    }
    if (self.backdropView) {
        if (restoreWindow) {
            [self.backdropView removeFromSuperview];
        }
        self.backdropView = nil;
    }
    NSWindow* window = self.window;
    if (restoreWindow && window) {
        window.toolbar = self.originalToolbar;
        window.toolbarStyle = self.originalToolbarStyle;
        window.opaque = self.originalOpaque;
        if (self.originalBackgroundColor) {
            window.backgroundColor = self.originalBackgroundColor;
        }
        window.styleMask = self.originalStyleMask;
        window.titleVisibility = self.originalTitleVisibility;
        window.titlebarAppearsTransparent = self.originalTitlebarTransparent;
        window.appearance = nil;
    }
    self.window = nil;
}

@end

@interface PrismMainWindowGlassController : NSObject <NSToolbarDelegate, NSToolbarItemValidation> {
   @public
    MacLiquidGlass::ToolbarCallbacks callbacks;
}
@property (nonatomic, assign) NSWindow* window;
@property (nonatomic, retain) PrismPassthroughView* backdropView;
@property (nonatomic, retain) PrismPassthroughVisualEffectView* leftEffectView;
@property (nonatomic, retain) PrismPassthroughView* leftTintView;
@property (nonatomic, retain) PrismPassthroughVisualEffectView* rightEffectView;
@property (nonatomic, retain) PrismPassthroughView* rightTintView;
@property (nonatomic, retain) PrismPassthroughView* dividerView;
@property (nonatomic, retain) PrismInteractiveOverlayView* overlayView;
@property (nonatomic, retain) NSMutableDictionary<NSString*, PrismNativeButtonEntry*>* buttonEntries;

@property (nonatomic, retain) NSToolbar* toolbar;
@property (nonatomic, retain) NSToolbarItem* newsItem;
@property (nonatomic, retain) NSToolbarItem* updateItem;
@property (nonatomic, retain) NSToolbarItem* catItem;
@property (nonatomic, retain) NSLayoutConstraint* spacerWidthConstraint;
@property (nonatomic, retain) PrismMenuBridge* helpBridge;
@property (nonatomic, retain) PrismMenuBridge* foldersBridge;

@property (nonatomic, assign) BOOL updateVisible;
@property (nonatomic, assign) BOOL updateEnabled;
@property (nonatomic, assign) BOOL catVisible;
@property (nonatomic, assign) BOOL catChecked;

@property (nonatomic, assign) NSInteger sidebarWidth;
@property (nonatomic, assign) BOOL darkMode;
@property (nonatomic, assign) BOOL originalOpaque;
@property (nonatomic, retain) NSColor* originalBackgroundColor;
@property (nonatomic, assign) NSWindowStyleMask originalStyleMask;
@property (nonatomic, assign) NSWindowTitleVisibility originalTitleVisibility;
@property (nonatomic, assign) BOOL originalTitlebarTransparent;
@property (nonatomic, retain) NSToolbar* originalToolbar;
@property (nonatomic, assign) NSWindowToolbarStyle originalToolbarStyle;
@end

@implementation PrismMainWindowGlassController

- (instancetype)initWithWindow:(NSWindow*)window sidebarWidth:(NSInteger)sidebarWidth darkMode:(BOOL)darkMode
{
    self = [super init];
    if (self) {
        _window = window;
        _sidebarWidth = sidebarWidth;
        _darkMode = darkMode;
        _buttonEntries = [[NSMutableDictionary alloc] init];
        _updateVisible = YES;
        _updateEnabled = YES;
        _catVisible = YES;
        _catChecked = NO;

        _originalOpaque = window.isOpaque;
        _originalBackgroundColor = [window.backgroundColor retain];
        _originalStyleMask = window.styleMask;
        _originalTitleVisibility = window.titleVisibility;
        _originalTitlebarTransparent = window.titlebarAppearsTransparent;
        _originalToolbar = [window.toolbar retain];
        _originalToolbarStyle = window.toolbarStyle;

        [self setupWindow];
        [self setupBackdropAndOverlay];

        NSNotificationCenter* nc = [NSNotificationCenter defaultCenter];
        [nc addObserver:self selector:@selector(windowDidResize:) name:NSWindowDidResizeNotification object:window];
    }
    return self;
}

- (void)dealloc
{
    [self teardownRestoringWindow:NO];
    [_backdropView release];
    [_leftEffectView release];
    [_leftTintView release];
    [_rightEffectView release];
    [_rightTintView release];
    [_dividerView release];
    [_overlayView release];
    [_buttonEntries release];
    [_toolbar release];
    [_newsItem release];
    [_updateItem release];
    [_catItem release];
    [_spacerWidthConstraint release];
    [_helpBridge release];
    [_foldersBridge release];
    [_originalBackgroundColor release];
    [_originalToolbar release];
    [super dealloc];
}

- (void)windowDidResize:(NSNotification*)note
{
    (void)note;
    [self layoutBackdrop];
}

- (void)setupWindow
{
    NSWindow* window = self.window;
    if (!window) {
        return;
    }

    window.styleMask |= NSWindowStyleMaskFullSizeContentView;
    window.titlebarAppearsTransparent = YES;
    window.titleVisibility = NSWindowTitleHidden;
    window.titlebarSeparatorStyle = NSTitlebarSeparatorStyleNone;
    window.opaque = NO;
    window.backgroundColor = [NSColor clearColor];
    window.movableByWindowBackground = NO;
    window.appearance = [NSAppearance appearanceNamed:self.darkMode ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
}

- (void)setupBackdropAndOverlay
{
    NSWindow* window = self.window;
    NSView* contentView = window.contentView;
    NSView* superview = contentView.superview;
    if (!window || !contentView || !superview) {
        return;
    }

    PrismPassthroughView* backdrop = [[[PrismPassthroughView alloc] initWithFrame:contentView.frame] autorelease];
    backdrop.flippedCoords = YES;
    backdrop.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    backdrop.wantsLayer = YES;
    self.backdropView = backdrop;

    // Left main pane: deep charcoal translucent glass
    PrismPassthroughVisualEffectView* leftEffect = [[[PrismPassthroughVisualEffectView alloc] initWithFrame:NSZeroRect] autorelease];
    leftEffect.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    leftEffect.material = NSVisualEffectMaterialUnderWindowBackground;
    leftEffect.state = NSVisualEffectStateActive;
    [backdrop addSubview:leftEffect];
    self.leftEffectView = leftEffect;

    PrismPassthroughView* leftTint = [[[PrismPassthroughView alloc] initWithFrame:NSZeroRect] autorelease];
    leftTint.wantsLayer = YES;
    leftTint.layer.backgroundColor = [NSColor colorWithSRGBRed:0.105 green:0.105 blue:0.115 alpha:0.90].CGColor;
    [backdrop addSubview:leftTint];
    self.leftTintView = leftTint;

    // Right inspector sidebar: vibrant frosted Liquid Glass
    PrismPassthroughVisualEffectView* rightEffect = [[[PrismPassthroughVisualEffectView alloc] initWithFrame:NSZeroRect] autorelease];
    rightEffect.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    rightEffect.material = NSVisualEffectMaterialHUDWindow;
    rightEffect.state = NSVisualEffectStateActive;
    [backdrop addSubview:rightEffect];
    self.rightEffectView = rightEffect;

    PrismPassthroughView* rightTint = [[[PrismPassthroughView alloc] initWithFrame:NSZeroRect] autorelease];
    rightTint.wantsLayer = YES;
    rightTint.layer.backgroundColor = [NSColor colorWithSRGBRed:0.05 green:0.065 blue:0.095 alpha:0.46].CGColor;
    [backdrop addSubview:rightTint];
    self.rightTintView = rightTint;

    // Subtle 1px hairline divider between panes
    PrismPassthroughView* divider = [[[PrismPassthroughView alloc] initWithFrame:NSZeroRect] autorelease];
    divider.wantsLayer = YES;
    divider.layer.backgroundColor = [NSColor colorWithWhite:1.0 alpha:0.09].CGColor;
    [backdrop addSubview:divider];
    self.dividerView = divider;

    [superview addSubview:backdrop positioned:NSWindowBelow relativeTo:contentView];

    PrismInteractiveOverlayView* overlay = [[[PrismInteractiveOverlayView alloc] initWithFrame:contentView.bounds] autorelease];
    overlay.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [contentView addSubview:overlay positioned:NSWindowAbove relativeTo:nil];
    self.overlayView = overlay;

    [self layoutBackdrop];
}

- (void)setupToolbarWithCallbacks:(const MacLiquidGlass::ToolbarCallbacks&)cb
{
    callbacks = cb;
    NSWindow* window = self.window;
    if (!window) {
        return;
    }

    if (self.toolbar) {
        self.helpBridge = [[[PrismMenuBridge alloc] initWithQtMenu:cb.helpMenu] autorelease];
        self.foldersBridge = [[[PrismMenuBridge alloc] initWithQtMenu:cb.foldersMenu] autorelease];
        window.toolbar = self.toolbar;
        window.toolbarStyle = NSWindowToolbarStyleUnified;
        return;
    }

    self.helpBridge = [[[PrismMenuBridge alloc] initWithQtMenu:cb.helpMenu] autorelease];
    self.foldersBridge = [[[PrismMenuBridge alloc] initWithQtMenu:cb.foldersMenu] autorelease];

    NSToolbar* tb = [[[NSToolbar alloc] initWithIdentifier:@"PrismLiquidGlassToolbar"] autorelease];
    tb.delegate = self;
    tb.displayMode = NSToolbarDisplayModeIconOnly;
    tb.allowsUserCustomization = NO;
    tb.autosavesConfiguration = NO;
    tb.showsBaselineSeparator = NO;
    self.toolbar = tb;

    window.toolbar = tb;
    window.toolbarStyle = NSWindowToolbarStyleUnified;
}

- (NSArray<NSToolbarItemIdentifier>*)toolbarDefaultItemIdentifiers:(NSToolbar*)toolbar
{
    (void)toolbar;
    return @[
        kItemNews,
        NSToolbarFlexibleSpaceItemIdentifier,
        kItemHelp,
        NSToolbarSpaceItemIdentifier,
        kItemFolders,
        NSToolbarSpaceItemIdentifier,
        kItemSettings,
        kItemUpdate,
        kItemCat,
        NSToolbarSpaceItemIdentifier,
        kItemAdd,
        kItemInspectorSpacer,
    ];
}

- (NSArray<NSToolbarItemIdentifier>*)toolbarAllowedItemIdentifiers:(NSToolbar*)toolbar
{
    return [self toolbarDefaultItemIdentifiers:toolbar];
}

- (NSToolbarItem*)toolbar:(NSToolbar*)toolbar
    itemForItemIdentifier:(NSToolbarItemIdentifier)itemIdentifier
    willBeInsertedIntoToolbar:(BOOL)flag
{
    (void)toolbar;
    (void)flag;

    if ([itemIdentifier isEqualToString:kItemNews]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.label = @"News";
        item.toolTip = @"News";
        item.image = symbolImage(@"newspaper");
        item.target = self;
        item.action = @selector(handleNews:);
        self.newsItem = item;
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemHelp]) {
        NSMenuToolbarItem* item = [[[NSMenuToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.showsIndicator = YES;
        item.label = @"Help";
        item.toolTip = @"Help";
        item.image = symbolImage(@"questionmark.circle");
        NSMenu* menu = [[[NSMenu alloc] initWithTitle:@"Help"] autorelease];
        menu.autoenablesItems = NO;
        menu.delegate = self.helpBridge;
        item.menu = menu;
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemFolders]) {
        NSMenuToolbarItem* item = [[[NSMenuToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.showsIndicator = YES;
        item.label = @"Folders";
        item.toolTip = @"Folders";
        item.image = symbolImage(@"folder");
        NSMenu* menu = [[[NSMenu alloc] initWithTitle:@"Folders"] autorelease];
        menu.autoenablesItems = NO;
        menu.delegate = self.foldersBridge;
        item.menu = menu;
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemSettings]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.label = @"Settings";
        item.toolTip = @"Settings";
        item.image = symbolImage(@"slider.horizontal.3");
        item.target = self;
        item.action = @selector(handleSettings:);
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemUpdate]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.label = @"Update";
        item.toolTip = @"Check for updates";
        item.image = symbolImage(@"icloud.and.arrow.down");
        item.target = self;
        item.action = @selector(handleUpdate:);
        if (@available(macOS 15.0, *)) {
            item.hidden = !self.updateVisible;
        }
        self.updateItem = item;
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemCat]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = YES;
        item.label = @"Cat";
        item.toolTip = @"Toggle cat";
        item.image = self.catChecked
                         ? tintedSymbolImage(@"cat", [NSColor colorWithSRGBRed:0.573 green:0.890 blue:0.345 alpha:1.0], @"pawprint.fill")
                         : symbolImage(@"cat", @"pawprint.fill");
        item.target = self;
        item.action = @selector(handleCat:);
        if (@available(macOS 15.0, *)) {
            item.hidden = !self.catVisible;
        }
        self.catItem = item;
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemAdd]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.label = @"Add Instance";
        item.toolTip = @"Add Instance";
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 260000
        if (prismUseLiquidGlass()) {
            if (@available(macOS 26.0, *)) {
                item.bordered = YES;
                item.image = createAddHexTemplateImage();
                item.target = self;
                item.action = @selector(handleAdd:);
                item.style = NSToolbarItemStyleProminent;
                item.backgroundTintColor = [NSColor colorWithSRGBRed:0.573 green:0.890 blue:0.345 alpha:1.0];
                return item;
            }
        }
#endif
        item.bordered = NO;
        NSButton* addBtn = [[[NSButton alloc] initWithFrame:NSMakeRect(0, 0, 30, 30)] autorelease];
        [addBtn setButtonType:NSButtonTypeMomentaryPushIn];
        addBtn.bordered = NO;
        addBtn.title = @"";
        addBtn.imagePosition = NSImageOnly;
        addBtn.focusRingType = NSFocusRingTypeNone;
        addBtn.image = createAddHexTemplateImage();
        addBtn.contentTintColor = [NSColor colorWithSRGBRed:0.078 green:0.094 blue:0.063 alpha:1.0];
        addBtn.wantsLayer = YES;
        addBtn.layer.cornerRadius = 15.0;
        addBtn.layer.masksToBounds = YES;
        addBtn.layer.backgroundColor = [NSColor colorWithSRGBRed:0.573 green:0.890 blue:0.345 alpha:0.92].CGColor;
        addBtn.layer.borderWidth = 0.75;
        addBtn.layer.borderColor = [NSColor colorWithWhite:1.0 alpha:0.26].CGColor;
        addBtn.translatesAutoresizingMaskIntoConstraints = NO;
        [addBtn.widthAnchor constraintEqualToConstant:30.0].active = YES;
        [addBtn.heightAnchor constraintEqualToConstant:30.0].active = YES;
        addBtn.target = self;
        addBtn.action = @selector(handleAdd:);
        item.view = addBtn;
        return item;
    }

    if ([itemIdentifier isEqualToString:kItemInspectorSpacer]) {
        NSToolbarItem* item = [[[NSToolbarItem alloc] initWithItemIdentifier:itemIdentifier] autorelease];
        item.bordered = NO;
        CGFloat spacerW = std::max<CGFloat>(0.0, (CGFloat)self.sidebarWidth + 6.0);
        PrismPassthroughView* spacer = [[[PrismPassthroughView alloc] initWithFrame:NSMakeRect(0, 0, spacerW, 1)] autorelease];
        spacer.translatesAutoresizingMaskIntoConstraints = NO;
        NSLayoutConstraint* wc = [spacer.widthAnchor constraintEqualToConstant:spacerW];
        wc.active = YES;
        [spacer.heightAnchor constraintEqualToConstant:1.0].active = YES;
        self.spacerWidthConstraint = wc;
        item.view = spacer;
        return item;
    }

    return nil;
}

- (BOOL)validateToolbarItem:(NSToolbarItem*)item
{
    if ([item.itemIdentifier isEqualToString:kItemUpdate]) {
        return self.updateEnabled;
    }
    return YES;
}

- (void)handleNews:(id)sender
{
    (void)sender;
    if (callbacks.onNews) {
        callbacks.onNews();
    }
}

- (void)handleSettings:(id)sender
{
    (void)sender;
    if (callbacks.onSettings) {
        callbacks.onSettings();
    }
}

- (void)handleUpdate:(id)sender
{
    (void)sender;
    if (callbacks.onUpdate) {
        callbacks.onUpdate();
    }
}

- (void)handleCat:(id)sender
{
    (void)sender;
    self.catChecked = !self.catChecked;
    [self refreshToolbarState];
    if (callbacks.onCatToggled) {
        callbacks.onCatToggled(self.catChecked);
    }
}

- (void)handleAdd:(id)sender
{
    (void)sender;
    if (callbacks.onAddInstance) {
        callbacks.onAddInstance();
    }
}

- (void)setLegacyToolbarItem:(NSToolbarItemIdentifier)identifier visible:(BOOL)visible anchorIndex:(NSInteger)anchorIdx
{
    if (!self.toolbar) {
        return;
    }
    NSInteger existingIdx = NSNotFound;
    for (NSUInteger i = 0; i < self.toolbar.items.count; ++i) {
        if ([self.toolbar.items[i].itemIdentifier isEqualToString:identifier]) {
            existingIdx = (NSInteger)i;
            break;
        }
    }
    if (visible && existingIdx == NSNotFound) {
        NSInteger insertAt = std::min<NSInteger>(anchorIdx, (NSInteger)self.toolbar.items.count);
        [self.toolbar insertItemWithItemIdentifier:identifier atIndex:insertAt];
    } else if (!visible && existingIdx != NSNotFound) {
        [self.toolbar removeItemAtIndex:existingIdx];
    }
}

- (void)refreshToolbarState
{
    if (@available(macOS 15.0, *)) {
        if (self.updateItem) {
            self.updateItem.hidden = !self.updateVisible;
        }
        if (self.catItem) {
            self.catItem.hidden = !self.catVisible;
        }
    } else {
        [self setLegacyToolbarItem:kItemUpdate visible:self.updateVisible anchorIndex:7];
        [self setLegacyToolbarItem:kItemCat visible:self.catVisible anchorIndex:(self.updateVisible ? 8 : 7)];
    }
    if (self.catItem) {
        self.catItem.image = self.catChecked
                                 ? tintedSymbolImage(@"cat", [NSColor colorWithSRGBRed:0.573 green:0.890 blue:0.345 alpha:1.0], @"pawprint.fill")
                                 : symbolImage(@"cat", @"pawprint.fill");
    }
    if (self.toolbar) {
        [self.toolbar validateVisibleItems];
    }
}

- (void)layoutBackdrop
{
    NSWindow* window = self.window;
    NSView* contentView = window.contentView;
    if (!window || !contentView || !self.backdropView) {
        return;
    }

    self.backdropView.frame = contentView.frame;
    if (self.overlayView) {
        self.overlayView.frame = contentView.bounds;
    }
    NSRect bounds = self.backdropView.bounds;
    CGFloat w = bounds.size.width;
    CGFloat h = bounds.size.height;
    CGFloat sidebarW = std::min<CGFloat>((CGFloat)self.sidebarWidth, w);
    CGFloat leftW = std::max<CGFloat>(0.0, w - sidebarW);

    NSRect leftRect = NSMakeRect(0, 0, leftW, h);
    NSRect rightRect = NSMakeRect(leftW, 0, sidebarW, h);

    self.leftEffectView.frame = leftRect;
    self.leftTintView.frame = leftRect;
    self.rightEffectView.frame = rightRect;
    self.rightTintView.frame = rightRect;
    self.dividerView.frame = NSMakeRect(leftW, 0, 1.0, h);

    if (self.spacerWidthConstraint) {
        self.spacerWidthConstraint.constant = std::max<CGFloat>(0.0, sidebarW + 6.0);
    }
}

- (void)updateNativeButtons:(const QList<MacLiquidGlass::NativeButtonSpec>&)buttons
{
    applySpecsToOverlay(self.overlayView, self.buttonEntries, nil, buttons, {});
}

- (void)teardownRestoringWindow:(BOOL)restoreWindow
{
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    if (self.toolbar) {
        self.toolbar.delegate = nil;
    }
    if (self.backdropView) {
        if (restoreWindow) {
            [self.backdropView removeFromSuperview];
        }
        self.backdropView = nil;
    }
    for (PrismNativeButtonEntry* entry in [self.buttonEntries allValues]) {
        if (entry.hostView) {
            [entry.hostView clearAction];
            if (restoreWindow) {
                [entry.hostView removeFromSuperview];
            }
        }
    }
    [self.buttonEntries removeAllObjects];
    if (self.overlayView) {
        if (restoreWindow) {
            [self.overlayView removeFromSuperview];
        }
        self.overlayView = nil;
    }

    NSWindow* window = self.window;
    if (restoreWindow && window) {
        window.toolbar = self.originalToolbar;
        window.toolbarStyle = self.originalToolbarStyle;
        window.opaque = self.originalOpaque;
        if (self.originalBackgroundColor) {
            window.backgroundColor = self.originalBackgroundColor;
        }
        window.styleMask = self.originalStyleMask;
        window.titleVisibility = self.originalTitleVisibility;
        window.titlebarAppearsTransparent = self.originalTitlebarTransparent;
        window.appearance = nil;
    }
    self.window = nil;
}

@end

namespace MacLiquidGlass {

bool isAvailable()
{
    return true;
}

void applyMainWindowGlass(QWidget* window, int sidebarWidth, bool darkMode)
{
    if (!window) {
        return;
    }

    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismMainWindowGlassController* existing = objc_getAssociatedObject(nsWindow, kPrismGlassControllerKey);
    if (existing) {
        existing.sidebarWidth = sidebarWidth;
        existing.darkMode = darkMode;
        [existing setupWindow];
        [existing layoutBackdrop];
        return;
    }

    PrismMainWindowGlassController* controller = [[[PrismMainWindowGlassController alloc] initWithWindow:nsWindow
                                                                                            sidebarWidth:sidebarWidth
                                                                                                darkMode:darkMode] autorelease];
    objc_setAssociatedObject(nsWindow, kPrismGlassControllerKey, controller, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

void configureMainWindowToolbar(QWidget* window, const ToolbarCallbacks& callbacks)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismMainWindowGlassController* controller = objc_getAssociatedObject(nsWindow, kPrismGlassControllerKey);
    if (!controller) {
        return;
    }
    [controller setupToolbarWithCallbacks:callbacks];
}

void updateToolbarState(QWidget* window,
                        bool updateVisible,
                        bool updateEnabled,
                        bool catVisible,
                        bool catChecked,
                        const QString& newsTooltip)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismMainWindowGlassController* controller = objc_getAssociatedObject(nsWindow, kPrismGlassControllerKey);
    if (!controller) {
        return;
    }

    controller.updateVisible = updateVisible;
    controller.updateEnabled = updateEnabled;
    controller.catVisible = catVisible;
    controller.catChecked = catChecked;
    if (controller.newsItem && !newsTooltip.isEmpty()) {
        controller.newsItem.toolTip = newsTooltip.toNSString();
    }
    [controller refreshToolbarState];
}

void updateMainWindowLayout(QWidget* window, int sidebarWidth, const QList<NativeButtonSpec>& buttons)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismMainWindowGlassController* controller = objc_getAssociatedObject(nsWindow, kPrismGlassControllerKey);
    if (!controller) {
        return;
    }

    controller.sidebarWidth = sidebarWidth;
    [controller layoutBackdrop];
    [controller updateNativeButtons:buttons];
}

void removeMainWindowGlass(QWidget* window)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismMainWindowGlassController* controller = objc_getAssociatedObject(nsWindow, kPrismGlassControllerKey);
    if (controller) {
        [controller teardownRestoringWindow:YES];
        objc_setAssociatedObject(nsWindow, kPrismGlassControllerKey, nil, OBJC_ASSOCIATION_ASSIGN);
    }
}

void applySidebarWindowGlass(QWidget* window, int leftSidebarWidth, bool darkMode)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismSidebarWindowController* existing = objc_getAssociatedObject(nsWindow, kPrismSidebarControllerKey);
    if (existing) {
        existing.leftSidebarWidth = leftSidebarWidth;
        existing.darkMode = darkMode;
        [existing setupWindow];
        [existing layoutBackdrop];
        return;
    }

    PrismSidebarWindowController* controller = [[[PrismSidebarWindowController alloc] initWithWindow:nsWindow
                                                                                    leftSidebarWidth:leftSidebarWidth
                                                                                            darkMode:darkMode] autorelease];
    objc_setAssociatedObject(nsWindow, kPrismSidebarControllerKey, controller, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

void updateSidebarWindowWidth(QWidget* window, int leftSidebarWidth)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismSidebarWindowController* controller = objc_getAssociatedObject(nsWindow, kPrismSidebarControllerKey);
    if (controller) {
        controller.leftSidebarWidth = leftSidebarWidth;
        [controller layoutBackdrop];
    }
}

void removeSidebarWindowGlass(QWidget* window)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismSidebarWindowController* controller = objc_getAssociatedObject(nsWindow, kPrismSidebarControllerKey);
    if (controller) {
        [controller teardownRestoringWindow:YES];
        objc_setAssociatedObject(nsWindow, kPrismSidebarControllerKey, nil, OBJC_ASSOCIATION_ASSIGN);
    }
}

void configureConsoleWindowToolbar(QWidget* window, const ConsoleToolbarCallbacks& callbacks)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismSidebarWindowController* controller = objc_getAssociatedObject(nsWindow, kPrismSidebarControllerKey);
    if (controller) {
        [controller configureConsoleToolbarWithCallbacks:callbacks];
    }
}

void updateConsoleToolbarState(QWidget* window,
                               const QString& instanceName,
                               const QString& pageName,
                               bool running,
                               bool canLaunch,
                               bool canRestart)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismSidebarWindowController* controller = objc_getAssociatedObject(nsWindow, kPrismSidebarControllerKey);
    if (controller) {
        [controller updateConsoleInstanceName:instanceName.toNSString()
                                     pageName:pageName.toNSString()
                                      running:running ? YES : NO
                                    canLaunch:canLaunch ? YES : NO
                                   canRestart:canRestart ? YES : NO];
    }
}

void applyDialogGlass(QWidget* window, bool darkMode)
{
    if (!window) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow || (nsWindow.styleMask & NSWindowStyleMaskTitled) == 0) {
        return;
    }
    if (isLiquidGlassManagedWindow((__bridge void*)nsWindow)) {
        return;
    }
    nsWindow.titlebarAppearsTransparent = YES;
    nsWindow.appearance = [NSAppearance appearanceNamed:darkMode ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
    nsWindow.backgroundColor = [NSColor colorWithSRGBRed:0.11 green:0.11 blue:0.12 alpha:1.0];
}

void updateWindowGlassControls(QWidget* topWindow,
                               const QList<NativeButtonSpec>& buttons,
                               const QList<NativeSegmentedSpec>& segmentedControls)
{
    if (!topWindow) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(topWindow->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismWindowOverlayController* controller = objc_getAssociatedObject(nsWindow, kPrismWindowOverlayKey);
    if (!controller) {
        controller = [[[PrismWindowOverlayController alloc] initWithWindow:nsWindow] autorelease];
        objc_setAssociatedObject(nsWindow, kPrismWindowOverlayKey, controller, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    [controller updateButtons:buttons segmentedControls:segmentedControls];
}

void updateWindowGlassButtons(QWidget* topWindow, const QList<NativeButtonSpec>& buttons)
{
    updateWindowGlassControls(topWindow, buttons, {});
}

void removeWindowGlassButtons(QWidget* topWindow)
{
    if (!topWindow) {
        return;
    }
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(topWindow->winId());
    NSWindow* nsWindow = [nsView window];
    if (!nsWindow) {
        return;
    }

    PrismWindowOverlayController* controller = objc_getAssociatedObject(nsWindow, kPrismWindowOverlayKey);
    if (controller) {
        [controller teardownRestoringWindow:YES];
        objc_setAssociatedObject(nsWindow, kPrismWindowOverlayKey, nil, OBJC_ASSOCIATION_ASSIGN);
    }
}

bool isLiquidGlassManagedWindow(void* nsWindowPtr)
{
    if (!nsWindowPtr) {
        return false;
    }
    NSWindow* nsWindow = (__bridge NSWindow*)nsWindowPtr;
    return objc_getAssociatedObject(nsWindow, kPrismGlassControllerKey) != nil ||
           objc_getAssociatedObject(nsWindow, kPrismSidebarControllerKey) != nil;
}

}  // namespace MacLiquidGlass
