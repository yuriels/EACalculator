#include "delegates.h"
#include "cal.h"

#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLocale>
#include <QTimeEdit>

// ---- CoordinateDelegate ----------------------------------------------------

CoordinateDelegate::CoordinateDelegate(double minimum, double maximum, QObject *parent)
    : QStyledItemDelegate(parent)
    , m_minimum(minimum)
    , m_maximum(maximum)
{
}

QWidget *CoordinateDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const
{
    QDoubleSpinBox *editor = new QDoubleSpinBox(parent);
    editor->setObjectName(QStringLiteral("cellEditor"));
    editor->setDecimals(6);
    editor->setRange(m_minimum, m_maximum);
    editor->setSingleStep(0.1);
    editor->setButtonSymbols(QAbstractSpinBox::NoButtons);
    editor->setLocale(QLocale::c());
    editor->setAccelerated(true);
    editor->setFrame(true);
    return editor;
}

void CoordinateDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QDoubleSpinBox *spin = qobject_cast<QDoubleSpinBox *>(editor);
    if (!spin) return;
    const double v = index.data(Qt::EditRole).toDouble();
    spin->setValue(v);
    spin->selectAll();
}

void CoordinateDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    QDoubleSpinBox *spin = qobject_cast<QDoubleSpinBox *>(editor);
    if (!spin) return;
    spin->interpretText();
    model->setData(index, spin->value(), Qt::EditRole);
}

void CoordinateDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

// ---- DateDelegate ----------------------------------------------------------

DateDelegate::DateDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *DateDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const
{
    QDateEdit *editor = new QDateEdit(parent);
    editor->setObjectName(QStringLiteral("cellEditor"));
    editor->setCalendarPopup(true);
    editor->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    editor->setDateRange(QDate(solarcalc::kMinYear, 1, 1), QDate(solarcalc::kMaxYear, 12, 31));
    return editor;
}

void DateDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QDateEdit *edit = qobject_cast<QDateEdit *>(editor);
    if (!edit) return;
    const QDate d = index.data(Qt::EditRole).toDate();
    if (d.isValid())
        edit->setDate(d);
}

void DateDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    QDateEdit *edit = qobject_cast<QDateEdit *>(editor);
    if (!edit) return;
    edit->interpretText();
    model->setData(index, edit->date(), Qt::EditRole);
}

void DateDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

// ---- TimeDelegate ----------------------------------------------------------

TimeDelegate::TimeDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *TimeDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const
{
    QTimeEdit *editor = new QTimeEdit(parent);
    editor->setObjectName(QStringLiteral("cellEditor"));
    editor->setDisplayFormat(QStringLiteral("HH:mm"));
    editor->setWrapping(false);
    return editor;
}

void TimeDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QTimeEdit *edit = qobject_cast<QTimeEdit *>(editor);
    if (!edit) return;
    const QTime t = index.data(Qt::EditRole).toTime();
    if (t.isValid())
        edit->setTime(t);
    edit->selectAll();
}

void TimeDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    QTimeEdit *edit = qobject_cast<QTimeEdit *>(editor);
    if (!edit) return;
    edit->interpretText();
    model->setData(index, edit->time(), Qt::EditRole);
}

void TimeDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}
