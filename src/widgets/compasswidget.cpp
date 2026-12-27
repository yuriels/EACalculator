#include "compasswidget.h"
#include "theme.h"

#include <QPainter>
#include <QRadialGradient>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

CompassWidget::CompassWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(190, 190);
}

void CompassWidget::setSun(double azimuthDeg, double altitudeDeg, bool hasData)
{
    m_azimuth = azimuthDeg;
    m_altitude = altitudeDeg;
    m_hasSun = hasData;
    update();
}

void CompassWidget::clearSun()
{
    m_hasSun = false;
    update();
}

void CompassWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const double side = std::min(width(), height());
    const double R = side / 2.0 - 26.0;
    if (R < 30.0)
        return;
    const QPointF c(width() / 2.0, height() / 2.0);

    // 天穹底色
    QRadialGradient grad(c, R);
    grad.setColorAt(0.0, QColor(0xFB, 0xFC, 0xFD));
    grad.setColorAt(1.0, QColor(0xF3, 0xF6, 0xFA));
    p.setPen(QPen(Theme::lineStrong(), 1.2));
    p.setBrush(grad);
    p.drawEllipse(c, R, R);

    // 十字与等高圈（30° / 60° 高度圈）
    p.setPen(QPen(QColor(0xE1, 0xE8, 0xEF), 1.0));
    p.drawLine(QPointF(c.x() - R, c.y()), QPointF(c.x() + R, c.y()));
    p.drawLine(QPointF(c.x(), c.y() - R), QPointF(c.x(), c.y() + R));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, R * (1.0 - 30.0 / 90.0), R * (1.0 - 30.0 / 90.0));
    p.drawEllipse(c, R * (1.0 - 60.0 / 90.0), R * (1.0 - 60.0 / 90.0));
    p.setPen(QPen(Theme::line(), 1.0));
    p.drawEllipse(c, 2.0, 2.0);

    // 外圈刻度
    for (int i = 0; i < 24; ++i) {
        const double a = i * 15.0 * kPi / 180.0;
        const bool major = (i % 3 == 0);
        const double len = major ? 7.0 : 4.0;
        const QPointF o(c.x() + std::sin(a) * R, c.y() - std::cos(a) * R);
        const QPointF in(c.x() + std::sin(a) * (R - len), c.y() - std::cos(a) * (R - len));
        p.setPen(QPen(major ? Theme::lineStrong() : Theme::line(), 1.2));
        p.drawLine(o, in);
    }

    // 方位文字
    QFont f = font();
    f.setPixelSize(12);
    f.setBold(true);
    p.setFont(f);
    p.setPen(Theme::ink());
    const double off = R + 15.0;
    p.drawText(QRectF(c.x() - 20, c.y() - off - 9, 40, 18), Qt::AlignCenter, QString::fromUtf8("北"));
    p.drawText(QRectF(c.x() - 20, c.y() + off - 9, 40, 18), Qt::AlignCenter, QString::fromUtf8("南"));
    p.drawText(QRectF(c.x() + off - 20, c.y() - 9, 40, 18), Qt::AlignCenter, QString::fromUtf8("东"));
    p.drawText(QRectF(c.x() - off - 20, c.y() - 9, 40, 18), Qt::AlignCenter, QString::fromUtf8("西"));

    QFont small = font();
    small.setPixelSize(10);
    small.setBold(false);
    p.setFont(small);
    p.setPen(Theme::inkFaint());
    const double d = off * 0.7071;
    p.drawText(QRectF(c.x() + d - 16, c.y() - d - 7, 32, 14), Qt::AlignCenter, QString::fromUtf8("东北"));
    p.drawText(QRectF(c.x() + d - 16, c.y() + d - 7, 32, 14), Qt::AlignCenter, QString::fromUtf8("东南"));
    p.drawText(QRectF(c.x() - d - 16, c.y() + d - 7, 32, 14), Qt::AlignCenter, QString::fromUtf8("西南"));
    p.drawText(QRectF(c.x() - d - 16, c.y() - d - 7, 32, 14), Qt::AlignCenter, QString::fromUtf8("西北"));

    if (!m_hasSun) {
        p.setPen(Theme::inkFaint());
        small.setPixelSize(11);
        p.setFont(small);
        p.drawText(QRectF(c.x() - R, c.y() + R * 0.42, 2 * R, 18), Qt::AlignCenter,
                   QString::fromUtf8("等待计算"));
        return;
    }

    // 方位弧（自正北顺时针到太阳方位）
    const double az = std::fmod(std::fmod(m_azimuth, 360.0) + 360.0, 360.0);
    const QRectF outerRect(c.x() - R, c.y() - R, 2 * R, 2 * R);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(0xD9, 0x9A, 0x1E, 200), 2.4, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(outerRect, 90 * 16, static_cast<int>(std::lround(-az * 16.0)));

    // 太阳位置
    const double azRad = az * kPi / 180.0;
    const double alt = std::max(-90.0, std::min(90.0, m_altitude));
    if (alt >= 0.0) {
        const double r = std::max(2.0, R * (1.0 - alt / 90.0));
        const QPointF s(c.x() + std::sin(azRad) * r, c.y() - std::cos(azRad) * r);

        p.setPen(QPen(QColor(0xD9, 0x9A, 0x1E, 130), 1.2));
        p.drawLine(c, s);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0xF2, 0xC2, 0x30, 70));
        p.drawEllipse(s, 13.0, 13.0);
        p.setBrush(Theme::sunBright());
        p.setPen(QPen(Theme::sun().darker(118), 1.4));
        p.drawEllipse(s, 6.5, 6.5);
        p.setBrush(QColor(0xFF, 0xFF, 0xFF, 150));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(s.x() - 1.8, s.y() - 1.8), 1.8, 1.8);
    } else {
        // 地平线以下：空心点落在最外圈
        const QPointF s(c.x() + std::sin(azRad) * R, c.y() - std::cos(azRad) * R);
        p.setPen(QPen(Theme::inkFaint(), 1.2, Qt::DashLine));
        p.drawLine(c, s);
        p.setPen(QPen(Theme::inkFaint(), 1.8));
        p.setBrush(Theme::surface());
        p.drawEllipse(s, 5.5, 5.5);
        p.setPen(Theme::inkFaint());
        small.setPixelSize(11);
        p.setFont(small);
        p.drawText(QRectF(c.x() - R, c.y() + R * 0.42, 2 * R, 18), Qt::AlignCenter,
                   QString::fromUtf8("太阳位于地平线下"));
    }
}
