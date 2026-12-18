#include "ExtensionModel.h"
#include "ShareDelegate.h"

#include <QLocale>

#include <algorithm>

namespace {

void addTotals(const FileNode& directory, TypeTotalsMap& totals)
{
    for (const auto& child : directory.children()) {
        if (child->isDirectory()) {
            addTotals(*child, totals);
            continue;
        }
        TypeTotals& entry = totals[child->extension()];
        entry.bytes += child->size();
        ++entry.files;
    }
}

QStandardItem* rightAligned(const QString& text)
{
    auto* item = new QStandardItem(text);
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return item;
}

}

TypeTotalsMap totalsByType(const FileNode& root)
{
    TypeTotalsMap totals;
    if (root.isDirectory())
        addTotals(root, totals);
    else
        totals[root.extension()] = { root.size(), 1 };
    return totals;
}

ExtensionModel::ExtensionModel(QObject* parent)
    : QStandardItemModel(0, 4, parent)
{
    setHorizontalHeaderLabels({ tr("Type"), tr("Size"), tr("Share"), tr("Files") });
}

void ExtensionModel::setTotals(TypeTotalsMap totals, qint64 totalBytes)
{
    m_totals = std::move(totals);
    m_totalBytes = totalBytes;
    fill();
}

void ExtensionModel::subtract(const FileNode& removed)
{
    const TypeTotalsMap removedTotals = totalsByType(removed);
    for (auto it = removedTotals.cbegin(); it != removedTotals.cend(); ++it) {
        TypeTotals& entry = m_totals[it.key()];
        entry.bytes -= it->bytes;
        entry.files -= it->files;
        if (entry.files == 0)
            m_totals.remove(it.key());
    }
    m_totalBytes -= removed.size();
    fill();
}

void ExtensionModel::fill()
{
    std::vector<std::pair<QString, TypeTotals>> entries(m_totals.keyValueBegin(), m_totals.keyValueEnd());
    std::sort(entries.begin(), entries.end(),
              [](const auto& a, const auto& b) { return a.second.bytes > b.second.bytes; });

    setRowCount(0);
    for (const auto& [extension, entry] : entries) {
        auto* type = new QStandardItem(extension.isEmpty() ? tr("no extension") : u'.' + extension);
        type->setData(extension, Qt::UserRole);
        auto* share = new QStandardItem;
        share->setData(m_totalBytes > 0 ? double(entry.bytes) / double(m_totalBytes) : 0.0, ShareRole);
        appendRow(
            { type, rightAligned(formatSize(entry.bytes)), share, rightAligned(QLocale().toString(entry.files)) });
    }
    recolor();
}

void ExtensionModel::setColors(const QList<QColor>& palette, const QColor& other)
{
    m_palette = palette;
    m_other = other;
    recolor();
}

void ExtensionModel::recolor()
{
    m_colors.clear();
    for (int row = 0; row < rowCount(); ++row) {
        QStandardItem* type = item(row, Type);
        if (row < m_palette.size())
            m_colors.insert(type->data(Qt::UserRole).toString(), m_palette[row]);
        type->setData(row < m_palette.size() ? m_palette[row] : m_other, Qt::DecorationRole);
    }
}

QColor ExtensionModel::colorOf(const FileNode& node) const
{
    return node.isDirectory() ? m_other : m_colors.value(node.extension(), m_other);
}
