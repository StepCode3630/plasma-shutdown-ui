#pragma once

#include "powercore.h"

#include <QDialog>

class QLabel;
class QListWidget;
class QPushButton;

class PowerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PowerDialog(bool preview);
    void setSession(SessionCapabilities session);

Q_SIGNALS:
    void actionConfirmed(PowerAction action);

private:
    bool preview;
    bool initialSelection = true;
    QLabel *status;
    QListWidget *choices;
    QPushButton *confirm;
};
