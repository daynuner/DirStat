#include "ShareDelegate.h"

#include <QPainter>

void ShareDelegate::setColors(const QColor& track, const QColor& fill)
{
    m_track = track;
    m_fill = fill;
}

void ShareDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    constexpr int Padding = 8;
    constexpr int LabelWidth = 48;
    constexpr qreal BarHeight = 3;

    // Колонка доли без DisplayRole, поэтому базовый делегат рисует только фон и выделение.
    QStyledItemDelegate::paint(painter, option, index);

    const double share = index.data(ShareRole).toDouble();
    const QRect area = option.rect.adjusted(Padding, 0, -Padding, 0);
    const QRectF track(area.left(), area.center().y() - BarHeight / 2, std::max(0, area.width() - LabelWidth),
                       BarHeight);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(m_track);
    painter->drawRoundedRect(track, BarHeight / 2, BarHeight / 2);
    painter->setBrush(m_fill);
    painter->drawRoundedRect(QRectF(track.topLeft(), QSizeF(track.width() * share, BarHeight)), BarHeight / 2,
                             BarHeight / 2);
    painter->setPen(option.palette.color(QPalette::PlaceholderText));
    painter->drawText(area, Qt::AlignRight | Qt::AlignVCenter, QString::number(share * 100, 'f', 1) + u'%');
    painter->restore();
}
