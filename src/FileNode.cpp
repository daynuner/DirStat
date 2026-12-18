#include "FileNode.h"

#include <QDir>
#include <QLocale>

#include <algorithm>

QString formatSize(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

FileNode::FileNode(QString name, bool isDirectory, qint64 size)
    : m_name(std::move(name))
    , m_isDirectory(isDirectory)
    , m_size(size)
    , m_fileCount(isDirectory ? 0 : 1)
{
}

QString FileNode::path() const
{
    return m_parent ? QDir(m_parent->path()).filePath(m_name) : m_name;
}

QString FileNode::extension() const
{
    const qsizetype dot = m_name.lastIndexOf(u'.');
    return !m_isDirectory && dot > 0 ? m_name.mid(dot + 1).toLower() : QString();
}

FileNode* FileNode::add(std::unique_ptr<FileNode> child)
{
    child->m_parent = this;
    child->m_row = childCount();
    m_children.push_back(std::move(child));
    return m_children.back().get();
}

void FileNode::remove(int row)
{
    const qint64 size = m_children[row]->m_size;
    const qint64 files = m_children[row]->m_fileCount;
    m_children.erase(m_children.begin() + row);
    renumberFrom(row);

    for (FileNode* ancestor = this; ancestor; ancestor = ancestor->m_parent) {
        ancestor->m_size -= size;
        ancestor->m_fileCount -= files;
    }
}

void FileNode::summarize()
{
    if (!m_isDirectory)
        return;

    m_size = 0;
    m_fileCount = 0;
    for (const auto& child : m_children) {
        child->summarize();
        m_size += child->m_size;
        m_fileCount += child->m_fileCount;
    }

    std::sort(m_children.begin(), m_children.end(), [](const auto& a, const auto& b) { return a->m_size > b->m_size; });
    renumberFrom(0);
}

void FileNode::renumberFrom(int row)
{
    for (; row < childCount(); ++row)
        m_children[row]->m_row = row;
}
