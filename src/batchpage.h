#ifndef EA_BATCHPAGE_H
#define EA_BATCHPAGE_H

#include <QWidget>

class BatchModel;
class QLabel;
class QTableView;

// 批量计算页：表格内直接编辑多组观测参数，一键计算并将结果写回表格、支持导出 CSV。
class BatchPage : public QWidget
{
    Q_OBJECT
public:
    explicit BatchPage(QWidget *parent = nullptr);

signals:
    void statusMessage(const QString &message);

private slots:
    void onAddRow();
    void onBatchGenerate();
    void onDeleteSelected();
    void onClearAll();
    void onCalculate();
    void onExportCsv();
    void updateSummary();

private:
    BatchModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLabel *m_summary = nullptr;
};

#endif // EA_BATCHPAGE_H
