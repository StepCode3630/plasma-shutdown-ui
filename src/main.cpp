#include "powerdialog.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusError>
#include <memory>

#include <sessionmanagement.h>

namespace {
constexpr auto serviceName = "io.github.plasmashutdownui.Dialog";

void connectSession(PowerDialog &dialog, SessionManagement &session)
{
    const auto refresh = [&] {
        if (session.state() != SessionManagement::State::Ready) {
            dialog.setActions({}, session.state() == SessionManagement::State::Loading);
            return;
        }

        QList<PowerAction> actions;
        if (session.canShutdown()) {
            actions << PowerAction::Shutdown;
        }
        if (session.canReboot()) {
            actions << PowerAction::Restart;
        }
        if (session.canSuspend()) {
            actions << PowerAction::Suspend;
        }
        if (session.canHibernate()) {
            actions << PowerAction::Hibernate;
        }
        if (session.canLock()) {
            actions << PowerAction::Lock;
        }
        if (session.canLogout()) {
            actions << PowerAction::Logout;
        }
        dialog.setActions(actions);
    };

    QObject::connect(&session, &SessionManagement::stateChanged, &dialog, refresh);
    QObject::connect(&session, &SessionManagement::canShutdownChanged, &dialog, refresh);
    QObject::connect(&session, &SessionManagement::canRebootChanged, &dialog, refresh);
    QObject::connect(&session, &SessionManagement::canSuspendChanged, &dialog, refresh);
    QObject::connect(&session, &SessionManagement::canHibernateChanged, &dialog, refresh);
    QObject::connect(&session, &SessionManagement::canLockChanged, &dialog, refresh);
    QObject::connect(&session, &SessionManagement::canLogoutChanged, &dialog, refresh);
    refresh();

    QObject::connect(&dialog, &PowerDialog::actionConfirmed, &session, [&](PowerAction action) {
        switch (action) {
        case PowerAction::Shutdown:
            session.requestShutdown();
            break;
        case PowerAction::Restart:
            session.requestReboot();
            break;
        case PowerAction::Suspend:
            session.suspend();
            break;
        case PowerAction::Hibernate:
            session.hibernate();
            break;
        case PowerAction::Lock:
            session.lock();
            break;
        case PowerAction::Logout:
            session.requestLogout();
            break;
        }
    });
}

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
    std::unique_ptr<SessionManagement> session;
    if (previewMode) {
        dialog.setActions({PowerAction::Shutdown, PowerAction::Restart, PowerAction::Suspend,
                           PowerAction::Hibernate, PowerAction::Lock, PowerAction::Logout});
    } else {
        session = std::make_unique<SessionManagement>();
        connectSession(dialog, *session);
    }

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
