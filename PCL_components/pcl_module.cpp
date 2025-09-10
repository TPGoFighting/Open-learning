#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileInfo>
#include <QMessageBox>
#include <QTreeWidgetItem>
#include <QIcon>

void MainWindow::loadPointCloudFile(const QString& filename)
{
    if (filename.isEmpty()) {
        QMessageBox::warning(this, "错误", "文件路径为空");
        return;
    }
    
    // 创建点云对象
    pcl::PointCloud<pcl::PointXYZ>::Ptr cloud(new pcl::PointCloud<pcl::PointXYZ>);
    
    // 根据文件扩展名加载点云
    QFileInfo fileInfo(filename);
    QString extension = fileInfo.suffix().toLower();
    int result = -1;
    
    if (extension == "pcd") {
        result = pcl::io::loadPCDFile<pcl::PointXYZ>(filename.toStdString(), *cloud);
    } else if (extension == "ply") {
        result = pcl::io::loadPLYFile<pcl::PointXYZ>(filename.toStdString(), *cloud);
    } else {
        QMessageBox::warning(this, "错误", "不支持的点云文件格式");
        return;
    }
    
    if (result == -1) {
        QMessageBox::critical(this, "错误", 
                            QString("无法加载点云文件: %1").arg(filename));
        return;
    }
    
    // 添加到元素树
    QTreeWidgetItem* item = addPointCloudElement(fileInfo.baseName(), filename, cloud);
    
    // 显示成功消息
    QMessageBox::information(this, "成功", 
                           QString("成功加载点云文件: %1\n点数量: %2")
                           .arg(fileInfo.fileName())
                           .arg(cloud->points.size()));
    
    // 自动打开预览窗口 - 只创建一个查看器
    if (item && cloudMap.contains(item) && filenameMap.contains(item)) {
        try {
            // 创建新的查看器窗口
            PointCloudViewer* viewer = new PointCloudViewer(filename, nullptr); // 使用 nullptr 作为父窗口避免依赖关系
            viewerMap.insert(item, viewer);
            
            // 显示窗口 - 确保窗口能正确显示
            viewer->show();
            viewer->raise();
            viewer->activateWindow();
            
            // 连接关闭事件，清理映射
            connect(viewer, &QWidget::destroyed, this, [this, item]() {
                viewerMap.remove(item);
            });
            
            qDebug() << "Point cloud viewer created and shown for:" << filename;
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "错误", 
                                QString("创建点云查看器失败: %1").arg(e.what()));
        }
    }
}

void MainWindow::signalsAndSlotsConnection()
{
    // PCL和元素树相关的信号槽连接
    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::on_addButton_clicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &MainWindow::on_deleteButton_clicked);
    connect(ui->searchButton, &QPushButton::clicked, this, &MainWindow::on_searchButton_clicked);
    connect(ui->switchviewButton, &QPushButton::clicked, this, &MainWindow::on_switchviewButton_clicked);
}

void MainWindow::setupElementTree()
{
    // 设置树形控件列数和标题
    ui->elementTree->setColumnCount(2);
    ui->elementTree->setHeaderLabels({"元素名称", "类型"});
    
    // 设置列宽
    ui->elementTree->setColumnWidth(0, 200);
    ui->elementTree->header()->setStretchLastSection(true);
    
    // 创建根节点
    QTreeWidgetItem* cloudRoot = new QTreeWidgetItem(ui->elementTree);
    cloudRoot->setText(0, "点云数据");
    cloudRoot->setText(1, "根节点");
    cloudRoot->setIcon(0, QIcon(":/icons/cloud.png")); // 如果有图标的话
    cloudRoot->setExpanded(true);
    
    // 设置可以多选
    ui->elementTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
}

QTreeWidgetItem* MainWindow::addPointCloudElement(const QString& name, const QString& filename, pcl::PointCloud<pcl::PointXYZ>::Ptr cloud)
{
    // 获取或创建根节点
    QTreeWidgetItem* root = nullptr;
    if (ui->elementTree->topLevelItemCount() > 0) {
        root = ui->elementTree->topLevelItem(0);
    } else {
        root = new QTreeWidgetItem(ui->elementTree);
        root->setText(0, "点云数据");
        root->setText(1, "根节点");
        root->setExpanded(true);
    }

    // 创建点云项目
    QTreeWidgetItem* item = new QTreeWidgetItem(root);
    item->setText(0, name);
    item->setText(1, "点云");
    item->setIcon(0, QIcon(":/icons/points.png")); // 如果有图标的话
    item->setCheckState(0, Qt::Checked);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    
    // 添加点云详细信息作为子项
    QTreeWidgetItem* infoItem = new QTreeWidgetItem(item);
    infoItem->setText(0, "基本信息");
    infoItem->setText(1, "属性");
    
    QTreeWidgetItem* countItem = new QTreeWidgetItem(infoItem);
    countItem->setText(0, "点数量");
    countItem->setText(1, QString::number(cloud->points.size()));
    
    QTreeWidgetItem* sizeItem = new QTreeWidgetItem(infoItem);
    sizeItem->setText(0, "有序");
    sizeItem->setText(1, cloud->isOrganized() ? "是" : "否");
    
    if (cloud->isOrganized()) {
        QTreeWidgetItem* widthItem = new QTreeWidgetItem(infoItem);
        widthItem->setText(0, "宽度");
        widthItem->setText(1, QString::number(cloud->width));
        
        QTreeWidgetItem* heightItem = new QTreeWidgetItem(infoItem);
        heightItem->setText(0, "高度");
        heightItem->setText(1, QString::number(cloud->height));
    }
    
    // 计算并添加边界盒信息
    if (!cloud->empty()) {
        pcl::PointXYZ minPt, maxPt;
        pcl::getMinMax3D(*cloud, minPt, maxPt);
        
        QTreeWidgetItem* boundsItem = new QTreeWidgetItem(infoItem);
        boundsItem->setText(0, "边界盒");
        boundsItem->setText(1, "范围");
        
        QTreeWidgetItem* rangeXItem = new QTreeWidgetItem(boundsItem);
        rangeXItem->setText(0, "X范围");
        rangeXItem->setText(1, QString("%.3f ~ %.3f").arg(minPt.x).arg(maxPt.x));
        
        QTreeWidgetItem* rangeYItem = new QTreeWidgetItem(boundsItem);
        rangeYItem->setText(0, "Y范围");
        rangeYItem->setText(1, QString("%.3f ~ %.3f").arg(minPt.y).arg(maxPt.y));
        
        QTreeWidgetItem* rangeZItem = new QTreeWidgetItem(boundsItem);
        rangeZItem->setText(0, "Z范围");
        rangeZItem->setText(1, QString("%.3f ~ %.3f").arg(minPt.z).arg(maxPt.z));
    }
    
    // 存储点云数据和文件名
    cloudMap.insert(item, cloud);
    filenameMap.insert(item, filename);
    visibilityMap.insert(item, true);
    
    // 展开新添加的项目
    item->setExpanded(true);
    infoItem->setExpanded(true);
    
    // 返回创建的项目，以便后续使用
    return item;
}

void MainWindow::toggleElementVisibility(QTreeWidgetItem* item, bool visible)
{
    if (!item) return;

    // 更新可见状态
    visibilityMap[item] = visible;
    
    // 更新复选框状态
    item->setCheckState(0, visible ? Qt::Checked : Qt::Unchecked);
    
    // 在这里可以添加VTK渲染器的显示/隐藏逻辑
    qDebug() << "元素" << item->text(0) << "可见性:" << (visible ? "显示" : "隐藏");
    
    // 如果是点云项目，可以控制对应查看器的显示
    if (viewerMap.contains(item)) {
        PointCloudViewer* viewer = viewerMap[item];
        if (viewer) {
            viewer->setVisible(visible);
        }
    }
}

void MainWindow::filterElements(const QString &keyword)
{
    // 递归遍历所有元素
    QTreeWidgetItemIterator it(ui->elementTree);
    while (*it) {
        QTreeWidgetItem* item = *it;
        bool matches = keyword.isEmpty() || 
                      item->text(0).contains(keyword, Qt::CaseInsensitive) ||
                      item->text(1).contains(keyword, Qt::CaseInsensitive);
        item->setHidden(!matches);
        ++it;
    }
}

void MainWindow::deleteSelectedElements()
{
    QList<QTreeWidgetItem*> selectedItems = ui->elementTree->selectedItems();
    
    if (selectedItems.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要删除的元素");
        return;
    }
    
    int ret = QMessageBox::question(this, "确认删除", 
                                   QString("确定要删除选中的 %1 个元素吗？")
                                   .arg(selectedItems.size()),
                                   QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        for (QTreeWidgetItem* item : selectedItems) {
            // 关闭对应的查看器窗口
            if (viewerMap.contains(item)) {
                PointCloudViewer* viewer = viewerMap[item];
                if (viewer) {
                    viewer->close();
                    viewer->deleteLater();
                }
                viewerMap.remove(item);
            }
            
            // 清除数据映射
            cloudMap.remove(item);
            filenameMap.remove(item);
            visibilityMap.remove(item);
            
            // 删除树项目
            delete item;
        }
        
        QMessageBox::information(this, "完成", "删除操作完成");
    }
}

void MainWindow::openSelectedElementDetails()
{
    QList<QTreeWidgetItem*> selectedItems = ui->elementTree->selectedItems();
    
    if (selectedItems.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要查看的点云元素");
        return;
    }
    
    for (QTreeWidgetItem* item : selectedItems) {
        // 只处理点云元素（跳过子项目）
        if (cloudMap.contains(item) && filenameMap.contains(item)) {
            QString filename = filenameMap[item];
            
            // 检查是否已经打开了查看器
            if (viewerMap.contains(item)) {
                PointCloudViewer* viewer = viewerMap[item];
                if (viewer) {
                    viewer->show();
                    viewer->raise();
                    viewer->activateWindow();
                    continue;
                }
            }
            
            // 创建新的查看器窗口
            PointCloudViewer* viewer = new PointCloudViewer(filename, this);
            viewerMap.insert(item, viewer);
            
            // 显示窗口
            viewer->show();
        }
    }
}

void MainWindow::on_elementTree_itemClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);

    if (!item) return;

    // 处理可见性切换（复选框点击）
    if (item->checkState(0) == Qt::Checked) {
        toggleElementVisibility(item, true);
    } else if (item->checkState(0) == Qt::Unchecked) {
        toggleElementVisibility(item, false);
    }

    // 如果是点云项目，更新状态显示
    if (cloudMap.contains(item)) {
        qDebug() << "选中点云:" << item->text(0) << "文件:" << filenameMap[item];
    }
}

void MainWindow::on_searchElement_textChanged(const QString &arg1)
{
    filterElements(arg1);
}

void MainWindow::on_addButton_clicked()
{
    // 打开文件对话框选择点云文件
    QString filter = "点云文件(*.pcd *.ply);;PCD文件(*.pcd);;PLY文件(*.ply);;所有文件(*.*)";
    QStringList filenames = QFileDialog::getOpenFileNames(this, "选择点云文件", 
                                                         QDir::currentPath(), filter);
    
    for (const QString& filename : filenames) {
        if (!filename.isEmpty()) {
            loadPointCloudFile(filename);
        }
    }
}

void MainWindow::on_deleteButton_clicked()
{
    deleteSelectedElements();
}

void MainWindow::on_searchButton_clicked()
{
    // 切换搜索框的焦点
    ui->searchElement->setFocus();
    ui->searchElement->selectAll();
}

void MainWindow::on_switchviewButton_clicked()
{
    QList<QTreeWidgetItem*> selectedItems = ui->elementTree->selectedItems();
    
    if (selectedItems.isEmpty()) {
        // 如果没有选中项目，则切换所有元素的可见性
        QTreeWidgetItemIterator it(ui->elementTree);
        while (*it) {
            QTreeWidgetItem* item = *it;
            if (cloudMap.contains(item)) {
                bool currentState = visibilityMap.value(item, true);
                toggleElementVisibility(item, !currentState);
            }
            ++it;
        }
    } else {
        // 切换选中元素的可见性
        for (QTreeWidgetItem* item : selectedItems) {
            if (cloudMap.contains(item)) {
                bool currentState = visibilityMap.value(item, true);
                toggleElementVisibility(item, !currentState);
            }
        }
    }
}




