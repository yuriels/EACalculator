#include "batchpage.h"
#include "addedialog.h"
#include "batchmodel.h"
#include "delegates.h"

#include <QAbstractItemView>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QTableView>
#include <QVBoxLayout>

namespace {

QPushButton *makeToolButton(const QString &text, const QString &tip, const QString &objectName, QWidget *parent)
{
    QPushButton *b = new QPushButton(text, parent);
    b->setObjectName(objectName);
    b->setToolTip(tip);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

} // namespace

BatchPage::BatchPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    // ---- 标题行 ----
    QHBoxLayout *header = new QHBoxLayout;
    header->setSpacing(12);
    QVBoxLayout *titleBox = new QVBoxLayout;
    titleBox->setSpacing(2);
    QLabel *title = new QLabel(QString::fromUtf8("批量计算"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    QLabel *sub = new QLabel(QString::fromUtf8("在表格中录入多组观测点与时间，一键计算并导出结果"), this);
    sub->setObjectName(QStringLiteral("pageSub"));
    titleBox->addWidget(title);
    titleBox->addWidget(sub);
    header->addLayout(titleBox);
    header->addStretch(1);

    QPushButton *calcBtn = new QPushButton(QString::fromUtf8("开始计算"), this);
    calcBtn->setObjectName(QStringLiteral("primaryButton"));
    calcBtn->setCursor(Qt::PointingHandCursor);
    calcBtn->setMinimumHeight(40);
    calcBtn->setMinimumWidth(128);
    calcBtn->setToolTip(QString::fromUtf8("计算表格中全部记录（Ctrl+Return）"));
    header->addWidget(calcBtn);
    root->addLayout(header);

    // ---- 工具栏 ----
    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->setSpacing(10);
    QPushButton *addBtn = makeToolButton(QString::fromUtf8("添加行"),
                                         QString::fromUtf8("在末尾追加一行，沿用上一行的坐标与日期"),
                                         QStringLiteral("secondaryButton"), this);
    QPushButton *genBtn = makeToolButton(QString::fromUtf8("批量生成…"),
                                         QString::fromUtf8("按固定时间间隔批量生成同一观测点的多行记录"),
                                         QStringLiteral("secondaryButton"), this);
    QPushButton *delBtn = makeToolButton(QString::fromUtf8("删除选中行"),
                                         QString::fromUtf8("删除表格中选中的行（快捷键 Ctrl+Delete）"),
                                         QStringLiteral("secondaryButton"), this);
    QPushButton *clearBtn = makeToolButton(QString::fromUtf8("清空全部"),
                                           QString::fromUtf8("清空表格中的全部记录"),
                                           QStringLiteral("dangerButton"), this);
    QPushButton *exportBtn = makeToolButton(QString::fromUtf8("导出 CSV"),
                                            QString::fromUtf8("将当前表格（含计算结果）导出为 CSV 文件，可用 Excel 打开"),
                                            QStringLiteral("secondaryButton"), this);
    toolbar->addWidget(addBtn);
    toolbar->addWidget(genBtn);
    toolbar->addWidget(delBtn);
    toolbar->addWidget(clearBtn);
    toolbar->addStretch(1);
    toolbar->addWidget(exportBtn);
    root->addLayout(toolbar);

    // ---- 表格 ----
    QFrame *tableCard = new QFrame(this);
    tableCard->setObjectName(QStringLiteral("card"));
    QVBoxLayout *tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(1, 1, 1, 1);
    tableLayout->setSpacing(0);

    m_model = new BatchModel(this);
    m_table = new QTableView(tableCard);
    m_table->setObjectName(QStringLiteral("batchTable"));
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->setTextElideMode(Qt::ElideRight);
    m_table->setFocusPolicy(Qt::StrongFocus);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->verticalHeader()->setMinimumSectionSize(32);

    QHeaderView *hh = m_table->horizontalHeader();
    hh->setHighlightSections(false);
    hh->setDefaultAlignment(Qt::AlignCenter);
    hh->setFixedHeight(42);
    hh->setSectionResizeMode(QHeaderView::Interactive);
    hh->setStretchLastSection(true);
    const int widths[BatchModel::ColumnCount] = { 48, 88, 88, 98, 70, 82, 82, 66, 66, 72, 86 };
    for (int c = 0; c < BatchModel::ColumnCount; ++c)
        m_table->setColumnWidth(c, widths[c]);

    m_table->setItemDelegateForColumn(BatchModel::ColLongitude, new CoordinateDelegate(-180.0, 180.0, this));
    m_table->setItemDelegateForColumn(BatchModel::ColLatitude, new CoordinateDelegate(-90.0, 90.0, this));
    m_table->setItemDelegateForColumn(BatchModel::ColDate, new DateDelegate(this));
    m_table->setItemDelegateForColumn(BatchModel::ColTime, new TimeDelegate(this));

    tableLayout->addWidget(m_table);
    root->addWidget(tableCard, 1);

    // ---- 底部汇总 ----
    QHBoxLayout *footer = new QHBoxLayout;
    m_summary = new QLabel(QString::fromUtf8("暂无记录"), this);
    m_summary->setObjectName(QStringLiteral("summaryLabel"));
    QLabel *hint = new QLabel(QString::fromUtf8("双击单元格编辑参数 · 选中整行后 Ctrl+Delete 删除"), this);
    hint->setObjectName(QStringLiteral("hintLabel"));
    footer->addWidget(m_summary);
    footer->addStretch(1);
    footer->addWidget(hint);
    root->addLayout(footer);

    // ---- 信号连接 ----
    connect(addBtn, &QPushButton::clicked, this, &BatchPage::onAddRow);
    connect(genBtn, &QPushButton::clicked, this, &BatchPage::onBatchGenerate);
    connect(delBtn, &QPushButton::clicked, this, &BatchPage::onDeleteSelected);
    connect(clearBtn, &QPushButton::clicked, this, &BatchPage::onClearAll);
    connect(calcBtn, &QPushButton::clicked, this, &BatchPage::onCalculate);
    connect(exportBtn, &QPushButton::clicked, this, &BatchPage::onExportCsv);

    QShortcut *delShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Delete")), m_table);
    delShortcut->setContext(Qt::WidgetShortcut);
    connect(delShortcut, &QShortcut::activated, this, &BatchPage::onDeleteSelected);

    QShortcut *calcShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Return")), this);
    calcShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(calcShortcut, &QShortcut::activated, this, &BatchPage::onCalculate);
    QShortcut *calcShortcut2 = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Enter")), this);
    calcShortcut2->setContext(Qt::WidgetWithChildrenShortcut);
    connect(calcShortcut2, &QShortcut::activated, this, &BatchPage::onCalculate);

    connect(m_model, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &, int, int) { updateSummary(); });
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, [this](const QModelIndex &, int, int) { updateSummary(); });
    connect(m_model, &QAbstractItemModel::modelReset, this, [this]() { updateSummary(); });
    connect(m_model, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QVector<int> &) { updateSummary(); });
}

void BatchPage::updateSummary()
{
    const int total = m_model->rowCount();
    if (total == 0) {
        m_summary->setText(QString::fromUtf8("暂无记录 · 点击“添加行”或“批量生成…”开始录入"));
        return;
    }
    int computed = 0;
    int failed = 0;
    for (int r = 0; r < total; ++r) {
        const QString status = m_model->index(r, BatchModel::ColStatus).data(Qt::DisplayRole).toString();
        if (status == QString::fromUtf8("已完成"))
            ++computed;
        else if (status != QString::fromUtf8("待计算"))
            ++failed;
    }
    QString text = QString::fromUtf8("共 %1 条记录 · 已完成 %2 条").arg(total).arg(computed);
    if (failed > 0)
        text += QString::fromUtf8(" · 失败 %1 条").arg(failed);
    if (computed + failed < total)
        text += QString::fromUtf8(" · 待计算 %1 条").arg(total - computed - failed);
    m_summary->setText(text);
}

void BatchPage::onAddRow()
{
    if (m_model->rowCount() >= BatchModel::kMaxRows) {
        QMessageBox::information(this, QString::fromUtf8("已达上限"),
                                 QString::fromUtf8("单次最多支持 %1 条记录。").arg(BatchModel::kMaxRows));
        return;
    }
    m_model->addRow();
    const int row = m_model->rowCount() - 1;
    const QModelIndex idx = m_model->index(row, BatchModel::ColLongitude);
    m_table->scrollTo(idx);
    m_table->selectRow(row);
    emit statusMessage(QString::fromUtf8("已添加第 %1 行，双击单元格可编辑参数").arg(row + 1));
}

void BatchPage::onBatchGenerate()
{
    double lon = 116.40;
    double lat = 39.90;
    QDate date = QDate::currentDate();
    QTime time(8, 0);
    if (m_model->rowCount() > 0) {
        const int last = m_model->rowCount() - 1;
        lon = m_model->index(last, BatchModel::ColLongitude).data(Qt::EditRole).toDouble();
        lat = m_model->index(last, BatchModel::ColLatitude).data(Qt::EditRole).toDouble();
        date = m_model->index(last, BatchModel::ColDate).data(Qt::EditRole).toDate();
        const QTime lastTime = m_model->index(last, BatchModel::ColTime).data(Qt::EditRole).toTime();
        if (lastTime.isValid())
            time = lastTime;
    }

    const int remaining = BatchModel::kMaxRows - m_model->rowCount();
    if (remaining <= 0) {
        QMessageBox::information(this, QString::fromUtf8("已达上限"),
                                 QString::fromUtf8("单次最多支持 %1 条记录，请先删除部分记录。").arg(BatchModel::kMaxRows));
        return;
    }

    BatchAddDialog dlg(lon, lat, date, time, this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    const QVector<BatchModel::Row> rows = dlg.rows();
    if (rows.isEmpty())
        return;
    const int added = m_model->addRows(rows);
    if (added < rows.size()) {
        emit statusMessage(QString::fromUtf8("已达到单次上限 %1 条，本次实际生成 %2 条记录")
                               .arg(BatchModel::kMaxRows).arg(added));
    } else {
        emit statusMessage(QString::fromUtf8("已批量生成 %1 条记录").arg(added));
    }
    if (added > 0) {
        const QModelIndex idx = m_model->index(m_model->rowCount() - added, BatchModel::ColTime);
        m_table->scrollTo(idx, QAbstractItemView::PositionAtTop);
    }
}

void BatchPage::onDeleteSelected()
{
    // 正在编辑单元格（焦点在编辑器子控件上）时不删除行，避免误操作
    QWidget *focus = m_table->focusWidget();
    if (focus && focus != m_table && focus != m_table->viewport())
        return;
    QList<int> rows;
    if (m_table->selectionModel()) {
        const QModelIndexList selected = m_table->selectionModel()->selectedRows();
        for (const QModelIndex &idx : selected)
            rows.append(idx.row());
    }
    if (rows.isEmpty()) {
        emit statusMessage(QString::fromUtf8("请先选中要删除的行"));
        return;
    }
    const int removed = m_model->removeRowsAt(rows);
    emit statusMessage(QString::fromUtf8("已删除 %1 条记录").arg(removed));
}

void BatchPage::onClearAll()
{
    const int total = m_model->rowCount();
    if (total == 0) {
        emit statusMessage(QString::fromUtf8("表格已为空"));
        return;
    }
    const QMessageBox::StandardButton ret = QMessageBox::question(
        this, QString::fromUtf8("清空确认"),
        QString::fromUtf8("确定要清空全部 %1 条记录吗？\n此操作不可撤销。").arg(total),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_model->clearAll();
    emit statusMessage(QString::fromUtf8("已清空全部 %1 条记录").arg(total));
}

void BatchPage::onCalculate()
{
    if (m_model->rowCount() == 0) {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("请先点击“添加行”或“批量生成…”录入至少一条记录。"));
        return;
    }
    int failed = 0;
    const int ok = m_model->calculateAll(&failed);
    const int total = m_model->rowCount();
    if (failed == 0) {
        emit statusMessage(QString::fromUtf8("计算完成：共 %1 条记录，全部计算成功").arg(total));
    } else {
        emit statusMessage(QString::fromUtf8("计算完成：成功 %1 条，失败 %2 条（失败原因见“状态”列）").arg(ok).arg(failed));
    }
}

void BatchPage::onExportCsv()
{
    if (m_model->rowCount() == 0) {
        QMessageBox::information(this, QString::fromUtf8("提示"), QString::fromUtf8("当前没有可导出的记录。"));
        return;
    }
    if (!m_model->hasResults()) {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("请先点击“开始计算”生成结果，再导出 CSV。"));
        return;
    }

    const QString fileName = QStringLiteral("EACalculator_%1.csv")
                                 .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmm")));
    QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (defaultDir.isEmpty())
        defaultDir = QDir::homePath();

    QString path = QFileDialog::getSaveFileName(this, QString::fromUtf8("导出计算结果"),
                                                QDir(defaultDir).filePath(fileName),
                                                QString::fromUtf8("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive))
        path += QStringLiteral(".csv");

    QString err;
    if (!m_model->exportCsv(path, &err)) {
        QMessageBox::critical(this, QString::fromUtf8("导出失败"),
                              QString::fromUtf8("无法写入文件：\n%1").arg(err));
        emit statusMessage(QString::fromUtf8("导出失败：") + err);
        return;
    }
    const int total = m_model->rowCount();
    emit statusMessage(QString::fromUtf8("已导出 %1 条记录到 %2").arg(total).arg(QDir::toNativeSeparators(path)));
    QMessageBox::information(this, QString::fromUtf8("导出成功"),
                             QString::fromUtf8("已导出 %1 条记录：\n%2")
                                 .arg(total)
                                 .arg(QDir::toNativeSeparators(path)));
}
