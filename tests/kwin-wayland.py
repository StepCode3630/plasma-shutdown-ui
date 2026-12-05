"""Exercise the installed shortcut with a virtual KWin and a private session bus."""

import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from xml.sax.saxutils import escape

SERVICE = "io.github.plasmashutdownui.Dialog"
OBSERVER = """
function report() {
    const window = workspace.activeWindow;
    callDBus("local.PlasmaTest", "/Probe", "local.PlasmaTest", "Record", window ? window.pid : 0);
}
workspace.windowActivated.connect(report);
report();
"""


def run_isolated(build):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        subprocess.run(["cmake", "--install", build, "--prefix", tmp], check=True)
        data = root / "share"
        service = data / "dbus-1/services" / (SERVICE + ".service")
        activation = service.read_text()
        if not activation.endswith(" --dbus\n"):
            raise RuntimeError("Unexpected D-Bus activation command")
        service.write_text(activation.rstrip() + " --preview\n")
        config = root / "config"
        config.mkdir()
        (config / "kwinrc").write_text("[Plugins]\nplasma-shutdown-uiEnabled=true\n")
        (config / "kglobalshortcutsrc").write_text("[kwin]\nWindow Close=none,Alt+F4,Close Window\n")
        (root / "observer.js").write_text(OBSERVER)
        runtime = root / "runtime"
        runtime.mkdir(mode=0o700)
        env = dict(os.environ, XDG_CONFIG_HOME=str(config), XDG_DATA_HOME=str(data),
                   XDG_RUNTIME_DIR=str(runtime), XDG_STATE_HOME=str(root / "state"),
                   XDG_CACHE_HOME=str(root / "cache"), WAYLAND_DISPLAY="power-test",
                   QT_QPA_PLATFORM="wayland", QT_STYLE_OVERRIDE="Fusion", QT_QUICK_BACKEND="software")
        for name in ("DISPLAY", "DBUS_SESSION_BUS_ADDRESS", "SESSION_MANAGER"):
            env.pop(name, None)
        # Only the preview service needs bus activation. Desktop portals would
        # otherwise start additional processes and mount FUSE into the fixture.
        bus_config = root / "bus.conf"
        bus_config.write_text(f"""<busconfig>
            <type>session</type><listen>unix:tmpdir={escape(str(runtime))}</listen>
            <servicedir>{escape(str(service.parent))}</servicedir>
            <policy context="default"><allow own="*"/><allow send_destination="*"/>
            <allow receive_sender="*"/></policy>
        </busconfig>""")
        subprocess.run(["dbus-run-session", f"--config-file={bus_config}", "--", sys.executable, __file__, "--session", tmp],
                       env=env, check=True)


def exercise(root):
    if os.environ.get("XDG_RUNTIME_DIR") != str(root / "runtime") or os.environ.get("WAYLAND_DISPLAY") != "power-test":
        raise RuntimeError("The virtual session must be started by run_isolated")

    import dbus
    import dbus.service
    from dbus.mainloop.glib import DBusGMainLoop
    from gi.repository import GLib

    DBusGMainLoop(set_as_default=True)
    bus = dbus.SessionBus()

    class Observer(dbus.service.Object):
        active_pid = -1

        @dbus.service.method("local.PlasmaTest", in_signature="i")
        def Record(self, pid):
            self.active_pid = int(pid)

    observer = Observer(dbus.service.BusName("local.PlasmaTest", bus=bus), "/Probe")

    def wait(description, predicate):
        deadline = time.monotonic() + 12
        while time.monotonic() < deadline:
            while GLib.MainContext.default().iteration(False):
                pass
            if predicate():
                return
            time.sleep(0.03)
        raise RuntimeError(f"Timed out waiting for {description} (active PID {observer.active_pid})")

    def interface(name, path, api):
        return dbus.Interface(bus.get_object(name, path, introspect=False), api)

    daemon = interface("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus")

    def dialog_focused():
        return bus.name_has_owner(SERVICE) and observer.active_pid == daemon.GetConnectionUnixProcessID(SERVICE)

    kwin = subprocess.Popen(["kwin_wayland", "--virtual", "--no-lockscreen", "--no-kactivities",
                             "--socket", os.environ["WAYLAND_DISPLAY"]],
                            env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
    app = None
    try:
        wait("KWin startup", lambda: bus.name_has_owner("org.kde.KWin"))
        scripts = interface("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting")
        wait("installed script", lambda: scripts.isScriptLoaded("plasma-shutdown-ui"))
        scripts.loadScript(str(root / "observer.js"), "power-test-observer")
        scripts.start()
        wait("focus observer", lambda: observer.active_pid >= 0)
        accel = interface("org.kde.kglobalaccel", "/kglobalaccel", "org.kde.KGlobalAccel")
        alt_f4 = 0x08000000 | 0x01000033  # Qt::AltModifier | Qt::Key_F4
        owners = [str(action[0]) for action in accel.getGlobalShortcutsByKey(alt_f4)]
        if owners != ["PlasmaShutdownUI"]:
            raise RuntimeError(f"Unexpected Alt+F4 registrations: {owners}")
        keys = interface("org.kde.kglobalaccel", "/component/kwin", "org.kde.kglobalaccel.Component")
        properties = interface("org.kde.KWin", "/KWin", "org.freedesktop.DBus.Properties")
        keys.invokeShortcut("PlasmaShutdownUI")
        wait("dialog on empty desktop", dialog_focused)
        keys.invokeShortcut("PlasmaShutdownUI")
        wait("focused dialog closing", lambda: not bus.name_has_owner(SERVICE))

        app = subprocess.Popen([root / "bin/plasma-shutdown-ui", "--preview"])
        wait("focused application", lambda: observer.active_pid == app.pid)
        keys.invokeShortcut("Show Desktop")
        wait("Show Desktop", lambda: properties.Get("org.kde.KWin", "showingDesktop"))
        keys.invokeShortcut("PlasmaShutdownUI")
        wait("dialog after Show Desktop", dialog_focused)
        if app.poll() is not None:
            raise RuntimeError("Alt+F4 closed the application hidden by Show Desktop")
        keys.invokeShortcut("PlasmaShutdownUI")
        wait("second dialog closing", lambda: not bus.name_has_owner(SERVICE))
        wait("restored application", lambda: observer.active_pid == app.pid)
        keys.invokeShortcut("PlasmaShutdownUI")
        wait("active application closing", lambda: app.poll() is not None)
        if app.returncode != 0 or bus.name_has_owner(SERVICE):
            raise RuntimeError("Unexpected result when closing the active application")
    finally:
        if app and app.poll() is None:
            app.terminate()
            app.wait(timeout=10)
        kwin.terminate()
        kwin.wait(timeout=10)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--session":
        exercise(Path(sys.argv[2]))
    elif len(sys.argv) == 2:
        run_isolated(sys.argv[1])
    else:
        sys.exit("Usage: python3 tests/kwin-wayland.py BUILD_DIRECTORY")
