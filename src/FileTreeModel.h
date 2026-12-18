#pragma once

#include "FileNode.h"

#include <QAbstractItemModel>

#include <memory>

class FileTreeModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum Column { Name, Size, Share, Files, ColumnCount };

    using QAbstractItemModel::QAbstractItemModel;

    // Возвращает прежний корень, чтобы вызывающий решил, где его разрушить.
    std::shared_ptr<FileNode> setRoot(std::shared_ptr<FileNode> root);
    FileNode* root() const { return m_root.get(); }
    FileNode* nodeAt(const QModelIndex& index) const;
    QModelIndex indexOf(const FileNode* node) const;
    void remove(const QModelIndex& index);

    QModelIndex index(int row, int column, const QModelIndex& parent = {}) const override;
    QModelIndex parent(const QModelIndex& index) const override;
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    std::shared_ptr<FileNode> m_root;
};
