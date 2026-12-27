// 界面截图工具：以离屏/窗口平台渲染各页面为 PNG，用于视觉走查。
// 用法：screenshot.exe <输出目录>

#include "addedialog.h"
#include "mainwindow.h"

#include <QApplication>
#include <QDate>
#include <QDateEdit>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFont>
#include <QPushButton>
#include <QTime>
#include <QTimeEdit>
#include <QTimer>

static void wait(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

static bool clickVisible(QWidget *root, const QString &text)
{
    const QList<QPushButton *> buttons = root->findChildren<QPushButton *>();
    for (QPushButton *b : buttons) {
        if (b->isVisible() && b->text() == text) {
            b->click();
            wait(120);
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("EACalculatorShot"));
    QCoreApplication::setOrganizationName(QStringLiteral("EACalculatorTest"));

    QFont font;
    font.setFamilies(QStringList() << QStringLiteral("Microsoft YaHei UI")
                                   << QStringLiteral("Microsoft YaHei") << QStringLiteral("Segoe UI"));
    font.setPointSize(10);
    app.setFont(font);
    QFile qss(QStringLiteral(":/styles/style.qss"));
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
        qss.close();
    }

    const QString outDir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QDir::currentPath();
    QDir().mkpath(outDir);

    MainWindow w;
    w.resize(1320, 840);
    w.show();
    wait(300);

    // 单次计算：填入夏至日 10:30，展示上午的太阳轨迹
    const QList<QDateEdit *> dates = w.findChildren<QDateEdit *>();
    if (!dates.isEmpty())
        dates.first()->setDate(QDate(2024, 6, 21));
    const QList<QTimeEdit *> times = w.findChildren<QTimeEdit *>();
    if (!times.isEmpty())
        times.first()->setTime(QTime(10, 30));
    clickVisible(&w, QString::fromUtf8("开始计算"));
    wait(200);
    w.grab().save(QDir(outDir).filePath(QStringLiteral("01_single.png")));

    // 批量计算
    clickVisible(&w, QString::fromUtf8("批量计算"));
    for (int i = 0; i < 4; ++i)
        clickVisible(&w, QString::fromUtf8("添加行"));
    clickVisible(&w, QString::fromUtf8("开始计算"));
    wait(200);
    w.grab().save(QDir(outDir).filePath(QStringLiteral("02_batch.png")));

    // 关于与说明
    clickVisible(&w, QString::fromUtf8("关于与说明"));
    wait(150);
    w.grab().save(QDir(outDir).filePath(QStringLiteral("03_about.png")));

    // 最小尺寸走查
    w.resize(1220, 700);
    clickVisible(&w, QString::fromUtf8("单次计算"));
    wait(250);
    w.grab().save(QDir(outDir).filePath(QStringLiteral("05_single_min.png")));
    clickVisible(&w, QString::fromUtf8("批量计算"));
    wait(250);
    w.grab().save(QDir(outDir).filePath(QStringLiteral("06_batch_min.png")));
    w.resize(1320, 840);
    wait(150);

    // 批量生成对话框
    BatchAddDialog dlg(116.40, 39.90, QDate(2024, 6, 21), QTime(8, 0));
    dlg.show();
    wait(250);
    dlg.grab().save(QDir(outDir).filePath(QStringLiteral("04_dialog.png")));
    dlg.close();

    return 0;
}
