#ifndef EA_SINGLEPAGE_H
#define EA_SINGLEPAGE_H

#include <QWidget>

#include "cal.h"

class QCheckBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QTimeEdit;
class SunChart;
class CompassWidget;
class QSettings;

// 单次计算页：左侧输入观测参数，右侧展示关键指标、太阳高度角日变化曲线、方位罗盘与计算详情。
class SinglePage : public QWidget
{
    Q_OBJECT
public:
    explicit SinglePage(QWidget *parent = nullptr);

    void loadSettings(QSettings &settings);
    void saveSettings(QSettings &settings) const;
    void calculateNow();

signals:
    void statusMessage(const QString &message);

private slots:
    void onCalculate();
    void onReset();
    void onUseNow();

private:
    solarcalc::Input currentInput() const;
    void showEmptyState();
    void showResult(const solarcalc::Input &in, const solarcalc::Result &r);

    QDoubleSpinBox *m_lon = nullptr;
    QDoubleSpinBox *m_lat = nullptr;
    QDateEdit *m_date = nullptr;
    QTimeEdit *m_time = nullptr;
    QCheckBox *m_eot = nullptr;
    QLabel *m_error = nullptr;

    QLabel *m_altValue = nullptr;
    QLabel *m_altHint = nullptr;
    QLabel *m_azValue = nullptr;
    QLabel *m_azHint = nullptr;
    QLabel *m_dayValue = nullptr;
    QLabel *m_dayHint = nullptr;

    QLabel *m_dN = nullptr;
    QLabel *m_dDec = nullptr;
    QLabel *m_dOmega = nullptr;
    QLabel *m_dTst = nullptr;
    QLabel *m_dEot = nullptr;
    QLabel *m_dSunrise = nullptr;
    QLabel *m_dSunset = nullptr;
    QLabel *m_dDayLen = nullptr;

    SunChart *m_chart = nullptr;
    CompassWidget *m_compass = nullptr;
};

#endif // EA_SINGLEPAGE_H
