#ifndef EA_BATCHMODEL_H
#define EA_BATCHMODEL_H

#include <QAbstractTableModel>
#include <QDate>
#include <QList>
#include <QString>
#include <QTime>
#include <QVector>

// 批量计算表格模型：输入列（经度/纬度/日期/时间）可编辑，结果列只读。
// 计算结果与错误信息直接写回模型，天然支持详情提示与 CSV 导出。
class BatchModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column {
        ColIndex = 0,
        ColLongitude,
        ColLatitude,
        ColDate,
        ColTime,
        ColAltitude,
        ColAzimuth,
        ColSunrise,
        ColSunset,
        ColDayLength,
        ColStatus,
        ColumnCount
    };

    struct Row {
        double longitude = 116.40;
        double latitude = 39.90;
        QDate date;
        QTime time = QTime(12, 0);

        bool computed = false;
        double altitude = 0.0;
        double azimuth = 0.0;
        bool hasSunrise = false;
        bool hasSunset = false;
        bool polarDay = false;
        bool polarNight = false;
        double sunrise = 0.0;
        double sunset = 0.0;
        double dayLength = 0.0;
        QString error;
    };

    static const int kMaxRows = 5000;

    explicit BatchModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

    void addRow();                                        // 追加一行（沿用上一行坐标与日期）
    int addRows(const QVector<Row> &rows);                // 追加多行，返回实际追加数量（受上限约束）
    int removeRowsAt(QList<int> rows);                    // 删除指定行（任意顺序、自动去重）
    void clearAll();

    // 计算全部行，返回成功条数；failedCount 返回失败条数。
    int calculateAll(int *failedCount = nullptr);
    int computedCount() const;
    bool hasResults() const;

    bool exportCsv(const QString &path, QString *error) const;

    static QString formatCoordinate(double value);
    static QString formatDegree(double value);

private:
    void resetResult(Row &row);

    QVector<Row> m_rows;
    double m_defaultLongitude = 116.40;
    double m_defaultLatitude = 39.90;
};

#endif // EA_BATCHMODEL_H
