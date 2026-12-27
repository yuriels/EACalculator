#include "addedialog.h"
#include "cal.h"

#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace {

QDoubleSpinBox *makeCoordinateSpin(QWidget *parent, double minimum, double maximum, double value)
{
    QDoubleSpinBox *spin = new QDoubleSpinBox(parent);
    spin->setDecimals(6);
    spin->setRange(minimum, maximum);
    spin->setSingleStep(0.1);
    spin->setSuffix(QString::fromUtf8(" °"));
    spin->setLocale(QLocale::c());
    spin->setAccelerated(true);
    spin->setValue(value);
    return spin;
}

QLabel *makeFieldLabel(const QString &text, QWidget *parent)
{
    QLabel *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("fieldLabel"));
    return label;
}

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
    w->update();
}

} // namespace

BatchAddDialog::BatchAddDialog(double longitude, double latitude, const QDate &date, const QTime &time,
                               QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QString::fromUtf8("批量生成时间段"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    setMinimumWidth(520);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(6);

    QLabel *title = new QLabel(QString::fromUtf8("批量生成时间段"), this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(title);

    QLabel *sub = new QLabel(QString::fromUtf8("为同一观测点按固定时间间隔生成指定时间段内的多条记录"), this);
    sub->setObjectName(QStringLiteral("dialogSub"));
    sub->setWordWrap(true);
    root->addWidget(sub);
    root->addSpacing(14);

    QGridLayout *grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(12);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);

    m_lon = makeCoordinateSpin(this, -180.0, 180.0, longitude);
    m_lon->setObjectName(QStringLiteral("lonSpin"));
    m_lat = makeCoordinateSpin(this, -90.0, 90.0, latitude);
    m_lat->setObjectName(QStringLiteral("latSpin"));

    m_date = new QDateEdit(date.isValid() ? date : QDate::currentDate(), this);
    m_date->setObjectName(QStringLiteral("dateEdit"));
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_date->setDateRange(QDate(solarcalc::kMinYear, 1, 1), QDate(solarcalc::kMaxYear, 12, 31));

    m_start = new QTimeEdit(time.isValid() ? time : QTime(8, 0), this);
    m_start->setObjectName(QStringLiteral("startTimeEdit"));
    m_start->setDisplayFormat(QStringLiteral("HH:mm"));
    m_start->setWrapping(false);

    // 默认结束时间 18:00；若带入的开始时间晚于 18:00，则结束时间顺延到 23:59
    const QTime endDefault = (time.isValid() && time > QTime(18, 0)) ? QTime(23, 59) : QTime(18, 0);
    m_end = new QTimeEdit(endDefault, this);
    m_end->setObjectName(QStringLiteral("endTimeEdit"));
    m_end->setDisplayFormat(QStringLiteral("HH:mm"));
    m_end->setWrapping(false);

    m_interval = new QSpinBox(this);
    m_interval->setObjectName(QStringLiteral("intervalSpin"));
    m_interval->setRange(1, 720); // 最小 1 分钟，杜绝 0 步长死循环
    m_interval->setValue(15);
    m_interval->setSuffix(QString::fromUtf8(" 分钟"));
    m_interval->setSingleStep(5);

    grid->addWidget(makeFieldLabel(QString::fromUtf8("经度（东经为正）"), this), 0, 0);
    grid->addWidget(m_lon, 0, 1);
    grid->addWidget(makeFieldLabel(QString::fromUtf8("纬度（北纬为正）"), this), 0, 2);
    grid->addWidget(m_lat, 0, 3);

    grid->addWidget(makeFieldLabel(QString::fromUtf8("日期"), this), 1, 0);
    grid->addWidget(m_date, 1, 1);
    grid->addWidget(makeFieldLabel(QString::fromUtf8("时间间隔"), this), 1, 2);
    grid->addWidget(m_interval, 1, 3);

    grid->addWidget(makeFieldLabel(QString::fromUtf8("开始时间"), this), 2, 0);
    grid->addWidget(m_start, 2, 1);
    grid->addWidget(makeFieldLabel(QString::fromUtf8("结束时间"), this), 2, 2);
    grid->addWidget(m_end, 2, 3);

    root->addLayout(grid);
    root->addSpacing(16);

    m_preview = new QLabel(this);
    m_preview->setObjectName(QStringLiteral("previewLabel"));
    m_preview->setWordWrap(true);
    m_preview->setMinimumHeight(44);
    m_preview->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    root->addWidget(m_preview);
    root->addSpacing(12);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->setSpacing(10);
    buttons->addStretch(1);

    QPushButton *cancel = new QPushButton(QString::fromUtf8("取消"), this);
    cancel->setObjectName(QStringLiteral("secondaryButton"));
    cancel->setAutoDefault(false);
    cancel->setMinimumWidth(96);

    m_okButton = new QPushButton(QString::fromUtf8("生成记录"), this);
    m_okButton->setObjectName(QStringLiteral("primaryButton"));
    m_okButton->setProperty("role", QStringLiteral("ok"));
    m_okButton->setDefault(true);
    m_okButton->setMinimumWidth(120);

    buttons->addWidget(cancel);
    buttons->addWidget(m_okButton);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_okButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_start, &QTimeEdit::timeChanged, this, &BatchAddDialog::updatePreview);
    connect(m_end, &QTimeEdit::timeChanged, this, &BatchAddDialog::updatePreview);
    connect(m_interval, QOverload<int>::of(&QSpinBox::valueChanged), this, &BatchAddDialog::updatePreview);

    updatePreview();
}

void BatchAddDialog::updatePreview()
{
    const int startMin = m_start->time().hour() * 60 + m_start->time().minute();
    const int endMin = m_end->time().hour() * 60 + m_end->time().minute();
    const int interval = m_interval->value();

    QString text;
    bool valid = true;
    if (interval <= 0) {
        text = QString::fromUtf8("时间间隔必须大于 0 分钟");
        valid = false;
    } else if (endMin < startMin) {
        text = QString::fromUtf8("结束时间不能早于开始时间");
        valid = false;
    } else {
        const int count = (endMin - startMin) / interval + 1;
        if (count > BatchModel::kMaxRows) {
            text = QString::fromUtf8("将生成 %1 条记录，超过单次上限 %2 条，请增大时间间隔或缩短时间范围")
                       .arg(count)
                       .arg(BatchModel::kMaxRows);
            valid = false;
        } else {
            text = QString::fromUtf8("将生成 <b>%1</b> 条记录：%2 %3 至 %4，每 %5 分钟一条")
                       .arg(count)
                       .arg(m_date->date().toString(QStringLiteral("yyyy-MM-dd")))
                       .arg(m_start->time().toString(QStringLiteral("HH:mm")))
                       .arg(m_end->time().toString(QStringLiteral("HH:mm")))
                       .arg(interval);
        }
    }
    m_preview->setText(text);
    m_preview->setProperty("state", valid ? QStringLiteral("ok") : QStringLiteral("error"));
    repolish(m_preview);
    m_okButton->setEnabled(valid);
}

QVector<BatchModel::Row> BatchAddDialog::rows() const
{
    QVector<BatchModel::Row> out;
    const int startMin = m_start->time().hour() * 60 + m_start->time().minute();
    const int endMin = m_end->time().hour() * 60 + m_end->time().minute();
    const int interval = m_interval->value();
    if (interval <= 0 || endMin < startMin)
        return out;

    const QDate date = m_date->date();
    for (int t = startMin; t <= endMin && out.size() < BatchModel::kMaxRows; t += interval) {
        BatchModel::Row row;
        row.longitude = m_lon->value();
        row.latitude = m_lat->value();
        row.date = date;
        row.time = QTime(t / 60, t % 60);
        out.append(row);
    }
    return out;
}
