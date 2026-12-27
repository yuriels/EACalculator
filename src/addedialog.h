#ifndef EA_ADDEDIALOG_H
#define EA_ADDEDIALOG_H

#include <QDialog>
#include <QVector>

#include "batchmodel.h"

class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTimeEdit;

// “批量生成时间段”对话框：按固定时间间隔一次性生成多条记录。
// 相对旧版 adds 窗体：
//   · 间隔最小值为 1 分钟（旧版允许 0，会导致死循环）；
//   · 开始/结束时间范围 00:00–23:59（旧版允许 1–24 时，24 点非法）；
//   · 实时校验并预览记录条数，单次上限 5000 条；
//   · 由调用方栈上创建并设置父对象，修复旧版 new 后不释放的内存泄漏。
class BatchAddDialog : public QDialog
{
    Q_OBJECT
public:
    BatchAddDialog(double longitude, double latitude, const QDate &date, const QTime &time,
                   QWidget *parent = nullptr);

    QVector<BatchModel::Row> rows() const;

private slots:
    void updatePreview();

private:
    QDoubleSpinBox *m_lon = nullptr;
    QDoubleSpinBox *m_lat = nullptr;
    QDateEdit *m_date = nullptr;
    QTimeEdit *m_start = nullptr;
    QTimeEdit *m_end = nullptr;
    QSpinBox *m_interval = nullptr;
    QLabel *m_preview = nullptr;
    QPushButton *m_okButton = nullptr;
};

#endif // EA_ADDEDIALOG_H
