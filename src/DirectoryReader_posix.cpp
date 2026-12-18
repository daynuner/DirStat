#include "DirectoryReader.h"

#include <QFile>

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>

#include <cstring>
#include <memory>

namespace {

struct DirectoryCloser
{
    void operator()(DIR* directory) const { ::closedir(directory); }
};

bool isSelfOrParent(const char* name)
{
    return std::strcmp(name, ".") == 0 || std::strcmp(name, "..") == 0;
}

// d_type позволяет отбросить ссылки и устройства без лишнего stat. DT_UNKNOWN проверяется через fstatat.
bool isSkippedType(unsigned char type)
{
    return type != DT_UNKNOWN && type != DT_DIR && type != DT_REG;
}

}

std::vector<DirectoryEntry> listDirectory(const QString& path)
{
    const std::unique_ptr<DIR, DirectoryCloser> directory(::opendir(QFile::encodeName(path).constData()));
    if (!directory)
        return {};

    const int descriptor = ::dirfd(directory.get());
    std::vector<DirectoryEntry> entries;
    while (const dirent* item = ::readdir(directory.get())) {
        if (isSelfOrParent(item->d_name) || isSkippedType(item->d_type))
            continue;

        struct stat status = {};
        if (::fstatat(descriptor, item->d_name, &status, AT_SYMLINK_NOFOLLOW) != 0)
            continue;
        const bool isDirectory = S_ISDIR(status.st_mode);
        if (!isDirectory && !S_ISREG(status.st_mode))
            continue;

        entries.push_back({ QFile::decodeName(item->d_name), isDirectory, isDirectory ? 0 : qint64(status.st_size),
                            quint64(status.st_dev) });
    }
    return entries;
}

quint64 volumeOf(const QString& path)
{
    struct stat status = {};
    return ::stat(QFile::encodeName(path).constData(), &status) == 0 ? quint64(status.st_dev) : 0;
}
