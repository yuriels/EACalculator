#include "singlepage.h"
#include "widgets/compasswidget.h"
#include "widgets/sunchart.h"

#include <QCheckBox>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QStringList>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <cmath>

namespace {

const double kDefaultLongitude = 116.40;
const double kDefaultLatitude = 39.90;

QString clockText(double hours)
{
    return QString::fromUtf8(solarcalc::formatClock(hours).c_str());
}

QString degreeText(double value, int precision = 2)
{
    if (std::fabs(value) < 0.5 * std::pow(10.0, -precision))
        value = 0.0;
    return QString::number(value, 'f', precision) + QString::fromUtf8("°");
}

QString signedDegreeText(double value, int precision = 2)
{
    if (std::fabs(value) < 0.5 * std::pow(10.0, -precision))
        value = 0.0;
    const QString body = QString::number(std::fabs(value), 'f', precision) + QString::fromUtf8("°");
    return (value < 0.0 ? QString::fromUtf8("−") : QString::fromUtf8("+")) + body;
}

QDoubleSpinBox *makeCoordinateSpin(QWidget *parent)
{
    QDoubleSpinBox *spin = new QDoubleSpinBox(parent);
    spin->setDecimals(6);
    spin->setSingleStep(0.1);
    spin->setSuffix(QString::fromUtf8(" °"));
    spin->setLocale(QLocale::c());
    spin->setAccelerated(true);
    spin->setMinimumHeight(34);
    return spin;
}

QLabel *makeLabel(const QString &text, const QString &objectName, QWidget *parent, bool wordWrap = false)
{
    QLabel *label = new QLabel(text, parent);
    label->setObjectName(objectName);
    label->setWordWrap(wordWrap);
    return label;
}

} // namespace

SinglePage::SinglePage(QWidget *parent)
    : QWidget(parent)
{
    QHBoxLayout *root = new QHBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(20);

    // ======================= 左：计算参数卡片 =======================
    QFrame *inputCard = new QFrame(this);
    inputCard->setObjectName(QStringLiteral("card"));
    inputCard->setFixedWidth(336);
    inputCard->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

    QVBoxLayout *left = new QVBoxLayout(inputCard);
    left->setContentsMargins(24, 22, 24, 22);
    left->setSpacing(6);

    left->addWidget(makeLabel(QString::fromUtf8("计算参数"), QStringLiteral("cardTitle"), inputCard));
    left->addWidget(makeLabel(QString::fromUtf8("输入观测点位置与北京时间"), QStringLiteral("cardSub"), inputCard));
    left->addSpacing(12);

    m_lon = makeCoordinateSpin(inputCard);
    m_lon->setRange(-180.0, 180.0);
    m_lon->setValue(kDefaultLongitude);
    left->addWidget(makeLabel(QString::fromUtf8("经度（东经为正，西经为负）"), QStringLiteral("fieldLabel"), inputCard));
    left->addWidget(m_lon);
    left->addSpacing(8);

    m_lat = makeCoordinateSpin(inputCard);
    m_lat->setRange(-90.0, 90.0);
    m_lat->setValue(kDefaultLatitude);
    left->addWidget(makeLabel(QString::fromUtf8("纬度（北纬为正，南纬为负）"), QStringLiteral("fieldLabel"), inputCard));
    left->addWidget(m_lat);
    left->addSpacing(8);

    // 日期 + 时间
    QHBoxLayout *dtRow = new QHBoxLayout;
    dtRow->setSpacing(12);
    QVBoxLayout *dateCol = new QVBoxLayout;
    dateCol->setSpacing(6);
    dateCol->addWidget(makeLabel(QString::fromUtf8("日期"), QStringLiteral("fieldLabel"), inputCard));
    m_date = new QDateEdit(QDate::currentDate(), inputCard);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_date->setDateRange(QDate(solarcalc::kMinYear, 1, 1), QDate(solarcalc::kMaxYear, 12, 31));
    m_date->setMinimumHeight(34);
    dateCol->addWidget(m_date);
    dtRow->addLayout(dateCol, 3);

    QVBoxLayout *timeCol = new QVBoxLayout;
    timeCol->setSpacing(6);
    timeCol->addWidget(makeLabel(QString::fromUtf8("时间（北京时间）"), QStringLiteral("fieldLabel"), inputCard));
    m_time = new QTimeEdit(QTime(12, 0), inputCard);
    m_time->setDisplayFormat(QStringLiteral("HH:mm"));
    m_time->setWrapping(false);
    m_time->setMinimumHeight(34);
    timeCol->addWidget(m_time);
    dtRow->addLayout(timeCol, 2);
    left->addLayout(dtRow);
    left->addSpacing(8);

    m_eot = new QCheckBox(QString::fromUtf8("计入均时差修正（真太阳时）"), inputCard);
    m_eot->setChecked(true);
    left->addWidget(m_eot);
    left->addWidget(makeLabel(QString::fromUtf8("关闭后仅做经度修正，与教材简化模型一致"), QStringLiteral("hintLabel"), inputCard));
    left->addSpacing(4);

    m_error = makeLabel(QString(), QStringLiteral("errorLabel"), inputCard);
    m_error->setWordWrap(true);
    m_error->hide();
    left->addWidget(m_error);

    left->addSpacing(6);
    QFrame *noteBox = new QFrame(inputCard);
    noteBox->setObjectName(QStringLiteral("noteBox"));
    QVBoxLayout *noteLayout = new QVBoxLayout(noteBox);
    noteLayout->setContentsMargins(12, 10, 12, 10);
    noteLayout->setSpacing(4);
    noteLayout->addWidget(makeLabel(QString::fromUtf8("结果说明"), QStringLiteral("noteTitle"), noteBox));
    const QStringList notes = {
        QString::fromUtf8("· 高度角为负表示太阳位于地平线以下"),
        QString::fromUtf8("· 日出、日落时间均为北京时间"),
        QString::fromUtf8("· 真太阳时 = 北京时间 + 经度修正 + 均时差")
    };
    for (const QString &line : notes)
        noteLayout->addWidget(makeLabel(line, QStringLiteral("noteText"), noteBox, true));
    left->addWidget(noteBox);

    left->addStretch(1);

    QPushButton *calcBtn = new QPushButton(QString::fromUtf8("开始计算"), inputCard);
    calcBtn->setObjectName(QStringLiteral("primaryButton"));
    calcBtn->setCursor(Qt::PointingHandCursor);
    calcBtn->setMinimumHeight(42);
    calcBtn->setDefault(true);
    left->addWidget(calcBtn);
    left->addSpacing(4);

    QHBoxLayout *btnRow = new QHBoxLayout;
    btnRow->setSpacing(10);
    QPushButton *resetBtn = new QPushButton(QString::fromUtf8("重置参数"), inputCard);
    resetBtn->setObjectName(QStringLiteral("secondaryButton"));
    resetBtn->setCursor(Qt::PointingHandCursor);
    resetBtn->setToolTip(QString::fromUtf8("恢复默认经纬度与时间，并清空当前结果"));
    QPushButton *nowBtn = new QPushButton(QString::fromUtf8("填入当前时间"), inputCard);
    nowBtn->setObjectName(QStringLiteral("secondaryButton"));
    nowBtn->setCursor(Qt::PointingHandCursor);
    nowBtn->setToolTip(QString::fromUtf8("将日期和时间设为此刻（北京时间）"));
    btnRow->addWidget(resetBtn, 1);
    btnRow->addWidget(nowBtn, 1);
    left->addLayout(btnRow);

    root->addWidget(inputCard);

    // ======================= 右：结果展示区 =======================
    QWidget *right = new QWidget(this);
    QVBoxLayout *rl = new QVBoxLayout(right);
    rl->setContentsMargins(0, 0, 0, 0);
    rl->setSpacing(16);

    // ---- 关键指标卡片 ----
    QHBoxLayout *statsRow = new QHBoxLayout;
    statsRow->setSpacing(16);
    auto makeStatCard = [&](const QString &objectName, const QString &title,
                            QLabel *&valueLabel, QLabel *&hintLabel) -> QFrame * {
        QFrame *card = new QFrame(right);
        card->setObjectName(objectName);
        card->setMinimumHeight(112);
        QVBoxLayout *v = new QVBoxLayout(card);
        v->setContentsMargins(20, 16, 20, 14);
        v->setSpacing(2);
        v->addWidget(makeLabel(title, QStringLiteral("statKey"), card));
        valueLabel = makeLabel(QString::fromUtf8("—"), QStringLiteral("statValue"), card);
        v->addWidget(valueLabel);
        hintLabel = makeLabel(QString::fromUtf8(" "), QStringLiteral("statHint"), card);
        v->addWidget(hintLabel);
        v->addStretch(1);
        return card;
    };
    statsRow->addWidget(makeStatCard(QStringLiteral("statCardAlt"), QString::fromUtf8("太阳高度角"), m_altValue, m_altHint), 1);
    statsRow->addWidget(makeStatCard(QStringLiteral("statCardAz"), QString::fromUtf8("太阳方位角"), m_azValue, m_azHint), 1);
    statsRow->addWidget(makeStatCard(QStringLiteral("statCardDay"), QString::fromUtf8("昼长"), m_dayValue, m_dayHint), 1);
    rl->addLayout(statsRow);

    // ---- 日变化曲线 + 方位罗盘 ----
    QHBoxLayout *middleRow = new QHBoxLayout;
    middleRow->setSpacing(16);

    QFrame *chartCard = new QFrame(right);
    chartCard->setObjectName(QStringLiteral("card"));
    QVBoxLayout *chartLayout = new QVBoxLayout(chartCard);
    chartLayout->setContentsMargins(20, 16, 14, 10);
    chartLayout->setSpacing(4);
    QHBoxLayout *chartHeader = new QHBoxLayout;
    chartHeader->addWidget(makeLabel(QString::fromUtf8("太阳高度角日变化"), QStringLiteral("cardTitle"), chartCard));
    chartHeader->addStretch(1);
    chartHeader->addWidget(makeLabel(QString::fromUtf8("北京时间 · 悬停查看任意时刻"), QStringLiteral("cardSub"), chartCard));
    chartLayout->addLayout(chartHeader);
    m_chart = new SunChart(chartCard);
    chartLayout->addWidget(m_chart, 1);
    middleRow->addWidget(chartCard, 1);

    QFrame *compassCard = new QFrame(right);
    compassCard->setObjectName(QStringLiteral("card"));
    compassCard->setFixedWidth(260);
    QVBoxLayout *compassLayout = new QVBoxLayout(compassCard);
    compassLayout->setContentsMargins(16, 16, 16, 12);
    compassLayout->setSpacing(0);
    compassLayout->addWidget(makeLabel(QString::fromUtf8("太阳方位 · 天顶投影"), QStringLiteral("cardTitle"), compassCard));
    m_compass = new CompassWidget(compassCard);
    compassLayout->addWidget(m_compass, 1, Qt::AlignCenter);
    QLabel *compassHint = makeLabel(QString::fromUtf8("外圈为地平线 0°，圆心为天顶 90°"), QStringLiteral("hintLabel"), compassCard);
    compassHint->setAlignment(Qt::AlignCenter);
    compassLayout->addWidget(compassHint);
    middleRow->addWidget(compassCard);

    rl->addLayout(middleRow, 1);

    // ---- 计算详情 ----
    QFrame *detailCard = new QFrame(right);
    detailCard->setObjectName(QStringLiteral("card"));
    QVBoxLayout *detailLayout = new QVBoxLayout(detailCard);
    detailLayout->setContentsMargins(22, 16, 22, 16);
    detailLayout->setSpacing(12);
    detailLayout->addWidget(makeLabel(QString::fromUtf8("计算详情"), QStringLiteral("cardTitle"), detailCard));

    QGridLayout *detailGrid = new QGridLayout;
    detailGrid->setHorizontalSpacing(18);
    detailGrid->setVerticalSpacing(10);
    auto addDetail = [&](int row, int col, const QString &key, QLabel *&valueLabel) {
        QWidget *box = new QWidget(detailCard);
        QVBoxLayout *bv = new QVBoxLayout(box);
        bv->setContentsMargins(0, 0, 0, 0);
        bv->setSpacing(2);
        bv->addWidget(makeLabel(key, QStringLiteral("detailKey"), box));
        valueLabel = makeLabel(QString::fromUtf8("—"), QStringLiteral("detailValue"), box);
        bv->addWidget(valueLabel);
        detailGrid->addWidget(box, row, col);
    };
    addDetail(0, 0, QString::fromUtf8("日期序数 n"), m_dN);
    addDetail(0, 1, QString::fromUtf8("太阳赤纬 δ"), m_dDec);
    addDetail(0, 2, QString::fromUtf8("时角 ω"), m_dOmega);
    addDetail(0, 3, QString::fromUtf8("真太阳时"), m_dTst);
    addDetail(1, 0, QString::fromUtf8("均时差"), m_dEot);
    addDetail(1, 1, QString::fromUtf8("日出（北京时间）"), m_dSunrise);
    addDetail(1, 2, QString::fromUtf8("日落（北京时间）"), m_dSunset);
    addDetail(1, 3, QString::fromUtf8("昼长"), m_dDayLen);
    for (int c = 0; c < 4; ++c)
        detailGrid->setColumnStretch(c, 1);
    detailLayout->addLayout(detailGrid);
    rl->addWidget(detailCard);

    root->addWidget(right, 1);

    connect(calcBtn, &QPushButton::clicked, this, &SinglePage::onCalculate);
    connect(resetBtn, &QPushButton::clicked, this, &SinglePage::onReset);
    connect(nowBtn, &QPushButton::clicked, this, &SinglePage::onUseNow);

    calculateNow(); // 启动即以默认参数展示一次结果
}

solarcalc::Input SinglePage::currentInput() const
{
    solarcalc::Input in;
    in.longitude = m_lon->value();
    in.latitude = m_lat->value();
    const QDate d = m_date->date();
    in.year = d.year();
    in.month = d.month();
    in.day = d.day();
    const QTime t = m_time->time();
    in.hour = t.hour();
    in.minute = t.minute();
    in.second = 0;
    in.useEquationOfTime = m_eot->isChecked();
    return in;
}

void SinglePage::calculateNow()
{
    onCalculate();
}

void SinglePage::onCalculate()
{
    const solarcalc::Input in = currentInput();
    std::string err;
    if (!solarcalc::validateInput(in, &err)) {
        const QString msg = QString::fromUtf8(err.c_str());
        m_error->setText(msg);
        m_error->show();
        emit statusMessage(QString::fromUtf8("输入有误：") + msg);
        return;
    }
    m_error->hide();

    const solarcalc::Result r = solarcalc::calculate(in);
    if (!r.valid) {
        const QString msg = QString::fromUtf8(r.error.c_str());
        m_error->setText(msg);
        m_error->show();
        emit statusMessage(QString::fromUtf8("计算失败：") + msg);
        return;
    }
    showResult(in, r);

    emit statusMessage(QString::fromUtf8("计算完成：%1 %2（北京时间）· 高度角 %3 · 方位角 %4")
                           .arg(m_date->date().toString(QStringLiteral("yyyy-MM-dd")),
                                m_time->time().toString(QStringLiteral("HH:mm")),
                                degreeText(r.altitude),
                                degreeText(r.azimuth)));
}

void SinglePage::showResult(const solarcalc::Input &in, const solarcalc::Result &r)
{
    // 关键指标
    m_altValue->setText(degreeText(r.altitude));
    if (r.altitude > 0.0005)
        m_altHint->setText(QString::fromUtf8("地平线以上"));
    else if (r.altitude < -0.0005)
        m_altHint->setText(QString::fromUtf8("地平线以下 · 夜间"));
    else
        m_altHint->setText(QString::fromUtf8("太阳正位于地平线上"));

    m_azValue->setText(degreeText(r.azimuth));
    m_azHint->setText(QString::fromUtf8("方位：%1 · 正北为 0°")
                          .arg(QString::fromUtf8(solarcalc::azimuthDirection(r.azimuth))));

    if (r.polarDay) {
        m_dayValue->setText(QString::fromUtf8("极昼 · 24.00 h"));
        m_dayHint->setText(QString::fromUtf8("太阳全天位于地平线以上"));
    } else if (r.polarNight) {
        m_dayValue->setText(QString::fromUtf8("极夜 · 0.00 h"));
        m_dayHint->setText(QString::fromUtf8("太阳全天位于地平线以下"));
    } else {
        m_dayValue->setText(QString::number(r.dayLength, 'f', 2) + QString::fromUtf8(" h"));
        m_dayHint->setText(QString::fromUtf8("日出 %1 · 日落 %2").arg(clockText(r.sunrise), clockText(r.sunset)));
    }

    // 计算详情
    m_dN->setText(QString::number(r.dayOfYear) + (r.leapYear ? QString::fromUtf8(" · 闰年") : QString()));
    m_dDec->setText(signedDegreeText(r.declination));
    m_dOmega->setText(signedDegreeText(r.hourAngle));
    m_dTst->setText(clockText(r.trueSolarTime));
    if (in.useEquationOfTime) {
        const QString sign = r.equationOfTime < 0.0 ? QString::fromUtf8("−") : QString::fromUtf8("+");
        m_dEot->setText(sign + QString::number(std::fabs(r.equationOfTime), 'f', 1) + QString::fromUtf8(" min"));
    } else {
        m_dEot->setText(QString::fromUtf8("未启用"));
    }
    if (r.polarDay) {
        m_dSunrise->setText(QString::fromUtf8("极昼"));
        m_dSunset->setText(QString::fromUtf8("极昼"));
    } else if (r.polarNight) {
        m_dSunrise->setText(QString::fromUtf8("极夜"));
        m_dSunset->setText(QString::fromUtf8("极夜"));
    } else {
        m_dSunrise->setText(r.hasSunrise ? clockText(r.sunrise) : QString::fromUtf8("—"));
        m_dSunset->setText(r.hasSunset ? clockText(r.sunset) : QString::fromUtf8("—"));
    }
    m_dDayLen->setText(QString::number(r.dayLength, 'f', 2) + QString::fromUtf8(" h"));

    // 日变化曲线：以 5 分钟步长采样全天 289 个点
    QVector<SunSample> samples;
    samples.reserve(24 * 12 + 1);
    for (int minute = 0; minute <= 24 * 60; minute += 5) {
        solarcalc::Input s = in;
        // 24:00 即次日 00:00，计算时用 00:00 参数，采样点横坐标仍记为 24
        const int clockMinute = minute % (24 * 60);
        s.hour = clockMinute / 60;
        s.minute = clockMinute % 60;
        s.second = 0;
        const solarcalc::Result rr = solarcalc::calculate(s);
        SunSample sample;
        sample.hour = minute / 60.0;
        sample.altitude = rr.altitude;
        sample.azimuth = rr.azimuth;
        samples.append(sample);
    }
    m_chart->setSeries(samples, r.hasSunrise, r.sunrise, r.hasSunset, r.sunset, r.polarDay, r.polarNight);
    m_chart->setMarker(in.hour + in.minute / 60.0, r.altitude);
    m_compass->setSun(r.azimuth, r.altitude, true);
}

void SinglePage::showEmptyState()
{
    const QString dash = QString::fromUtf8("—");
    m_altValue->setText(dash);
    m_altHint->setText(QString::fromUtf8(" "));
    m_azValue->setText(dash);
    m_azHint->setText(QString::fromUtf8(" "));
    m_dayValue->setText(dash);
    m_dayHint->setText(QString::fromUtf8(" "));

    m_dN->setText(dash);
    m_dDec->setText(dash);
    m_dOmega->setText(dash);
    m_dTst->setText(dash);
    m_dEot->setText(dash);
    m_dSunrise->setText(dash);
    m_dSunset->setText(dash);
    m_dDayLen->setText(dash);

    m_chart->clearData();
    m_compass->clearSun();
}

void SinglePage::onReset()
{
    m_lon->setValue(kDefaultLongitude);
    m_lat->setValue(kDefaultLatitude);
    m_date->setDate(QDate::currentDate());
    m_time->setTime(QTime(12, 0));
    m_eot->setChecked(true);
    m_error->hide();
    showEmptyState();
    emit statusMessage(QString::fromUtf8("已重置为默认参数，点击“开始计算”查看结果"));
}

void SinglePage::onUseNow()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_date->setDate(now.date());
    m_time->setTime(QTime(now.time().hour(), now.time().minute()));
    emit statusMessage(QString::fromUtf8("已填入当前时间（%1 %2），点击“开始计算”查看结果")
                           .arg(now.date().toString(QStringLiteral("yyyy-MM-dd")),
                                now.time().toString(QStringLiteral("HH:mm"))));
}

void SinglePage::loadSettings(QSettings &settings)
{
    m_lon->setValue(settings.value(QStringLiteral("single/longitude"), kDefaultLongitude).toDouble());
    m_lat->setValue(settings.value(QStringLiteral("single/latitude"), kDefaultLatitude).toDouble());

    const QDate d = QDate::fromString(settings.value(QStringLiteral("single/date")).toString(),
                                      QStringLiteral("yyyy-MM-dd"));
    if (d.isValid() && d.year() >= solarcalc::kMinYear && d.year() <= solarcalc::kMaxYear)
        m_date->setDate(d);

    const QTime t = QTime::fromString(settings.value(QStringLiteral("single/time")).toString(),
                                      QStringLiteral("HH:mm"));
    if (t.isValid())
        m_time->setTime(t);

    m_eot->setChecked(settings.value(QStringLiteral("single/eot"), true).toBool());
}

void SinglePage::saveSettings(QSettings &settings) const
{
    settings.setValue(QStringLiteral("single/longitude"), m_lon->value());
    settings.setValue(QStringLiteral("single/latitude"), m_lat->value());
    settings.setValue(QStringLiteral("single/date"), m_date->date().toString(QStringLiteral("yyyy-MM-dd")));
    settings.setValue(QStringLiteral("single/time"), m_time->time().toString(QStringLiteral("HH:mm")));
    settings.setValue(QStringLiteral("single/eot"), m_eot->isChecked());
}
