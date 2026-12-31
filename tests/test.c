#include "mailto.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char prefix[] = "https://mail.google.com/mail/u/0/?extsrc=mailto&url=";

static void check(const char *input, const char *encoded) {
    CFURLRef url = gmailURL((const UInt8 *)input, strlen(input));
    if (!encoded) {
        assert(!url);
        return;
    }
    assert(url);
    UInt8 actual[1024];
    CFIndex count = CFURLGetBytes(url, actual, sizeof(actual));
    assert(count == (CFIndex)(strlen(prefix) + strlen(encoded)));
    assert(memcmp(actual, prefix, strlen(prefix)) == 0);
    assert(memcmp(actual + strlen(prefix), encoded, strlen(encoded)) == 0);
    CFRelease(url);
}

static void boundary(size_t n) {
    UInt8 *data = malloc(n);
    assert(data);
    memcpy(data, "mailto:", 7);
    memset(data + 7, '+', n - 7);
    CFURLRef url = gmailURL(data, n);
    free(data);
    if (n > MaxLinkBytes) {
        assert(!url);
        return;
    }
    assert(url);
    CFIndex expected = (CFIndex)(strlen(prefix) + strlen("mailto%3A") + 3 * (n - 7));
    assert(CFURLGetBytes(url, NULL, 0) == expected);
    assert(CFStringHasSuffix(CFURLGetString(url), CFSTR("%2B")));
    CFRelease(url);
}

static void benchmark(void) {
    static const UInt8 input[] = "mailto:a+tag@example.invalid?subject=Hello%20world&body=One%0ATwo";
    const int runs = 100000;
    uint64_t start = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    for (int i = 0; i < runs; ++i) {
        CFURLRef url = gmailURL(input, sizeof(input) - 1);
        assert(url);
        CFRelease(url);
    }
    uint64_t elapsed = clock_gettime_nsec_np(CLOCK_UPTIME_RAW) - start;
    printf("%d URL conversions, %.0f ns each on average (no app launch or browser)\n",
           runs, (double)elapsed / runs);
}

int main(int argc, char **argv) {
    check("", NULL);
    check("mail", NULL);
    check("file:///tmp/test", NULL);
    check("https://example.invalid/?mailto:", NULL);
    check("mailtos:a@example.invalid", NULL);
    check("mailto:", "mailto%3A");
    check("MAILTO:a+b@example.invalid", "MAILTO%3Aa%2Bb%40example.invalid");
    check("mailto:a,b?cc=c&bcc=d", "mailto%3Aa%2Cb%3Fcc%3Dc%26bcc%3Dd");
    check("mailto:?subject=A%20%26%20B&body=1%0A2",
          "mailto%3A%3Fsubject%3DA%2520%2526%2520B%26body%3D1%250A2");
    check("mailto:?subject=أ", "mailto%3A%3Fsubject%3D%D8%A3");
    check("mailto:?body=.+_-~#&url=x", "mailto%3A%3Fbody%3D.%2B_-~%23%26url%3Dx");
    const size_t sizes[] = { InlineBytes - 1, InlineBytes, InlineBytes + 1,
                             2048, 65535, MaxLinkBytes, MaxLinkBytes + 1 };
    for (size_t i = 0; i < sizeof(sizes) / sizeof(*sizes); ++i) boundary(sizes[i]);
    puts("All 18 offline URL tests passed.");
    if (argc == 2 && strcmp(argv[1], "--bench") == 0) benchmark();
    return 0;
}
