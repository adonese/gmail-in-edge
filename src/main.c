#include "mailto.h"
#include <Carbon/Carbon.h>
#include <stdlib.h>

enum Delivery { Waiting, Delivered, Failed };

static OSStatus openInEdge(CFURLRef url) {
    static const UInt8 path[] = "/Applications/Microsoft Edge.app";
    CFURLRef edge = CFURLCreateFromFileSystemRepresentation(NULL, path, sizeof(path) - 1, true);
    if (!edge) return fnfErr;
    const void *item = url;
    CFArrayRef urls = CFArrayCreate(NULL, &item, 1, &kCFTypeArrayCallBacks);
    if (!urls) {
        CFRelease(edge);
        return memFullErr;
    }

    // Leave kLSLaunchNewInstance unset so Launch Services can reuse running Edge.
    const LSLaunchURLSpec request = {
        .appURL = edge,
        .itemURLs = urls,
        .launchFlags = kLSLaunchDefaults | kLSLaunchDontAddToRecents
    };
    OSStatus result = LSOpenFromURLSpec(&request, NULL);
    CFRelease(urls);
    CFRelease(edge);
    return result;
}

static OSErr handleURL(const AppleEvent *event, AppleEvent *reply, SRefCon refcon) {
    (void)reply;
    enum Delivery *state = (enum Delivery *)refcon;
    *state = Failed;

    // AEGetParamPtr reports the complete UTF-8 size even if the buffer is short.
    UInt8 small[InlineBytes];
    UInt8 *bytes = small;
    Size count = 0;
    OSErr error = AEGetParamPtr(event, keyDirectObject, typeUTF8Text, NULL,
                               small, sizeof(small), &count);
    if (count < 7 || count > MaxLinkBytes) return paramErr;
    if (count > InlineBytes) {
        const Size capacity = count;
        bytes = malloc(capacity);
        if (!bytes) return memFullErr;
        error = AEGetParamPtr(event, keyDirectObject, typeUTF8Text, NULL,
                              bytes, capacity, &count);
        if (count < 7 || count > capacity) error = paramErr;
    }

    CFURLRef url = error ? NULL : gmailURL(bytes, (size_t)count);
    if (bytes != small) free(bytes);
    if (!url) return paramErr;
    OSStatus result = openInEdge(url);
    CFRelease(url);
    if (result != noErr) return errAEEventNotHandled;
    *state = Delivered;
    return noErr;
}

int main(void) {
    enum Delivery state = Waiting;
    if (AEInstallEventHandler('GURL', 'GURL', handleURL, (SRefCon)&state, false)) return 1;

    // Wait only for initial delivery. Drain queued clicks without sleeping.
    // The two-second limit covers manual launches with no URL.
    const EventTypeSpec type = { kEventClassAppleEvent, kEventAppleEvent };
    const double deadline = CFAbsoluteTimeGetCurrent() + 2.0;
    for (;;) {
        double wait = state == Waiting ? deadline - CFAbsoluteTimeGetCurrent() : 0;
        EventRef event;
        if (wait < 0 || ReceiveNextEvent(1, &type, wait, true, &event) != noErr) break;
        AEProcessEvent(event);
        ReleaseEvent(event);
    }
    return state == Failed;
}
