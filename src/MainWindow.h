#pragma once

#include "ExtensionModel.h"

#include <QFutureWatcher>
#include <QMainWindow>
#include <QTimer>

#include <memory>

namespace Ui {
class MainWindow;
}

class FileTreeModel;
class Scanner;
class ShareDelegate;
struct Theme;

struct ScanResult
{
    std::shared_ptr<FileNode> root;
    TypeTotalsMap types;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(bool systemPrefersDark, QWidget* parent = nullptr);
    ~MainWindow() override;

    void scan(const QString& path);

private:
    void setupActions();
    void setupViews();
    void fillDriveList();

    void chooseDirectory();
    void rescan();
    void finishScan();

    void revealSelection();
    void copySelectionPath();
    void removeSelection(bool permanently);
    void showContextMenu(const QPoint& globalPosition);
    void selectNode(const FileNode* node);
    FileNode* selectedNode() const;

    const Theme& theme() const;
    void toggleTheme();
    void applyTheme();
    void refresh();
    void updateActions();
    void updateStatus();
    void updateUsage();

    std::unique_ptr<Ui::MainWindow> m_ui;
    FileTreeModel* m_treeModel;
    ExtensionModel* m_extensionModel;
    ShareDelegate* m_shareDelegate;
    // Общий с фоновой задачей: прерванный обход дорабатывает уже после замены сканера.
    std::shared_ptr<Scanner> m_scanner;
    QFutureWatcher<ScanResult> m_scanWatcher;
    QTimer m_progressTimer;
    QString m_scanPath;
    bool m_darkTheme;
};
