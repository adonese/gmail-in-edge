# Gmail in Edge

Click an email address on your Mac and a Gmail compose tab opens in Microsoft Edge. The page you were reading stays open.

The helper is a small C program. macOS starts it for a `mailto:` link, it hands the link to Edge, and it exits. Nothing stays running between clicks.

## Install

You need macOS 12 or later, Apple's Command Line Tools, and Microsoft Edge in `/Applications`. Sign in to Gmail in Edge first.

```sh
git clone https://github.com/adonese/gmail-in-edge.git
cd gmail-in-edge
make install
```

This runs the offline tests, builds and signs the app locally, installs it in `~/Applications`, and sets it as your default for email links. It leaves your default web browser alone. Run `make status` to check the current handler.

## What happens on click

The helper encodes the original link as a single parameter for Gmail's compose page. This preserves addresses like `name+tag@example.com`, along with subject, body, Cc and Bcc. Gmail receives the link contents, which can also appear in browser history. The helper never reads your inbox, stores credentials, logs links or sends mail.

Edge decides which window and profile receive the tab. Gmail uses the first signed-in account in that profile (`/mail/u/0/`). Edge starts if it is closed. A browser that handles email links internally can bypass the macOS default.

## Footprint and tests

On an Apple M2 the installed executable measured about 34 KB. The helper uses native macOS frameworks and has no login item, extension or background service. Swift runs only for setup, removal and status checks.

| Command | What it does |
| --- | --- |
| `make` | Build the native executable without changing settings |
| `make test` | Check URL encoding and simulated macOS events offline |
| `make sanitize` | Run both test suites with AddressSanitizer and UndefinedBehaviorSanitizer |
| `make bench` | Print the executable size and average time for 100,000 URL conversions |

The benchmark excludes process startup and Gmail loading time. The helper accepts links up to 1 MiB. Edge and Gmail can impose smaller limits.

## Uninstall

Run `make uninstall` from this directory. If Gmail in Edge is still the default email handler, the command switches back to Apple Mail. If you already chose another handler, it keeps that choice. It then moves the helper to the Trash.
