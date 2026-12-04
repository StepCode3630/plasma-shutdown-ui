#include "powerdialog.h"
#include "sessionadapter.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusError>

namespace {
constexpr auto serviceName = "io.github.plasmashutdownui.Dialog";

class DialogService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.plasmashutdownui.Dialog")

public:
    explicit DialogService(PowerDialog &dialog)
        : dialog(dialog)
    {
    }

public Q_SLOTS:
    void Show()
    {
        dialog.show();
        dialog.raise();
        dialog.activateWindow();
    }

private:
    PowerDialog &dialog;
};
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("plasma-shutdown-ui"));
    app.setDesktopFileName(QString::fromLatin1(serviceName));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption preview(QStringLiteral("preview"), QStringLiteral("Simuler les actions système."));
    const QCommandLineOption dbus(QStringLiteral("dbus"), QStringLiteral("Attendre l’appel de KWin sur D-Bus."));
    parser.addOptions({preview, dbus});
    parser.process(app);

    const bool previewMode = parser.isSet(preview);
    PowerDialog dialog(previewMode);
    bindPowerSession(dialog, previewMode);

    DialogService service(dialog);
    if (parser.isSet(dbus)) {
        auto bus = QDBusConnection::sessionBus();
        if (!bus.registerObject(QStringLiteral("/Dialog"), &service, QDBusConnection::ExportAllSlots)
            || !bus.registerService(QString::fromLatin1(serviceName))) {
            qCritical() << "D-Bus:" << bus.lastError().message();
            return 1;
        }
    } else {
        service.Show();
    }
    return app.exec();
}

#include "main.moc"
