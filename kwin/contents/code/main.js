const dialogService = "io.github.plasmashutdownui.Dialog";

function showPowerDialog() {
    callDBus(dialogService, "/Dialog", dialogService, "Show");
}

function isVisibleAppWindow(window) {
    if (window.specialWindow || window.minimized || window.hidden) {
        return false;
    }

    const desktop = workspace.currentDesktopForScreen(window.output);
    const onDesktop = window.desktops.length === 0 || Array.from(window.desktops).includes(desktop);
    const onActivity = window.activities.length === 0 || window.activities.includes(workspace.currentActivity);
    return onDesktop && onActivity;
}

function closeWindowOrShowPowerDialog() {
    const active = workspace.activeWindow;
    // During Show Desktop, KWin can still report the hidden application as active.
    callDBus("org.kde.KWin", "/KWin", "org.freedesktop.DBus.Properties", "Get",
        "org.kde.KWin", "showingDesktop", (showingDesktop) => {
            const current = workspace.activeWindow;
            if (current !== active && current && !current.desktopWindow) {
                return;
            }
            if (showingDesktop === true) {
                showPowerDialog();
            } else if (current !== active) {
                return;
            } else if (current && !current.desktopWindow) {
                workspace.slotWindowClose();
            } else if (!workspace.windowList().some(isVisibleAppWindow)) {
                showPowerDialog();
            }
        });
}

registerShortcut(
    "PlasmaShutdownUI",
    "Close Window or Show Power Dialog",
    "Alt+F4",
    closeWindowOrShowPowerDialog
);
