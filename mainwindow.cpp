// mainwindow.cpp
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QTreeWidgetItem>
#include <QIcon>
#include <QDebug>
#include <QDockWidget>
#include <QMenuBar>
#include <QMenu>
#include <QSplitter>
#include <QInputDialog>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QScrollBar>
#include <QTimer>
#include <QFile>
#include <QTextStream>

// OpenCV
#include <opencv2/opencv.hpp>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 设置主窗口初始比例为4:3
    resize(1200, 900);

    // ====== 停靠窗口特性设置 ======
    setupDockFeatures();

    // ====== 应用样式表 ======
    applyStyles();

    // ====== 连接信号槽 ======
    setupConnections();

    // 连接菜单/工具栏：新建/打开/保存/撤销/重做/关于
    connect(ui->newAction, &QAction::triggered, this, [this]() { newStlDocument(); });
    connect(ui->actionNew, &QAction::triggered, this, [this]() { newStlDocument(); });

    connect(ui->openFile, &QAction::triggered, this, &MainWindow::on_openFile_triggered);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::on_openFile_triggered);

    // 保存（菜单和工具栏、以及saveAction都统一）
    auto doSave = [this]() {
        if (!saveStl()) {
            // 如果保存失败不提示；saveStlAs中已处理
        }
    };
    connect(ui->saveAction, &QAction::triggered, this, doSave);
    connect(ui->actionSave, &QAction::triggered, this, doSave);

    // 帮助-关于
    connect(ui->aboutUS, &QAction::triggered, this, &MainWindow::showAboutDialog);

    // ====== 设置元素树 ======
    setupElementTree();

    // ====== 设置 QSplitter 布局 ======
    setupSplitterLayout();

    // ====== 初始化状态（在splitter布局设置之后） ======
    initializeState();

    // ====== 设置文件管理器 ======
    setupFileExplorer();

    // ====== 设置操作面板 ======
    setupActionsDock();

    // ====== 初始化属性面板列表 ======
    initPropertiesDock();

    // ====== 设置 DockWidget 管理 ======
    setupDockWidgetManagement();

    // 记录默认工具栏动作
    m_defaultToolBarActions = ui->toolBar->actions();

    // 设置模式菜单
    setupModeMenu();

    // 导出菜单
    {
        QMenu* exportMenu = menuBar()->addMenu("导出");
        QAction* actExportCsv = exportMenu->addAction("导出为Excel(CSV)");
        connect(actExportCsv, &QAction::triggered, this, &MainWindow::exportObjectsToExcelCsv);
    }

    initRender3D();
    signalsAndSlotsConnection();

    // 连接双击事件以打开详细窗口
    connect(ui->elementTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int column) {
        Q_UNUSED(column);
        if (cloudMap.contains(item)) {
            openSelectedElementDetails();
        }
    });

    // 文件列表点击时恢复工具栏
    if (m_fileListWidget) m_fileListWidget->installEventFilter(this);
}

MainWindow::~MainWindow()
{
    // 保存分割器状态
    saveSplitterState();
    
    // 清理所有点云查看器窗口
    for (auto viewer : viewerMap.values()) {
        if (viewer) {
            viewer->close();
            viewer->deleteLater();
        }
    }
    viewerMap.clear();
    
    delete ui;
}

void MainWindow::applyStyles()
{
    // 主窗口样式
    setStyleSheet(R"(
        QMainWindow {
            background-color: #f0f0f0;
        }

        /* 网格布局分隔线 */
        QGridLayout {
            border: none;
        }
    )");
}

// 实现缺失的函数
void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);  // 先调用基类实现
    adjustLayoutProportions();         // 调整布局比例
}

void MainWindow::adjustLayoutProportions() {
    // 使用QSplitter布局，根据窗口尺寸动态调整比例
    if (mainSplitter) {
        int width = this->width();
        if (width < 1000) {
            // 小窗口时调整比例（左列表更窄）
            mainSplitter->setSizes({140, width - 140});
            if (rightSplitter) {
                int rightWidth = width - 140;
                rightSplitter->setSizes({rightWidth * 3 / 5, rightWidth * 2 / 5});
            }
        } else {
            // 大窗口时调整比例（左列表略窄以把空间让给图像/VTK）
            mainSplitter->setSizes({160, width - 160});
            if (rightSplitter) {
                int rightWidth = width - 160;
                rightSplitter->setSizes({rightWidth * 3 / 5, rightWidth * 2 / 5});
            }
        }
        
        // 右上部分：图像区域尽量宽，右侧文件/操作栏更窄
        if (rightTopSplitter) {
            // 拉伸因子：图像:右侧 = 4:1
            rightTopSplitter->setStretchFactor(0, 4);
            rightTopSplitter->setStretchFactor(1, 1);
            QList<int> sizes = rightTopSplitter->sizes();
            if (sizes.size() >= 2) {
                int total = sizes[0] + sizes[1];
                if (total <= 0) total = this->width();
                rightTopSplitter->setSizes({ total * 4 / 5, total * 1 / 5 });
            }
        }
        
        // 调整右下部分的比例（属性:VTK = 1:2）
        if (rightBottomSplitter) {
            QList<int> sizes = rightBottomSplitter->sizes();
            if (sizes.size() >= 2) {
                int total = sizes[0] + sizes[1];
                if (total <= 0) total = this->width() / 2;
                rightBottomSplitter->setSizes({ total / 3, total * 2 / 3 });
            }
        }
    }
}

void MainWindow::setupConnections() {
    // 添加所有信号槽连接（示例）
    connect(ui->elementTree, &QTreeWidget::itemClicked,
            this, &MainWindow::on_elementTree_itemClicked);

    connect(ui->searchElement, &QLineEdit::textChanged,
            this, &MainWindow::on_searchElement_textChanged);
}

void MainWindow::initializeState() {
    // 初始化应用程序状态 - 确保所有dock widget都可见并正确显示
    if (ui->elementListDock) {
        ui->elementListDock->setVisible(true);
        ui->elementListDock->show();
        ui->elementListDock->raise();
        // 更窄一些，给图像和VTK更多空间
        ui->elementListDock->setMinimumWidth(120);
        ui->elementListDock->setMaximumWidth(240);
    }
    
    if (ui->graphicsView) {
        ui->graphicsView->setVisible(true);
        ui->graphicsView->show();
        ui->graphicsView->raise();
        ui->graphicsView->setMinimumWidth(400);
    }
    
    if (ui->fileListDock) {
        ui->fileListDock->setVisible(true);
        ui->fileListDock->show();
        ui->fileListDock->raise();
        // 收窄文件资源管理器的横向宽度
        ui->fileListDock->setMaximumWidth(260);
    }
    
    if (ui->actionsDock) {
        ui->actionsDock->setVisible(true);
        ui->actionsDock->show();
        ui->actionsDock->raise();
        ui->actionsDock->setMaximumWidth(260);
    }
    
    if (ui->propertiesDock) {
        ui->propertiesDock->setVisible(true);
        ui->propertiesDock->show();
        ui->propertiesDock->raise();
        ui->propertiesDock->setMinimumWidth(220);
    }
    
    if (ui->vtkDock) {
        ui->vtkDock->setVisible(true);
        ui->vtkDock->show();
        ui->vtkDock->raise();
        ui->vtkDock->setMinimumWidth(400);
    }
    
    // 确保主分割器也可见
    if (mainSplitter) {
        mainSplitter->setVisible(true);
        mainSplitter->show();
        
        // 强制更新布局
        mainSplitter->update();
        this->update();
    }
    
    qDebug() << "All dock widgets initialized and should be visible";
}

void MainWindow::saveSplitterState()
{
    // 保存分割器状态到QSettings或其他持久化存储
    if (mainSplitter) {
        // 这里可以保存到QSettings
    }
}

void MainWindow::restoreSplitterState()
{
    // 从QSettings或其他持久化存储恢复分割器状态
    if (mainSplitter) {
        // 这里可以恢复
    }
}

void MainWindow::setupSplitterLayout()
{
    // 首先移除所有dock widget，我们将把它们放入splitter中
    removeDockWidget(ui->elementListDock);
    removeDockWidget(ui->graphicsView);
    removeDockWidget(ui->fileListDock);
    removeDockWidget(ui->actionsDock);
    removeDockWidget(ui->propertiesDock);
    removeDockWidget(ui->vtkDock);

    // 创建主分割器（水平分割）
    mainSplitter = new QSplitter(Qt::Horizontal, this);
    
    // 左侧：元素列表widget（对应图中的"元素列表widget"）
    mainSplitter->addWidget(ui->elementListDock);
    
    // 右侧：创建垂直分割器
    rightSplitter = new QSplitter(Qt::Vertical, this);
    
    // 右上部分：创建水平分割器包含图像区域和右侧的垂直分割器
    rightTopSplitter = new QSplitter(Qt::Horizontal, this);
    
    // 图像区域（对应图中的"图像区域"）
    rightTopSplitter->addWidget(ui->graphicsView);
    
    // 右上角的垂直分割器：文件列表区域和操作按钮区
    QSplitter *rightTopRightSplitter = new QSplitter(Qt::Vertical, this);
    rightTopRightSplitter->addWidget(ui->fileListDock);  // 文件列表区域
    rightTopRightSplitter->addWidget(ui->actionsDock);   // 操作按钮区
    // 限制右侧列的最大宽度，使其更窄
    rightTopRightSplitter->setMaximumWidth(280);
    
    // 设置右上角垂直分割器的比例（文件列表：操作按钮 = 2:1）
    rightTopRightSplitter->setSizes({200, 100});
    rightTopRightSplitter->setCollapsible(0, false);  // 防止文件列表区域被完全折叠
    rightTopRightSplitter->setCollapsible(1, false);  // 防止操作按钮区域被完全折叠
    
    rightTopSplitter->addWidget(rightTopRightSplitter);
    
    // 设置右上部分的比例（图像区域：右侧区域 = 4:1，更偏向于图像区域）
    rightTopSplitter->setStretchFactor(0, 4);
    rightTopSplitter->setStretchFactor(1, 1);
    rightTopSplitter->setSizes({700, 180});
    rightTopSplitter->setCollapsible(0, false);  // 防止图像区域被完全折叠
    rightTopSplitter->setCollapsible(1, false);  // 防止右侧区域被完全折叠
    
    // 右下部分：创建水平分割器包含属性显示区和VTK三维展示区
    rightBottomSplitter = new QSplitter(Qt::Horizontal, this);
    rightBottomSplitter->addWidget(ui->propertiesDock);  // 属性显示区
    rightBottomSplitter->addWidget(ui->vtkDock);         // VTK三维展示区
    
    // 设置右下部分的比例（属性显示区：VTK三维展示区 = 1:2）
    rightBottomSplitter->setSizes({220, 480});
    rightBottomSplitter->setCollapsible(0, false);  // 防止属性显示区被完全折叠
    rightBottomSplitter->setCollapsible(1, false);  // 防止VTK区域被完全折叠
    
    // 将上下两部分添加到右侧分割器
    rightSplitter->addWidget(rightTopSplitter);
    rightSplitter->addWidget(rightBottomSplitter);
    
    // 设置上下比例（上部分：下部分 = 3:2）
    rightSplitter->setSizes({450, 300});
    rightSplitter->setCollapsible(0, false);  // 防止上部分被完全折叠
    rightSplitter->setCollapsible(1, false);  // 防止下部分被完全折叠
    
    // 将右侧分割器添加到主分割器
    mainSplitter->addWidget(rightSplitter);
    
    // 设置主分割器的比例（左侧元素列表更窄，右侧区域更宽）
    int w = this->width();
    mainSplitter->setSizes({ qMax(140, w/8), w - qMax(140, w/8) });
    mainSplitter->setCollapsible(0, false);  // 防止左侧元素列表被完全折叠
    mainSplitter->setCollapsible(1, false);  // 防止右侧区域被完全折叠
    
    // 设置分割器样式
    setupSplitterStyles();
    
    // 将主分割器设置为中央widget
    setCentralWidget(mainSplitter);
    
    // 确保所有dock widget都可见（在布局设置完成后）
    ui->elementListDock->setVisible(true);
    ui->graphicsView->setVisible(true);
    ui->fileListDock->setVisible(true);
    ui->actionsDock->setVisible(true);
    ui->propertiesDock->setVisible(true);
    ui->vtkDock->setVisible(true);
    
    // 恢复之前保存的状态（如果有的话）
    restoreSplitterState();
    
    qDebug() << "Splitter layout setup completed, all widgets should be visible";
}

void MainWindow::setupSplitterStyles()
{
    // 设置分割器的样式
    QString splitterStyle = R"(
        QSplitter::handle {
            background-color: #d0d0d0;
            border: 1px solid #b0b0b0;
        }
        
        QSplitter::handle:horizontal {
            width: 1px;
            margin: 0px;
        }
        
        QSplitter::handle:vertical {
            height: 1px;
            margin: 0px;
        }
        
        QSplitter::handle:pressed {
            background-color: #a0a0a0;
        }
    )";
    
    mainSplitter->setStyleSheet(splitterStyle);
    rightSplitter->setStyleSheet(splitterStyle);
    rightTopSplitter->setStyleSheet(splitterStyle);
    rightBottomSplitter->setStyleSheet(splitterStyle);
    
    // 设置dock widget为普通widget样式，移除dock特性
    QDockWidget::DockWidgetFeatures noFeatures = QDockWidget::NoDockWidgetFeatures;
    
    ui->elementListDock->setFeatures(noFeatures);
    ui->graphicsView->setFeatures(noFeatures);
    ui->fileListDock->setFeatures(noFeatures);
    ui->actionsDock->setFeatures(noFeatures);
    ui->propertiesDock->setFeatures(noFeatures);
    ui->vtkDock->setFeatures(noFeatures);
    
    // 移除dock widget的标题栏
    ui->elementListDock->setTitleBarWidget(new QWidget());
    ui->graphicsView->setTitleBarWidget(new QWidget());
    ui->fileListDock->setTitleBarWidget(new QWidget());
    ui->actionsDock->setTitleBarWidget(new QWidget());
    ui->propertiesDock->setTitleBarWidget(new QWidget());
    ui->vtkDock->setTitleBarWidget(new QWidget());
}

void MainWindow::setupDockWidgetManagement()
{
    // 记录所有 dock 的初始位置
    recordDockOriginalPositions();
    
    // 创建视图菜单
    QMenu* viewMenu = menuBar()->addMenu("视图(&V)");
    
    // 添加 dock widget 的切换动作
    QAction* elementListAction = viewMenu->addAction("元素列表");
    elementListAction->setCheckable(true);
    elementListAction->setChecked(ui->elementListDock->isVisible());
    connect(elementListAction, &QAction::triggered, this, &MainWindow::toggleElementListDock);
    connect(ui->elementListDock, &QDockWidget::visibilityChanged, elementListAction, &QAction::setChecked);
    
    QAction* fileListAction = viewMenu->addAction("文件列表");
    fileListAction->setCheckable(true);
    fileListAction->setChecked(ui->fileListDock->isVisible());
    connect(fileListAction, &QAction::triggered, this, &MainWindow::toggleFileListDock);
    connect(ui->fileListDock, &QDockWidget::visibilityChanged, fileListAction, &QAction::setChecked);
    
    QAction* actionsAction = viewMenu->addAction("操作面板");
    actionsAction->setCheckable(true);
    actionsAction->setChecked(ui->actionsDock->isVisible());
    connect(actionsAction, &QAction::triggered, this, &MainWindow::toggleActionsDock);
    connect(ui->actionsDock, &QDockWidget::visibilityChanged, actionsAction, &QAction::setChecked);
    
    QAction* propertiesAction = viewMenu->addAction("属性面板");
    propertiesAction->setCheckable(true);
    propertiesAction->setChecked(ui->propertiesDock->isVisible());
    connect(propertiesAction, &QAction::triggered, this, &MainWindow::togglePropertiesDock);
    connect(ui->propertiesDock, &QDockWidget::visibilityChanged, propertiesAction, &QAction::setChecked);
    
    QAction* vtkAction = viewMenu->addAction("3D视图");
    vtkAction->setCheckable(true);
    vtkAction->setChecked(ui->vtkDock->isVisible());
    connect(vtkAction, &QAction::triggered, this, &MainWindow::toggleVtkDock);
    connect(ui->vtkDock, &QDockWidget::visibilityChanged, vtkAction, &QAction::setChecked);
    
    // 添加图片视图菜单项
    QAction* graphicsAction = viewMenu->addAction("图片视图");
    graphicsAction->setCheckable(true);
    graphicsAction->setChecked(ui->graphicsView->isVisible());
    connect(graphicsAction, &QAction::triggered, this, &MainWindow::toggleGraphicsViewDock);
    connect(ui->graphicsView, &QDockWidget::visibilityChanged, graphicsAction, &QAction::setChecked);
    
    // 为每个 dock widget 连接关闭信号，记录关闭前状态
    connect(ui->elementListDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && ui->elementListDock->isFloating()) {
            dockWasFloating[ui->elementListDock] = true;
        }
    });
    
    connect(ui->fileListDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && ui->fileListDock->isFloating()) {
            dockWasFloating[ui->fileListDock] = true;
        }
    });
    
    connect(ui->actionsDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && ui->actionsDock->isFloating()) {
            dockWasFloating[ui->actionsDock] = true;
        }
    });
    
    connect(ui->propertiesDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && ui->propertiesDock->isFloating()) {
            dockWasFloating[ui->propertiesDock] = true;
        }
    });
    
    connect(ui->vtkDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && ui->vtkDock->isFloating()) {
            dockWasFloating[ui->vtkDock] = true;
        }
    });
    
    // 添加图片视图的浮动状态监控
    connect(ui->graphicsView, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && ui->graphicsView->isFloating()) {
            dockWasFloating[ui->graphicsView] = true;
        }
    });
}

void MainWindow::recordDockOriginalPositions()
{
    // 记录每个 dock widget 的初始区域
    dockOriginalAreas[ui->elementListDock] = Qt::LeftDockWidgetArea;
    dockOriginalAreas[ui->fileListDock] = Qt::RightDockWidgetArea;
    dockOriginalAreas[ui->actionsDock] = Qt::RightDockWidgetArea;
    dockOriginalAreas[ui->propertiesDock] = Qt::LeftDockWidgetArea;
    dockOriginalAreas[ui->vtkDock] = Qt::RightDockWidgetArea;
    dockOriginalAreas[ui->graphicsView] = Qt::LeftDockWidgetArea;  // 添加图片视图
    
    // 初始化浮动状态记录
    dockWasFloating[ui->elementListDock] = false;
    dockWasFloating[ui->fileListDock] = false;
    dockWasFloating[ui->actionsDock] = false;
    dockWasFloating[ui->propertiesDock] = false;
    dockWasFloating[ui->vtkDock] = false;
    dockWasFloating[ui->graphicsView] = false;  // 添加图片视图
}

void MainWindow::resetDockToOriginalPosition(QDockWidget* dock)
{
    if (!dock || !dockOriginalAreas.contains(dock)) {
        return;
    }
    
    // 如果dock之前是浮动的，重置为不浮动状态
    if (dockWasFloating.value(dock, false)) {
        dock->setFloating(false);
        dockWasFloating[dock] = false;
    }
    
    // 移除dock（如果已经在某个区域）
    removeDockWidget(dock);
    
    // 重新添加到原始位置
    Qt::DockWidgetArea originalArea = dockOriginalAreas[dock];
    addDockWidget(originalArea, dock);
    
    // 确保dock可见
    dock->show();
    dock->raise();
}

// DockWidget 菜单槽函数实现
void MainWindow::toggleElementListDock()
{
    if (ui->elementListDock->isVisible()) {
        ui->elementListDock->hide();
    } else {
        resetDockToOriginalPosition(ui->elementListDock);
    }
}

void MainWindow::toggleFileListDock()
{
    if (ui->fileListDock->isVisible()) {
        ui->fileListDock->hide();
    } else {
        resetDockToOriginalPosition(ui->fileListDock);
    }
}

void MainWindow::toggleActionsDock()
{
    if (ui->actionsDock->isVisible()) {
        ui->actionsDock->hide();
    } else {
        resetDockToOriginalPosition(ui->actionsDock);
    }
}

void MainWindow::togglePropertiesDock()
{
    if (ui->propertiesDock->isVisible()) {
        ui->propertiesDock->hide();
    } else {
        resetDockToOriginalPosition(ui->propertiesDock);
    }
}

void MainWindow::toggleVtkDock()
{
    if (ui->vtkDock->isVisible()) {
        ui->vtkDock->hide();
    } else {
        resetDockToOriginalPosition(ui->vtkDock);
    }
}

void MainWindow::toggleGraphicsViewDock()
{
    if (ui->graphicsView->isVisible()) {
        ui->graphicsView->hide();
    } else {
        resetDockToOriginalPosition(ui->graphicsView);
    }
}

// 判断是否为点云文件
bool MainWindow::isPointCloudFile(const QString &suffix)
{
    return suffix == "pcd" || suffix == "ply" || suffix == "las" || suffix == "laz";
}

// 判断是否为图片文件
bool MainWindow::isImageFile(const QString &suffix)
{
    return suffix == "png" || suffix == "jpg" || suffix == "jpeg" || suffix == "bmp";
}

// 判断是否为网格文件
bool MainWindow::isMeshFile(const QString &suffix)
{
    return suffix == "stl" || suffix == "obj";
}

void MainWindow::on_openFile_triggered()
{
    QString windowtitle="打开文件";
    QString path=QDir::currentPath();
    QString filter="所有文件(*.*);;点云文件(*.pcd *.ply *.las *.laz);;图片文件(*.png *.jpg *.jpeg *.bmp);;网格文件(*.stl *.obj)";
    QString files[12]={".pcd",".ply",".las",".laz",".png",".jpg",".jpeg",
                       ".bmp",".txt",".csv",".stl",".obj"};
    Q_UNUSED(files);
    QStringList filenames=QFileDialog::getOpenFileNames(this,windowtitle,path,filter);
    if(filenames.isEmpty()) return;
    for(const QString &filename : filenames)
    {
        QFileInfo fileInfo(filename);
        QString suffix = fileInfo.suffix().toLower();
        if (isPointCloudFile(suffix)) {
            loadPointCloudFile(filename);
        }
        else if (isImageFile(suffix)) {
            loadImageFile(filename);
        }
        else if (isMeshFile(suffix)) {
            loadMeshFile(filename);
        }
        else {
            QMessageBox::warning(this, "不支持的文件类型",
                                 tr("不支持的文件类型: .%1").arg(suffix));
        }
    }
}

void MainWindow::setupDockFeatures()
{
    // 启用停靠动画
    setDockOptions(QMainWindow::AnimatedDocks |
                   QMainWindow::AllowNestedDocks);

}

void MainWindow::resetSplitterToDefault()
{
    // 重置所有分割器到默认比例
    if (mainSplitter) {
        mainSplitter->setSizes({200, 800});
    }
    
    if (rightSplitter) {
        rightSplitter->setSizes({450, 300});
    }
    
    if (rightTopSplitter) {
        rightTopSplitter->setSizes({600, 200});
    }
    
    if (rightBottomSplitter) {
        rightBottomSplitter->setSizes({200, 400});
    }
}

// ===== 模式/工具栏 =====
void MainWindow::setupModeMenu()
{
    m_modeMenu = menuBar()->addMenu("模式");
    m_actCalibration = m_modeMenu->addAction("校准");
    m_actMeasurement = m_modeMenu->addAction("测量");

    connect(m_actCalibration, &QAction::triggered, this, &MainWindow::enterCalibrationMode);
    connect(m_actMeasurement, &QAction::triggered, this, &MainWindow::enterMeasurementMode);
}

void MainWindow::buildShapeToolBar()
{
    // 先备份一次原始动作（若为空）
    if (m_defaultToolBarActions.isEmpty()) {
        m_defaultToolBarActions = ui->toolBar->actions();
    }
    ui->toolBar->clear();

    m_shapeActionGroup = new QActionGroup(this);
    m_shapeActionGroup->setExclusive(true);

    m_actPoint = ui->toolBar->addAction("点");
    m_actPoint->setCheckable(true);
    m_shapeActionGroup->addAction(m_actPoint);

    m_actLine = ui->toolBar->addAction("线");
    m_actLine->setCheckable(true);
    m_shapeActionGroup->addAction(m_actLine);

    m_actCircle = ui->toolBar->addAction("圆");
    m_actCircle->setCheckable(true);
    m_shapeActionGroup->addAction(m_actCircle);

    // 多边形子菜单
    QToolButton* polyBtn = new QToolButton(this);
    polyBtn->setText("多边形");
    polyBtn->setPopupMode(QToolButton::MenuButtonPopup);
    m_polygonMenu = new QMenu(this);
    m_actTriangle = m_polygonMenu->addAction("三角形");
    m_actSquare = m_polygonMenu->addAction("正方形");
    m_actRectangle = m_polygonMenu->addAction("长方形");
    m_actRegularPolygon = m_polygonMenu->addAction("正多边形");
    m_actOtherPolygon = m_polygonMenu->addAction("其他");
    polyBtn->setMenu(m_polygonMenu);
    QWidget* spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    ui->toolBar->addWidget(polyBtn);
    ui->toolBar->addWidget(spacer);

    auto selectShape = [this](ShapeMode mode){
        m_shapeMode = mode;
        resetImageAnnotations();
        switch (mode) {
        case ShapeMode::Point: m_expectedPoints = 1; break;
        case ShapeMode::Line: m_expectedPoints = 2; break;
        case ShapeMode::Circle: m_expectedPoints = 3; break;
        default: m_expectedPoints = -1; break; // 多边形：点击首点完成
        }
    };

    connect(m_actPoint, &QAction::triggered, this, [=](){ selectShape(ShapeMode::Point); });
    connect(m_actLine, &QAction::triggered, this, [=](){ selectShape(ShapeMode::Line); });
    connect(m_actCircle, &QAction::triggered, this, [=](){ selectShape(ShapeMode::Circle); });

    connect(m_actTriangle, &QAction::triggered, this, [=](){ selectShape(ShapeMode::Triangle); });
    connect(m_actSquare, &QAction::triggered, this, [=](){ selectShape(ShapeMode::Square); });
    connect(m_actRectangle, &QAction::triggered, this, [=](){ selectShape(ShapeMode::Rectangle); });
    connect(m_actRegularPolygon, &QAction::triggered, this, [=](){
        bool ok=false; int n = QInputDialog::getInt(this, "正多边形", "边数:", 6, 3, 100, 1, &ok);
        if (!ok) return; m_regPolygonSides = n; selectShape(ShapeMode::RegularPolygon);
    });
    connect(m_actOtherPolygon, &QAction::triggered, this, [=](){ selectShape(ShapeMode::OtherPolygon); });
}

void MainWindow::restoreDefaultToolBar()
{
    if (m_defaultToolBarActions.isEmpty()) return;
    ui->toolBar->clear();
    for (QAction* a : m_defaultToolBarActions) ui->toolBar->addAction(a);
    m_shapeMode = ShapeMode::None;
}

void MainWindow::enterCalibrationMode()
{
    m_workMode = WorkMode::Calibration;
    // 打开标准图片（让用户选择）
    QString filename = QFileDialog::getOpenFileName(this, "选择标准图片", QDir::homePath(), "图片 (*.png *.jpg *.jpeg *.bmp)");
    if (filename.isEmpty()) return;
    QImage img(filename);
    if (img.isNull()) { QMessageBox::warning(this, "错误", "无法打开图片"); return; }
    openImageInGraphicsDock(img);
    buildShapeToolBar();
    statusBar()->showMessage("校准模式：请在图片上选择形状并输入实际尺寸以完成标定", 5000);
}

void MainWindow::enterMeasurementMode()
{
    if (m_unitsPerPixel <= 0) {
        QMessageBox::information(this, "提示", "尚未完成校准，请先进行校准。");
        return;
    }
    m_workMode = WorkMode::Measurement;
    // 选择图片
    QString filename = QFileDialog::getOpenFileName(this, "选择待测图片", QDir::homePath(), "图片 (*.png *.jpg *.jpeg *.bmp)");
    if (filename.isEmpty()) return;
    QImage img(filename);
    if (img.isNull()) { QMessageBox::warning(this, "错误", "无法打开图片"); return; }
    openImageInGraphicsDock(img);
    buildShapeToolBar();
    statusBar()->showMessage("测量模式：根据校准比例进行测量并建模", 5000);
}

void MainWindow::openImageInGraphicsDock(const QImage& img)
{
    if (!ui->graphics) return;

    // 清理graphics内容
    if (ui->graphics->layout()) {
        QLayoutItem* it;
        while ((it = ui->graphics->layout()->takeAt(0)) != nullptr) {
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        delete ui->graphics->layout();
    }

    m_imageScene = new QGraphicsScene(ui->graphics);
    m_pixItem = new QGraphicsPixmapItem(QPixmap::fromImage(img));
    m_imageScene->addItem(m_pixItem);

    m_imageView = new QGraphicsView(m_imageScene, ui->graphics);
    // 鼠标交互：左键点击选择，右键拖动平移
    m_imageView->setDragMode(QGraphicsView::NoDrag);
    m_imageView->setCursor(Qt::CrossCursor);
    m_imageView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_imageView->setResizeAnchor(QGraphicsView::AnchorUnderMouse);
    m_imageView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    m_imageView->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

    QVBoxLayout* l = new QVBoxLayout();
    l->setContentsMargins(0,0,0,0);
    l->addWidget(m_imageView);
    ui->graphics->setLayout(l);

    // 保存OpenCV图像（RGB）
    {
        QImage rgb = img.convertToFormat(QImage::Format_RGB888);
        m_cvImage = cv::Mat(rgb.height(), rgb.width(), CV_8UC3, const_cast<uchar*>(rgb.bits()), rgb.bytesPerLine()).clone();
    }

    // 事件过滤器
    m_imageView->viewport()->installEventFilter(this);
    resetImageAnnotations();

    // 适应视图（延迟到布局完成后，避免初始缩放过小）
    QTimer::singleShot(0, this, [this]() {
        if (m_imageView && m_pixItem)
            m_imageView->fitInView(m_pixItem, Qt::KeepAspectRatio);
    });
    ui->graphicsView->show();
}

void MainWindow::resetImageAnnotations()
{
    // 清除覆盖物
    for (auto* it : m_overlayItems) {
        if (m_imageScene) m_imageScene->removeItem(it);
        delete it;
    }
    m_overlayItems.clear();
    m_clickedPoints.clear();
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (m_imageView && obj == m_imageView->viewport()) {
        if (event->type() == QEvent::Wheel) {
            auto* we = static_cast<QWheelEvent*>(event);
            const double scaleFactor = (we->angleDelta().y() > 0) ? 1.15 : 1.0/1.15;
            m_imageView->scale(scaleFactor, scaleFactor);
            return true;
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                QPointF scenePos = m_imageView->mapToScene(me->pos());
                onImageViewClicked(scenePos);
                return true;
            } else if (me->button() == Qt::RightButton) {
                m_panning = true;
                m_lastPanPos = me->pos();
                m_imageView->setCursor(Qt::ClosedHandCursor);
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            if (m_panning) {
                auto* me = static_cast<QMouseEvent*>(event);
                QPointF delta = me->pos() - m_lastPanPos;
                m_lastPanPos = me->pos();
                m_imageView->horizontalScrollBar()->setValue(m_imageView->horizontalScrollBar()->value() - delta.x());
                m_imageView->verticalScrollBar()->setValue(m_imageView->verticalScrollBar()->value() - delta.y());
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::RightButton) {
                m_panning = false;
                m_imageView->setCursor(Qt::CrossCursor);
                return true;
            }
        }
    }
    if (m_fileListWidget && obj == m_fileListWidget && event->type() == QEvent::MouseButtonPress) {
        restoreDefaultToolBar();
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::onImageViewClicked(const QPointF& scenePos)
{
    if (!m_pixItem) return;
    // 只允许点击在图像范围内
    QRectF imgRect = m_pixItem->boundingRect();
    if (!imgRect.contains(scenePos)) return;

    // 绘制点和编号
    const int idx = m_clickedPoints.size() + 1;
    auto* dot = new QGraphicsEllipseItem(scenePos.x()-3, scenePos.y()-3, 6, 6);
    dot->setBrush(QBrush(Qt::red));
    dot->setPen(Qt::NoPen);
    auto* text = new QGraphicsSimpleTextItem(QString::number(idx));
    text->setBrush(QBrush(Qt::yellow));
    text->setPos(scenePos + QPointF(5, -5));
    m_imageScene->addItem(dot);
    m_imageScene->addItem(text);
    m_overlayItems << dot << text;
    m_clickedPoints.push_back(scenePos);

    // 完成条件
    if (m_expectedPoints > 0 && m_clickedPoints.size() >= m_expectedPoints) {
        finalizeCurrentShape();
        return;
    }
    if (m_expectedPoints < 0 && m_clickedPoints.size() >= 3) {
        // 多边形：点击回首点完成
        if (distance2D(m_clickedPoints.front(), scenePos) <= 6.0) {
            finalizeCurrentShape();
            return;
        }
    }
}

static QPointF imageToWorld(const QPointF& pImg, int imgH, double unitsPerPixel)
{
    // 图片左下角为(0,0)
    return QPointF(pImg.x() * unitsPerPixel, (imgH - pImg.y()) * unitsPerPixel);
}

void MainWindow::finalizeCurrentShape()
{
    if (!m_pixItem) return;
    int imgW = m_pixItem->pixmap().width();
    int imgH = m_pixItem->pixmap().height();
    Q_UNUSED(imgW);

    auto pixelLength = [&](double v){ return v; };

    // 根据模式决定是否弹输入框并设置比例
    auto ensureScaleFromInput = [&](double pixelMeasure, const QString& prompt){
        if (m_workMode == WorkMode::Calibration) {
            bool ok=false; double realLen = QInputDialog::getDouble(this, "输入尺寸", prompt, pixelMeasure, 0.0001, 1e9, 4, &ok);
            if (!ok || realLen <= 0) return false;
            m_unitsPerPixel = realLen / pixelMeasure;
            statusBar()->showMessage(QString("已校准：%1 像素 = %2 单位").arg(pixelMeasure).arg(realLen), 5000);
        }
        return true;
    };

    // 计算世界坐标并建模
    if (m_shapeMode == ShapeMode::Point && m_clickedPoints.size() >= 1) {
        QPointF p = m_clickedPoints[0];
        // 像素距离到原点
        double pixDist = std::sqrt(p.x()*p.x() + (imgH - p.y())*(imgH - p.y()));
        if (!ensureScaleFromInput(pixDist, "请输入该点到原点的实际距离")) { resetImageAnnotations(); return; }
        QPointF wp = imageToWorld(p, imgH, m_unitsPerPixel);
        QString nm = QString("点%1").arg(++m_seqPoint);
        auto obj = QSharedPointer<SceneObject>(new PointObject(nm, wp.x(), wp.y(), 0.0));
        addSceneObject(obj);
        if (m_workMode == WorkMode::Measurement) {
            QMessageBox::information(this, "测量", QString("点到原点距离: %1").arg(pixDist*m_unitsPerPixel));
        }
    } else if (m_shapeMode == ShapeMode::Line && m_clickedPoints.size() >= 2) {
        QPointF p1 = m_clickedPoints[0]; QPointF p2 = m_clickedPoints[1];
        double pixLen = distance2D(p1, p2);
        if (!ensureScaleFromInput(pixLen, "请输入该线段的实际长度")) { resetImageAnnotations(); return; }
        QPointF w1 = imageToWorld(p1, imgH, m_unitsPerPixel);
        QPointF w2 = imageToWorld(p2, imgH, m_unitsPerPixel);
        QString nm = QString("线%1").arg(++m_seqLine);
        auto obj = QSharedPointer<SceneObject>(new LineObject(nm, w1.x(), w1.y(), 0.0, w2.x(), w2.y(), 0.0));
        addSceneObject(obj);
        if (m_workMode == WorkMode::Measurement) {
            QMessageBox::information(this, "测量", QString("线长度: %1").arg(pixLen*m_unitsPerPixel));
        }
    } else if (m_shapeMode == ShapeMode::Circle && m_clickedPoints.size() >= 3) {
        QPointF c; double rPix=0.0;
        // 先用三点估计，再用OpenCV细化
        if (!computeCircleFrom3Points(m_clickedPoints[0], m_clickedPoints[1], m_clickedPoints[2], c, rPix)) {
            QMessageBox::warning(this, "错误", "三点共线，无法拟合圆"); resetImageAnnotations(); return; }
        QPointF cRef = c; double rRefPix = rPix;
        if (!refineCircleWithEdges(m_clickedPoints[0], m_clickedPoints[1], m_clickedPoints[2], cRef, rRefPix)) {
            // 细化失败则使用初值
            cRef = c; rRefPix = rPix;
        }
        double dPix = 2.0 * rRefPix;
        if (!ensureScaleFromInput(dPix, "请输入该圆的实际直径")) { resetImageAnnotations(); return; }
        QPointF wc = imageToWorld(cRef, imgH, m_unitsPerPixel);
        QString nm = QString("圆%1").arg(++m_seqCircle);
        auto obj = QSharedPointer<SceneObject>(new CircleObject(nm, wc.x(), wc.y(), rRefPix*m_unitsPerPixel));
        addSceneObject(obj);
        if (m_workMode == WorkMode::Measurement) {
            QMessageBox::information(this, "测量", QString("圆直径: %1").arg(dPix*m_unitsPerPixel));
        }
    } else {
        // 多边形：使用所有点击到首点
        if (m_clickedPoints.size() >= 3) {
            // 准备像素点（去掉回首点）
            QVector<QPointF> approxPts = m_clickedPoints;
            if (distance2D(approxPts.front(), approxPts.back()) <= 6.0) approxPts.removeLast();
            QVector<QPointF> refinedPtsPix;
            if (!refinePolygonWithEdges(approxPts, refinedPtsPix)) {
                refinedPtsPix = approxPts; // 细化失败则退回
            }
            // 计算最长距离（像素）
            double maxdPix = 0.0;
            for (int i=0;i<refinedPtsPix.size();++i){ for(int j=i+1;j<refinedPtsPix.size();++j){ maxdPix = std::max(maxdPix, distance2D(refinedPtsPix[i], refinedPtsPix[j])); } }
            if (m_shapeMode == ShapeMode::RegularPolygon && m_regPolygonSides >= 3) {
                // 取多边形顶点中心作为中心，半径为平均到中心距离
                QPointF center(0,0); for (const auto& p : refinedPtsPix) center += p; center /= refinedPtsPix.size();
                double avgR=0; for (const auto& p : refinedPtsPix) avgR += distance2D(p, center); avgR/=refinedPtsPix.size();
                if (!ensureScaleFromInput(avgR, "请输入正多边形的实际外接圆半径")) { resetImageAnnotations(); return; }
            } else {
                if (!ensureScaleFromInput(maxdPix, "请输入该多边形最远两点的实际距离")) { resetImageAnnotations(); return; }
            }
            // 转世界坐标
            QVector<QPointF> wpts;
            wpts.reserve(refinedPtsPix.size());
            for (const auto& p : refinedPtsPix) wpts.push_back(imageToWorld(p, imgH, m_unitsPerPixel));
            QString nm = QString("多边形%1").arg(++m_seqPolygon);
            auto obj = QSharedPointer<SceneObject>(new PolygonObject(nm, wpts, 0.0));
            addSceneObject(obj);
            if (m_workMode == WorkMode::Measurement) {
                QMessageBox::information(this, "测量", QString("多边形最远两点长度: %1").arg(maxdPix*m_unitsPerPixel));
            }
        }
    }

    // 一次完成后清除标注，继续下一次
    resetImageAnnotations();
}

bool MainWindow::computeCircleFrom3Points(const QPointF& p1, const QPointF& p2, const QPointF& p3, QPointF& center, double& radius)
{
    double x1=p1.x(), y1=p1.y();
    double x2=p2.x(), y2=p2.y();
    double x3=p3.x(), y3=p3.y();
    double a = x1*(y2 - y3) - y1*(x2 - x3) + x2*y3 - x3*y2;
    if (std::fabs(a) < 1e-8) return false; // 共线
    double b = (x1*x1 + y1*y1)*(y3 - y2) + (x2*x2 + y2*y2)*(y1 - y3) + (x3*x3 + y3*y3)*(y2 - y1);
    double c = (x1*x1 + y1*y1)*(x2 - x3) + (x2*x2 + y2*y2)*(x3 - x1) + (x3*x3 + y3*y3)*(x1 - x2);
    double cx = -b/(2*a);
    double cy = -c/(2*a);
    center = QPointF(cx, cy);
    radius = std::sqrt((cx - x1)*(cx - x1) + (cy - y1)*(cy - y1));
    return true;
}

// ===== OpenCV 细化：圆 =====
bool MainWindow::refineCircleWithEdges(const QPointF& p1, const QPointF& p2, const QPointF& p3, QPointF& outCenter, double& outRadiusPix)
{
    if (m_cvImage.empty()) return false;
    QPointF c; double r; if (!computeCircleFrom3Points(p1,p2,p3,c,r)) return false;

    // 准备灰度与掩膜
    cv::Mat gray; cv::cvtColor(m_cvImage, gray, cv::COLOR_RGB2GRAY);
    cv::GaussianBlur(gray, gray, cv::Size(5,5), 1.2);

    cv::Mat mask(gray.size(), CV_8UC1, cv::Scalar(0));
    int thickness = std::max(6, int(std::round(r * 0.08))); // 圆环宽度
    cv::circle(mask, cv::Point(int(std::round(c.x())), int(std::round(c.y()))), int(std::round(r)), cv::Scalar(255), thickness);

    cv::Mat maskedGray; gray.copyTo(maskedGray, mask);

    // HoughCircles
    std::vector<cv::Vec3f> circles;
    double dp = 1.2; double minDist = std::max(10.0, r*0.5);
    double param1 = 120; double param2 = 20; // canny高阈值/累加器阈值
    int minR = std::max(5, int(std::round(r * 0.7)));
    int maxR = std::min(std::max(minR+1, int(std::round(r * 1.3))), std::max(m_cvImage.cols, m_cvImage.rows));
    cv::HoughCircles(maskedGray, circles, cv::HOUGH_GRADIENT, dp, minDist, param1, param2, minR, maxR);

    if (circles.empty()) {
        outCenter = c; outRadiusPix = r; return false;
    }

    // 选择最接近初值的圆
    double bestScore = 1e18; cv::Vec3f bestC;
    for (auto &vc : circles) {
        double dx = vc[0] - c.x(); double dy = vc[1] - c.y(); double dr = vc[2] - r;
        double score = dx*dx + dy*dy + 4*dr*dr;
        if (score < bestScore) { bestScore = score; bestC = vc; }
    }
    outCenter = QPointF(bestC[0], bestC[1]);
    outRadiusPix = bestC[2];
    return true;
}

// ===== OpenCV 细化：多边形 =====
bool MainWindow::refinePolygonWithEdges(const QVector<QPointF>& approxPtsPix, QVector<QPointF>& refinedPtsPix)
{
    refinedPtsPix.clear();
    if (m_cvImage.empty() || approxPtsPix.size() < 3) return false;

    // 灰度与边缘
    cv::Mat gray; cv::cvtColor(m_cvImage, gray, cv::COLOR_RGB2GRAY);
    cv::GaussianBlur(gray, gray, cv::Size(3,3), 0.8);
    cv::Mat edges; cv::Canny(gray, edges, 60, 150);

    // 掩膜：在近似多边形边界周围构建带状区域
    cv::Mat mask(edges.size(), CV_8UC1, cv::Scalar(0));
    std::vector<cv::Point> poly;
    poly.reserve(approxPtsPix.size());
    for (const auto& q : approxPtsPix) poly.emplace_back(int(std::round(q.x())), int(std::round(q.y())));
    const int band = 8; // 带宽
    cv::polylines(mask, poly, true, cv::Scalar(255), band*2);

    cv::Mat masked; cv::bitwise_and(edges, mask, masked);

    // 轮廓
    std::vector<std::vector<cv::Point>> contours; std::vector<cv::Vec4i> hierarchy;
    cv::findContours(masked, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
    if (contours.empty()) return false;

    // 选择周长最大的轮廓
    size_t bestIdx = 0; double bestPerim = 0.0;
    for (size_t i=0;i<contours.size();++i) {
        double per = cv::arcLength(contours[i], true);
        if (per > bestPerim) { bestPerim = per; bestIdx = i; }
    }

    // 多边形逼近
    std::vector<cv::Point> approx;
    double eps = 0.01 * bestPerim;
    cv::approxPolyDP(contours[bestIdx], approx, eps, true);
    if (approx.size() < 3) return false;

    for (auto &p : approx) refinedPtsPix.push_back(QPointF(p.x, p.y));
    return true;
}

// ===== 导出 Excel(CSV) =====
void MainWindow::exportObjectsToExcelCsv()
{
    if (!m_propertiesTree || m_objectMap.isEmpty()) { QMessageBox::information(this, "提示", "没有可导出的对象"); return; }
    QString path = QFileDialog::getSaveFileName(this, "导出为CSV", QDir::homePath() + "/测量导出.csv", "CSV 文件 (*.csv)");
    if (path.isEmpty()) return;
    if (!path.toLower().endsWith(".csv")) path += ".csv";

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) { QMessageBox::warning(this, "错误", "无法写入文件"); return; }
    QTextStream ts(&f);
#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
    ts.setEncoding(QStringConverter::Utf8);
#else
    ts.setCodec("UTF-8");
#endif
    // 写入UTF-8 BOM 以便于Excel识别
    f.write("\xEF\xBB\xBF", 3);

    ts << "名称,类型,半径,直径,最长边\n";

    // 遍历属性树对应map（保持插入顺序不保证，这里按树顺序导出）
    const int count = m_propertiesTree->topLevelItemCount();
    for (int i=0;i<count;++i) {
        QTreeWidgetItem* it = m_propertiesTree->topLevelItem(i);
        if (!it || !m_objectMap.contains(it)) continue;
        const QSharedPointer<SceneObject> obj = m_objectMap.value(it);
        QString name = it->text(0);
        QString type = obj ? obj->typeText() : QString();
        QString radiusStr, diameterStr, longestStr;

        if (obj) {
            // 判定类型
            if (obj->kind() == SceneObject::Kind::Circle) {
                const CircleObject* co = dynamic_cast<const CircleObject*>(obj.data());
                if (co) {
                    double r = co->getRadius(); // 世界单位（已按像素比例换算）
                    radiusStr = QString::number(r);
                    diameterStr = QString::number(2.0 * r);
                }
            } else if (obj->kind() == SceneObject::Kind::Polygon) {
                const PolygonObject* po = dynamic_cast<const PolygonObject*>(obj.data());
                if (po && po->points().size() >= 2) {
                    double maxd = 0.0; const auto &pts = po->points();
                    for (int a=0;a<pts.size();++a) for (int b=a+1;b<pts.size();++b) {
                        double dx = pts[a].x()-pts[b].x(); double dy = pts[a].y()-pts[b].y();
                        maxd = std::max(maxd, std::sqrt(dx*dx+dy*dy));
                    }
                    longestStr = QString::number(maxd);
                }
            }
        }

        ts << name << "," << type << "," << radiusStr << "," << diameterStr << "," << longestStr << "\n";
    }

    f.close();
    QMessageBox::information(this, "成功", "已导出CSV");
}

