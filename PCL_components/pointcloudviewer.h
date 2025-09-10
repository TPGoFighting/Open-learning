#ifndef POINTCLOUDVIEWER_H
#define POINTCLOUDVIEWER_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QSplitter>
#include <QGroupBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QHeaderView>
#include <QTimer>

#include <QVTKOpenGLNativeWidget.h>

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl/io/pcd_io.h>
#include <pcl/io/ply_io.h>
#include <pcl/visualization/pcl_visualizer.h>
#include <pcl/common/common.h>

#include <vtkSmartPointer.h>
#include <vtkRenderer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkFloatArray.h>
#include <vtkCellArray.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>

class PointCloudViewer : public QWidget
{
    Q_OBJECT

public:
    explicit PointCloudViewer(const QString& filename, QWidget *parent = nullptr);
    ~PointCloudViewer();

private slots:
    void onPointSizeChanged(int size);
    void onColorModeChanged(const QString& mode);
    void onBackgroundColorChanged();
    void onResetView();
    void onShowAxes(bool show);
    void onFilterPoints();

private:
    void setupUI();
    void setupVTK();
    void setupAxes();
    void loadPointCloud(const QString& filename);
    void updateVisualization();
    void updatePropertyTree();
    void createPropertyTree();
    
    // UI components
    QVTKOpenGLNativeWidget* m_vtkWidget;
    QTreeWidget* m_propertyTree;
    QPushButton* m_resetViewBtn;
    QPushButton* m_backgroundBtn;
    QSpinBox* m_pointSizeSpin;
    QComboBox* m_colorModeCombo;
    QCheckBox* m_showAxesCheck;
    QLineEdit* m_filterEdit;
    QPushButton* m_filterBtn;
    
    // VTK components
    vtkSmartPointer<vtkRenderer> m_renderer;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_renderWindow;
    vtkSmartPointer<vtkRenderWindowInteractor> m_interactor;
    vtkSmartPointer<vtkActor> m_pointCloudActor;
    vtkSmartPointer<vtkAxesActor> m_axesActor;
    vtkSmartPointer<vtkOrientationMarkerWidget> m_orientationWidget;
    
    // Point cloud data
    pcl::PointCloud<pcl::PointXYZ>::Ptr m_pointCloud;
    QString m_filename;
    
    // Display properties
    int m_pointSize;
    QString m_colorMode;
    bool m_showAxes;
};

#endif // POINTCLOUDVIEWER_H