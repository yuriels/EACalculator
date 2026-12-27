// EACalculator 5.1 主界面交互测试（建议以 offscreen 平台运行）
// 覆盖：单次计算错误提示与恢复、均时差开关、页面导航、批量表格增删改与重新计算。

#include "batchmodel.h"
#include "mainwindow.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableView>
#include <QTimer>

#include <cstdio>

static int g_passed = 0;
static int g_failed = 0;

static void check(bool cond, const char *name)
{
    if (cond) {
        ++g_passed;
        std::printf("  [PASS] %s\n", name);
    } else {
        ++g_failed;
        std::printf("  [FAIL] %s\n", name);
    }
}

static void pump()
{
    QEventLoop loop;
    QTimer::singleShot(30, &loop, &QEventLoop::quit);
    loop.exec();
}

static bool clickVisible(QWidget *root, const QString &text)
{
    const QList<QPushButton *> buttons = root->findChildren<QPushButton *>();
    for (QPushButton *b : buttons) {
        if (b->isVisible() && b->text() == text) {
            b->click();
            pump();
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("EACalculatorTest"));
    QCoreApplication::setOrganizationName(QStringLiteral("EACalculatorTest"));

    MainWindow w;
    w.show();
    pump();

    std::printf("== 1. 主窗体与导航 ==\n");
    check(w.windowTitle().contains(QStringLiteral("EA Calculator")), "窗口标题包含 EA Calculator");
    check(w.minimumWidth() == 1220 && w.minimumHeight() == 700, "窗口设置了合理的最小尺寸");
    QStackedWidget *stack = w.findChild<QStackedWidget *>(QStringLiteral("pages"));
    check(stack && stack->count() == 3, "页面栈包含 3 个页面（单次/批量/关于）");
    check(stack && stack->currentIndex() == 0, "启动默认进入单次计算页");
    if (!stack) {
        std::printf("\n结果：通过 %d 项，失败 %d 项\n", g_passed, g_failed);
        return 1;
    }

    std::printf("== 2. 单次计算：校验、错误恢复与均时差开关 ==\n");
    {
        const QList<QDoubleSpinBox *> spins = w.findChildren<QDoubleSpinBox *>();
        QCheckBox *eot = w.findChild<QCheckBox *>();
        QLabel *error = w.findChild<QLabel *>(QStringLiteral("errorLabel"));
        const QList<QLabel *> statValues = w.findChildren<QLabel *>(QStringLiteral("statValue"));
        const QList<QLabel *> detailValues = w.findChildren<QLabel *>(QStringLiteral("detailValue"));
        check(spins.size() == 2 && eot && error && statValues.size() == 3 && detailValues.size() == 8, "单次页控件齐全");
        if (spins.size() == 2 && eot && error && statValues.size() == 3 && detailValues.size() == 8) {
            QDoubleSpinBox *lon = spins[0];
            QDoubleSpinBox *lat = spins[1];
            check(lon->minimum() == -180.0 && lon->maximum() == 180.0 && lon->decimals() == 6, "经度输入范围与精度正确");
            check(lat->minimum() == -90.0 && lat->maximum() == 90.0 && lat->decimals() == 6, "纬度输入范围与精度正确");
            check(statValues[0]->text() != QString::fromUtf8("—"), "启动后自动完成一次默认计算");

            // 非法：极点纬度 → 内联错误提示
            lat->setValue(90.0);
            check(clickVisible(&w, QString::fromUtf8("开始计算")), "点击开始计算");
            check(!error->isHidden() && error->text().contains(QString::fromUtf8("纬度")), "纬度 90° 时显示内联错误提示");

            // 恢复合法纬度 → 错误消失、结果刷新
            lat->setValue(39.90);
            clickVisible(&w, QString::fromUtf8("开始计算"));
            check(error->isHidden(), "修正输入后错误提示隐藏");
            check(statValues[0]->text().endsWith(QString::fromUtf8("°")), "高度角为度数格式");

            // 关闭均时差
            eot->setChecked(false);
            clickVisible(&w, QString::fromUtf8("开始计算"));
            check(detailValues[4]->text() == QString::fromUtf8("未启用"), "关闭均时差后详情显示“未启用”");
            eot->setChecked(true);
            clickVisible(&w, QString::fromUtf8("开始计算"));
            check(detailValues[4]->text().contains(QStringLiteral("min")), "开启均时差后详情显示分钟数");

            // 填入当前时间不改变页面
            check(clickVisible(&w, QString::fromUtf8("填入当前时间")), "点击填入当前时间");
            check(stack->currentIndex() == 0, "仍停留在单次计算页");

            // 重置
            check(clickVisible(&w, QString::fromUtf8("重置参数")), "点击重置参数");
            check(statValues[0]->text() == QString::fromUtf8("—"), "重置后清空结果");
        }
    }

    std::printf("== 3. 批量计算页交互 ==\n");
    {
        check(clickVisible(&w, QString::fromUtf8("批量计算")), "切换到批量计算页");
        check(stack->currentIndex() == 1, "页面栈切换到批量页");
        QTableView *table = w.findChild<QTableView *>(QStringLiteral("batchTable"));
        QLabel *summary = w.findChild<QLabel *>(QStringLiteral("summaryLabel"));
        check(table && summary, "批量表格与汇总标签存在");
        if (table && summary) {
            QAbstractItemModel *m = table->model();
            check(m && m->rowCount() == 0, "初始表格为空");
            check(summary->text().contains(QString::fromUtf8("暂无记录")), "初始汇总显示暂无记录");

            for (int i = 0; i < 3; ++i)
                clickVisible(&w, QString::fromUtf8("添加行"));
            check(m->rowCount() == 3, "点击添加行 3 次得到 3 条记录");
            check(clickVisible(&w, QString::fromUtf8("开始计算")), "点击批量开始计算");
            bool allDone = true;
            for (int r = 0; r < 3; ++r) {
                if (m->index(r, BatchModel::ColStatus).data().toString() != QString::fromUtf8("已完成"))
                    allDone = false;
            }
            check(allDone, "3 条记录全部计算完成");
            check(summary->text().contains(QString::fromUtf8("共 3 条记录")) &&
                  summary->text().contains(QString::fromUtf8("已完成 3 条")), "汇总显示共 3 条、已完成 3 条");

            table->selectRow(1);
            check(clickVisible(&w, QString::fromUtf8("删除选中行")), "删除选中的第 2 行");
            check(m->rowCount() == 2, "删除后剩 2 条记录");
            check(m->index(0, BatchModel::ColIndex).data().toInt() == 1 &&
                  m->index(1, BatchModel::ColIndex).data().toInt() == 2, "删除后序号自动重排为 1、2");

            // 修改输入后结果失效，重新计算恢复
            check(m->setData(m->index(0, BatchModel::ColTime), QTime(13, 0), Qt::EditRole), "修改第 1 行时间");
            check(m->index(0, BatchModel::ColStatus).data().toString() == QString::fromUtf8("待计算"), "修改后该行状态变为待计算");
            check(summary->text().contains(QString::fromUtf8("待计算 1 条")), "汇总显示待计算 1 条");
            clickVisible(&w, QString::fromUtf8("开始计算"));
            check(m->index(0, BatchModel::ColStatus).data().toString() == QString::fromUtf8("已完成") &&
                  summary->text().contains(QString::fromUtf8("已完成 2 条")), "重新计算后全部完成");
        }
    }

    std::printf("== 4. 关于页 ==\n");
    {
        check(clickVisible(&w, QString::fromUtf8("关于与说明")), "切换到关于与说明页");
        check(stack->currentIndex() == 2, "页面栈切换到关于页");
        check(clickVisible(&w, QString::fromUtf8("单次计算")) && stack->currentIndex() == 0, "可返回单次计算页");
    }

    w.close();
    std::printf("\n结果：通过 %d 项，失败 %d 项\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
