#import <AppKit/AppKit.h>

#include "ui/Graphics.h"

namespace chess::ui {
namespace {
NSTextField* field = nil;
id keyMonitor = nil;

NSString* nativeString(const std::u32string& value) {
    const auto bytes = sf::String(value).toUtf8();
    return [[[NSString alloc] initWithBytes:bytes.data() length:bytes.size() encoding:NSUTF8StringEncoding] autorelease];
}
}

bool UpdateMacTextField(sf::WindowHandle handle, sf::Vector2u renderSize, Rectangle bounds, float textSize, std::u32string& value,
    bool (*acceptsCharacter)(char32_t), std::size_t maxLength) {
    @autoreleasepool {
        auto* window = static_cast<NSWindow*>(handle);
        NSView* content = window.contentView;
        if (!content || renderSize.x == 0 || renderSize.y == 0) return false;
        if (!field) {
            field = [[NSTextField alloc] initWithFrame:NSZeroRect];
            field.stringValue = nativeString(value);
            field.bordered = NO;
            field.drawsBackground = NO;
            field.focusRingType = NSFocusRingTypeNone;
            field.textColor = [NSColor colorWithSRGBRed:1 green:225.0 / 255 blue:53.0 / 255 alpha:1];
            field.cell.usesSingleLineMode = YES;
            field.placeholderAttributedString = [[[NSAttributedString alloc]
                initWithString:@"Nhập tên ván cờ"
                attributes:@{NSForegroundColorAttributeName: [NSColor colorWithSRGBRed:163.0 / 255
                    green:139.0 / 255 blue:81.0 / 255 alpha:1]}] autorelease];
            [content addSubview:field];
            keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
                if (event.window != field.window) return event;
                const auto characters = event.charactersIgnoringModifiers;
                if (characters.length != 1) return event;
                const unichar character = [characters characterAtIndex:0];
                const auto* editor = static_cast<NSTextView*>(field.currentEditor);
                if (character == 0x1b && ![editor hasMarkedText]) InjectEvent(sf::Event::KeyPressed{KEY_ESCAPE});
                else if (character == NSF11FunctionKey) InjectEvent(sf::Event::KeyPressed{KEY_F11});
                else return event;
                return nil;
            }];
        }

        // Use the render viewport's actual dimensions, which can already be in points on macOS.
        const NSRect viewBounds = content.bounds;
        const CGFloat scaleX = NSWidth(viewBounds) / renderSize.x;
        const CGFloat scaleY = NSHeight(viewBounds) / renderSize.y;
        const CGFloat fontSize = textSize * scaleY;
        if (field.font.pointSize != fontSize) field.font = [NSFont systemFontOfSize:fontSize];
        const CGFloat height = field.intrinsicContentSize.height;
        const CGFloat top = bounds.y * scaleY + (bounds.height * scaleY - height) / 2;
        const CGFloat y = content.isFlipped ? NSMinY(viewBounds) + top : NSMaxY(viewBounds) - top - height;
        field.frame = NSMakeRect(NSMinX(viewBounds) + bounds.x * scaleX, y, bounds.width * scaleX, height);

        if (!field.currentEditor && window.isKeyWindow) {
            [window makeFirstResponder:field];
            auto* editor = static_cast<NSTextView*>(field.currentEditor);
            editor.insertionPointColor = field.textColor;
            editor.selectedRange = NSMakeRange(editor.string.length, 0);
        }

        auto* editor = static_cast<NSTextView*>(field.currentEditor);
        NSString* displayed = editor ? editor.string : field.stringValue;
        const char* bytes = displayed.UTF8String;
        auto characters = sf::String::fromUtf8(bytes, bytes + [displayed lengthOfBytesUsingEncoding:NSUTF8StringEncoding]).toUtf32();
        value.clear();
        for (char32_t character : characters) {
            if (value.size() == maxLength) break;
            if (acceptsCharacter(character)) value += character;
        }
        // Let the input method finish composing before changing the editor's text.
        if (value != characters && !editor.hasMarkedText) {
            if (editor) {
                editor.string = nativeString(value);
                editor.selectedRange = NSMakeRange(editor.string.length, 0);
            } else {
                field.stringValue = nativeString(value);
            }
        }
        return true;
    }
}

void CloseNativeTextField() {
    if (!field) return;
    @autoreleasepool {
        [NSEvent removeMonitor:keyMonitor];
        keyMonitor = nil;
        if (field.currentEditor) [field.window makeFirstResponder:field.window.contentView];
        [field removeFromSuperview];
        [field release];
        field = nil;
    }
}
}
