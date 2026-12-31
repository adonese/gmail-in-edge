#include "mailto.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// Pass the entire original URI to Gmail as one parameter. In particular, '+' is
// part of an address and an existing '%26' must survive one round of decoding.
CFURLRef gmailURL(const UInt8 *input, size_t count) {
    static const char prefix[] = "https://mail.google.com/mail/u/0/?extsrc=mailto&url=";
    static const char hex[] = "0123456789ABCDEF";

    if (count < 7 || count > MaxLinkBytes ||
        strncasecmp((const char *)input, "mailto:", 7) != 0) {
        return NULL;
    }

    // Three output bytes per input byte is the worst case. The size cap above
    // bounds this multiplication and keeps ordinary links on the stack.
    UInt8 small[sizeof(prefix) + 3 * InlineBytes];
    UInt8 *start = count <= InlineBytes ? small : malloc(sizeof(prefix) + 3 * count);
    if (!start) return NULL;

    memcpy(start, prefix, sizeof(prefix) - 1);
    UInt8 *p = start + sizeof(prefix) - 1;
    for (size_t i = 0; i < count; ++i) {
        unsigned c = input[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            *p++ = c;
        } else {
            *p++ = '%';
            *p++ = hex[c >> 4];
            *p++ = hex[c & 15];
        }
    }

    CFURLRef result = CFURLCreateWithBytes(NULL, start, p - start, kCFStringEncodingASCII, NULL);
    if (start != small) free(start);
    return result;
}
