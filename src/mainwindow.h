#ifndef EA_MAINWINDOW_H
#define EA_MAINWINDOW_H

#include <QMainWindow>

class QButtonGroup;
class QStackedWidget;
class BatchPage;
class SinglePage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void switchPage(int index);
    void showStatus(const QString &message);

private:
    QWidget *buildHeader();
    QWidget *buildSidebar();
    QWidget *buildAboutPage();

    SinglePage *m_single = nullptr;
    BatchPage *m_batch = nullptr;
    QStackedWidget *m_stack = nullptr;
    QButtonGroup *m_navGroup = nullptr;
};

#endif // EA_MAINWINDOW_H
