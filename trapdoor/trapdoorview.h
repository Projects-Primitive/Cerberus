#ifndef TRAPDOORVIEW_H
#define TRAPDOORVIEW_H

#include <QWidget>
#include <QTcpServer>

namespace Ui {
class TrapdoorView;
}

class TrapdoorView : public QWidget
{
    Q_OBJECT

public:
    explicit TrapdoorView(QWidget *parent = nullptr);
    ~TrapdoorView();
private slots:
    void onStartClicked();
    void onStopClicked();
    void onNewConnection();
    void onClearClicked();
    void onExportClicked();

private:
    void setupDatabase();
    void loadHits();
    Ui::TrapdoorView *ui;
    QTcpServer *server;
    QHash<QString, QDateTime> lastHit;

};

#endif // TRAPDOORVIEW_H