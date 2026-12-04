const assert = require("node:assert/strict");
const { readFileSync } = require("node:fs");
const { join } = require("node:path");
const test = require("node:test");
const { runInNewContext } = require("node:vm");

const script = readFileSync(join(__dirname, "../kwin/contents/code/main.js"), "utf8");
const desktop = { desktopWindow: true, specialWindow: true };
const app = { desktops: [], activities: [] };

function pressAltF4({ activeWindow, windows, showingDesktop = false }) {
    const events = [];
    let shortcut;
    runInNewContext(script, {
        workspace: {
            activeWindow,
            windowList: () => windows,
            slotWindowClose: () => events.push("close"),
            currentDesktopForScreen: () => "desktop-1",
            currentActivity: "activity-1",
        },
        registerShortcut: (_id, _text, key, callback) => {
            assert.equal(key, "Alt+F4");
            shortcut = callback;
        },
        callDBus: (service, path, iface, method, ...args) => {
            if (service === "org.kde.KWin") {
                assert.deepEqual([path, iface, method, ...args.slice(0, -1)],
                    ["/KWin", "org.freedesktop.DBus.Properties", "Get", "org.kde.KWin", "showingDesktop"]);
                args.at(-1)(showingDesktop);
            } else {
                assert.deepEqual([service, path, iface, method],
                    ["io.github.plasmashutdownui.Dialog", "/Dialog", "io.github.plasmashutdownui.Dialog", "Show"]);
                events.push("dialog");
            }
        },
    });
    shortcut();
    return events;
}

test("closes an active application", () => {
    assert.deepEqual(pressAltF4({ activeWindow: app, windows: [desktop, app] }), ["close"]);
});

test("opens after Meta+D even with open applications", () => {
    assert.deepEqual(pressAltF4({ activeWindow: desktop, windows: [desktop, app], showingDesktop: true }), ["dialog"]);
});

test("opens on an empty desktop, including minimized and off-desktop windows", () => {
    assert.deepEqual(pressAltF4({
        activeWindow: desktop,
        windows: [desktop, { ...app, minimized: true }, { ...app, desktops: ["desktop-2"] }],
    }), ["dialog"]);
});

test("keeps a visible application open when the wallpaper has focus", () => {
    assert.deepEqual(pressAltF4({ activeWindow: desktop, windows: [desktop, app] }), []);
});
