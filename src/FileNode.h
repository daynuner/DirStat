#pragma once

#include <QString>

#include <memory>
#include <vector>

QString formatSize(qint64 bytes);

class FileNode
{
public:
    using Children = std::vector<std::unique_ptr<FileNode>>;

    FileNode(QString name, bool isDirectory, qint64 size = 0);

    const QString& name() const { return m_name; }
    QString path() const;
    QString extension() const;
    bool isDirectory() const { return m_isDirectory; }
    qint64 size() const { return m_size; }
    qint64 fileCount() const { return m_fileCount; }

    FileNode* parent() const { return m_parent; }
    int row() const { return m_row; }
    const Children& children() const { return m_children; }
    FileNode* child(int row) const { return m_children[row].get(); }
    int childCount() const { return int(m_children.size()); }

    void reserve(size_t count) { m_children.reserve(count); }
    FileNode* add(std::unique_ptr<FileNode> child);
    // Вычитает размер удалённого из всех предков.
    void remove(int row);
    // Считает размеры папок снизу вверх и сортирует детей по убыванию размера.
    void summarize();

private:
    void renumberFrom(int row);

    QString m_name;
    bool m_isDirectory;
    qint64 m_size;
    qint64 m_fileCount;
    FileNode* m_parent = nullptr;
    int m_row = 0;
    Children m_children;
};
