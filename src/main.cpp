#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QStringList>

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    // 高分屏适配（Qt 6 默认开启）
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("EACalculator"));
    QCoreApplication::setApplicationVersion(QStringLiteral("5.1.0"));
    QCoreApplication::setOrganizationName(QStringLiteral("EACalculator"));

    // 界面字体：优先使用微软雅黑 UI，缺失时自动回退
    QFont font;
    font.setFamilies(QStringList() << QStringLiteral("Microsoft YaHei UI")
                                   << QStringLiteral("Microsoft YaHei")
                                   << QStringLiteral("Segoe UI"));
    font.setPointSize(10);
    app.setFont(font);

    // 全局样式表
    QFile qss(QStringLiteral(":/styles/style.qss"));
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
        qss.close();
    }

    MainWindow window;
    window.show();
    return app.exec();
}
