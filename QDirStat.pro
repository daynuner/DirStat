QT += widgets concurrent
CONFIG += c++20 utf8_source
TARGET = qdirstat
INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/FileNode.cpp \
    src/Scanner.cpp \
    src/FileTreeModel.cpp \
    src/ExtensionModel.cpp \
    src/ShareDelegate.cpp \
    src/TreemapView.cpp \
    src/Theme.cpp

HEADERS += \
    src/MainWindow.h \
    src/FileNode.h \
    src/DirectoryReader.h \
    src/Scanner.h \
    src/FileTreeModel.h \
    src/ExtensionModel.h \
    src/ShareDelegate.h \
    src/TreemapView.h \
    src/Theme.h

FORMS += src/MainWindow.ui

win32: SOURCES += src/DirectoryReader_windows.cpp
else: SOURCES += src/DirectoryReader_posix.cpp
