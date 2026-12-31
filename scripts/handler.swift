// Setup only. The app that handles links is compiled from C.
import AppKit
import CoreServices

let fm = FileManager.default
let workspace = NSWorkspace.shared
let target = fm.homeDirectoryForCurrentUser.appendingPathComponent("Applications/Gmail in Edge.app")
let probe = URL(string: "mailto:check@example.invalid")!
let identifier = "local.adonese.GmailInEdge"

func fail(_ message: String) -> Never {
    FileHandle.standardError.write(Data((message + "\n").utf8))
    exit(1)
}

@MainActor func current() -> URL? {
    workspace.urlForApplication(toOpen: probe)?.standardizedFileURL
}

@MainActor func isOurs(_ url: URL) -> Bool {
    (try? url.resourceValues(forKeys: [.isSymbolicLinkKey]).isSymbolicLink) == false
        && Bundle(url: url)?.bundleIdentifier == identifier
}

@MainActor func setHandler(_ app: URL) async throws {
    if current()?.path != app.path {
        try await workspace.setDefaultApplication(at: app, toOpenURLsWithScheme: "mailto")
    }
    guard current()?.path == app.path else {
        fail("Could not verify the new email handler. Check Mail > Settings > General.")
    }
}

@MainActor func manage(_ action: String) async throws {
    let exists = fm.fileExists(atPath: target.path)
    if action != "status" && exists && !isOurs(target) {
        fail("A different file already exists at \(target.path). Leaving it alone.")
    }

    switch action {
    case "install":
        let source = URL(fileURLWithPath: "build/Gmail in Edge.app")
        guard isOurs(source) else { fail("Run make install from the project directory.") }
        guard fm.fileExists(atPath: "/Applications/Microsoft Edge.app") else {
            fail("Microsoft Edge must be in /Applications.")
        }
        try fm.createDirectory(at: target.deletingLastPathComponent(), withIntermediateDirectories: true)
        if exists {
            _ = try fm.replaceItemAt(target, withItemAt: source, options: .usingNewMetadataOnly)
        } else {
            try fm.moveItem(at: source, to: target)
        }
        guard LSRegisterURL(target as CFURL, true) == noErr else {
            fail("macOS could not register \(target.path).")
        }
        try await setHandler(target)
    case "uninstall":
        if current()?.path == target.path {
            try await setHandler(URL(fileURLWithPath: "/System/Applications/Mail.app"))
        }
        if exists { try fm.trashItem(at: target, resultingItemURL: nil) }
    case "status":
        break
    default:
        fail("Use make install, make status or make uninstall.")
    }
    print("Current mailto handler: \(current()?.path ?? "none")")
}

do {
    try await manage(CommandLine.arguments.dropFirst().first ?? "status")
} catch {
    fail(error.localizedDescription)
}
