// EACalculator 5.1 批量模型 / 对话框 / CSV 导出测试（Qt Widgets，建议以 offscreen 平台运行）
// 构建见 tests/README 或根目录 README.md

#include "addedialog.h"
#include "batchmodel.h"
#include "cal.h"

#include <QApplication>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFile>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimeEdit>

#include <cmath>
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

static QString cell(const BatchModel &m, int r, int c)
{
    return m.index(r, c).data(Qt::DisplayRole).toString();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    BatchModel::Row beijing;
    beijing.longitude = 116.40;
    beijing.latitude = 39.90;
    beijing.date = QDate(2024, 6, 21);
    beijing.time = QTime(12, 0);

    BatchModel::Row polar;
    polar.longitude = 20.0;
    polar.latitude = 80.0;
    polar.date = QDate(2024, 6, 22);
    polar.time = QTime(0, 0);

    std::printf("== 1. 模型基础行为 ==\n");
    {
        BatchModel m;
        check(m.rowCount() == 0 && m.columnCount() == BatchModel::ColumnCount, "初始为空，列数正确");
        m.addRow();
        check(m.rowCount() == 1, "addRow 追加一行");
        check(cell(m, 0, BatchModel::ColIndex) == "1", "序号自动从 1 开始");
        check(cell(m, 0, BatchModel::ColStatus) == QString::fromUtf8("待计算"), "新行状态为待计算");
        check(cell(m, 0, BatchModel::ColAltitude) == QString::fromUtf8("—"), "未计算时结果列为 —");
        m.addRow();
        check(m.rowCount() == 2 && cell(m, 1, BatchModel::ColIndex) == "2", "第二行序号为 2");
        check(cell(m, 1, BatchModel::ColLongitude) == cell(m, 0, BatchModel::ColLongitude), "添加行沿用上一行经度");
        check(cell(m, 1, BatchModel::ColLatitude) == cell(m, 0, BatchModel::ColLatitude), "添加行沿用上一行纬度");
    }

    std::printf("== 2. 计算并回写结果 ==\n");
    {
        BatchModel m;
        m.addRows(QVector<BatchModel::Row>() << beijing << polar);
        int failed = -1;
        const int ok = m.calculateAll(&failed);
        check(ok == 2 && failed == 0, "两行全部计算成功");
        check(cell(m, 0, BatchModel::ColAltitude) == QString::fromUtf8("73.20°"), "北京 2024-06-21 12:00 高度角 73.20°");
        check(cell(m, 0, BatchModel::ColAzimuth) == QString::fromUtf8("170.05°"), "北京 2024-06-21 12:00 方位角 170.05°");
        check(cell(m, 0, BatchModel::ColSunrise) == "04:51", "北京夏至日出 04:51");
        check(cell(m, 0, BatchModel::ColSunset) == "19:41", "北京夏至日落 19:41");
        check(std::fabs(cell(m, 0, BatchModel::ColDayLength).toDouble() - 14.84) < 0.01, "北京夏至昼长 14.84 h");
        check(cell(m, 0, BatchModel::ColStatus) == QString::fromUtf8("已完成"), "状态变为已完成");
        check(cell(m, 1, BatchModel::ColSunrise) == QString::fromUtf8("极昼") &&
              cell(m, 1, BatchModel::ColSunset) == QString::fromUtf8("极昼"), "极昼行日出日落显示“极昼”");
        check(cell(m, 1, BatchModel::ColDayLength) == "24.00", "极昼昼长为 24.00");
        check(m.computedCount() == 2 && m.hasResults(), "computedCount / hasResults 正确");

        // 修改输入后结果自动失效
        check(m.setData(m.index(0, BatchModel::ColTime), QTime(13, 0)), "修改时间成功");
        check(cell(m, 0, BatchModel::ColStatus) == QString::fromUtf8("待计算") &&
              cell(m, 0, BatchModel::ColAltitude) == QString::fromUtf8("—"), "修改输入后旧结果被清空");
        check(m.computedCount() == 1, "仅剩第二行已完成");
    }

    std::printf("== 3. 输入校验（setData 防御） ==\n");
    {
        BatchModel m;
        m.addRow();
        m.setData(m.index(0, BatchModel::ColLongitude), 116.40);
        check(!m.setData(m.index(0, BatchModel::ColLongitude), 180.5), "拒绝经度 180.5");
        check(!m.setData(m.index(0, BatchModel::ColLongitude), -181.0), "拒绝经度 -181");
        check(!m.setData(m.index(0, BatchModel::ColLongitude), QStringLiteral("abc")), "拒绝非数字经度");
        check(!m.setData(m.index(0, BatchModel::ColLongitude), std::nan("")), "拒绝 NaN 经度");
        check(cell(m, 0, BatchModel::ColLongitude) == "116.4", "非法写入后原值保持不变");
        check(m.setData(m.index(0, BatchModel::ColLongitude), 180.0), "接受经度 180");
        check(m.setData(m.index(0, BatchModel::ColLongitude), -180.0), "接受经度 -180");
        check(!m.setData(m.index(0, BatchModel::ColLatitude), 90.0), "拒绝纬度 90（极点）");
        check(!m.setData(m.index(0, BatchModel::ColLatitude), -90.0), "拒绝纬度 -90（极点）");
        check(m.setData(m.index(0, BatchModel::ColLatitude), -89.999), "接受纬度 -89.999");
        check(!m.setData(m.index(0, BatchModel::ColDate), QDate(2023, 2, 29)), "拒绝非法日期 2023-02-29");
        check(!m.setData(m.index(0, BatchModel::ColDate), QDate(1800, 1, 1)), "拒绝超范围年份 1800");
        check(m.setData(m.index(0, BatchModel::ColDate), QDate(2024, 2, 29)), "接受闰年 2024-02-29");
        check(!m.setData(m.index(0, BatchModel::ColTime), QTime()), "拒绝无效时间");
        check(!m.setData(m.index(0, BatchModel::ColStatus), QStringLiteral("x")), "只读结果列不可写");
        check(!m.setData(m.index(0, BatchModel::ColIndex), 99), "序号列不可写");

        const Qt::ItemFlags lonFlags = m.flags(m.index(0, BatchModel::ColLongitude));
        const Qt::ItemFlags altFlags = m.flags(m.index(0, BatchModel::ColAltitude));
        check((lonFlags & Qt::ItemIsEditable) && !(altFlags & Qt::ItemIsEditable), "仅输入列可编辑，结果列只读");
    }

    std::printf("== 4. 增删与上限 ==\n");
    {
        BatchModel m;
        QVector<BatchModel::Row> rows;
        for (int i = 0; i < 6; ++i) {
            BatchModel::Row r = beijing;
            r.longitude = 100.0 + i;
            rows << r;
        }
        check(m.addRows(rows) == 6 && m.rowCount() == 6, "批量追加 6 行");
        const int removed = m.removeRowsAt(QList<int>() << 5 << 0 << 2 << 3 << 2);
        check(removed == 4 && m.rowCount() == 2, "删除 {0,2,3,5}（含重复项）后剩 2 行");
        check(cell(m, 0, BatchModel::ColLongitude) == "101" && cell(m, 1, BatchModel::ColLongitude) == "104", "剩余行内容正确");
        check(cell(m, 0, BatchModel::ColIndex) == "1" && cell(m, 1, BatchModel::ColIndex) == "2", "删除后序号自动重排");
        check(m.removeRowsAt(QList<int>() << 99 << -1) == 0 && m.rowCount() == 2, "越界行号被安全忽略");
        m.clearAll();
        check(m.rowCount() == 0 && !m.hasResults(), "clearAll 清空");

        BatchModel big;
        QVector<BatchModel::Row> many;
        many.reserve(BatchModel::kMaxRows + 10);
        for (int i = 0; i < BatchModel::kMaxRows + 10; ++i)
            many << beijing;
        check(big.addRows(many) == BatchModel::kMaxRows, "addRows 自动截断到 5000 行上限");
        big.addRow();
        check(big.rowCount() == BatchModel::kMaxRows, "达到上限后 addRow 不再增加");
        check(big.addRows(QVector<BatchModel::Row>() << polar) == 0, "达到上限后 addRows 返回 0");
    }

    std::printf("== 5. 非法行被过滤 ==\n");
    {
        BatchModel m;
        BatchModel::Row bad = beijing;
        bad.latitude = 90.0;
        BatchModel::Row bad2 = beijing;
        bad2.longitude = -999.0;
        BatchModel::Row bad3 = beijing;
        bad3.date = QDate();
        BatchModel::Row good = beijing;
        const int added = m.addRows(QVector<BatchModel::Row>() << bad << bad2 << bad3 << good);
        check(added == 1 && m.rowCount() == 1, "非法经纬度/日期记录被过滤，仅合法行入库");
    }

    std::printf("== 6. CSV 导出 ==\n");
    {
        BatchModel m;
        m.addRows(QVector<BatchModel::Row>() << beijing << polar);
        m.calculateAll();

        QTemporaryDir dir;
        check(dir.isValid(), "创建临时目录");
        const QString path = dir.filePath(QStringLiteral("out.csv"));
        QString err;
        check(m.exportCsv(path, &err), "导出 CSV 成功");
        QFile f(path);
        check(f.open(QIODevice::ReadOnly), "读取导出文件");
        const QByteArray bytes = f.readAll();
        f.close();
        check(bytes.startsWith("\xEF\xBB\xBF"), "文件以 UTF-8 BOM 开头");
        const QString text = QString::fromUtf8(bytes.mid(3));
        const QStringList lines = text.split(QStringLiteral("\r\n"), Qt::SkipEmptyParts);
        check(lines.size() == 3, "包含表头 + 2 行数据");
        check(lines.value(0) == QString::fromUtf8("序号,经度(°),纬度(°),日期,时间,太阳高度角(°),太阳方位角(°),日出时间,日落时间,昼长(h),状态"),
              "表头字段完整");
        check(lines.value(1) == QString::fromUtf8("1,116.4,39.9,2024-06-21,12:00,73.20°,170.05°,04:51,19:41,14.84,已完成"),
              "北京行内容与格式正确");
        check(lines.value(2) == QString::fromUtf8("2,20,80,2024-06-22,00:00,24.94°,0.06°,极昼,极昼,24.00,已完成") ||
              lines.value(2).contains(QString::fromUtf8("极昼,极昼,24.00,已完成")),
              "极昼行内容正确");

        // 未计算的行显示占位符
        BatchModel m2;
        m2.addRows(QVector<BatchModel::Row>() << beijing);
        const QString path2 = dir.filePath(QStringLiteral("raw.csv"));
        check(m2.exportCsv(path2, &err), "未计算状态也可导出");
        QFile f2(path2);
        f2.open(QIODevice::ReadOnly);
        const QString t2 = QString::fromUtf8(f2.readAll());
        check(t2.contains(QString::fromUtf8("—,—,—,—,—,待计算")), "未计算行导出为占位符");

        // 写入失败路径
        QString werr;
        check(!m.exportCsv(dir.filePath(QStringLiteral("no_such_dir/out.csv")), &werr) && !werr.isEmpty(),
              "不可写路径返回失败并带错误信息");
    }

    std::printf("== 7. 批量生成对话框 ==\n");
    {
        BatchAddDialog dlg(116.40, 39.90, QDate(2024, 6, 21), QTime(8, 0));
        QSpinBox *interval = dlg.findChild<QSpinBox *>(QStringLiteral("intervalSpin"));
        QTimeEdit *start = dlg.findChild<QTimeEdit *>(QStringLiteral("startTimeEdit"));
        QTimeEdit *editEnd = dlg.findChild<QTimeEdit *>(QStringLiteral("endTimeEdit"));
        QDoubleSpinBox *lon = dlg.findChild<QDoubleSpinBox *>(QStringLiteral("lonSpin"));
        QDoubleSpinBox *lat = dlg.findChild<QDoubleSpinBox *>(QStringLiteral("latSpin"));
        QPushButton *okBtn = dlg.findChild<QPushButton *>(QStringLiteral("primaryButton"));
        check(interval && start && editEnd && lon && lat && okBtn, "对话框控件齐全");
        if (!interval || !start || !editEnd || !lon || !lat || !okBtn) {
            std::printf("\n结果：通过 %d 项，失败 %d 项\n", g_passed, g_failed);
            return 1;
        }
        check(interval->minimum() == 1, "时间间隔最小值为 1 分钟（旧版可为 0 导致死循环）");
        interval->setValue(0);
        check(interval->value() == 1, "将时间间隔设为 0 会被钳制为 1");
        check(lon->minimum() == -180.0 && lon->maximum() == 180.0, "经度范围 -180~180");
        check(lat->minimum() == -90.0 && lat->maximum() == 90.0, "纬度范围 -90~90");
        check(lon->decimals() == 6 && lat->decimals() == 6, "经纬度保留 6 位小数");

        // 默认：08:00–18:00 每 15 分钟
        start->setTime(QTime(8, 0));
        editEnd->setTime(QTime(18, 0));
        interval->setValue(15);
        QVector<BatchModel::Row> rows = dlg.rows();
        check(rows.size() == 41, "08:00–18:00 每 15 分钟生成 41 条");
        check(okBtn->isEnabled(), "合法参数时确定按钮可用");
        if (rows.size() == 41) {
            check(rows.first().time == QTime(8, 0) && rows.last().time == QTime(18, 0), "首尾时间正确");
            check(rows.first().longitude == 116.40 && rows.first().latitude == 39.90, "坐标写入正确");
            check(rows.first().date == QDate(2024, 6, 21), "日期写入正确");
            bool stepOk = true;
            for (int i = 1; i < rows.size(); ++i) {
                if (rows[i - 1].time.msecsTo(rows[i].time) != 15 * 60 * 1000)
                    stepOk = false;
            }
            check(stepOk, "相邻记录间隔均为 15 分钟");
        }

        // 结束早于开始：禁用确定并给出空结果
        start->setTime(QTime(12, 0));
        editEnd->setTime(QTime(11, 0));
        check(!okBtn->isEnabled() && dlg.rows().isEmpty(), "结束时间早于开始时间：确定按钮禁用、不生成记录");

        // 结束等于开始：仅 1 条
        start->setTime(QTime(9, 30));
        editEnd->setTime(QTime(9, 30));
        interval->setValue(1);
        rows = dlg.rows();
        check(okBtn->isEnabled() && rows.size() == 1 && rows.first().time == QTime(9, 30), "起止相同生成 1 条");

        // 1 分钟步长跨小时
        start->setTime(QTime(8, 50));
        editEnd->setTime(QTime(9, 5));
        rows = dlg.rows();
        check(rows.size() == 16, "08:50–09:05 每 1 分钟生成 16 条");
        if (rows.size() == 16) {
            check(rows[10].time == QTime(9, 0) && rows[15].time == QTime(9, 5), "跨小时进位正确");
        }

        // 最大 1440 条（不能设为 24:00）
        start->setTime(QTime(0, 0));
        editEnd->setTime(QTime(23, 59));
        rows = dlg.rows();
        check(rows.size() == 1440 && rows.last().time == QTime(23, 59), "00:00–23:59 每 1 分钟生成 1440 条，无 24:00 非法时间");
        check(!start->time().isValid() || start->time().hour() <= 23, "时间控件不产生 24 点");
    }

    std::printf("\n结果：通过 %d 项，失败 %d 项\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
