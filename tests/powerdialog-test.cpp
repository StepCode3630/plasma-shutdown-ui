#include "powerdialog.h"

#include <QDialogButtonBox>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

class PowerDialogTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cancelAfterSelecting();
    void returnOnCancelRejects();
    void confirmSelectedAction();
    void unavailableActionIsRemoved();
};

void PowerDialogTest::cancelAfterSelecting()
{
    PowerDialog dialog(true);
    dialog.setActions({PowerAction::Shutdown});
    QSignalSpy confirmed(&dialog, &PowerDialog::actionConfirmed);
    QSignalSpy rejected(&dialog, &QDialog::rejected);
    dialog.show();
    dialog.findChild<QListWidget *>()->setCurrentRow(0);

    QTest::keyClick(&dialog, Qt::Key_Escape);

    QCOMPARE(rejected.size(), 1);
    QCOMPARE(confirmed.size(), 0);
}

void PowerDialogTest::confirmSelectedAction()
{
    PowerDialog dialog(true);
    dialog.setActions({PowerAction::Shutdown, PowerAction::Suspend});
    QSignalSpy confirmed(&dialog, &PowerDialog::actionConfirmed);
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));

    QPushButton *confirm = nullptr;
    auto *buttons = dialog.findChild<QDialogButtonBox *>();
    for (auto *button : buttons->buttons()) {
        if (buttons->buttonRole(button) == QDialogButtonBox::AcceptRole) {
            confirm = qobject_cast<QPushButton *>(button);
        }
    }
    QVERIFY(confirm);
    QVERIFY(!confirm->isEnabled());

    auto *choices = dialog.findChild<QListWidget *>();
    choices->setCurrentRow(1);
    choices->setFocus();
    QVERIFY(confirm->isEnabled());
    QTest::keyClick(choices, Qt::Key_Return);
    QCOMPARE(confirmed.size(), 1);
    QCOMPARE(confirmed.at(0).at(0).value<PowerAction>(), PowerAction::Suspend);
    QCOMPARE(dialog.result(), QDialog::Accepted);
}

void PowerDialogTest::returnOnCancelRejects()
{
    PowerDialog dialog(true);
    dialog.setActions({PowerAction::Shutdown});
    QSignalSpy confirmed(&dialog, &PowerDialog::actionConfirmed);
    QSignalSpy rejected(&dialog, &QDialog::rejected);
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    auto *cancel = dialog.focusWidget();
    QVERIFY(cancel);

    auto *choices = dialog.findChild<QListWidget *>();
    choices->setFocus();
    choices->setCurrentRow(0);
    cancel->setFocus();
    QTest::keyClick(cancel, Qt::Key_Return);

    QCOMPARE(rejected.size(), 1);
    QCOMPARE(confirmed.size(), 0);
}

void PowerDialogTest::unavailableActionIsRemoved()
{
    PowerDialog dialog(true);
    dialog.setActions({PowerAction::Suspend, PowerAction::Hibernate});
    auto *choices = dialog.findChild<QListWidget *>();
    choices->setCurrentRow(1);

    dialog.setActions({PowerAction::Suspend});

    QCOMPARE(choices->count(), 1);
    QVERIFY(choices->selectedItems().isEmpty());
}

QTEST_MAIN(PowerDialogTest)
#include "powerdialog-test.moc"
