#include "sessionadapter.h"
#include "powerdialog.h"

#include <sessionmanagement.h>

namespace {
SessionCapabilities capabilities(SessionManagement *session)
{
    if (!session) {
        return {};
    }
    const auto state = session->state();
    if (state != SessionManagement::State::Ready) {
        return {false, state == SessionManagement::State::Loading, false, false, false, false, false, false};
    }
    return {true, false, session->canShutdown(), session->canReboot(), session->canSuspend(),
            session->canHibernate(), session->canLock(), session->canLogout()};
}
}

void bindPowerSession(PowerDialog &dialog, bool preview)
{
    auto *session = preview ? nullptr : new SessionManagement(&dialog);
    const auto refresh = [&dialog, session] { dialog.setSession(capabilities(session)); };
    if (session) {
        QObject::connect(session, &SessionManagement::stateChanged, &dialog, refresh);
        QObject::connect(session, &SessionManagement::canShutdownChanged, &dialog, refresh);
        QObject::connect(session, &SessionManagement::canRebootChanged, &dialog, refresh);
        QObject::connect(session, &SessionManagement::canSuspendChanged, &dialog, refresh);
        QObject::connect(session, &SessionManagement::canHibernateChanged, &dialog, refresh);
        QObject::connect(session, &SessionManagement::canLockChanged, &dialog, refresh);
        QObject::connect(session, &SessionManagement::canLogoutChanged, &dialog, refresh);
    }
    refresh();

    QObject::connect(&dialog, &PowerDialog::actionConfirmed, &dialog, [session, preview](PowerAction action) {
        const auto command = power_confirm(capabilities(session), preview, static_cast<std::uint8_t>(action));
        if (command == noAction || !session) {
            return;
        }
        switch (static_cast<PowerAction>(command)) {
        case PowerAction::Shutdown:
            session->requestShutdown();
            break;
        case PowerAction::Restart:
            session->requestReboot();
            break;
        case PowerAction::Suspend:
            session->suspend();
            break;
        case PowerAction::Hibernate:
            session->hibernate();
            break;
        case PowerAction::Lock:
            session->lock();
            break;
        case PowerAction::Logout:
            session->requestLogout();
            break;
        }
    });
}
