#ifndef EA_SUNCHART_H
#define EA_SUNCHART_H

#include <QColor>
#include <QVector>
#include <QWidget>

// 一日内太阳高度角曲线采样点
struct SunSample {
    double hour = 0.0;      // 北京时间（h）
    double altitude = 0.0;  // 高度角（°）
    double azimuth = 0.0;   // 方位角（°）
};

// 太阳高度角日变化曲线：阴影区为地平线以下，圆点标记当前计算时刻。
class SunChart : public QWidget
{
    Q_OBJECT
public:
    explicit SunChart(QWidget *parent = nullptr);

    void setSeries(const QVector<SunSample> &samples,
                   bool hasSunrise, double sunrise,
                   bool hasSunset, double sunset,
                   bool polarDay, bool polarNight);
    void setMarker(double hour, double altitude);
    void clearData();

    QSize sizeHint() const override { return QSize(560, 230); }
    QSize minimumSizeHint() const override { return QSize(280, 170); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRectF plotRect() const;
    QPointF mapPoint(double hour, double altitude, const QRectF &plot) const;

    QVector<SunSample> m_samples;
    bool m_hasData = false;
    bool m_hasSunrise = false;
    bool m_hasSunset = false;
    bool m_polarDay = false;
    bool m_polarNight = false;
    double m_sunrise = 0.0;
    double m_sunset = 0.0;
    double m_markerHour = 12.0;
    double m_markerAltitude = 0.0;
    int m_hoverIndex = -1;
};

#endif // EA_SUNCHART_H
