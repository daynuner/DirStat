#pragma once

#include "FileNode.h"

#include <QColor>
#include <QHash>
#include <QStandardItemModel>

struct TypeTotals
{
    qint64 bytes = 0;
    qint64 files = 0;
};

using TypeTotalsMap = QHash<QString, TypeTotals>;

// Обходит всё поддерево, поэтому для большого дерева вызывается в фоне.
TypeTotalsMap totalsByType(const FileNode& root);

class ExtensionModel : public QStandardItemModel
{
    Q_OBJECT

public:
    enum Column { Type, Size, Share, Files };

    explicit ExtensionModel(QObject* parent = nullptr);

    void setTotals(TypeTotalsMap totals, qint64 totalBytes);
    void subtract(const FileNode& removed);
    // Первые типы по объёму получают цвета палитры, остальные и папки — other.
    void setColors(const QList<QColor>& palette, const QColor& other);
    QColor colorOf(const FileNode& node) const;

private:
    void fill();
    void recolor();

    TypeTotalsMap m_totals;
    qint64 m_totalBytes = 0;
    QList<QColor> m_palette;
    QColor m_other;
    QHash<QString, QColor> m_colors;
};
