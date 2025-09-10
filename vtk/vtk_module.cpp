#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QTimer>
#include <QDebug>
#include <QMessageBox>
#include <QFileInfo>
#include <QApplication>

void MainWindow::initRender3D()
{
    try {
        // 创建VTK渲染器和窗口
        render = vtkSmartPointer<vtkRenderer>::New();
        renWin = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
        
        // 设置背景色和渐变
        render->SetBackground(1.0, 1.0, 1.0);
        render->SetBackground2(0.6, 0.6078, 0.92157);
        render->SetGradientBackground(1);
        
        // 添加渲染器到渲染窗口
        renWin->AddRenderer(render);
        
        // 设置渲染窗口到widget
        ui->vtkShowWidget->setRenderWindow(renWin);
        
        // 创建mapper和actor（初始化为空）
        mapper1 = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper2 = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper3 = vtkSmartPointer<vtkPolyDataMapper>::New();
        actor = vtkSmartPointer<vtkActor>::New();
        actor1 = vtkSmartPointer<vtkActor>::New();
        actor2 = vtkSmartPointer<vtkActor>::New();
        actor3 = vtkSmartPointer<vtkActor>::New();
        
        // 延迟初始化交互器和其他组件，确保OpenGL上下文完全就绪
        QTimer::singleShot(200, this, [this]() {
            initializeVTKComponents();
        });
        
    } catch (const std::exception& e) {
        qDebug() << "VTK initialization error:" << e.what();
        QMessageBox::critical(this, "错误", 
                            QString("VTK初始化失败: %1").arg(e.what()));
    }
}

void MainWindow::initializeVTKComponents()
{
    try {
        // 检查OpenGL上下文是否可用
        if (!renWin || !renWin->GetGenericContext()) {
            qDebug() << "OpenGL context not ready, retrying...";
            QTimer::singleShot(100, this, [this]() {
                initializeVTKComponents();
            });
            return;
        }
        
        // 创建交互器
        interactor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
        interactor->SetRenderWindow(renWin);
        
        // 设置交互样式
        vtkSmartPointer<vtkInteractorStyleTrackballCamera> style = 
            vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
        style->SetDefaultRenderer(render);
        interactor->SetInteractorStyle(style);
        
        // 初始化交互器
        interactor->Initialize();
        
        // 创建坐标轴
        axes = vtkSmartPointer<vtkAxesActor>::New();
        orientationMarkerWidget = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
        orientationMarkerWidget->SetOutlineColor(0.93, 0.57, 0.13);
        orientationMarkerWidget->SetOrientationMarker(axes);
        orientationMarkerWidget->SetInteractor(interactor);
        orientationMarkerWidget->SetViewport(0.0, 0.0, 0.3, 0.3);
        orientationMarkerWidget->SetEnabled(1);
        orientationMarkerWidget->InteractiveOff();
        
        // 选取回调：高亮属性树
        // 使用vtkCallbackCommand替代不可用的lambda AddObserver重载
        m_leftBtnCallback = vtkSmartPointer<vtkCallbackCommand>::New();
        m_leftBtnCallback->SetClientData(this);
        m_leftBtnCallback->SetCallback([](vtkObject* caller, unsigned long, void* clientData, void*){
            auto* self = static_cast<MainWindow*>(clientData);
            auto* ia = vtkRenderWindowInteractor::SafeDownCast(caller);
            if (!self || !ia || !self->render) return;
            auto picker = vtkSmartPointer<vtkPropPicker>::New();
            int* pos = ia->GetEventPosition();
            if (picker->Pick(pos[0], pos[1], 0, self->render)) {
                vtkProp* prop = picker->GetViewProp();
                vtkActor* pickedActor = vtkActor::SafeDownCast(prop);
                if (pickedActor && self->m_actorToItem.contains(pickedActor)) {
                    QTreeWidgetItem* item = self->m_actorToItem.value(pickedActor);
                    if (item && self->m_propertiesTree) {
                        // 确保属性面板可见
                        if (self->ui->propertiesDock) {
                            self->ui->propertiesDock->show();
                            self->ui->propertiesDock->raise();
                        }
                        // 高亮并滚动到中心
                        self->m_propertiesTree->clearSelection();
                        item->setSelected(true);
                        self->m_propertiesTree->setCurrentItem(item);
                        self->m_propertiesTree->scrollToItem(item, QAbstractItemView::PositionAtCenter);
                        self->m_propertiesTree->setFocus();
                    }
                }
            }
        });
        interactor->AddObserver(vtkCommand::LeftButtonPressEvent, m_leftBtnCallback);
        
        // 重置相机并更新
        render->ResetCamera();
        updateWindow();
        
        qDebug() << "VTK components initialized successfully";
        
    } catch (const std::exception& e) {
        qDebug() << "VTK component initialization error:" << e.what();
    }
}

void MainWindow::updateWindow()
{
    // 确保渲染窗口存在并且可见
    if (renWin && ui->vtkShowWidget && ui->vtkShowWidget->isVisible()) {
        try {
            // 检查OpenGL上下文是否可用
            if (renWin->GetGenericContext()) {
                // 安全的渲染调用
                renWin->Render();
                ui->vtkShowWidget->update();
            }
        } catch (const std::exception& e) {
            qDebug() << "Render error:" << e.what();
        }
    }
}

void MainWindow::clearWindow()
{
    if (render) {
        try {
            render->RemoveAllViewProps();
            updateWindow();
        } catch (const std::exception& e) {
            qDebug() << "Clear window error:" << e.what();
        }
    }
}

void MainWindow::loadMeshFile(const QString& filename)
{
    if (!render || !renWin) {
        QMessageBox::warning(this, "错误", "VTK渲染器未初始化");
        return;
    }
    
    if (filename.isEmpty()) {
        QMessageBox::information(this, "提示", "文件路径为空！");
        return;
    }
    
    try {
        // 检查文件是否存在
        QFileInfo fileInfo(filename);
        if (!fileInfo.exists()) {
            QMessageBox::warning(this, "错误", "文件不存在：" + filename);
            return;
        }
        
        // 创建STL读取器
        vtkSmartPointer<vtkSTLReader> reader = vtkSmartPointer<vtkSTLReader>::New();
        reader->SetFileName(filename.toStdString().c_str());
        reader->Update();
        
        // 检查读取是否成功
        if (!reader->GetOutput() || reader->GetOutput()->GetNumberOfPoints() == 0) {
            QMessageBox::warning(this, "错误", "无法读取STL文件或文件为空");
            return;
        }
        
        // 移除之前的actor
        if (actor) {
            render->RemoveActor(actor);
        }
        
        // 创建新的mapper和actor
        vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(reader->GetOutputPort());
        
        actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        
        // 设置actor属性
        actor->GetProperty()->SetColor(0.8, 0.8, 0.9);
        actor->GetProperty()->SetAmbient(0.3);
        actor->GetProperty()->SetDiffuse(0.6);
        actor->GetProperty()->SetSpecular(0.1);
        
        // 添加到渲染器
        render->AddActor(actor);
        render->ResetCamera();
        
        // 设置当前STL路径（用于保存时默认路径）
        m_currentStlPath = filename;
        
        // 延迟更新以确保渲染稳定
        QTimer::singleShot(50, this, [this]() {
            updateWindow();
        });
        
        // 显示成功消息
        QMessageBox::information(this, "成功", 
                               QString("成功加载STL文件: %1\n顶点数量: %2")
                               .arg(fileInfo.fileName())
                               .arg(reader->GetOutput()->GetNumberOfPoints()));
        
    } catch (const std::exception& e) {
        qDebug() << "Load mesh file error:" << e.what();
        QMessageBox::critical(this, "错误", 
                            QString("加载STL文件失败: %1").arg(e.what()));
    }
}

