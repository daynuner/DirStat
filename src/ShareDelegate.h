#pragma once

#include <QStyledItemDelegate>

inline constexpr int ShareRole = Qt::UserRole + 1;

class ShareDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void setColors(const QColor& track, const QColor& fill);
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    QColor m_track;
    QColor m_fill;
};
