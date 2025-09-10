#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileIconProvider>
#include <QDesktopServices>
#include <QUrl>
#include <QClipboard>
#include <QApplication>
#include <QMessageBox>
#include <QInputDialog>
#include <QMenu>
#include <QAction>
#include <QContextMenuEvent>
#include <QMimeData>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QProgressDialog>
#include <QScopedPointer>  // 添加智能指针头文件

void MainWindow::setupFileExplorer()
{
    // 初始化文件管理器
    m_currentPath = QDir::homePath(); // 默认从用户主目录开始
    m_clipboardPath.clear();
    m_clipboardOperation = ClipboardOperation::None;
    
    // 创建文件系统监视器
    m_fileSystemWatcher = new QFileSystemWatcher(this);
    connect(m_fileSystemWatcher, &QFileSystemWatcher::directoryChanged, 
            this, &MainWindow::onDirectoryChanged);
    
    // 设置文件列表dock的布局
    setupFileListWidget();
    
    // 初始化显示
    loadDirectory(m_currentPath);
}

void MainWindow::setupFileListWidget()
{
    // 获取文件列表dock widget
    QWidget* fileListContainer = ui->fileListDock->widget();
    if (!fileListContainer) {
        fileListContainer = new QWidget();
        ui->fileListDock->setWidget(fileListContainer);
    }
    
    // 清空现有布局
    if (fileListContainer->layout()) {
        QLayoutItem* item;
        while ((item = fileListContainer->layout()->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        delete fileListContainer->layout();
    }
    
    // 创建主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(fileListContainer);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);
    
    // 创建路径导航栏
    createPathNavigationBar(mainLayout);
    
    // 创建文件列表
    createFileListView(mainLayout);
    
    fileListContainer->setLayout(mainLayout);
}

void MainWindow::createPathNavigationBar(QVBoxLayout* parentLayout)
{
    // 创建路径导航容器
    QWidget* pathContainer = new QWidget();
    QHBoxLayout* pathLayout = new QHBoxLayout(pathContainer);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->setSpacing(3);
    
    // 创建上级目录按钮
    QPushButton* upButton = new QPushButton("↑");
    upButton->setFixedSize(30, 30);
    upButton->setToolTip("上级目录");
    upButton->setStyleSheet(R"(
        QPushButton {
            border: 1px solid #ccc;
            border-radius: 3px;
            background-color: #f0f0f0;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #e0e0e0;
        }
        QPushButton:pressed {
            background-color: #d0d0d0;
        }
    )");
    
    connect(upButton, &QPushButton::clicked, this, &MainWindow::navigateUp);
    
    // 创建路径显示控件
    m_pathLineEdit = new QLineEdit();
    m_pathLineEdit->setReadOnly(false); // 允许编辑
    m_pathLineEdit->setStyleSheet(R"(
        QLineEdit {
            border: 1px solid #ccc;
            border-radius: 3px;
            padding: 5px;
            background-color: #f9f9f9;
        }
        QLineEdit:focus {
            border-color: #4CAF50;
            background-color: white;
        }
    )");
    connect(m_pathLineEdit, &QLineEdit::returnPressed, this, &MainWindow::onPathLineEditReturnPressed);
    
    // 创建驱动器选择菜单按钮
    m_driveMenuButton = new QPushButton("▼");
    m_driveMenuButton->setFixedSize(30, 30);
    m_driveMenuButton->setToolTip("选择驱动器");
    m_driveMenuButton->setStyleSheet(upButton->styleSheet());
    
    // 使用直接连接而不是命名槽
    connect(m_driveMenuButton, &QPushButton::clicked, this, &MainWindow::showDriveMenu);
    
    // 创建刷新按钮
    QPushButton* refreshButton = new QPushButton("⟲");
    refreshButton->setFixedSize(30, 30);
    refreshButton->setToolTip("刷新");
    refreshButton->setStyleSheet(upButton->styleSheet());
    
    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        loadDirectory(m_currentPath);
    });
    
    pathLayout->addWidget(upButton);
    pathLayout->addWidget(m_pathLineEdit);
    pathLayout->addWidget(m_driveMenuButton);
    pathLayout->addWidget(refreshButton);
    
    parentLayout->addWidget(pathContainer);
}

void MainWindow::createFileListView(QVBoxLayout* parentLayout)
{
    // 创建文件列表视图
    m_fileListWidget = new QListWidget();
    m_fileListWidget->setViewMode(QListWidget::ListMode);
    m_fileListWidget->setResizeMode(QListWidget::Adjust);
    m_fileListWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_fileListWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    m_fileListWidget->setDragDropMode(QAbstractItemView::DragDrop);
    m_fileListWidget->setDefaultDropAction(Qt::MoveAction);
    
    // 设置样式
    m_fileListWidget->setStyleSheet(R"(
        QListWidget {
            border: 1px solid #ccc;
            border-radius: 3px;
            background-color: white;
            selection-background-color: #e3f2fd;
        }
        QListWidget::item {
            padding: 8px;
            border-bottom: 1px solid #f0f0f0;
        }
        QListWidget::item:hover {
            background-color: #f5f5f5;
        }
        QListWidget::item:selected {
            background-color: #e3f2fd;
            color: black;
        }
    )");
    
    // 连接信号
    connect(m_fileListWidget, &QListWidget::itemDoubleClicked, 
            this, &MainWindow::onFileItemDoubleClicked);
    connect(m_fileListWidget, &QListWidget::customContextMenuRequested,
            this, &MainWindow::showFileContextMenu);
    
    parentLayout->addWidget(m_fileListWidget);
}

void MainWindow::loadDirectory(const QString& path)
{
    if (!QDir(path).exists()) {
        QMessageBox::warning(this, "错误", "目录不存在: " + path);
        return;
    }
    
    m_currentPath = path;
    m_pathLineEdit->setText(path);
    
    // 更新文件系统监视器
    if (!m_fileSystemWatcher->directories().isEmpty()) {
        m_fileSystemWatcher->removePaths(m_fileSystemWatcher->directories());
    }
    m_fileSystemWatcher->addPath(path);
    
    // 清空列表
    m_fileListWidget->clear();
    
    QDir dir(path);
    dir.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    dir.setSorting(QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    
    QFileInfoList fileList = dir.entryInfoList();
    QFileIconProvider iconProvider;
    
    for (const QFileInfo& fileInfo : fileList) {
        QListWidgetItem* item = new QListWidgetItem();
        
        // 设置图标
        QIcon icon;
        if (fileInfo.isDir()) {
            icon = iconProvider.icon(QFileIconProvider::Folder);
        } else {
            icon = iconProvider.icon(fileInfo);
            // 如果没有关联图标，使用默认文件图标
            if (icon.isNull()) {
                icon = iconProvider.icon(QFileIconProvider::File);
            }
        }
        item->setIcon(icon);
        
        // 设置文本 - 移除文件夹的表情符号，让系统图标来显示
        QString displayText = fileInfo.fileName();
        // 不再为文件夹添加📁表情符号，避免重复图标
        item->setText(displayText);
        
        // 存储完整路径
        item->setData(Qt::UserRole, fileInfo.absoluteFilePath());
        item->setData(Qt::UserRole + 1, fileInfo.isDir());
        
        // 设置工具提示
        QString toolTip = QString("名称: %1\n路径: %2\n大小: %3\n修改时间: %4")
                         .arg(fileInfo.fileName())
                         .arg(fileInfo.absoluteFilePath())
                         .arg(fileInfo.isDir() ? "目录" : QString::number(fileInfo.size()) + " 字节")
                         .arg(fileInfo.lastModified().toString("yyyy-MM-dd hh:mm:ss"));
        item->setToolTip(toolTip);
        
        m_fileListWidget->addItem(item);
    }
    
    // 更新路径导航
    updatePathNavigation();
}

void MainWindow::updatePathNavigation()
{
    // 创建可点击的路径片段
    // 这里可以扩展为面包屑导航
    m_pathLineEdit->setText(m_currentPath);
}

void MainWindow::onFileItemDoubleClicked(QListWidgetItem* item)
{
    if (!item) return;
    
    QString filePath = item->data(Qt::UserRole).toString();
    bool isDir = item->data(Qt::UserRole + 1).toBool();
    
    if (isDir) {
        // 双击文件夹，进入该文件夹
        loadDirectory(filePath);
    } else {
        // 双击文件，尝试加载到程序中
        QFileInfo fileInfo(filePath);
        QString suffix = fileInfo.suffix().toLower();
        
        if (isPointCloudFile(suffix)) {
            loadPointCloudFile(filePath);
        } else if (isImageFile(suffix)) {
            loadImageFile(filePath);
        } else if (isMeshFile(suffix)) {
            loadMeshFile(filePath);
        } else {
            // 如果不是支持的文件类型，询问是否用系统默认程序打开
            int ret = QMessageBox::question(this, "打开文件", 
                                           QString("无法在程序中预览此文件类型。\n是否使用系统默认程序打开？\n\n文件: %1")
                                           .arg(fileInfo.fileName()),
                                           QMessageBox::Yes | QMessageBox::No);
            if (ret == QMessageBox::Yes) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
            }
        }
    }
}

void MainWindow::showFileContextMenu(const QPoint& pos)
{
    QListWidgetItem* item = m_fileListWidget->itemAt(pos);
    QMenu menu(this);
    
    if (item) {
        // 右键点击在文件/文件夹上
        QString filePath = item->data(Qt::UserRole).toString();
        bool isDir = item->data(Qt::UserRole + 1).toBool();
        
        // 复制
        QAction* copyAction = menu.addAction("复制");
        connect(copyAction, &QAction::triggered, this, [this, filePath]() {
            copyToClipboard(filePath);
        });
        
        // 剪切
        QAction* cutAction = menu.addAction("剪切");
        connect(cutAction, &QAction::triggered, this, [this, filePath]() {
            cutToClipboard(filePath);
        });
        
        menu.addSeparator();
        
        // 重命名
        QAction* renameAction = menu.addAction("重命名");
        connect(renameAction, &QAction::triggered, this, [this, filePath]() {
            renameFile(filePath);
        });
        
        // 删除
        QAction* deleteAction = menu.addAction("删除");
        connect(deleteAction, &QAction::triggered, this, [this, filePath]() {
            deleteFile(filePath);
        });
        
        menu.addSeparator();
        
        // 在文件管理器中打开
        QAction* openInExplorerAction = menu.addAction("在文件管理器中打开");
        connect(openInExplorerAction, &QAction::triggered, this, [this, filePath]() {
            openInSystemExplorer(filePath);
        });
        
        // 如果不是目录且是可识别的文件，添加加载选项
        if (!isDir) {
            QFileInfo fileInfo(filePath);
            QString suffix = fileInfo.suffix().toLower();
            
            if (isPointCloudFile(suffix) || isImageFile(suffix) || isMeshFile(suffix)) {
                menu.addSeparator();
                QAction* loadAction = menu.addAction("加载到程序");
                connect(loadAction, &QAction::triggered, this, [this, filePath]() {
                    onFileItemDoubleClicked(m_fileListWidget->currentItem());
                });
            }
        }
    } else {
        // 右键点击在空白区域
        
        // 粘贴
        QAction* pasteAction = menu.addAction("粘贴");
        pasteAction->setEnabled(!m_clipboardPath.isEmpty());
        connect(pasteAction, &QAction::triggered, this, [this]() {
            pasteFromClipboard();
        });
        
        menu.addSeparator();
        
        // 排序方式子菜单
        QMenu* sortMenu = menu.addMenu("排序方式");
        
        QAction* sortByNameAction = sortMenu->addAction("按名称");
        connect(sortByNameAction, &QAction::triggered, this, [this]() {
            setSortOrder(QDir::Name);
        });
        
        QAction* sortBySizeAction = sortMenu->addAction("按大小");
        connect(sortBySizeAction, &QAction::triggered, this, [this]() {
            setSortOrder(QDir::Size);
        });
        
        QAction* sortByDateAction = sortMenu->addAction("按修改时间");
        connect(sortByDateAction, &QAction::triggered, this, [this]() {
            setSortOrder(QDir::Time);
        });
        
        QAction* sortByTypeAction = sortMenu->addAction("按类型");
        connect(sortByTypeAction, &QAction::triggered, this, [this]() {
            setSortOrder(QDir::Type);
        });
        
        menu.addSeparator();
        
        // 新建子菜单
        QMenu* newMenu = menu.addMenu("新建");
        
        QAction* newFolderAction = newMenu->addAction("新建文件夹");
        connect(newFolderAction, &QAction::triggered, this, [this]() {
            createNewFolder();
        });
        
        QAction* newFileAction = newMenu->addAction("新建文件");
        connect(newFileAction, &QAction::triggered, this, [this]() {
            createNewFile();
        });
        
        menu.addSeparator();
        
        // 在文件管理器中打开当前目录
        QAction* openCurrentAction = menu.addAction("在文件管理器中打开");
        connect(openCurrentAction, &QAction::triggered, this, [this]() {
            openInSystemExplorer(m_currentPath);
        });
    }
    
    menu.exec(m_fileListWidget->mapToGlobal(pos));
}

void MainWindow::navigateUp()
{
    QDir currentDir(m_currentPath);
    if (currentDir.cdUp()) {
        loadDirectory(currentDir.absolutePath());
    }
}

void MainWindow::copyToClipboard(const QString& path)
{
    m_clipboardPath = path;
    m_clipboardOperation = ClipboardOperation::Copy;
    
    // 也复制到系统剪贴板
    QMimeData* mimeData = new QMimeData;
    QList<QUrl> urls;
    urls << QUrl::fromLocalFile(path);
    mimeData->setUrls(urls);
    QApplication::clipboard()->setMimeData(mimeData);
    
    qDebug() << "Copied to clipboard:" << path;
}

void MainWindow::cutToClipboard(const QString& path)
{
    m_clipboardPath = path;
    m_clipboardOperation = ClipboardOperation::Cut;
    
    // 也复制到系统剪贴板
    QMimeData* mimeData = new QMimeData;
    QList<QUrl> urls;
    urls << QUrl::fromLocalFile(path);
    mimeData->setUrls(urls);
    QApplication::clipboard()->setMimeData(mimeData);
    
    qDebug() << "Cut to clipboard:" << path;
}

void MainWindow::pasteFromClipboard()
{
    if (m_clipboardPath.isEmpty()) return;
    
    QFileInfo sourceInfo(m_clipboardPath);
    QString targetPath = QDir(m_currentPath).filePath(sourceInfo.fileName());
    
    // 检查目标是否已存在
    if (QFileInfo::exists(targetPath)) {
        int ret = QMessageBox::question(this, "文件已存在", 
                                       QString("目标位置已存在同名文件/文件夹：\n%1\n\n是否覆盖？")
                                       .arg(sourceInfo.fileName()),
                                       QMessageBox::Yes | QMessageBox::No);
        if (ret != QMessageBox::Yes) {
            return;
        }
        
        // 删除现有文件/文件夹
        if (QFileInfo(targetPath).isDir()) {
            QDir(targetPath).removeRecursively();
        } else {
            QFile::remove(targetPath);
        }
    }
    
    bool success = false;
    
    if (m_clipboardOperation == ClipboardOperation::Copy) {
        success = copyFileOrDirectory(m_clipboardPath, targetPath);
    } else if (m_clipboardOperation == ClipboardOperation::Cut) {
        success = moveFileOrDirectory(m_clipboardPath, targetPath);
        if (success) {
            // 清空剪贴板
            m_clipboardPath.clear();
            m_clipboardOperation = ClipboardOperation::None;
        }
    }
    
    if (success) {
        loadDirectory(m_currentPath); // 刷新显示
        QMessageBox::information(this, "成功", "操作完成");
    } else {
        QMessageBox::critical(this, "错误", "操作失败");
    }
}

bool MainWindow::copyFileOrDirectory(const QString& source, const QString& target)
{
    QFileInfo sourceInfo(source);
    
    if (sourceInfo.isDir()) {
        return copyDirectory(source, target);
    } else {
        return QFile::copy(source, target);
    }
}

bool MainWindow::copyDirectory(const QString& source, const QString& target)
{
    QDir sourceDir(source);
    if (!sourceDir.exists()) return false;
    
    QDir targetDir;
    if (!targetDir.mkpath(target)) return false;
    
    QFileInfoList fileList = sourceDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    
    for (const QFileInfo& fileInfo : fileList) {
        QString sourcePath = fileInfo.absoluteFilePath();
        QString targetPath = QDir(target).filePath(fileInfo.fileName());
        
        if (fileInfo.isDir()) {
            if (!copyDirectory(sourcePath, targetPath)) {
                return false;
            }
        } else {
            if (!QFile::copy(sourcePath, targetPath)) {
                return false;
            }
        }
    }
    
    return true;
}

bool MainWindow::moveFileOrDirectory(const QString& source, const QString& target)
{
    QFileInfo sourceInfo(source);
    
    if (sourceInfo.isDir()) {
        if (copyDirectory(source, target)) {
            return QDir(source).removeRecursively();
        }
        return false;
    } else {
        return QFile::rename(source, target);
    }
}

void MainWindow::renameFile(const QString& path)
{
    QFileInfo fileInfo(path);
    bool ok;
    QString newName = QInputDialog::getText(this, "重命名", 
                                           "请输入新名称:", 
                                           QLineEdit::Normal, 
                                           fileInfo.fileName(), 
                                           &ok);
    
    if (ok && !newName.isEmpty() && newName != fileInfo.fileName()) {
        QString newPath = QDir(fileInfo.path()).filePath(newName);
        
        if (QFileInfo::exists(newPath)) {
            QMessageBox::warning(this, "错误", "同名文件/文件夹已存在");
            return;
        }
        
        if (QFile::rename(path, newPath)) {
            loadDirectory(m_currentPath); // 刷新显示
        } else {
            QMessageBox::critical(this, "错误", "重命名失败");
        }
    }
}

void MainWindow::deleteFile(const QString& path)
{
    QFileInfo fileInfo(path);
    int ret = QMessageBox::question(this, "确认删除", 
                                   QString("确定要删除以下%1吗？\n\n%2")
                                   .arg(fileInfo.isDir() ? "文件夹" : "文件")
                                   .arg(fileInfo.fileName()),
                                   QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        bool success = false;
        
        if (fileInfo.isDir()) {
            success = QDir(path).removeRecursively();
        } else {
            success = QFile::remove(path);
        }
        
        if (success) {
            loadDirectory(m_currentPath); // 刷新显示
        } else {
            QMessageBox::critical(this, "错误", "删除失败");
        }
    }
}

void MainWindow::openInSystemExplorer(const QString& path)
{
    QFileInfo fileInfo(path);
    QString targetPath;
    
    if (fileInfo.isDir()) {
        targetPath = fileInfo.absoluteFilePath();
    } else {
        targetPath = fileInfo.absolutePath();
    }
    
#ifdef Q_OS_WIN
    QProcess::startDetached("explorer", QStringList() << QDir::toNativeSeparators(targetPath));
#elif defined(Q_OS_MAC)
    QProcess::startDetached("open", QStringList() << targetPath);
#else
    QProcess::startDetached("xdg-open", QStringList() << targetPath);
#endif
}

void MainWindow::setSortOrder(QDir::SortFlag sortFlag)
{
    QDir dir(m_currentPath);
    dir.setSorting(QDir::DirsFirst | sortFlag | QDir::IgnoreCase);
    loadDirectory(m_currentPath);
}

void MainWindow::createNewFolder()
{
    bool ok;
    QString folderName = QInputDialog::getText(this, "新建文件夹", 
                                              "请输入文件夹名称:", 
                                              QLineEdit::Normal, 
                                              "新建文件夹", 
                                              &ok);
    
    if (ok && !folderName.isEmpty()) {
        QString folderPath = QDir(m_currentPath).filePath(folderName);
        
        if (QFileInfo::exists(folderPath)) {
            QMessageBox::warning(this, "错误", "同名文件夹已存在");
            return;
        }
        
        if (QDir().mkpath(folderPath)) {
            loadDirectory(m_currentPath); // 刷新显示
        } else {
            QMessageBox::critical(this, "错误", "创建文件夹失败");
        }
    }
}

void MainWindow::createNewFile()
{
    bool ok;
    QString fileName = QInputDialog::getText(this, "新建文件", 
                                            "请输入文件名称:", 
                                            QLineEdit::Normal, 
                                            "新建文件.txt", 
                                            &ok);
    
    if (ok && !fileName.isEmpty()) {
        QString filePath = QDir(m_currentPath).filePath(fileName);
        
        if (QFileInfo::exists(filePath)) {
            QMessageBox::warning(this, "错误", "同名文件已存在");
            return;
        }
        
        QFile file(filePath);
        if (file.open(QIODevice::WriteOnly)) {
            file.close();
            loadDirectory(m_currentPath); // 刷新显示
        } else {
            QMessageBox::critical(this, "错误", "创建文件失败");
        }
    }
}

void MainWindow::onDirectoryChanged(const QString& path)
{
    // 延迟刷新，避免频繁更新
    if (path == m_currentPath) {
        QTimer::singleShot(100, this, [this]() {
            loadDirectory(m_currentPath);
        });
    }
}

void MainWindow::showDriveMenu()
{
    // 使用智能指针自动管理菜单内存
    QScopedPointer<QMenu> driveMenu(new QMenu(this));
    driveMenu->setTitle("选择驱动器");
    
    QStringList availableDrives = getAvailableDrives();
    
    if (availableDrives.isEmpty()) {
        QAction* noDrivesAction = driveMenu->addAction("无可用驱动器");
        noDrivesAction->setEnabled(false);
    } else {
        for (const QString& drivePath : availableDrives) {
            QStorageInfo storage(drivePath);
            QString driveText;
            
            if (storage.isValid()) {
                QString driveName = storage.displayName();
                qint64 totalSize = storage.bytesTotal();
                qint64 freeSize = storage.bytesAvailable();
                
                // 格式化大小显示
                QString totalSizeStr = formatByteSize(totalSize);
                QString freeSizeStr = formatByteSize(freeSize);
                
                if (driveName.isEmpty()) {
                    driveText = QString("%1 (%2 可用, 共 %3)")
                               .arg(drivePath)
                               .arg(freeSizeStr)
                               .arg(totalSizeStr);
                } else {
                    driveText = QString("%1 (%2) - %3 可用, 共 %4")
                               .arg(drivePath)
                               .arg(driveName)
                               .arg(freeSizeStr)
                               .arg(totalSizeStr);
                }
            } else {
                driveText = drivePath;
            }
            
            QAction* driveAction = driveMenu->addAction(driveText);
            
            // 标记当前驱动器
            if (m_currentPath.startsWith(drivePath, Qt::CaseInsensitive)) {
                driveAction->setCheckable(true);
                driveAction->setChecked(true);
                QFont font = driveAction->font();
                font.setBold(true);
                driveAction->setFont(font);
            }
            
            // 使用捕获驱动器路径的lambda连接
            connect(driveAction, &QAction::triggered, this, [this, drivePath]() {
                switchToDrive(drivePath);
            });
        }
    }
    
    // 添加分隔符和特殊选项
    driveMenu->addSeparator();
    
    // 用户主目录
    QAction* homeAction = driveMenu->addAction("🏠 用户主目录");
    connect(homeAction, &QAction::triggered, this, [this]() {
        switchToDrive(QDir::homePath());
    });
    
    // 桌面
    QAction* desktopAction = driveMenu->addAction("🖥️ 桌面");
    connect(desktopAction, &QAction::triggered, this, [this]() {
        switchToDrive(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
    });
    
    // 文档
    QAction* documentsAction = driveMenu->addAction("📄 文档");
    connect(documentsAction, &QAction::triggered, this, [this]() {
        switchToDrive(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    });
    
    // 下载
    QAction* downloadsAction = driveMenu->addAction("⬇️ 下载");
    connect(downloadsAction, &QAction::triggered, this, [this]() {
        switchToDrive(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    });
    
    // 在按钮下方显示菜单
    if (m_driveMenuButton) {
        QPoint buttonPos = m_driveMenuButton->mapToGlobal(QPoint(0, m_driveMenuButton->height()));
        driveMenu->exec(buttonPos);
    }
    // QScopedPointer会自动删除菜单对象，防止内存泄漏
}

void MainWindow::switchToDrive(const QString& drivePath)
{
    if (drivePath.isEmpty()) {
        return;
    }
    
    // 验证路径是否存在
    QDir dir(drivePath);
    if (!dir.exists()) {
        QMessageBox::warning(this, "错误", QString("无法访问路径: %1").arg(drivePath));
        return;
    }
    
    // 切换到指定驱动器/路径
    loadDirectory(drivePath);
}

QStringList MainWindow::getAvailableDrives()
{
    QStringList drives;
    
#ifdef Q_OS_WIN
    // Windows系统：获取所有驱动器盘符
    QFileInfoList driveList = QDir::drives();
    for (const QFileInfo& driveInfo : driveList) {
        QString drivePath = driveInfo.absoluteFilePath();
        QStorageInfo storage(drivePath);
        
        // 只添加可读的驱动器
        if (storage.isValid() && storage.isReady()) {
            drives.append(drivePath);
        }
    }
#else
    // Unix/Linux/macOS系统：获取挂载的文件系统
    QList<QStorageInfo> storageList = QStorageInfo::mountedVolumes();
    for (const QStorageInfo& storage : storageList) {
        if (storage.isValid() && storage.isReady()) {
            QString rootPath = storage.rootPath();
            if (!rootPath.isEmpty()) {
                drives.append(rootPath);
            }
        }
    }
#endif
    
    return drives;
}

QString MainWindow::formatByteSize(qint64 bytes)
{
    if (bytes < 0) {
        return "N/A";
    }
    
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;
    const qint64 TB = GB * 1024;
    
    if (bytes >= TB) {
        return QString::number(bytes / (double)TB, 'f', 1) + " TB";
    } else if (bytes >= GB) {
        return QString::number(bytes / (double)GB, 'f', 1) + " GB";
    } else if (bytes >= MB) {
        return QString::number(bytes / (double)MB, 'f', 1) + " MB";
    } else if (bytes >= KB) {
        return QString::number(bytes / (double)KB, 'f', 1) + " KB";
    } else {
        return QString::number(bytes) + " B";
    }
}

void MainWindow::onPathLineEditReturnPressed()
{
    QString inputPath = m_pathLineEdit->text().trimmed();
    if (!inputPath.isEmpty()) {
        loadDirectory(inputPath);
    }
}
