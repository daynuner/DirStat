#include "DirectoryReader.h"

#include <QDir>

#include <windows.h>

namespace {

bool isSelfOrParent(const wchar_t* name)
{
    return name[0] == L'.' && (name[1] == L'\0' || (name[1] == L'.' && name[2] == L'\0'));
}

// Symlink и junction пропускаются: иначе возможны циклы и уход на другой диск.
bool isLink(const WIN32_FIND_DATAW& data)
{
    return (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
           (data.dwReserved0 == IO_REPARSE_TAG_SYMLINK || data.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT);
}

}

std::vector<DirectoryEntry> listDirectory(const QString& path)
{
    // Префикс \\?\ снимает ограничение MAX_PATH в 260 символов; для UNC-путей он \\?\UNC\.
    QString native = QDir::toNativeSeparators(QDir::cleanPath(path));
    if (native.startsWith(QLatin1String("\\\\")))
        native.replace(0, 2, QLatin1String("\\\\?\\UNC\\"));
    else
        native.prepend(QLatin1String("\\\\?\\"));
    const std::wstring pattern = (native.endsWith(u'\\') ? native : native + u'\\').toStdWString() + L'*';

    WIN32_FIND_DATAW data;
    const HANDLE search = ::FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr,
                                             FIND_FIRST_EX_LARGE_FETCH);
    if (search == INVALID_HANDLE_VALUE)
        return {};

    std::vector<DirectoryEntry> entries;
    do {
        if (isSelfOrParent(data.cFileName) || isLink(data))
            continue;
        const bool isDirectory = data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY;
        const qint64 size = (qint64(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
        entries.push_back({ QString::fromWCharArray(data.cFileName), isDirectory, isDirectory ? 0 : size, 0 });
    } while (::FindNextFileW(search, &data));

    ::FindClose(search);
    return entries;
}

// Другой том внутри папки на Windows бывает только через junction, а они уже пропущены.
quint64 volumeOf(const QString&)
{
    return 0;
}
