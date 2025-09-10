#include "pointcloudviewer.h"
#include <QMessageBox>
#include <QColorDialog>
#include <QFileInfo>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QApplication>
#include <QDebug>
#include <QGroupBox>
#include <QLabel>
#include <QTimer>

PointCloudViewer::PointCloudViewer(const QString& filename, QWidget *parent)
    : QWidget(parent)
    , m_filename(filename)
    , m_pointSize(2)
    , m_colorMode("Single Color")
    , m_showAxes(true)
{
    setWindowTitle(QString("Point Cloud Viewer - %1").arg(QFileInfo(filename).baseName()));
    setMinimumSize(1200, 800);
    
    // Initialize point cloud
    m_pointCloud.reset(new pcl::PointCloud<pcl::PointXYZ>);
    
    setupUI();
    setupVTK();
    loadPointCloud(filename);
    updateVisualization();
    updatePropertyTree();
    
    // 确保窗口显示
    setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowFlags(Qt::Window);
}

PointCloudViewer::~PointCloudViewer()
{
}

void PointCloudViewer::setupUI()
{
    // Main layout
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    
    // Left control panel
    QGroupBox* controlGroup = new QGroupBox("Control Panel", this);
    controlGroup->setMaximumWidth(300);
    controlGroup->setMinimumWidth(250);
    
    QVBoxLayout* controlLayout = new QVBoxLayout(controlGroup);
    
    // Display control
    QGroupBox* displayGroup = new QGroupBox("Display Control", controlGroup);
    QGridLayout* displayLayout = new QGridLayout(displayGroup);
    
    displayLayout->addWidget(new QLabel("Point Size:"), 0, 0);
    m_pointSizeSpin = new QSpinBox(displayGroup);
    m_pointSizeSpin->setRange(1, 10);
    m_pointSizeSpin->setValue(m_pointSize);
    displayLayout->addWidget(m_pointSizeSpin, 0, 1);
    
    displayLayout->addWidget(new QLabel("Color Mode:"), 1, 0);
    m_colorModeCombo = new QComboBox(displayGroup);
    m_colorModeCombo->addItems({"Single Color", "Height Map", "Intensity Map"});
    displayLayout->addWidget(m_colorModeCombo, 1, 1);
    
    m_showAxesCheck = new QCheckBox("Show Axes", displayGroup);
    m_showAxesCheck->setChecked(m_showAxes);
    displayLayout->addWidget(m_showAxesCheck, 2, 0, 1, 2);
    
    controlLayout->addWidget(displayGroup);
    
    // View control
    QGroupBox* viewGroup = new QGroupBox("View Control", controlGroup);
    QVBoxLayout* viewLayout = new QVBoxLayout(viewGroup);
    
    m_resetViewBtn = new QPushButton("Reset View", viewGroup);
    m_backgroundBtn = new QPushButton("Background Color", viewGroup);
    
    viewLayout->addWidget(m_resetViewBtn);
    viewLayout->addWidget(m_backgroundBtn);
    
    controlLayout->addWidget(viewGroup);
    
    // Filter control
    QGroupBox* filterGroup = new QGroupBox("Point Filter", controlGroup);
    QVBoxLayout* filterLayout = new QVBoxLayout(filterGroup);
    
    m_filterEdit = new QLineEdit(filterGroup);
    m_filterEdit->setPlaceholderText("Input filter condition...");
    m_filterBtn = new QPushButton("Apply Filter", filterGroup);
    
    filterLayout->addWidget(m_filterEdit);
    filterLayout->addWidget(m_filterBtn);
    
    controlLayout->addWidget(filterGroup);
    
    // Property tree
    QGroupBox* propGroup = new QGroupBox("Point Cloud Properties", controlGroup);
    QVBoxLayout* propLayout = new QVBoxLayout(propGroup);
    
    m_propertyTree = new QTreeWidget(propGroup);
    m_propertyTree->setHeaderLabels({"Property", "Value"});
    m_propertyTree->header()->setStretchLastSection(false);
    m_propertyTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_propertyTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    
    propLayout->addWidget(m_propertyTree);
    controlLayout->addWidget(propGroup);
    
    controlLayout->addStretch();
    
    // VTK display area
    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    
    // Add to main layout
    mainLayout->addWidget(controlGroup);
    mainLayout->addWidget(m_vtkWidget, 1);
    
    // Connect signals and slots
    connect(m_pointSizeSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &PointCloudViewer::onPointSizeChanged);
    connect(m_colorModeCombo, &QComboBox::currentTextChanged,
            this, &PointCloudViewer::onColorModeChanged);
    connect(m_resetViewBtn, &QPushButton::clicked,
            this, &PointCloudViewer::onResetView);
    connect(m_backgroundBtn, &QPushButton::clicked,
            this, &PointCloudViewer::onBackgroundColorChanged);
    connect(m_showAxesCheck, &QCheckBox::toggled,
            this, &PointCloudViewer::onShowAxes);
    connect(m_filterBtn, &QPushButton::clicked,
            this, &PointCloudViewer::onFilterPoints);
}

void PointCloudViewer::setupVTK()
{
    // Create VTK components
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    
    // Set background
    m_renderer->SetBackground(0.2, 0.3, 0.4);
    m_renderer->SetBackground2(0.7, 0.7, 0.9);
    m_renderer->SetGradientBackground(true);
    
    // Set render window - 这里很重要，先添加renderer再设置到widget
    m_renderWindow->AddRenderer(m_renderer);
    m_vtkWidget->setRenderWindow(m_renderWindow);
    
    // 延迟创建交互器，确保OpenGL上下文已经初始化
    QTimer::singleShot(100, this, [this]() {
        // Create interactor after widget is properly initialized
        m_interactor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
        m_interactor->SetRenderWindow(m_renderWindow);
        
        vtkSmartPointer<vtkInteractorStyleTrackballCamera> style = 
            vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
        m_interactor->SetInteractorStyle(style);
        
        // 确保OpenGL上下文存在后再初始化交互器
        if (m_renderWindow->GetGenericContext()) {
            m_interactor->Initialize();
        }
        
        // Add axes after interactor is ready
        setupAxes();
    });
}

void PointCloudViewer::setupAxes()
{
    if (!m_interactor) return;
    
    // Add axes
    m_axesActor = vtkSmartPointer<vtkAxesActor>::New();
    m_orientationWidget = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
    m_orientationWidget->SetOutlineColor(0.93, 0.57, 0.13);
    m_orientationWidget->SetOrientationMarker(m_axesActor);
    m_orientationWidget->SetInteractor(m_interactor);
    m_orientationWidget->SetViewport(0.0, 0.0, 0.3, 0.3);
    m_orientationWidget->SetEnabled(m_showAxes);
    m_orientationWidget->InteractiveOff();
}

void PointCloudViewer::loadPointCloud(const QString& filename)
{
    QFileInfo fileInfo(filename);
    QString extension = fileInfo.suffix().toLower();
    
    int result = -1;
    
    if (extension == "pcd") {
        result = pcl::io::loadPCDFile<pcl::PointXYZ>(filename.toStdString(), *m_pointCloud);
    } else if (extension == "ply") {
        result = pcl::io::loadPLYFile<pcl::PointXYZ>(filename.toStdString(), *m_pointCloud);
    }
    
    if (result == -1) {
        QMessageBox::critical(this, "Error", 
                            QString("Cannot load point cloud file: %1").arg(filename));
        return;
    }
    
    qDebug() << "Successfully loaded point cloud with " << m_pointCloud->points.size() << " points";
}

void PointCloudViewer::updateVisualization()
{
    if (m_pointCloud->empty()) return;
    
    // 确保渲染器和渲染窗口已经初始化
    if (!m_renderer || !m_renderWindow) return;
    
    // Remove previous actor
    if (m_pointCloudActor) {
        m_renderer->RemoveActor(m_pointCloudActor);
    }
    
    // Create VTK point data
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    vtkSmartPointer<vtkFloatArray> colors = vtkSmartPointer<vtkFloatArray>::New();
    colors->SetNumberOfComponents(3);
    colors->SetName("Colors");
    
    // Calculate bounding box for color mapping
    float minZ = std::numeric_limits<float>::max();
    float maxZ = std::numeric_limits<float>::lowest();
    
    for (const auto& point : m_pointCloud->points) {
        minZ = std::min(minZ, point.z);
        maxZ = std::max(maxZ, point.z);
    }
    
    float zRange = maxZ - minZ;
    
    // Add points and colors
    for (const auto& point : m_pointCloud->points) {
        points->InsertNextPoint(point.x, point.y, point.z);
        
        // Set color based on color mode
        float r = 1.0f, g = 1.0f, b = 1.0f;
        
        if (m_colorMode == "Height Map" && zRange > 0) {
            float normalizedZ = (point.z - minZ) / zRange;
            // Use rainbow color mapping
            if (normalizedZ < 0.25f) {
                r = 0.0f; g = 4.0f * normalizedZ; b = 1.0f;
            } else if (normalizedZ < 0.5f) {
                r = 0.0f; g = 1.0f; b = 1.0f - 4.0f * (normalizedZ - 0.25f);
            } else if (normalizedZ < 0.75f) {
                r = 4.0f * (normalizedZ - 0.5f); g = 1.0f; b = 0.0f;
            } else {
                r = 1.0f; g = 1.0f - 4.0f * (normalizedZ - 0.75f); b = 0.0f;
            }
        } else if (m_colorMode == "Single Color") {
            r = 0.8f; g = 0.2f; b = 0.2f;  // Red color
        }
        
        colors->InsertNextTuple3(r, g, b);
    }
    
    // Create polydata
    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->GetPointData()->SetScalars(colors);
    
    // Create vertices
    vtkSmartPointer<vtkVertexGlyphFilter> vertexFilter = 
        vtkSmartPointer<vtkVertexGlyphFilter>::New();
    vertexFilter->SetInputData(polyData);
    vertexFilter->Update();
    
    // Create mapper and actor
    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(vertexFilter->GetOutputPort());
    
    m_pointCloudActor = vtkSmartPointer<vtkActor>::New();
    m_pointCloudActor->SetMapper(mapper);
    m_pointCloudActor->GetProperty()->SetPointSize(m_pointSize);
    
    // Add to renderer
    m_renderer->AddActor(m_pointCloudActor);
    m_renderer->ResetCamera();
    
    // 安全地更新显示
    try {
        m_renderWindow->Render();
    } catch (const std::exception& e) {
        qDebug() << "Render error:" << e.what();
    }
}

void PointCloudViewer::updatePropertyTree()
{
    m_propertyTree->clear();
    
    if (m_pointCloud->empty()) return;
    
    // File information
    QTreeWidgetItem* fileItem = new QTreeWidgetItem(m_propertyTree);
    fileItem->setText(0, "File Information");
    fileItem->setExpanded(true);
    
    QFileInfo fileInfo(m_filename);
    
    QTreeWidgetItem* nameItem = new QTreeWidgetItem(fileItem);
    nameItem->setText(0, "Filename");
    nameItem->setText(1, fileInfo.fileName());
    
    QTreeWidgetItem* pathItem = new QTreeWidgetItem(fileItem);
    pathItem->setText(0, "Path");
    pathItem->setText(1, fileInfo.absolutePath());
    
    QTreeWidgetItem* fileSizeItem = new QTreeWidgetItem(fileItem);
    fileSizeItem->setText(0, "File Size");
    fileSizeItem->setText(1, QString("%1 KB").arg(fileInfo.size() / 1024));
    
    // Point cloud properties
    QTreeWidgetItem* cloudItem = new QTreeWidgetItem(m_propertyTree);
    cloudItem->setText(0, "Point Cloud Properties");
    cloudItem->setExpanded(true);
    
    QTreeWidgetItem* countItem = new QTreeWidgetItem(cloudItem);
    countItem->setText(0, "Point Count");
    countItem->setText(1, QString::number(m_pointCloud->points.size()));
    
    QTreeWidgetItem* organizedItem = new QTreeWidgetItem(cloudItem);
    organizedItem->setText(0, "Is Organized");
    organizedItem->setText(1, m_pointCloud->isOrganized() ? "Yes" : "No");
    
    if (m_pointCloud->isOrganized()) {
        QTreeWidgetItem* widthItem = new QTreeWidgetItem(cloudItem);
        widthItem->setText(0, "Width");
        widthItem->setText(1, QString::number(m_pointCloud->width));
        
        QTreeWidgetItem* heightItem = new QTreeWidgetItem(cloudItem);
        heightItem->setText(0, "Height");
        heightItem->setText(1, QString::number(m_pointCloud->height));
    }
    
    // Bounding box information
    if (!m_pointCloud->empty()) {
        pcl::PointXYZ minPt, maxPt;
        pcl::getMinMax3D(*m_pointCloud, minPt, maxPt);
        
        QTreeWidgetItem* boundsItem = new QTreeWidgetItem(m_propertyTree);
        boundsItem->setText(0, "Bounding Box");
        boundsItem->setExpanded(true);
        
        QTreeWidgetItem* minXItem = new QTreeWidgetItem(boundsItem);
        minXItem->setText(0, "Min X");
        minXItem->setText(1, QString::number(minPt.x, 'f', 3));
        
        QTreeWidgetItem* maxXItem = new QTreeWidgetItem(boundsItem);
        maxXItem->setText(0, "Max X");
        maxXItem->setText(1, QString::number(maxPt.x, 'f', 3));
        
        QTreeWidgetItem* minYItem = new QTreeWidgetItem(boundsItem);
        minYItem->setText(0, "Min Y");
        minYItem->setText(1, QString::number(minPt.y, 'f', 3));
        
        QTreeWidgetItem* maxYItem = new QTreeWidgetItem(boundsItem);
        maxYItem->setText(0, "Max Y");
        maxYItem->setText(1, QString::number(maxPt.y, 'f', 3));
        
        QTreeWidgetItem* minZItem = new QTreeWidgetItem(boundsItem);
        minZItem->setText(0, "Min Z");
        minZItem->setText(1, QString::number(minPt.z, 'f', 3));
        
        QTreeWidgetItem* maxZItem = new QTreeWidgetItem(boundsItem);
        maxZItem->setText(0, "Max Z");
        maxZItem->setText(1, QString::number(maxPt.z, 'f', 3));
        
        // Dimensions
        QTreeWidgetItem* sizeXItem = new QTreeWidgetItem(boundsItem);
        sizeXItem->setText(0, "X Size");
        sizeXItem->setText(1, QString::number(maxPt.x - minPt.x, 'f', 3));
        
        QTreeWidgetItem* sizeYItem = new QTreeWidgetItem(boundsItem);
        sizeYItem->setText(0, "Y Size");
        sizeYItem->setText(1, QString::number(maxPt.y - minPt.y, 'f', 3));
        
        QTreeWidgetItem* sizeZItem = new QTreeWidgetItem(boundsItem);
        sizeZItem->setText(0, "Z Size");
        sizeZItem->setText(1, QString::number(maxPt.z - minPt.z, 'f', 3));
    }
}

void PointCloudViewer::onPointSizeChanged(int size)
{
    m_pointSize = size;
    if (m_pointCloudActor) {
        m_pointCloudActor->GetProperty()->SetPointSize(size);
        m_renderWindow->Render();
    }
}

void PointCloudViewer::onColorModeChanged(const QString& mode)
{
    m_colorMode = mode;
    updateVisualization();
}

void PointCloudViewer::onBackgroundColorChanged()
{
    double r, g, b;
    m_renderer->GetBackground(r, g, b);
    
    QColor currentColor = QColor::fromRgbF(r, g, b);
    QColor newColor = QColorDialog::getColor(currentColor, this, "Select Background Color");
    
    if (newColor.isValid()) {
        m_renderer->SetBackground(newColor.redF(), newColor.greenF(), newColor.blueF());
        m_renderWindow->Render();
    }
}

void PointCloudViewer::onResetView()
{
    m_renderer->ResetCamera();
    m_renderWindow->Render();
}

void PointCloudViewer::onShowAxes(bool show)
{
    m_showAxes = show;
    if (m_orientationWidget) {
        m_orientationWidget->SetEnabled(show);
        m_renderWindow->Render();
    }
}

void PointCloudViewer::onFilterPoints()
{
    QString filterText = m_filterEdit->text().trimmed();
    if (filterText.isEmpty()) {
        QMessageBox::information(this, "Info", "Please input filter condition");
        return;
    }
    
    // Filter functionality can be implemented here
    // For example: filter by Z value, filter by density, etc.
    QMessageBox::information(this, "Info", "Point cloud filter function to be implemented");
}