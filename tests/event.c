// Feed a local event to the real handler. Intercept the last call before it
// reaches Launch Services, so the test cannot open Edge or create a draft.
#include <Carbon/Carbon.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static CFURLRef captured;

static OSStatus capture(const LSLaunchURLSpec *request, CFURLRef *unused) {
    (void)unused;
    assert(!(request->launchFlags & kLSLaunchNewInstance));
    assert(request->launchFlags & kLSLaunchDontAddToRecents);
    CFStringRef path = CFURLCopyFileSystemPath(request->appURL, kCFURLPOSIXPathStyle);
    assert(CFEqual(path, CFSTR("/Applications/Microsoft Edge.app")));
    CFRelease(path);
    assert(CFArrayGetCount(request->itemURLs) == 1);
    captured = CFRetain(CFArrayGetValueAtIndex(request->itemURLs, 0));
    return noErr;
}

#define LSOpenFromURLSpec capture
#define main helperMain
#include "../src/main.c"
#undef main
#undef LSOpenFromURLSpec

static void simulate(const char *input, enum Delivery expected) {
    AppleEvent event = {0};
    AEAddressDesc address = {typeNull, NULL};
    assert(AECreateAppleEvent('GURL', 'GURL', &address, kAutoGenerateReturnID,
                              kAnyTransactionID, &event) == noErr);
    assert(AEPutParamPtr(&event, keyDirectObject, typeUTF8Text, input, strlen(input)) == noErr);
    enum Delivery state = Waiting;
    OSErr result = handleURL(&event, NULL, (SRefCon)&state);
    assert(state == expected);
    if (expected == Delivered) {
        assert(result == noErr && captured);
        CFURLRef reference = gmailURL((const UInt8 *)input, strlen(input));
        assert(CFEqual(captured, reference));
        CFRelease(reference);
        CFRelease(captured);
        captured = NULL;
    } else {
        assert(result != noErr && !captured);
    }
    AEDisposeDesc(&event);
}

int main(void) {
    simulate("mailto:check@example.invalid?subject=Link%20check", Delivered);
    simulate("https://example.invalid/", Failed);
    char longLink[8192] = "mailto:?body=";
    size_t offset = strlen(longLink);
    memset(longLink + offset, 'x', sizeof(longLink) - offset - 1);
    longLink[sizeof(longLink) - 1] = 0;
    simulate(longLink, Delivered);
    puts("All 3 offline event tests passed.");
    return 0;
}
