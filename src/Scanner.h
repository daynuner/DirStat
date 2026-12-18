#pragma once

#include "FileNode.h"

#include <QThreadPool>

#include <atomic>
#include <memory>

// Каждая папка — отдельная задача пула. Мьютекс не нужен: детей узлу добавляет
// только задача, читающая эту папку, а адреса узлов стабильны благодаря unique_ptr.
class Scanner
{
public:
    // Блокирует до конца обхода.
    std::shared_ptr<FileNode> scan(const QString& path);
    void cancel() { m_cancelled = true; }
    qint64 scannedEntries() const { return m_scannedEntries; }

private:
    void enqueue(FileNode* directory, QString path);
    void scanDirectory(FileNode* directory, const QString& path);

    std::atomic_bool m_cancelled = false;
    std::atomic<qint64> m_scannedEntries = 0;
    quint64 m_rootVolume = 0;
    // Последнее поле разрушается первым: пул дожидается задач, пока остальные поля живы.
    QThreadPool m_pool;
};
