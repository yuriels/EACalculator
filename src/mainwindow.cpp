#include "mainwindow.h"
#include "batchpage.h"
#include "singlepage.h"
#include "theme.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {

QLabel *makeLabel(const QString &text, const QString &objectName, QWidget *parent, bool wordWrap = false)
{
    QLabel *label = new QLabel(text, parent);
    label->setObjectName(objectName);
    label->setWordWrap(wordWrap);
    return label;
}

QPushButton *makeNavButton(const QString &text, QWidget *parent)
{
    QPushButton *b = new QPushButton(text, parent);
    b->setObjectName(QStringLiteral("navButton"));
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(42);
    return b;
}

void addModelItem(QVBoxLayout *layout, const QString &title, const QString &body, QWidget *parent)
{
    layout->addWidget(makeLabel(title, QStringLiteral("modelItemTitle"), parent));
    QLabel *b = makeLabel(body, QStringLiteral("modelItemBody"), parent, true);
    b->setTextFormat(Qt::PlainText);
    b->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(b);
    layout->addSpacing(10);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QString::fromUtf8("EA Calculator · 太阳高度角方位角计算器"));
    setWindowIcon(QIcon(QStringLiteral(":/images/logo")));
    resize(1320, 830);
    setMinimumSize(1220, 700);

    QWidget *root = new QWidget(this);
    root->setObjectName(QStringLiteral("appRoot"));
    QVBoxLayout *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(buildHeader());

    QWidget *body = new QWidget(root);
    QHBoxLayout *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);
    bodyLayout->addWidget(buildSidebar());

    m_stack = new QStackedWidget(body);
    m_stack->setObjectName(QStringLiteral("pages"));
    m_single = new SinglePage(m_stack);
    m_batch = new BatchPage(m_stack);
    m_stack->addWidget(m_single);
    m_stack->addWidget(m_batch);
    m_stack->addWidget(buildAboutPage());
    bodyLayout->addWidget(m_stack, 1);
    rootLayout->addWidget(body, 1);
    setCentralWidget(root);

    connect(m_single, &SinglePage::statusMessage, this, &MainWindow::showStatus);
    connect(m_batch, &BatchPage::statusMessage, this, &MainWindow::showStatus);

    connect(m_navGroup, &QButtonGroup::idClicked, this, &MainWindow::switchPage);

    // 状态栏
    statusBar()->setSizeGripEnabled(false);
    QLabel *convention = new QLabel(QString::fromUtf8("北京时间（UTC+8） · 方位角以正北为 0° 顺时针计量"), this);
    convention->setObjectName(QStringLiteral("statusHint"));
    statusBar()->addPermanentWidget(convention);

    // 恢复上次窗口位置与单次计算参数
    QSettings settings;
    const QByteArray geometry = settings.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);
    m_single->loadSettings(settings);
    m_single->calculateNow();

    // 默认进入单次计算页
    if (QAbstractButton *first = m_navGroup->button(0)) {
        first->setChecked(true);
        switchPage(0);
    }
    showStatus(QString::fromUtf8("就绪"));
}

MainWindow::~MainWindow()
{
}

QWidget *MainWindow::buildHeader()
{
    QFrame *header = new QFrame(this);
    header->setObjectName(QStringLiteral("header"));
    header->setFixedHeight(64);

    QHBoxLayout *layout = new QHBoxLayout(header);
    layout->setContentsMargins(22, 0, 24, 0);
    layout->setSpacing(12);

    QLabel *logo = new QLabel(header);
    logo->setFixedSize(34, 34);
    logo->setPixmap(QPixmap(QStringLiteral(":/images/logo"))
                        .scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    layout->addWidget(logo);

    QVBoxLayout *brand = new QVBoxLayout;
    brand->setContentsMargins(0, 0, 0, 0);
    brand->setSpacing(0);
    brand->addStretch(1);
    brand->addWidget(makeLabel(QStringLiteral("EA Calculator"), QStringLiteral("brandTitle"), header));
    brand->addWidget(makeLabel(QString::fromUtf8("太阳高度角 · 方位角计算器"), QStringLiteral("brandSub"), header));
    brand->addStretch(1);
    layout->addLayout(brand);
    layout->addStretch(1);

    QLabel *pill = makeLabel(QStringLiteral("v5.1  ·  Qt 5.15"), QStringLiteral("versionPill"), header);
    pill->setAlignment(Qt::AlignCenter);
    layout->addWidget(pill);

    return header;
}

QWidget *MainWindow::buildSidebar()
{
    QFrame *sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(204);

    QVBoxLayout *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(14, 22, 14, 16);
    layout->setSpacing(6);

    layout->addWidget(makeLabel(QString::fromUtf8("计算模式"), QStringLiteral("navSection"), sidebar));
    layout->addSpacing(2);

    QPushButton *navSingle = makeNavButton(QString::fromUtf8("单次计算"), sidebar);
    navSingle->setToolTip(QString::fromUtf8("计算单个观测点在指定时刻的太阳位置与日出日落"));
    QPushButton *navBatch = makeNavButton(QString::fromUtf8("批量计算"), sidebar);
    navBatch->setToolTip(QString::fromUtf8("在表格中批量计算多组观测数据并导出 CSV"));
    layout->addWidget(navSingle);
    layout->addWidget(navBatch);

    layout->addStretch(1);

    QLabel *hint = makeLabel(QString::fromUtf8("计算约定\n· 时间为北京时间（UTC+8）\n· 高度角：地平线 0°\n· 天顶为 +90°，夜间为负\n· 方位角：正北 0°，顺时针"),
                             QStringLiteral("sideHint"), sidebar, true);
    layout->addWidget(hint);
    layout->addSpacing(10);

    QPushButton *navAbout = makeNavButton(QString::fromUtf8("关于与说明"), sidebar);
    layout->addWidget(navAbout);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);
    m_navGroup->addButton(navSingle, 0);
    m_navGroup->addButton(navBatch, 1);
    m_navGroup->addButton(navAbout, 2);

    return sidebar;
}

QWidget *MainWindow::buildAboutPage()
{
    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);

    QWidget *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("aboutContent"));
    QVBoxLayout *root = new QVBoxLayout(content);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    QVBoxLayout *titleBox = new QVBoxLayout;
    titleBox->setSpacing(2);
    titleBox->addWidget(makeLabel(QString::fromUtf8("关于与说明"), QStringLiteral("pageTitle"), content));
    titleBox->addWidget(makeLabel(QString::fromUtf8("EACalculator 5.1 · 太阳高度角方位角辅助计算程序"), QStringLiteral("pageSub"), content));
    root->addLayout(titleBox);

    QHBoxLayout *cards = new QHBoxLayout;
    cards->setSpacing(16);

    // ---- 软件简介 ----
    QFrame *introCard = new QFrame(content);
    introCard->setObjectName(QStringLiteral("card"));
    QVBoxLayout *intro = new QVBoxLayout(introCard);
    intro->setContentsMargins(24, 22, 24, 22);
    intro->setSpacing(8);
    intro->addWidget(makeLabel(QString::fromUtf8("软件简介"), QStringLiteral("cardTitle"), introCard));
    intro->addSpacing(4);

    QLabel *desc = makeLabel(QString::fromUtf8(
        "EACalculator 是一款太阳高度角及方位角辅助计算程序。用户只需输入经纬度、日期与时间等简单参数，"
        "即可一键计算单个或多个时刻的太阳高度角、方位角以及日出日落时间，"
        "并可导出 CSV 结果，用于提高光伏电站设计及运维效率。"),
        QStringLiteral("aboutText"), introCard, true);
    desc->setTextFormat(Qt::PlainText);
    desc->setTextInteractionFlags(Qt::TextSelectableByMouse);
    intro->addWidget(desc);
    intro->addSpacing(8);

    auto addInfoRow = [&](const QString &key, const QString &value) {
        QHBoxLayout *row = new QHBoxLayout;
        row->setSpacing(12);
        QLabel *k = makeLabel(key, QStringLiteral("aboutKey"), introCard);
        k->setFixedWidth(64);
        k->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        QLabel *v = makeLabel(value, QStringLiteral("aboutValue"), introCard, true);
        v->setTextFormat(Qt::PlainText);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        row->addWidget(k);
        row->addWidget(v, 1);
        intro->addLayout(row);
    };
    addInfoRow(QString::fromUtf8("项目"), QString::fromUtf8("EACalculator 开源项目"));
    addInfoRow(QString::fromUtf8("版本"), QString::fromUtf8("5.1（界面与计算逻辑重构版，基于 Qt 5.15）"));
    addInfoRow(QString::fromUtf8("许可"), QString::fromUtf8("MIT License · 可自由使用、修改与分发"));
    addInfoRow(QString::fromUtf8("反馈"), QString::fromUtf8("欢迎在 GitHub 仓库提交 Issue 或 Pull Request"));
    intro->addSpacing(6);
    QLabel *copyright = makeLabel(
        QString::fromUtf8("Copyright © 2024-present EACalculator Contributors"),
        QStringLiteral("aboutCopyright"), introCard, true);
    copyright->setTextFormat(Qt::PlainText);
    intro->addWidget(copyright);
    intro->addStretch(1);
    cards->addWidget(introCard, 1);

    // ---- 计算模型 ----
    QFrame *modelCard = new QFrame(content);
    modelCard->setObjectName(QStringLiteral("card"));
    QVBoxLayout *model = new QVBoxLayout(modelCard);
    model->setContentsMargins(24, 22, 24, 18);
    model->setSpacing(4);
    model->addWidget(makeLabel(QString::fromUtf8("计算模型与约定"), QStringLiteral("cardTitle"), modelCard));
    model->addSpacing(6);

    addModelItem(model, QString::fromUtf8("真太阳时与时角"),
                 QString::fromUtf8("真太阳时 = 北京时间 +（当地经度 − 120°）÷ 15 + 均时差 ÷ 60；"
                                   "均时差按 B = 360° × (n − 81) ÷ 364，E = 9.87 sin 2B − 7.53 cos B − 1.5 sin B（min）计算。"
                                   "时角 ω = 15° × (真太阳时 − 12)。"),
                 modelCard);
    addModelItem(model, QString::fromUtf8("太阳赤纬角"),
                 QString::fromUtf8("δ = 23.45° × sin[360° × (284 + n) ÷ 365]，n 为日期序数（1 月 1 日记为 1，闰年 3 月起顺延）；"
                                   "春分、秋分、夏至、冬至分别按教材取修正值 0°、0°、23.5°、−23.5°。"),
                 modelCard);
    addModelItem(model, QString::fromUtf8("高度角与方位角"),
                 QString::fromUtf8("sin α = sin φ · sin δ + cos φ · cos δ · cos ω（φ 为纬度）；方位角以正北为 0°、顺时针计量，"
                                   "采用无奇异点的 atan2 形式求解，天顶附近同样稳定。"),
                 modelCard);
    addModelItem(model, QString::fromUtf8("日出、日落与昼长"),
                 QString::fromUtf8("日出/日落时角 ωs = arccos(−tan φ · tan δ)，昼长 = 2ωs ÷ 15；"
                                   "结果已由真太阳时换算为北京时间，并自动识别极昼、极夜。"),
                 modelCard);
    addModelItem(model, QString::fromUtf8("适用范围"),
                 QString::fromUtf8("适用于光伏电站设计与运维中的快速辅助估算。结果为几何太阳位置，"
                                   "未计入大气折射与太阳视半径，与天文历书中的实测日出日落可能相差数分钟。"),
                 modelCard);
    model->addStretch(1);
    cards->addWidget(modelCard, 1);

    root->addLayout(cards, 1);
    scroll->setWidget(content);
    return scroll;
}

void MainWindow::switchPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;
    m_stack->setCurrentIndex(index);
    if (QAbstractButton *b = m_navGroup->button(index))
        b->setChecked(true);
    statusBar()->clearMessage();
}

void MainWindow::showStatus(const QString &message)
{
    statusBar()->showMessage(message, 8000);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    m_single->saveSettings(settings);
    settings.sync();
    QMainWindow::closeEvent(event);
}
