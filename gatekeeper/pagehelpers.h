#ifndef PAGEHELPERS_H
#define PAGEHELPERS_H

#include <QTableWidget>
#include <QHeaderView>
#include <QString>
#include <QColor>
#include <QFont>

inline QString cellText(QTableWidget *table, int row, int col)
{
    QTableWidgetItem *it = table->item(row, col);
    return it ? it->text() : QString();
}

inline QTableWidgetItem *makeItem(const QString &text)
{
    auto *it = new QTableWidgetItem(text);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    return it;
}

inline void setupTable(QTableWidget *t)
{
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setVisible(false);
    t->setCornerButtonEnabled(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
}

inline void styleHeader(QTableWidget *t)
{
    QHeaderView *h = t->horizontalHeader();
    h->setVisible(true);
    h->setDefaultAlignment(Qt::AlignCenter);
    h->setSectionResizeMode(QHeaderView::Stretch);
    h->setHighlightSections(false);
    h->setFixedHeight(36);

    h->setStyleSheet(R"(
        QHeaderView::section {
            background-color: #16233b;
            color: #4da3ff;
            font-weight: bold;
            font-size: 10pt;
            border: none;
            border-bottom: 1px solid #1c2a44;
            padding: 6px;
        }
    )");
}
#endif // PAGEHELPERS_H