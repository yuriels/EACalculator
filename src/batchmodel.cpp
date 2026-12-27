#include "batchmodel.h"
#include "cal.h"

#include <QColor>
#include <QPair>
#include <QSaveFile>
#include <QStringList>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace {

QString clockText(double hours)
{
    return QString::fromUtf8(solarcalc::formatClock(hours).c_str());
}

QString csvField(const QString &text)
{
    QString t = text;
    if (t.contains(QLatin1Char(',')) || t.contains(QLatin1Char('"')) ||
        t.contains(QLatin1Char('\n')) || t.contains(QLatin1Char('\r'))) {
        t.replace(QLatin1String("\""), QLatin1String("\"\""));
        t = QLatin1Char('"') + t + QLatin1Char('"');
    }
    return t;
}

} // namespace

BatchModel::BatchModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int BatchModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int BatchModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QString BatchModel::formatCoordinate(double value)
{
    if (std::fabs(value) < 0.0000005)
        value = 0.0;
    QString s = QString::number(value, 'f', 6);
    while (s.endsWith(QLatin1Char('0')))
        s.chop(1);
    if (s.endsWith(QLatin1Char('.')))
        s.chop(1);
    if (s == QLatin1String("-0"))
        s = QLatin1String("0");
    return s;
}

QString BatchModel::formatDegree(double value)
{
    if (std::fabs(value) < 0.0005)
        value = 0.0;
    return QString::number(value, 'f', 2) + QString::fromUtf8("°");
}

static QString sunriseText(const BatchModel::Row &row)
{
    if (!row.computed)
        return QString::fromUtf8("—");
    if (row.polarDay)
        return QString::fromUtf8("极昼");
    if (row.polarNight)
        return QString::fromUtf8("极夜");
    return row.hasSunrise ? clockText(row.sunrise) : QString::fromUtf8("—");
}

static QString sunsetText(const BatchModel::Row &row)
{
    if (!row.computed)
        return QString::fromUtf8("—");
    if (row.polarDay)
        return QString::fromUtf8("极昼");
    if (row.polarNight)
        return QString::fromUtf8("极夜");
    return row.hasSunset ? clockText(row.sunset) : QString::fromUtf8("—");
}

QVariant BatchModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return QVariant();
    const int col = index.column();
    const Row &row = m_rows.at(index.row());

    if (role == Qt::EditRole) {
        switch (col) {
        case ColLongitude: return row.longitude;
        case ColLatitude:  return row.latitude;
        case ColDate:      return row.date;
        case ColTime:      return row.time;
        default:           return QVariant();
        }
    }

    if (role == Qt::DisplayRole) {
        switch (col) {
        case ColIndex:     return index.row() + 1;
        case ColLongitude: return formatCoordinate(row.longitude);
        case ColLatitude:  return formatCoordinate(row.latitude);
        case ColDate:      return row.date.isValid() ? row.date.toString(QStringLiteral("yyyy-MM-dd")) : QString::fromUtf8("—");
        case ColTime:      return row.time.isValid() ? row.time.toString(QStringLiteral("HH:mm")) : QString::fromUtf8("—");
        case ColAltitude:  return row.computed ? formatDegree(row.altitude) : QString::fromUtf8("—");
        case ColAzimuth:   return row.computed ? formatDegree(row.azimuth) : QString::fromUtf8("—");
        case ColSunrise:   return sunriseText(row);
        case ColSunset:    return sunsetText(row);
        case ColDayLength: return row.computed ? QString::number(row.dayLength, 'f', 2) : QString::fromUtf8("—");
        case ColStatus:
            if (!row.error.isEmpty())
                return row.error;
            return row.computed ? QString::fromUtf8("已完成") : QString::fromUtf8("待计算");
        default: return QVariant();
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (col == ColStatus)
            return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
        return static_cast<int>(Qt::AlignCenter);
    }

    if (role == Qt::ForegroundRole) {
        if (col == ColStatus) {
            if (!row.error.isEmpty())
                return QColor(0xC2, 0x48, 0x3E);
            if (row.computed)
                return QColor(0x2F, 0x7D, 0x63);
            return QColor(0x8B, 0x99, 0xAC);
        }
        if (col >= ColAltitude && col <= ColDayLength && !row.computed)
            return QColor(0x8B, 0x99, 0xAC);
        return QVariant();
    }

    if (role == Qt::ToolTipRole) {
        if (!row.error.isEmpty())
            return row.error;
        if (col >= ColAltitude && col <= ColDayLength && row.computed) {
            return QString::fromUtf8("北京时间 %1 · 高度角 %2° · 方位角 %3°")
                .arg(row.time.toString(QStringLiteral("HH:mm")))
                .arg(row.altitude, 0, 'f', 2)
                .arg(row.azimuth, 0, 'f', 2);
        }
        return QVariant();
    }

    return QVariant();
}

QVariant BatchModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QAbstractTableModel::headerData(section, orientation, role);
    switch (section) {
    case ColIndex:     return QString::fromUtf8("序号");
    case ColLongitude: return QString::fromUtf8("经度 (°)");
    case ColLatitude:  return QString::fromUtf8("纬度 (°)");
    case ColDate:      return QString::fromUtf8("日期");
    case ColTime:      return QString::fromUtf8("时间");
    case ColAltitude:  return QString::fromUtf8("高度角 (°)");
    case ColAzimuth:   return QString::fromUtf8("方位角 (°)");
    case ColSunrise:   return QString::fromUtf8("日出");
    case ColSunset:    return QString::fromUtf8("日落");
    case ColDayLength: return QString::fromUtf8("昼长 (h)");
    case ColStatus:    return QString::fromUtf8("状态");
    default:           return QVariant();
    }
}

Qt::ItemFlags BatchModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() >= ColLongitude && index.column() <= ColTime)
        f |= Qt::ItemIsEditable;
    return f;
}

void BatchModel::resetResult(Row &row)
{
    row.computed = false;
    row.altitude = 0.0;
    row.azimuth = 0.0;
    row.hasSunrise = row.hasSunset = false;
    row.polarDay = row.polarNight = false;
    row.sunrise = row.sunset = row.dayLength = 0.0;
    row.error.clear();
}

bool BatchModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != Qt::EditRole || !index.isValid())
        return false;
    const int r = index.row();
    if (r < 0 || r >= m_rows.size())
        return false;
    Row &row = m_rows[r];
    switch (index.column()) {
    case ColLongitude: {
        bool ok = false;
        const double v = value.toDouble(&ok);
        if (!ok || !std::isfinite(v) || v < -180.0 || v > 180.0)
            return false;
        row.longitude = v;
        break;
    }
    case ColLatitude: {
        bool ok = false;
        const double v = value.toDouble(&ok);
        if (!ok || !std::isfinite(v) || v <= -90.0 || v >= 90.0)
            return false;
        row.latitude = v;
        break;
    }
    case ColDate: {
        const QDate d = value.toDate();
        if (!d.isValid() || d.year() < solarcalc::kMinYear || d.year() > solarcalc::kMaxYear)
            return false;
        row.date = d;
        break;
    }
    case ColTime: {
        const QTime t = value.toTime();
        if (!t.isValid())
            return false;
        row.time = t;
        break;
    }
    default:
        return false;
    }
    resetResult(row);
    emit dataChanged(QAbstractTableModel::index(r, 0), QAbstractTableModel::index(r, ColumnCount - 1));
    return true;
}

void BatchModel::addRow()
{
    if (m_rows.size() >= kMaxRows)
        return;
    Row row;
    if (!m_rows.isEmpty()) {
        const Row &last = m_rows.last();
        row.longitude = last.longitude;
        row.latitude = last.latitude;
        row.date = last.date;
        row.time = last.time;
    } else {
        row.longitude = m_defaultLongitude;
        row.latitude = m_defaultLatitude;
        row.date = QDate::currentDate();
        row.time = QTime(12, 0);
    }
    const int pos = m_rows.size();
    beginInsertRows(QModelIndex(), pos, pos);
    m_rows.append(row);
    endInsertRows();
}

int BatchModel::addRows(const QVector<Row> &rows)
{
    QVector<Row> accepted;
    accepted.reserve(std::min(rows.size(), kMaxRows));
    for (const Row &in : rows) {
        if (m_rows.size() + accepted.size() >= kMaxRows)
            break;
        Row row;
        if (!std::isfinite(in.longitude) || in.longitude < -180.0 || in.longitude > 180.0 ||
            !std::isfinite(in.latitude) || in.latitude <= -90.0 || in.latitude >= 90.0)
            continue;
        if (!in.date.isValid() || in.date.year() < solarcalc::kMinYear || in.date.year() > solarcalc::kMaxYear)
            continue;
        if (!in.time.isValid())
            continue;
        row.longitude = in.longitude;
        row.latitude = in.latitude;
        row.date = in.date;
        row.time = in.time;
        accepted.append(row);
    }
    if (accepted.isEmpty())
        return 0;
    const int first = m_rows.size();
    beginInsertRows(QModelIndex(), first, first + accepted.size() - 1);
    m_rows += accepted;
    endInsertRows();
    return accepted.size();
}

int BatchModel::removeRowsAt(QList<int> rows)
{
    if (rows.isEmpty())
        return 0;
    std::sort(rows.begin(), rows.end());
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    QVector<int> valid;
    valid.reserve(rows.size());
    for (int r : rows) {
        if (r >= 0 && r < m_rows.size())
            valid.append(r);
    }
    if (valid.isEmpty())
        return 0;

    // 合并为连续区间，从后往前整段删除，减少模型信号次数
    QVector<QPair<int, int>> ranges;
    int start = valid.first();
    int prev = start;
    for (int i = 1; i < valid.size(); ++i) {
        if (valid[i] == prev + 1) {
            prev = valid[i];
        } else {
            ranges.append(qMakePair(start, prev));
            start = prev = valid[i];
        }
    }
    ranges.append(qMakePair(start, prev));

    int removed = 0;
    for (int i = ranges.size() - 1; i >= 0; --i) {
        const int first = ranges[i].first;
        const int last = ranges[i].second;
        beginRemoveRows(QModelIndex(), first, last);
        m_rows.remove(first, last - first + 1);
        endRemoveRows();
        removed += last - first + 1;
    }
    return removed;
}

void BatchModel::clearAll()
{
    if (m_rows.isEmpty())
        return;
    beginResetModel();
    m_rows.clear();
    endResetModel();
}

int BatchModel::calculateAll(int *failedCount)
{
    int ok = 0;
    int failed = 0;
    for (Row &row : m_rows) {
        solarcalc::Input in;
        in.longitude = row.longitude;
        in.latitude = row.latitude;
        in.year = row.date.year();
        in.month = row.date.month();
        in.day = row.date.day();
        in.hour = row.time.hour();
        in.minute = row.time.minute();
        in.second = 0;
        in.useEquationOfTime = true;

        const solarcalc::Result res = solarcalc::calculate(in);
        if (res.valid) {
            row.computed = true;
            row.error.clear();
            row.altitude = res.altitude;
            row.azimuth = res.azimuth;
            row.hasSunrise = res.hasSunrise;
            row.hasSunset = res.hasSunset;
            row.polarDay = res.polarDay;
            row.polarNight = res.polarNight;
            row.sunrise = res.sunrise;
            row.sunset = res.sunset;
            row.dayLength = res.dayLength;
            ++ok;
        } else {
            resetResult(row);
            row.error = QString::fromUtf8(res.error.c_str());
            ++failed;
        }
    }
    if (!m_rows.isEmpty())
        emit dataChanged(index(0, ColAltitude), index(m_rows.size() - 1, ColStatus));
    if (failedCount)
        *failedCount = failed;
    return ok;
}

int BatchModel::computedCount() const
{
    int n = 0;
    for (const Row &r : m_rows)
        n += r.computed ? 1 : 0;
    return n;
}

bool BatchModel::hasResults() const
{
    return computedCount() > 0;
}

bool BatchModel::exportCsv(const QString &path, QString *error) const
{
    auto fail = [error](const QString &msg) {
        if (error) *error = msg;
        return false;
    };

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return fail(file.errorString());

    QByteArray out;
    out.append("\xEF\xBB\xBF"); // UTF-8 BOM，便于 Excel 正确识别中文

    const QStringList header = {
        QString::fromUtf8("序号"), QString::fromUtf8("经度(°)"), QString::fromUtf8("纬度(°)"),
        QString::fromUtf8("日期"), QString::fromUtf8("时间"), QString::fromUtf8("太阳高度角(°)"),
        QString::fromUtf8("太阳方位角(°)"), QString::fromUtf8("日出时间"), QString::fromUtf8("日落时间"),
        QString::fromUtf8("昼长(h)"), QString::fromUtf8("状态")
    };
    QStringList headerFields;
    for (const QString &h : header)
        headerFields << csvField(h);
    out.append(headerFields.join(QLatin1Char(',')).toUtf8());
    out.append("\r\n");

    for (int i = 0; i < m_rows.size(); ++i) {
        const Row &row = m_rows.at(i);
        QStringList f;
        f << QString::number(i + 1)
          << formatCoordinate(row.longitude)
          << formatCoordinate(row.latitude)
          << row.date.toString(QStringLiteral("yyyy-MM-dd"))
          << row.time.toString(QStringLiteral("HH:mm"))
          << (row.computed ? formatDegree(row.altitude) : QString::fromUtf8("—"))
          << (row.computed ? formatDegree(row.azimuth) : QString::fromUtf8("—"))
          << sunriseText(row)
          << sunsetText(row)
          << (row.computed ? QString::number(row.dayLength, 'f', 2) : QString::fromUtf8("—"))
          << (!row.error.isEmpty() ? row.error
                                   : (row.computed ? QString::fromUtf8("已完成") : QString::fromUtf8("待计算")));
        QStringList fields;
        for (const QString &v : f)
            fields << csvField(v);
        out.append(fields.join(QLatin1Char(',')).toUtf8());
        out.append("\r\n");
    }

    const qint64 written = file.write(out);
    if (written != out.size()) {
        const QString err = file.errorString();
        file.cancelWriting();
        return fail(err);
    }
    if (!file.commit())
        return fail(file.errorString());
    if (error) error->clear();
    return true;
}
