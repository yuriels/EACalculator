#ifndef EA_COMPASSWIDGET_H
#define EA_COMPASSWIDGET_H

#include <QWidget>

// 太阳方位罗盘（天顶投影）：外圈为地平线 0°，圆心为天顶 90°，正北朝上、顺时针计量方位角。
class CompassWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CompassWidget(QWidget *parent = nullptr);

    void setSun(double azimuthDeg, double altitudeDeg, bool hasData);
    void clearSun();

    QSize sizeHint() const override { return QSize(240, 240); }
    QSize minimumSizeHint() const override { return QSize(190, 190); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_azimuth = 0.0;
    double m_altitude = 0.0;
    bool m_hasSun = false;
};

#endif // EA_COMPASSWIDGET_H
