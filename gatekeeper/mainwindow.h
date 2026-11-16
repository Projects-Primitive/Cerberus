#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow> // Main window class inherit korar jonno

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow; // UI design class declaration
}
QT_END_NAMESPACE

// Main Application Window Class
class MainWindow : public QMainWindow
{
    Q_OBJECT // Qt signal o slot mechanism enable kore

public:
    // Window create o destroy korar constructor & destructor
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // Button Click Event Functions (Slots)
    void on_browseButton_clicked();       // Browse button click hole ei function cholbe
    void on_analyzeButton_clicked();    // Analyze Log button click hole ei function cholbe
    void on_banButton_clicked();        // Add to Banned List button click hole ei function cholbe

    void on_unbanButton_clicked();

    void on_addIpButton_clicked();

    void on_generateButton_clicked();

    void on_exportCsvButton_clicked();

    void on_exportPdfButton_clicked();

private:
    Ui::MainWindow *ui; // UI components-gulo access korar jonno pointer

};
#endif // MAINWINDOW_H