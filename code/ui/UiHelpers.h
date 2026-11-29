#pragma once

#include <QAbstractItemView>
#include <QHeaderView>
#include <QMessageBox>
#include <QString>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVariant>

namespace Ui {
inline QString money(double value)
{
    return QStringLiteral("¥%1").arg(value, 0, 'f', 2);
}

inline QTableWidgetItem *item(const QString &text, const QVariant &id = QVariant())
{
    auto *result = new QTableWidgetItem(text);
    if (id.isValid()) {
        result->setData(Qt::UserRole, id);
    }
    return result;
}

inline void setupTable(QTableWidget *table, const QStringList &headers)
{
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setAlternatingRowColors(true);
}

inline int selectedId(QTableWidget *table, int idColumn = 0)
{
    const auto items = table->selectedItems();
    if (items.isEmpty()) {
        return 0;
    }
    QTableWidgetItem *cell = table->item(items.first()->row(), idColumn);
    return cell ? cell->data(Qt::UserRole).toInt() : 0;
}

inline void info(QWidget *parent, const QString &message)
{
    QMessageBox::information(parent, QStringLiteral("提示"), message);
}

inline void error(QWidget *parent, const QString &message)
{
    QMessageBox::warning(parent, QStringLiteral("提示"), message);
}

inline bool confirm(QWidget *parent, const QString &message)
{
    return QMessageBox::question(parent, QStringLiteral("确认"), message,
                                 QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
}
}
