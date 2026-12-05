#include "powerdialog.h"

#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QVBoxLayout>

namespace {
struct ActionPresentation {
    QString label;
    QString icon;
};

ActionPresentation presentation(PowerAction action)
{
    switch (action) {
    case PowerAction::Shutdown:
        return {PowerDialog::tr("Éteindre"), QStringLiteral("system-shutdown")};
    case PowerAction::Restart:
        return {PowerDialog::tr("Redémarrer"), QStringLiteral("system-reboot")};
    case PowerAction::Suspend:
        return {PowerDialog::tr("Mettre en veille"), QStringLiteral("system-suspend")};
    case PowerAction::Hibernate:
        return {PowerDialog::tr("Mettre en veille prolongée"), QStringLiteral("system-suspend-hibernate")};
    case PowerAction::Lock:
        return {PowerDialog::tr("Verrouiller"), QStringLiteral("system-lock-screen")};
    case PowerAction::Logout:
        return {PowerDialog::tr("Fermer la session"), QStringLiteral("system-log-out")};
    }
    Q_UNREACHABLE();
}
}

PowerDialog::PowerDialog(bool preview)
    : preview(preview)
    , status(new QLabel(this))
    , choices(new QListWidget(this))
{
    setWindowTitle(tr("Options d’alimentation"));
    setWindowIcon(QIcon::fromTheme(QStringLiteral("system-shutdown")));
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setModal(true);

    auto *layout = new QVBoxLayout(this);
    auto *prompt = new QLabel(tr("Choisissez une action pour cette session."), this);
    layout->addWidget(prompt);
    if (preview) {
        auto *notice = new QLabel(tr("Aperçu · Les actions sont simulées."), this);
        layout->addWidget(notice);
    }
    status->setWordWrap(true);
    layout->addWidget(status);

    choices->setAccessibleName(tr("Actions d’alimentation"));
    choices->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    choices->setSelectionMode(QAbstractItemView::SingleSelection);
    choices->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    layout->addWidget(choices);

    auto *buttons = new QDialogButtonBox(this);
    confirm = buttons->addButton(tr("Valider"), QDialogButtonBox::AcceptRole);
    confirm->setEnabled(false);
    confirm->setDefault(true);
    auto *cancel = buttons->addButton(tr("Annuler"), QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);

    for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) {
        auto *shortcut = new QShortcut(QKeySequence(key), choices);
        shortcut->setContext(Qt::WidgetShortcut);
        connect(shortcut, &QShortcut::activated, confirm, &QPushButton::click);
    }
    connect(choices, &QListWidget::itemSelectionChanged, this, [this] {
        confirm->setEnabled(!choices->selectedItems().isEmpty());
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        const auto selected = choices->selectedItems();
        if (selected.isEmpty()) {
            return;
        }
        Q_EMIT actionConfirmed(static_cast<PowerAction>(selected.first()->data(Qt::UserRole).toInt()));
        accept();
    });
    cancel->setFocus();
}

void PowerDialog::setSession(SessionCapabilities session)
{
    const auto selected = choices->selectedItems();
    const auto previous = selected.isEmpty() ? noAction : selected.first()->data(Qt::UserRole).value<std::uint8_t>();
    const auto actions = power_actions(session, preview, previous, initialSelection);
    choices->clear();

    const int rowHeight = qMax(fontMetrics().height() + 12, 30);
    for (int i = 0; i < actions.count; ++i) {
        const auto action = static_cast<PowerAction>(actions.ids[i]);
        const auto entry = presentation(action);
        auto *item = new QListWidgetItem(QIcon::fromTheme(entry.icon), entry.label, choices);
        item->setData(Qt::UserRole, static_cast<int>(action));
        item->setSizeHint(QSize(fontMetrics().horizontalAdvance(entry.label) + 48, rowHeight));
        if (actions.ids[i] == actions.selected) {
            choices->setCurrentItem(item);
        }
    }

    choices->setMinimumHeight(rowHeight * actions.count + 2 * choices->frameWidth());
    choices->setVisible(actions.count > 0);
    if (initialSelection && actions.count > 0) {
        initialSelection = false;
        if (actions.selected != noAction) {
            choices->setFocus();
        }
    }
    status->setVisible(actions.count == 0);
    status->setText(actions.loading ? tr("Vérification des actions disponibles…") : tr("Aucune action disponible pour cette session."));
    adjustSize();
}
