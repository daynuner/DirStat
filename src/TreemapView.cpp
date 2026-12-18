#include "TreemapView.h"

#include <QDir>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

#include <algorithm>
#include <numeric>

struct TreemapBlock
{
    const FileNode* node;
    qint64 bytes;
    bool isRemainder;
};

namespace {

constexpr int Gap = 1;
constexpr int Padding = 1;
constexpr int MinimumSide = 3;
constexpr double MinimumArea = 12;

// Соседние плитки получают общую границу, поэтому между ними нет щелей от округления.
QRect snapped(const QRectF& bounds)
{
    return QRect(QPoint(qRound(bounds.left()), qRound(bounds.top())),
                 QPoint(qRound(bounds.right()) - 1, qRound(bounds.bottom()) - 1));
}

bool isLargeEnough(const QRect& rect)
{
    return rect.width() >= MinimumSide && rect.height() >= MinimumSide;
}

// Дети по убыванию размера; всё, что меньше MinimumArea пикселей, сливается в один блок.
// Сортировка нужна и после удаления: уменьшившаяся папка может стоять не на своём месте.
std::vector<TreemapBlock> blocksOf(const FileNode& directory, double scale)
{
    std::vector<TreemapBlock> blocks;
    for (const auto& child : directory.children())
        if (child->size() > 0)
            blocks.push_back({ child.get(), child->size(), false });

    const auto bySize = [](const TreemapBlock& a, const TreemapBlock& b) { return a.bytes > b.bytes; };
    std::sort(blocks.begin(), blocks.end(), bySize);

    const auto tiny = std::partition_point(blocks.begin(), blocks.end(), [scale](const TreemapBlock& block) {
        return block.bytes * scale >= MinimumArea;
    });
    if (blocks.end() - tiny < 2)
        return blocks;

    const qint64 bytes =
        std::accumulate(tiny, blocks.end(), qint64(0), [](qint64 sum, const TreemapBlock& b) { return sum + b.bytes; });
    blocks.erase(tiny, blocks.end());
    const TreemapBlock remainder { &directory, bytes, true };
    blocks.insert(std::upper_bound(blocks.begin(), blocks.end(), remainder, bySize), remainder);
    return blocks;
}

// Критерий squarified: худшее соотношение сторон плиток ряда. Чем ближе к 1, тем лучше.
double worstAspect(double largest, double smallest, double rowArea, double side)
{
    const double sideSquared = side * side;
    const double rowSquared = rowArea * rowArea;
    return std::max(sideSquared * largest / rowSquared, rowSquared / (sideSquared * smallest));
}

}

TreemapView::TreemapView(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(160);
}

void TreemapView::setRoot(const FileNode* root)
{
    m_root = root;
    m_selected = nullptr;
    invalidate();
}

void TreemapView::setColors(const QColor& background, const QColor& outline, Colorizer colorizer)
{
    m_background = background;
    m_outline = outline;
    m_colorizer = std::move(colorizer);
    invalidate();
}

void TreemapView::setSelected(const FileNode* node)
{
    m_selected = node;
    m_selectedTile = tileOf(node);
    update();
}

const FileNode* TreemapView::nodeAt(const QPoint& point)
{
    if (m_dirty)
        rebuild();
    const int tile = tileAt(point);
    return tile >= 0 ? m_tiles[tile].node : nullptr;
}

void TreemapView::invalidate()
{
    m_dirty = true;
    m_hovered = -1;
    update();
}

bool TreemapView::event(QEvent* event)
{
    if (event->type() != QEvent::ToolTip || m_dirty)
        return QWidget::event(event);

    const auto* help = static_cast<QHelpEvent*>(event);
    const int tile = tileAt(help->pos());
    if (tile < 0) {
        QToolTip::hideText();
        return true;
    }
    const Tile& hovered = m_tiles[tile];
    const QString size = formatSize(hovered.bytes);
    const QString details = hovered.isRemainder ? tr("%1 in small files").arg(size) : size;
    QToolTip::showText(help->globalPos(), QDir::toNativeSeparators(hovered.node->path()) + u'\n' + details, this);
    return true;
}

void TreemapView::paintEvent(QPaintEvent*)
{
    if (m_dirty)
        rebuild();

    QPainter painter(this);
    painter.drawPixmap(0, 0, m_cache);
    if (m_hovered >= 0) {
        QColor hover = m_outline;
        hover.setAlpha(48);
        painter.fillRect(paintedRect(m_hovered), hover);
    }
    if (m_selectedTile >= 0) {
        painter.setPen(QPen(m_outline, 2));
        painter.drawRect(QRectF(m_tiles[m_selectedTile].rect).adjusted(1, 1, -1, -1));
    }
}

void TreemapView::resizeEvent(QResizeEvent*)
{
    invalidate();
}

void TreemapView::mouseMoveEvent(QMouseEvent* event)
{
    const int tile = m_dirty ? -1 : tileAt(event->position().toPoint());
    if (tile != m_hovered) {
        m_hovered = tile;
        update();
    }
}

void TreemapView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    if (const FileNode* node = nodeAt(event->position().toPoint()))
        emit nodeClicked(node);
}

void TreemapView::leaveEvent(QEvent*)
{
    m_hovered = -1;
    update();
}

void TreemapView::rebuild()
{
    m_tiles.clear();
    if (m_root && m_root->size() > 0)
        addTile(*m_root, rect());
    m_selectedTile = tileOf(m_selected);

    const qreal ratio = devicePixelRatioF();
    m_cache = QPixmap(size() * ratio);
    m_cache.setDevicePixelRatio(ratio);
    m_cache.fill(m_background);

    QPainter painter(&m_cache);
    for (int tile = 0; tile < int(m_tiles.size()); ++tile)
        if (m_tiles[tile].isLeaf)
            painter.fillRect(paintedRect(tile), m_colorizer(*m_tiles[tile].node));
    m_dirty = false;
}

void TreemapView::addTile(const FileNode& node, const QRectF& bounds)
{
    const QRect rect = snapped(bounds);
    if (!isLargeEnough(rect))
        return;

    const QRect inner = rect.adjusted(Padding, Padding, -Padding, -Padding);
    const bool isBranch = node.isDirectory() && isLargeEnough(inner);
    m_tiles.push_back({ rect, &node, node.size(), !isBranch, false });
    if (!isBranch)
        return;

    const double scale = double(inner.width()) * inner.height() / double(node.size());
    layoutBlocks(blocksOf(node, scale), inner, scale);
}

void TreemapView::place(const TreemapBlock& block, const QRectF& bounds)
{
    if (!block.isRemainder) {
        addTile(*block.node, bounds);
        return;
    }
    const QRect rect = snapped(bounds);
    if (isLargeEnough(rect))
        m_tiles.push_back({ rect, block.node, block.bytes, true, true });
}

// Squarified (Bruls, Huizing, van Wijk): ряд кладётся вдоль короткой стороны
// и растёт, пока его худшее соотношение сторон уменьшается.
void TreemapView::layoutBlocks(Blocks blocks, QRectF bounds, double scale)
{
    while (!blocks.empty()) {
        const double side = std::min(bounds.width(), bounds.height());
        if (side < 1)
            return;

        const double largest = blocks.front().bytes * scale;
        double rowArea = largest;
        double worst = worstAspect(largest, largest, rowArea, side);
        size_t length = 1;
        for (; length < blocks.size(); ++length) {
            const double area = blocks[length].bytes * scale;
            const double candidate = worstAspect(largest, area, rowArea + area, side);
            if (candidate > worst)
                break;
            worst = candidate;
            rowArea += area;
        }

        bounds = layoutRow(blocks.first(length), bounds, scale);
        blocks = blocks.subspan(length);
    }
}

QRectF TreemapView::layoutRow(Blocks row, const QRectF& bounds, double scale)
{
    const double rowArea = std::accumulate(
        row.begin(), row.end(), 0.0, [scale](double sum, const TreemapBlock& b) { return sum + b.bytes * scale; });
    const bool isColumn = bounds.width() >= bounds.height();
    const double thickness = rowArea / (isColumn ? bounds.height() : bounds.width());

    double offset = 0;
    for (const TreemapBlock& block : row) {
        const double length = block.bytes * scale / thickness;
        place(block, isColumn ? QRectF(bounds.left(), bounds.top() + offset, thickness, length)
                              : QRectF(bounds.left() + offset, bounds.top(), length, thickness));
        offset += length;
    }
    return isColumn ? bounds.adjusted(thickness, 0, 0, 0) : bounds.adjusted(0, thickness, 0, 0);
}

// Потомки идут после предка, соседи не пересекаются: последняя подходящая плитка — самая глубокая.
int TreemapView::tileAt(const QPoint& point) const
{
    for (int tile = int(m_tiles.size()) - 1; tile >= 0; --tile)
        if (m_tiles[tile].rect.contains(point))
            return tile;
    return -1;
}

// Узел может быть слишком мал для плитки — тогда берётся ближайший нарисованный предок.
int TreemapView::tileOf(const FileNode* node) const
{
    for (; node; node = node->parent()) {
        const auto found = std::find_if(m_tiles.begin(), m_tiles.end(),
                                        [node](const Tile& tile) { return tile.node == node && !tile.isRemainder; });
        if (found != m_tiles.end())
            return int(found - m_tiles.begin());
    }
    return -1;
}

QRect TreemapView::paintedRect(int tile) const
{
    const Tile& painted = m_tiles[tile];
    return painted.isLeaf ? painted.rect.adjusted(0, 0, -Gap, -Gap) : painted.rect;
}
