#pragma once

#include "../core/Entities.h"

#include <QMainWindow>

class QLabel;
class QTableWidget;

class RiderWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit RiderWindow(const User &user, QWidget *parent = nullptr);

private slots:
    void refreshAll();
    void refreshAvailable();
    void refreshMine();
    void grabTask();
    void pickUp();
    void deliver();
    void reportFailure();

private:
    User m_user;
    QLabel *m_statsLabel = nullptr;
    QTableWidget *m_availableTable = nullptr;
    QTableWidget *m_mineTable = nullptr;
};
