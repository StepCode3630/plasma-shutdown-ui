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
    void enterConfirmsDefaultShutdown_data();
    void enterConfirmsDefaultShutdown();
    void enterDoesNotConfirmWithoutShutdown();
    void cancelAfterSelecting();
    void returnOnCancelRejects();
    void confirmSelectedAction();
    void unavailableActionIsRemoved();
};

void PowerDialogTest::enterConfirmsDefaultShutdown_data()
{
    QTest::addColumn<Qt::Key>("key");
    QTest::addColumn<bool>("loading");
    QTest::addColumn<bool>("preview");
    QTest::newRow("return on open") << Qt::Key_Return << false << false;
    QTest::newRow("keypad enter after loading") << Qt::Key_Enter << true << false;
    QTest::newRow("return in preview") << Qt::Key_Return << false << true;
}

void PowerDialogTest::enterConfirmsDefaultShutdown()
{
    QFETCH(Qt::Key, key);
    QFETCH(bool, loading);
    QFETCH(bool, preview);
    const SessionCapabilities ready{true, false, true, true};
    PowerDialog dialog(preview);
    dialog.setSession(loading ? SessionCapabilities{false, true} : ready);
    QSignalSpy confirmed(&dialog, &PowerDialog::actionConfirmed);
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    if (loading) {
        QVERIFY(dialog.findChild<QListWidget *>()->isHidden());
        dialog.setSession(ready);
    }

    auto *choices = dialog.findChild<QListWidget *>();
    QCOMPARE(dialog.focusWidget(), choices);
    QTest::keyClick(dialog.windowHandle(), key);

    QCOMPARE(confirmed.size(), 1);
    QCOMPARE(confirmed.at(0).at(0).value<PowerAction>(), PowerAction::Shutdown);
    QCOMPARE(dialog.result(), QDialog::Accepted);
}

void PowerDialogTest::enterDoesNotConfirmWithoutShutdown()
{
    PowerDialog dialog(false);
    dialog.setSession({true, false, false, true});
    QSignalSpy confirmed(&dialog, &PowerDialog::actionConfirmed);
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    QVERIFY(dialog.findChild<QListWidget *>()->selectedItems().isEmpty());
    QTest::keyClick(dialog.windowHandle(), Qt::Key_Return);
    QCOMPARE(confirmed.size(), 0);
}

void PowerDialogTest::cancelAfterSelecting()
{
    PowerDialog dialog(false);
    dialog.setSession({true, false, true});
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
    PowerDialog dialog(false);
    dialog.setSession({true, false, true, false, true});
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
    QVERIFY(confirm->isEnabled());

    auto *choices = dialog.findChild<QListWidget *>();
    QCOMPARE(dialog.focusWidget(), choices);
    QTest::keyClick(dialog.windowHandle(), Qt::Key_Down);
    dialog.setSession({true, false, true, true, true});
    QTest::keyClick(choices, Qt::Key_Return);
    QCOMPARE(confirmed.size(), 1);
    QCOMPARE(confirmed.at(0).at(0).value<PowerAction>(), PowerAction::Suspend);
    QCOMPARE(dialog.result(), QDialog::Accepted);
}

void PowerDialogTest::returnOnCancelRejects()
{
    PowerDialog dialog(false);
    dialog.setSession({true, false, true});
    QSignalSpy confirmed(&dialog, &PowerDialog::actionConfirmed);
    QSignalSpy rejected(&dialog, &QDialog::rejected);
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    auto *buttons = dialog.findChild<QDialogButtonBox *>();
    QAbstractButton *cancel = nullptr;
    for (auto *button : buttons->buttons()) {
        if (buttons->buttonRole(button) == QDialogButtonBox::RejectRole) {
            cancel = button;
        }
    }
    QVERIFY(cancel);

    cancel->setFocus();
    QTest::keyClick(cancel, Qt::Key_Return);

    QCOMPARE(rejected.size(), 1);
    QCOMPARE(confirmed.size(), 0);
}

void PowerDialogTest::unavailableActionIsRemoved()
{
    PowerDialog dialog(false);
    dialog.setSession({true, false, false, false, true, true});
    auto *choices = dialog.findChild<QListWidget *>();
    choices->setCurrentRow(1);

    dialog.setSession({true, false, false, false, true});

    QCOMPARE(choices->count(), 1);
    QVERIFY(choices->selectedItems().isEmpty());
}

QTEST_MAIN(PowerDialogTest)
#include "powerdialog-test.moc"
