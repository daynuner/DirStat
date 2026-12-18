#include "Scanner.h"
#include "DirectoryReader.h"

#include <QDir>

std::shared_ptr<FileNode> Scanner::scan(const QString& path)
{
    const QString rootPath = QDir(path).absolutePath();
    m_rootVolume = volumeOf(rootPath);

    auto root = std::make_shared<FileNode>(rootPath, true);
    enqueue(root.get(), rootPath);
    m_pool.waitForDone();
    if (!m_cancelled)
        root->summarize();
    return root;
}

void Scanner::enqueue(FileNode* directory, QString path)
{
    m_pool.start([this, directory, path = std::move(path)] { scanDirectory(directory, path); });
}

void Scanner::scanDirectory(FileNode* directory, const QString& path)
{
    if (m_cancelled)
        return;

    std::vector<DirectoryEntry> entries = listDirectory(path);
    m_scannedEntries += qint64(entries.size());
    directory->reserve(entries.size());

    const QString prefix = path.endsWith(u'/') ? path : path + u'/';
    for (DirectoryEntry& entry : entries) {
        if (!entry.isDirectory)
            directory->add(std::make_unique<FileNode>(std::move(entry.name), false, entry.size));
        else if (entry.volume == m_rootVolume)
            enqueue(directory->add(std::make_unique<FileNode>(entry.name, true)), prefix + entry.name);
    }
}
