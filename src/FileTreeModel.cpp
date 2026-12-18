#include "FileTreeModel.h"
#include "ShareDelegate.h"

#include <QDir>
#include <QLocale>

std::shared_ptr<FileNode> FileTreeModel::setRoot(std::shared_ptr<FileNode> root)
{
    beginResetModel();
    std::swap(m_root, root);
    endResetModel();
    return root;
}

FileNode* FileTreeModel::nodeAt(const QModelIndex& index) const
{
    return static_cast<FileNode*>(index.internalPointer());
}

QModelIndex FileTreeModel::indexOf(const FileNode* node) const
{
    return node ? createIndex(node->row(), Name, node) : QModelIndex();
}

void FileTreeModel::remove(const QModelIndex& index)
{
    const QModelIndex parent = index.parent();
    beginRemoveRows(parent, index.row(), index.row());
    nodeAt(parent)->remove(index.row());
    endRemoveRows();

    // Изменились размеры всех предков и доли их соседей.
    for (QModelIndex level = parent;; level = level.parent()) {
        if (rowCount(level) > 0)
            emit dataChanged(this->index(0, Name, level), this->index(rowCount(level) - 1, ColumnCount - 1, level));
        if (!level.isValid())
            break;
    }
}

// Под невидимым корнем модели одна строка — сама сканируемая папка.
QModelIndex FileTreeModel::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent))
        return {};
    return createIndex(row, column, parent.isValid() ? nodeAt(parent)->child(row) : m_root.get());
}

QModelIndex FileTreeModel::parent(const QModelIndex& index) const
{
    return index.isValid() ? indexOf(nodeAt(index)->parent()) : QModelIndex();
}

int FileTreeModel::rowCount(const QModelIndex& parent) const
{
    if (!parent.isValid())
        return m_root ? 1 : 0;
    return parent.column() == Name ? nodeAt(parent)->childCount() : 0;
}

int FileTreeModel::columnCount(const QModelIndex&) const
{
    return ColumnCount;
}

QVariant FileTreeModel::data(const QModelIndex& index, int role) const
{
    const FileNode* node = nodeAt(index);
    const FileNode* parent = node->parent() ? node->parent() : node;

    if (role == ShareRole)
        return parent->size() > 0 ? double(node->size()) / double(parent->size()) : 0.0;
    if (role == Qt::ToolTipRole)
        return QDir::toNativeSeparators(node->path());
    if (role == Qt::TextAlignmentRole && index.column() != Name)
        return QVariant(Qt::AlignRight | Qt::AlignVCenter);
    if (role != Qt::DisplayRole)
        return {};

    switch (index.column()) {
    case Name: return QDir::toNativeSeparators(node->name());
    case Size: return formatSize(node->size());
    case Files: return node->isDirectory() ? QLocale().toString(node->fileCount()) : QString();
    default: return {};
    }
}

QVariant FileTreeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};
    return QStringList { tr("Name"), tr("Size"), tr("Share"), tr("Files") }.value(section);
}
