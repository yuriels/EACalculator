#include "sunchart.h"
#include "theme.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace {

QString clockText(double hour)
{
    int minutes = static_cast<int>(std::lround(hour * 60.0));
    minutes = ((minutes % 1440) + 1440) % 1440;
    return QString("%1:%2")
        .arg(minutes / 60, 2, 10, QChar('0'))
        .arg(minutes % 60, 2, 10, QChar('0'));
}

QString altitudeText(double altitude)
{
    return QString::number(altitude, 'f', 1) + QString::fromUtf8("°");
}

} // namespace

SunChart::SunChart(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setMinimumHeight(170);
}

void SunChart::setSeries(const QVector<SunSample> &samples,
                         bool hasSunrise, double sunrise,
                         bool hasSunset, double sunset,
                         bool polarDay, bool polarNight)
{
    m_samples = samples;
    m_hasData = !samples.isEmpty();
    m_hasSunrise = hasSunrise;
    m_hasSunset = hasSunset;
    m_sunrise = sunrise;
    m_sunset = sunset;
    m_polarDay = polarDay;
    m_polarNight = polarNight;
    m_hoverIndex = -1;
    update();
}

void SunChart::setMarker(double hour, double altitude)
{
    m_markerHour = hour;
    m_markerAltitude = altitude;
    update();
}

void SunChart::clearData()
{
    m_samples.clear();
    m_hasData = false;
    m_hasSunrise = m_hasSunset = false;
    m_polarDay = m_polarNight = false;
    m_hoverIndex = -1;
    update();
}

QRectF SunChart::plotRect() const
{
    return QRectF(rect()).adjusted(46, 18, -18, -30);
}

QPointF SunChart::mapPoint(double hour, double altitude, const QRectF &plot) const
{
    double yMin = -30.0;
    if (m_hasData) {
        double minAlt = m_samples.first().altitude;
        for (const SunSample &s : m_samples)
            minAlt = std::min(minAlt, s.altitude);
        if (minAlt < -28.0)
            yMin = -60.0;
    }
    const double yMax = 90.0;
    const double x = plot.left() + (hour / 24.0) * plot.width();
    const double y = plot.bottom() - ((altitude - yMin) / (yMax - yMin)) * plot.height();
    return QPointF(x, y);
}

void SunChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const QRectF plot = plotRect();

    QFont labelFont = font();
    labelFont.setPixelSize(11);
    p.setFont(labelFont);

    if (!m_hasData) {
        p.setPen(Theme::inkFaint());
        p.drawText(plot, Qt::AlignCenter, QString::fromUtf8("点击“开始计算”后显示太阳高度角日变化曲线"));
        return;
    }

    // 纵轴范围
    double minAlt = m_samples.first().altitude;
    for (const SunSample &s : m_samples)
        minAlt = std::min(minAlt, s.altitude);
    const double yMin = (minAlt < -28.0) ? -60.0 : -30.0;
    const double yMax = 90.0;
    auto yOf = [&](double alt) {
        return plot.bottom() - ((alt - yMin) / (yMax - yMin)) * plot.height();
    };
    auto xOf = [&](double hour) {
        return plot.left() + (hour / 24.0) * plot.width();
    };
    const double yZero = yOf(0.0);

    // 地平线以下（夜间）底色
    const QRectF nightRect(plot.left(), yZero, plot.width(), plot.bottom() - yZero);
    p.fillRect(nightRect, QColor(0xF3, 0xF6, 0xFA));

    // 横向网格与纵轴刻度
    QVector<double> yTicks;
    if (yMin < -30.0)
        yTicks << -60.0;
    yTicks << -30.0 << 0.0 << 30.0 << 60.0 << 90.0;
    for (double t : yTicks) {
        const double y = yOf(t);
        if (t == 0.0) {
            p.setPen(QPen(Theme::lineStrong(), 1.0));
        } else {
            p.setPen(QPen(QColor(0xE6, 0xEB, 0xF2), 1.0));
        }
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        p.setPen(Theme::inkFaint());
        const QString text = (t > 0 ? "+" : "") + QString::number(static_cast<int>(t)) + "°";
        p.drawText(QRectF(0, y - 8, plot.left() - 8, 16), Qt::AlignRight | Qt::AlignVCenter, text);
    }

    // 纵向网格与时间刻度
    for (int h = 0; h <= 24; h += 4) {
        const double x = xOf(h);
        p.setPen(QPen(QColor(0xE6, 0xEB, 0xF2), 1.0));
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        const QString text = QString("%1:00").arg(h, 2, 10, QChar('0'));
        p.setPen(Theme::inkFaint());
        p.drawText(QRectF(x - 28, plot.bottom() + 6, 56, 16), Qt::AlignCenter, text);
    }

    // 曲线与填充
    QPainterPath curve;
    curve.moveTo(xOf(m_samples.first().hour), yOf(m_samples.first().altitude));
    for (int i = 1; i < m_samples.size(); ++i)
        curve.lineTo(xOf(m_samples[i].hour), yOf(m_samples[i].altitude));

    QPainterPath area = curve;
    area.lineTo(xOf(m_samples.last().hour), yZero);
    area.lineTo(xOf(m_samples.first().hour), yZero);
    area.closeSubpath();

    p.save();
    p.setClipRect(QRectF(plot.left(), plot.top() - 2, plot.width(), yZero - plot.top() + 2));
    p.fillPath(area, QColor(0xF2, 0xC2, 0x30, 52));
    p.restore();

    p.save();
    p.setClipRect(plot.adjusted(-1, -1, 1, 0));
    p.setPen(QPen(Theme::sun(), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(curve);
    p.restore();

    // 日出 / 日落标记
    QFont smallFont = labelFont;
    smallFont.setPixelSize(11);
    p.setFont(smallFont);
    if (m_hasSunrise) {
        const double x = xOf(m_sunrise);
        p.setPen(QPen(Theme::sun(), 1.6));
        p.drawLine(QPointF(x, yZero - 7), QPointF(x, yZero + 7));
        p.setBrush(Theme::sun());
        p.drawEllipse(QPointF(x, yZero), 2.6, 2.6);
        p.setPen(Theme::sun().darker(115));
        const bool leftSide = m_sunrise < 12.0;
        const QRectF r(leftSide ? x - 92 : x + 6, plot.top() - 2, 92, 16);
        p.drawText(r, leftSide ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromUtf8("日出 ") + clockText(m_sunrise));
    }
    if (m_hasSunset) {
        const double x = xOf(m_sunset);
        p.setPen(QPen(Theme::sun(), 1.6));
        p.drawLine(QPointF(x, yZero - 7), QPointF(x, yZero + 7));
        p.setBrush(Theme::sun());
        p.drawEllipse(QPointF(x, yZero), 2.6, 2.6);
        p.setPen(Theme::sun().darker(115));
        const bool leftSide = m_sunset < 12.0;
        const QRectF r(leftSide ? x - 92 : x + 6, plot.top() - 2, 92, 16);
        p.drawText(r, leftSide ? Qt::AlignRight | Qt::AlignVCenter : Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromUtf8("日落 ") + clockText(m_sunset));
    }
    if (m_polarDay) {
        p.setPen(Theme::sun().darker(115));
        p.drawText(QRectF(plot.left(), plot.top() - 2, plot.width() - 6, 16),
                   Qt::AlignRight | Qt::AlignVCenter, QString::fromUtf8("极昼 · 太阳全天位于地平线以上"));
    }
    if (m_polarNight) {
        p.setPen(Theme::inkFaint());
        p.drawText(QRectF(plot.left(), plot.top() - 2, plot.width() - 6, 16),
                   Qt::AlignRight | Qt::AlignVCenter, QString::fromUtf8("极夜 · 太阳全天位于地平线以下"));
    }

    // 悬停指示
    if (m_hoverIndex >= 0 && m_hoverIndex < m_samples.size()) {
        const SunSample &s = m_samples[m_hoverIndex];
        const double x = xOf(s.hour);
        p.setPen(QPen(QColor(0x1E, 0x62, 0x74, 110), 1.0, Qt::DashLine));
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        p.setPen(QPen(Theme::accent(), 1.6));
        p.setBrush(Theme::surface());
        p.drawEllipse(QPointF(x, yOf(s.altitude)), 3.4, 3.4);
    }

    // 当前时刻标记
    {
        const double hx = xOf(m_markerHour);
        const double hy = yOf(m_markerAltitude);
        p.setPen(QPen(QColor(0x15, 0x23, 0x3A, 80), 1.0, Qt::DashLine));
        p.drawLine(QPointF(hx, plot.top()), QPointF(hx, plot.bottom()));

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0xF2, 0xC2, 0x30, 70));
        p.drawEllipse(QPointF(hx, hy), 11.0, 11.0);
        p.setBrush(Theme::sunBright());
        p.setPen(QPen(Theme::surface(), 2.0));
        p.drawEllipse(QPointF(hx, hy), 5.5, 5.5);
        if (m_markerAltitude >= 0.0) {
            p.setPen(QPen(Theme::sun().darker(120), 1.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(hx, hy), 5.5, 5.5);
        }

        // 标注气泡
        p.setFont(labelFont);
        const QFontMetrics fm2(labelFont);
        const QString label = clockText(m_markerHour) + QString::fromUtf8("  ") + altitudeText(m_markerAltitude);
        const double bw = fm2.horizontalAdvance(label) + 18.0;
        const double bh = 22.0;
        double bx = hx + 12.0;
        double by = hy - bh - 10.0;
        if (bx + bw > plot.right())
            bx = hx - bw - 12.0;
        if (bx < plot.left())
            bx = plot.left() + 2;
        if (by < plot.top())
            by = hy + 12.0;
        if (by + bh > yZero - 2 && m_markerAltitude > 2.0)
            by = hy - bh - 10.0;
        const QRectF bubble(bx, by, bw, bh);
        p.setPen(QPen(Theme::lineStrong(), 1.0));
        p.setBrush(Theme::surface());
        p.drawRoundedRect(bubble, 3.0, 3.0);
        p.setPen(Theme::ink());
        p.drawText(bubble, Qt::AlignCenter, label);
    }
}

void SunChart::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_hasData || m_samples.isEmpty()) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const QRectF plot = plotRect();
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPoint pos = event->position().toPoint();
    const QPoint globalPos = event->globalPosition().toPoint();
#else
    const QPoint pos = event->pos();
    const QPoint globalPos = event->globalPos();
#endif
    if (!plot.contains(pos)) {
        if (m_hoverIndex != -1) {
            m_hoverIndex = -1;
            update();
        }
        QToolTip::hideText();
        return;
    }
    const double ratio = (pos.x() - plot.left()) / plot.width();
    const double hour = qBound(0.0, ratio * 24.0, 24.0);
    int best = 0;
    double bestDiff = 1e9;
    for (int i = 0; i < m_samples.size(); ++i) {
        const double d = std::fabs(m_samples[i].hour - hour);
        if (d < bestDiff) {
            bestDiff = d;
            best = i;
        }
    }
    if (best != m_hoverIndex) {
        m_hoverIndex = best;
        update();
    }
    const SunSample &s = m_samples[best];
    const QString tip = QString::fromUtf8("北京时间 %1\n高度角 %2°　方位角 %3°")
                            .arg(clockText(s.hour))
                            .arg(s.altitude, 0, 'f', 1)
                            .arg(s.azimuth, 0, 'f', 1);
    QToolTip::showText(globalPos, tip, this);
}

void SunChart::leaveEvent(QEvent *event)
{
    if (m_hoverIndex != -1) {
        m_hoverIndex = -1;
        update();
    }
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}
