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
    if (active && !active.desktopWindow) {
        workspace.slotWindowClose();
        return;
    }
    if (!workspace.windowList().some(isVisibleAppWindow)) {
        showPowerDialog();
        return;
    }

    // Even with applications open, Show Desktop directs focus to the wallpaper.
    // Check KWin's mode before treating a click on the wallpaper as a shortcut.
    callDBus("org.kde.KWin", "/KWin", "org.freedesktop.DBus.Properties", "Get",
        "org.kde.KWin", "showingDesktop", (showingDesktop) => {
            const current = workspace.activeWindow;
            if (showingDesktop === true && (!current || current.desktopWindow)) {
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
