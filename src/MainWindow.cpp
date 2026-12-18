#include "MainWindow.h"
#include "ui_MainWindow.h"

#include "ExtensionModel.h"
#include "FileTreeModel.h"
#include "Scanner.h"
#include "ShareDelegate.h"
#include "Theme.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFileDialog>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QStorageInfo>
#include <QtConcurrent>

namespace {

const auto DarkThemeKey = QStringLiteral("darkTheme");

bool removePath(const QString& path, bool isDirectory, bool permanently)
{
    if (!permanently)
        return QFile::moveToTrash(path);
    return isDirectory ? QDir(path).removeRecursively() : QFile::remove(path);
}

}

MainWindow::MainWindow(bool systemPrefersDark, QWidget* parent)
    : QMainWindow(parent)
    , m_ui(std::make_unique<Ui::MainWindow>())
    , m_treeModel(new FileTreeModel(this))
    , m_extensionModel(new ExtensionModel(this))
    , m_shareDelegate(new ShareDelegate(this))
    , m_darkTheme(QSettings().value(DarkThemeKey, systemPrefersDark).toBool())
{
    m_ui->setupUi(this);
    setupActions();
    setupViews();
    fillDriveList();

    m_progressTimer.setInterval(100);
    connect(&m_progressTimer, &QTimer::timeout, this, &MainWindow::updateStatus);
    connect(&m_scanWatcher, &QFutureWatcherBase::finished, this, &MainWindow::finishScan);

    applyTheme();
    refresh();
}

MainWindow::~MainWindow()
{
    if (m_scanner)
        m_scanner->cancel();
    m_scanWatcher.waitForFinished();
}

void MainWindow::scan(const QString& path)
{
    // Прерванный обход не ждём: его задачи увидят флаг и быстро завершатся,
    // а setFuture отключает наблюдатель от старого результата.
    if (m_scanner)
        m_scanner->cancel();

    m_scanPath = path;
    m_scanner = std::make_shared<Scanner>();
    m_scanWatcher.setFuture(QtConcurrent::run([scanner = m_scanner, path] {
        std::shared_ptr<FileNode> root = scanner->scan(path);
        TypeTotalsMap types = totalsByType(*root);
        return ScanResult { std::move(root), std::move(types) };
    }));
    m_progressTimer.start();
    m_ui->activityBar->show();

    refresh();
}

void MainWindow::setupActions()
{
    connect(m_ui->openAction, &QAction::triggered, this, &MainWindow::chooseDirectory);
    connect(m_ui->rescanAction, &QAction::triggered, this, &MainWindow::rescan);
    connect(m_ui->revealAction, &QAction::triggered, this, &MainWindow::revealSelection);
    connect(m_ui->copyPathAction, &QAction::triggered, this, &MainWindow::copySelectionPath);
    connect(m_ui->trashAction, &QAction::triggered, this, [this] { removeSelection(false); });
    connect(m_ui->deleteAction, &QAction::triggered, this, [this] { removeSelection(true); });
    connect(m_ui->themeAction, &QAction::triggered, this, &MainWindow::toggleTheme);
    connect(m_ui->aboutQtAction, &QAction::triggered, qApp, &QApplication::aboutQt);

    m_ui->openButton->setDefaultAction(m_ui->openAction);
    m_ui->rescanButton->setDefaultAction(m_ui->rescanAction);
    m_ui->revealButton->setDefaultAction(m_ui->revealAction);
    m_ui->trashButton->setDefaultAction(m_ui->trashAction);
    m_ui->themeButton->setDefaultAction(m_ui->themeAction);
    m_ui->aboutQtButton->setDefaultAction(m_ui->aboutQtAction);
}

void MainWindow::setupViews()
{
    m_ui->tree->setModel(m_treeModel);
    m_ui->tree->setItemDelegateForColumn(FileTreeModel::Share, m_shareDelegate);
    m_ui->tree->header()->setStretchLastSection(false);
    m_ui->tree->header()->setSectionResizeMode(FileTreeModel::Name, QHeaderView::Stretch);
    m_ui->extensionTable->setModel(m_extensionModel);
    m_ui->extensionTable->setItemDelegateForColumn(ExtensionModel::Share, m_shareDelegate);
    m_ui->extensionTable->horizontalHeader()->setSectionResizeMode(ExtensionModel::Type, QHeaderView::Stretch);

    connect(m_ui->tree->selectionModel(), &QItemSelectionModel::currentChanged, this, [this] {
        m_ui->treemap->setSelected(selectedNode());
        updateActions();
    });
    connect(m_ui->treemap, &TreemapView::nodeClicked, this, &MainWindow::selectNode);

    connect(m_ui->tree, &QWidget::customContextMenuRequested, this, [this](const QPoint& position) {
        if (m_ui->tree->indexAt(position).isValid())
            showContextMenu(m_ui->tree->viewport()->mapToGlobal(position));
    });
    connect(m_ui->treemap, &QWidget::customContextMenuRequested, this, [this](const QPoint& position) {
        if (const FileNode* node = m_ui->treemap->nodeAt(position)) {
            selectNode(node);
            showContextMenu(m_ui->treemap->mapToGlobal(position));
        }
    });
    connect(m_ui->driveBox, &QComboBox::activated, this,
            [this](int index) { scan(m_ui->driveBox->itemData(index).toString()); });
}

void MainWindow::fillDriveList()
{
    const QList<QByteArray> virtualTypes { "tmpfs", "devtmpfs", "overlay", "squashfs" };
    for (const QStorageInfo& volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isValid() || !volume.isReady() || virtualTypes.contains(volume.fileSystemType()))
            continue;
        const QString root = QDir::toNativeSeparators(volume.rootPath());
        m_ui->driveBox->addItem(QStringLiteral("%1  (%2)").arg(root, formatSize(volume.bytesTotal())),
                                volume.rootPath());
    }
    m_ui->driveBox->setCurrentIndex(-1);
}

void MainWindow::chooseDirectory()
{
    const QString path = QFileDialog::getExistingDirectory(this, tr("Choose a directory"), m_scanPath);
    if (!path.isEmpty())
        scan(path);
}

void MainWindow::rescan()
{
    if (!m_scanPath.isEmpty())
        scan(m_scanPath);
}

void MainWindow::finishScan()
{
    m_progressTimer.stop();
    m_ui->activityBar->hide();

    ScanResult result = m_scanWatcher.result();
    m_ui->treemap->setRoot(result.root.get());
    // Освобождение миллионов узлов прежнего дерева не должно тормозить окно.
    QThreadPool::globalInstance()->start([old = m_treeModel->setRoot(result.root)] {});
    m_extensionModel->setTotals(std::move(result.types), result.root->size());
    m_ui->tree->expand(m_treeModel->indexOf(result.root.get()));

    refresh();
}

void MainWindow::revealSelection()
{
    const FileNode* node = selectedNode();
    const FileNode* directory = node->isDirectory() ? node : node->parent();
    QDesktopServices::openUrl(QUrl::fromLocalFile(directory->path()));
}

void MainWindow::copySelectionPath()
{
    QApplication::clipboard()->setText(QDir::toNativeSeparators(selectedNode()->path()));
}

void MainWindow::removeSelection(bool permanently)
{
    const FileNode* node = selectedNode();
    const QString path = node->path();
    const QString title = permanently ? tr("Delete permanently") : tr("Move to trash");
    const QString question =
        permanently ? tr("Permanently delete %1 (%2)?\nThis cannot be undone.") : tr("Move %1 (%2) to trash?");
    const auto answer =
        QMessageBox::question(this, title, question.arg(QDir::toNativeSeparators(path), formatSize(node->size())),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    if (!removePath(path, node->isDirectory(), permanently)) {
        // Часть файлов могла удалиться, поэтому дереву больше нельзя верить.
        QMessageBox::warning(this, title, tr("Could not remove %1.").arg(QDir::toNativeSeparators(path)));
        rescan();
        return;
    }

    m_extensionModel->subtract(*node);
    m_treeModel->remove(m_ui->tree->currentIndex());
    m_ui->treemap->setRoot(m_treeModel->root());
    m_ui->treemap->setSelected(selectedNode());
    refresh();
}

void MainWindow::showContextMenu(const QPoint& globalPosition)
{
    QMenu menu(this);
    menu.addActions({ m_ui->revealAction, m_ui->copyPathAction });
    menu.addSeparator();
    menu.addActions({ m_ui->trashAction, m_ui->deleteAction });
    menu.exec(globalPosition);
}

void MainWindow::selectNode(const FileNode* node)
{
    const QModelIndex index = m_treeModel->indexOf(node);
    m_ui->tree->setCurrentIndex(index);
    m_ui->tree->scrollTo(index);
}

FileNode* MainWindow::selectedNode() const
{
    return m_treeModel->nodeAt(m_ui->tree->currentIndex());
}

const Theme& MainWindow::theme() const
{
    return m_darkTheme ? Theme::mocha() : Theme::latte();
}

void MainWindow::toggleTheme()
{
    m_darkTheme = !m_darkTheme;
    QSettings().setValue(DarkThemeKey, m_darkTheme);
    applyTheme();
}

void MainWindow::applyTheme()
{
    theme().apply();
    m_shareDelegate->setColors(theme().surface0, theme().accent);
    m_extensionModel->setColors(theme().palette, theme().surface1);
    m_ui->treemap->setColors(theme().mantle, theme().text,
                             [this](const FileNode& node) { return m_extensionModel->colorOf(node); });
}

void MainWindow::refresh()
{
    updateActions();
    updateStatus();
    updateUsage();
}

void MainWindow::updateActions()
{
    const FileNode* node = selectedNode();
    const bool scanning = m_scanWatcher.isRunning();
    const bool canRemove = !scanning && node && node->parent();

    m_ui->rescanAction->setEnabled(!scanning && !m_scanPath.isEmpty());
    m_ui->revealAction->setEnabled(node);
    m_ui->copyPathAction->setEnabled(node);
    m_ui->trashAction->setEnabled(canRemove);
    m_ui->deleteAction->setEnabled(canRemove);
}

void MainWindow::updateStatus()
{
    m_ui->pathLabel->setText(QDir::toNativeSeparators(m_scanPath));
    m_ui->pathLabel->setToolTip(m_ui->pathLabel->text());

    if (m_scanWatcher.isRunning())
        m_ui->summaryLabel->setText(tr("%1 items").arg(QLocale().toString(m_scanner->scannedEntries())));
    else if (const FileNode* root = m_treeModel->root())
        m_ui->summaryLabel->setText(
            tr("%1 in %2 files").arg(formatSize(root->size()), QLocale().toString(root->fileCount())));
    else
        m_ui->summaryLabel->setText(tr("Open a directory or choose a drive"));
}

void MainWindow::updateUsage()
{
    const QStorageInfo volume(m_scanPath);
    const bool isKnown = !m_scanPath.isEmpty() && volume.bytesTotal() > 0;
    m_ui->usageLabel->setVisible(isKnown);
    m_ui->usageBar->setVisible(isKnown);
    if (!isKnown)
        return;

    const qint64 used = volume.bytesTotal() - volume.bytesFree();
    m_ui->usageLabel->setText(tr("%1 of %2 used").arg(formatSize(used), formatSize(volume.bytesTotal())));
    m_ui->usageBar->setValue(int(used * m_ui->usageBar->maximum() / volume.bytesTotal()));
    m_ui->driveBox->setCurrentIndex(m_ui->driveBox->findData(volume.rootPath()));
}
