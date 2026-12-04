#pragma once

#include <QDialog>
#include <QList>

class QLabel;
class QListWidget;
class QPushButton;

enum class PowerAction { Shutdown, Restart, Suspend, Hibernate, Lock, Logout };

class PowerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PowerDialog(bool preview);
    void setActions(const QList<PowerAction> &actions, bool loading = false);

Q_SIGNALS:
    void actionConfirmed(PowerAction action);

private:
    QLabel *status;
    QListWidget *choices;
    QPushButton *confirm;
};
