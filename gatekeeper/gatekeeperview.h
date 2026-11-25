#ifndef GATEKEEPERVIEW_H
#define GATEKEEPERVIEW_H

#include <QMainWindow>
QT_BEGIN_NAMESPACE
namespace Ui
{
class GatekeeperView;
}
QT_END_NAMESPACE

class GatekeeperView : public QMainWindow
{
    Q_OBJECT

public:
    explicit GatekeeperView(QWidget *parent = nullptr);
    ~GatekeeperView() override;
    void showPage(int index);   // 0 = Gatekeeper, 1 = Banned IPs, 2 = Reports

private slots:
    void on_browseButton_clicked();
    void on_analyzeButton_clicked();
    void on_banButton_clicked();
    void on_unbanButton_clicked();
    void on_addIpButton_clicked();
    void on_generateButton_clicked();
    void on_exportCsvButton_clicked();
    void on_exportPdfButton_clicked();

private:
    Ui::GatekeeperView *ui;
};

#endif // GATEKEEPERVIEW_H