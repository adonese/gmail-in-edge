#pragma once

#include <CoreFoundation/CoreFoundation.h>

enum { InlineBytes = 1024, MaxLinkBytes = 1024 * 1024 };

// Returns an owned URL, or NULL for malformed or oversized input.
CFURLRef gmailURL(const UInt8 *input, size_t count);
