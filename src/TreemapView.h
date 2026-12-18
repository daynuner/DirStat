#pragma once

#include "FileNode.h"

#include <QPixmap>
#include <QWidget>

#include <functional>
#include <span>
#include <vector>

struct TreemapBlock;

class TreemapView : public QWidget
{
    Q_OBJECT

public:
    using Colorizer = std::function<QColor(const FileNode&)>;

    explicit TreemapView(QWidget* parent = nullptr);

    void setRoot(const FileNode* root);
    void setColors(const QColor& background, const QColor& outline, Colorizer colorizer);
    void setSelected(const FileNode* node);
    const FileNode* nodeAt(const QPoint& point);

signals:
    void nodeClicked(const FileNode* node);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    using Blocks = std::span<const TreemapBlock>;

    struct Tile
    {
        QRect rect;
        const FileNode* node;
        qint64 bytes;
        bool isLeaf;
        // Объединённые мелкие файлы папки node.
        bool isRemainder;
    };

    void invalidate();
    void rebuild();
    void addTile(const FileNode& node, const QRectF& bounds);
    void place(const TreemapBlock& block, const QRectF& bounds);
    void layoutBlocks(Blocks blocks, QRectF bounds, double scale);
    QRectF layoutRow(Blocks row, const QRectF& bounds, double scale);
    int tileAt(const QPoint& point) const;
    int tileOf(const FileNode* node) const;
    QRect paintedRect(int tile) const;

    const FileNode* m_root = nullptr;
    const FileNode* m_selected = nullptr;
    Colorizer m_colorizer;
    QColor m_background;
    QColor m_outline;
    // Порядок обхода: папка, затем её содержимое.
    std::vector<Tile> m_tiles;
    QPixmap m_cache;
    bool m_dirty = true;
    int m_hovered = -1;
    int m_selectedTile = -1;
};
