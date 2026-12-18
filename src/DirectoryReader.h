#pragma once

#include <QString>

#include <vector>

struct DirectoryEntry
{
    QString name;
    bool isDirectory;
    qint64 size;
    quint64 volume;
};

// Без "." и "..", ссылок и специальных файлов. Реализация своя для POSIX и Windows.
std::vector<DirectoryEntry> listDirectory(const QString& path);
quint64 volumeOf(const QString& path);
