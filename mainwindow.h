#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMenu>
#include <QMainWindow>
#include <QPoint>
#include <QPointF>
#include <QMap>
#include <QTreeWidgetItem>
#include <QDockWidget>
#include <QWidget>
#include <QDebug>
#include <QMessageBox>
#include <QPushButton>
#include <QFileDialog>
#include <QDir>
#include <QString>
#include <QVTKOpenGLNativeWidget.h>
#include <QFileInfo>
#include <QLabel>
#include <QSplitter>  // 添加QSplitter头文件
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>
#include <QFileSystemWatcher>
#include <QStorageInfo>  // 添加获取驱动器信息的头文件
#include <QTreeWidget>   // 属性面板列表
#include <QVariant>
#include <QSharedPointer>
#include <QToolButton>
#include <QActionGroup>
#include <QImage>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QList>
#include <QVector>
#include <QEvent>
#include <vtkCallbackCommand.h>

#include <algorithm>
#include <cmath>

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl/io/pcd_io.h>
#include <pcl/io/ply_io.h>
#include <pcl/common/common.h>

// 新增：OpenCV 支持
#include <opencv2/opencv.hpp>

#include "PCL_components/pointcloudviewer.h"

#include "vtkAutoInit.h"
VTK_MODULE_INIT(vtkRenderingOpenGL2)
VTK_MODULE_INIT(vtkInteractionStyle)
VTK_MODULE_INIT(vtkRenderingFreeType)
VTK_MODULE_INIT(vtkRenderingVolumeOpenGL2)

#include <vtkAxesActor.h>
#include <vtkCellArray.h>
#include <vtkCubeAxesActor.h>
#include <vtkSphereSource.h>
#include <vtkCylinder.h>
#include <vtkConeSource.h>
#include <vtkSphere.h>
#include <vtkCone.h>
#include <vtkObjectFactory.h>
#include <vtkProperty.h>
#include <vtkNamedColors.h>
#include <vtkInteractorStyleTrackballActor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkSTLWriter.h>
#include <vtkAppendPolyData.h>
#include <vtkGenericDataObjectReader.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkSmartPointer.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyData.h>
#include <vtkCylinderSource.h>
#include <vtkActor.h>
#include <vtkRenderWindow.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSTLReader.h>
#include <vtkLine.h>
#include <vtkPoints.h>
#include <vtkType.h>
#include <vtkPlaneSource.h>
#include <vtkPlane.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkRegularPolygonSource.h>
#include <vtkLinearExtrusionFilter.h>
#include <vtkPropPicker.h>
#include <vtkCommand.h>
#include <vtkPolygon.h>
#include <vtkCallbackCommand.h>
#include <vtkPolyLine.h>

// 常量
static constexpr double SCENE_PI = 3.14159265358979323846;

enum ElementType {
    POINT_CLOUD,      // 点云
    SEGMENT_CLUSTER,  // 分割簇
    MEASURE_LINE      // 测量线
};

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// ===== 面向对象的场景对象体系 =====
class SceneObject {
public:
    enum class Kind {
        Point,
        Line,
        Plane,
        Prism,
        Cylinder,
        Pyramid,
        CircularCone,
        RegularPolyhedron,
        Sphere,
        Circle,
        Polygon
    };

    SceneObject(QString name, QString typeText, Kind kind)
        : m_name(std::move(name)), m_typeText(std::move(typeText)), m_kind(kind) {}
    virtual ~SceneObject() = default;

    const QString& name() const { return m_name; }
    void setName(const QString& n) { m_name = n; }
    const QString& typeText() const { return m_typeText; }
    Kind kind() const { return m_kind; }

    vtkSmartPointer<vtkActor> actor() const {
        if (!m_actor) {
            m_actor = buildActor();
        }
        return m_actor;
    }

    // 填充属性面板
    virtual void fillProperties(QTreeWidget* tree) const {
        auto* itName = new QTreeWidgetItem(tree);
        itName->setText(0, QStringLiteral("名称"));
        itName->setText(1, m_name);
        tree->addTopLevelItem(itName);

        auto* itType = new QTreeWidgetItem(tree);
        itType->setText(0, QStringLiteral("类型"));
        itType->setText(1, m_typeText);
        tree->addTopLevelItem(itType);
    }

    virtual QSharedPointer<SceneObject> clone() const = 0;

protected:
    virtual vtkSmartPointer<vtkActor> buildActor() const = 0;

    QString m_name;
    QString m_typeText;
    Kind m_kind;
    mutable vtkSmartPointer<vtkActor> m_actor; // 延迟创建
};

class PointObject : public SceneObject {
public:
    PointObject(const QString& name, double x, double y, double z)
        : SceneObject(name, QStringLiteral("点"), Kind::Point), x(x), y(y), z(z) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto pts = vtkSmartPointer<vtkPoints>::New();
        pts->InsertNextPoint(x, y, z);
        auto pd = vtkSmartPointer<vtkPolyData>::New();
        pd->SetPoints(pts);
        auto vg = vtkSmartPointer<vtkVertexGlyphFilter>::New();
        vg->SetInputData(pd);
        vg->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(vg->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetPointSize(5.0);
        a->GetProperty()->SetColor(1.0, 0.0, 0.0);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto* it = new QTreeWidgetItem(tree);
        it->setText(0, QStringLiteral("坐标"));
        it->setText(1, QString("(%1,%2,%3)").arg(x).arg(y).arg(z));
        tree->addTopLevelItem(it);
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new PointObject(m_name, x, y, z));
    }
    double x, y, z;
};

class LineObject : public SceneObject {
public:
    LineObject(const QString& name, double x1, double y1, double z1, double x2, double y2, double z2)
        : SceneObject(name, QStringLiteral("线"), Kind::Line), x1(x1), y1(y1), z1(z1), x2(x2), y2(y2), z2(z2) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto pts = vtkSmartPointer<vtkPoints>::New();
        vtkIdType id1 = pts->InsertNextPoint(x1, y1, z1);
        vtkIdType id2 = pts->InsertNextPoint(x2, y2, z2);
        auto line = vtkSmartPointer<vtkLine>::New();
        line->GetPointIds()->SetId(0, id1);
        line->GetPointIds()->SetId(1, id2);
        auto cells = vtkSmartPointer<vtkCellArray>::New();
        cells->InsertNextCell(line);
        auto pd = vtkSmartPointer<vtkPolyData>::New();
        pd->SetPoints(pts);
        pd->SetLines(cells);
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputData(pd);
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetLineWidth(2.0);
        a->GetProperty()->SetColor(0.0, 1.0, 0.0);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto* it1 = new QTreeWidgetItem(tree);
        it1->setText(0, QStringLiteral("坐标1"));
        it1->setText(1, QString("(%1,%2,%3)").arg(x1).arg(y1).arg(z1));
        tree->addTopLevelItem(it1);
        auto* it2 = new QTreeWidgetItem(tree);
        it2->setText(0, QStringLiteral("坐标2"));
        it2->setText(1, QString("(%1,%2,%3)").arg(x2).arg(y2).arg(z2));
        tree->addTopLevelItem(it2);
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new LineObject(m_name, x1, y1, z1, x2, y2, z2));
    }
    double x1, y1, z1, x2, y2, z2;
};

class PlaneObject : public SceneObject {
public:
    PlaneObject(const QString& name, double nx, double ny, double nz, double ox, double oy, double oz)
        : SceneObject(name, QStringLiteral("平面"), Kind::Plane), nx(nx), ny(ny), nz(nz), ox(ox), oy(oy), oz(oz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto src = vtkSmartPointer<vtkPlaneSource>::New();
        src->SetNormal(nx, ny, nz);
        src->SetCenter(ox, oy, oz);
        src->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(src->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.0, 0.0, 1.0);
        a->GetProperty()->SetOpacity(0.5);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto* itn = new QTreeWidgetItem(tree);
        itn->setText(0, QStringLiteral("法向量"));
        itn->setText(1, QString("(%1,%2,%3)").arg(nx).arg(ny).arg(nz));
        tree->addTopLevelItem(itn);
        auto* ito = new QTreeWidgetItem(tree);
        ito->setText(0, QStringLiteral("过点"));
        ito->setText(1, QString("(%1,%2,%3)").arg(ox).arg(oy).arg(oz));
        tree->addTopLevelItem(ito);
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new PlaneObject(m_name, nx, ny, nz, ox, oy, oz));
    }
    double nx, ny, nz, ox, oy, oz;
};

class PrismObject : public SceneObject {
public:
    PrismObject(const QString& name, int sides, double side, double height, double cx, double cy, double cz)
        : SceneObject(name, QStringLiteral("正多棱柱"), Kind::Prism), sides(sides), side(side), height(height), cx(cx), cy(cy), cz(cz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        double radius = (sides >= 3) ? side / (2.0 * std::sin(SCENE_PI / sides)) : side;
        auto poly = vtkSmartPointer<vtkRegularPolygonSource>::New();
        poly->SetNumberOfSides(std::max(3, sides));
        poly->SetRadius(radius);
        poly->SetCenter(0, 0, 0);
        auto extrude = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
        extrude->SetInputConnection(poly->GetOutputPort());
        extrude->SetExtrusionTypeToVectorExtrusion();
        extrude->SetVector(0, 0, height);
        extrude->SetScaleFactor(1.0);
        extrude->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(extrude->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.8, 0.4, 0.1);
        a->SetPosition(cx, cy, cz - height / 2.0);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto add = [&](const QString& k, const QString& v){ auto* it = new QTreeWidgetItem(tree); it->setText(0,k); it->setText(1,v); tree->addTopLevelItem(it); };
        add(QStringLiteral("高度"), QString::number(height));
        add(QStringLiteral("边长"), QString::number(side));
        add(QStringLiteral("棱数"), QString::number(sides));
        add(QStringLiteral("中心"), QString("(%1,%2,%3)").arg(cx).arg(cy).arg(cz));
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new PrismObject(m_name, sides, side, height, cx, cy, cz));
    }
    int sides; double side; double height; double cx, cy, cz;
};

class CylinderObject : public SceneObject {
public:
    CylinderObject(const QString& name, double height, double radius, double cx, double cy, double cz)
        : SceneObject(name, QStringLiteral("圆柱"), Kind::Cylinder), height(height), radius(radius), cx(cx), cy(cy), cz(cz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto src = vtkSmartPointer<vtkCylinderSource>::New();
        src->SetHeight(height);
        src->SetRadius(radius);
        src->SetCenter(cx, cy, cz);
        src->SetResolution(32);
        src->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(src->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.7, 0.7, 0.7);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto add = [&](const QString& k, const QString& v){ auto* it = new QTreeWidgetItem(tree); it->setText(0,k); it->setText(1,v); tree->addTopLevelItem(it); };
        add(QStringLiteral("高度"), QString::number(height));
        add(QStringLiteral("半径"), QString::number(radius));
        add(QStringLiteral("中心"), QString("(%1,%2,%3)").arg(cx).arg(cy).arg(cz));
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new CylinderObject(m_name, height, radius, cx, cy, cz));
    }
    double height, radius, cx, cy, cz;
};

class PyramidObject : public SceneObject {
public:
    PyramidObject(const QString& name, int sides, double side, double height, double cx, double cy, double cz)
        : SceneObject(name, QStringLiteral("正多棱锥"), Kind::Pyramid), sides(sides), side(side), height(height), cx(cx), cy(cy), cz(cz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        double radius = (sides >= 3) ? side / (2.0 * std::sin(SCENE_PI / sides)) : side;
        auto base = vtkSmartPointer<vtkRegularPolygonSource>::New();
        base->SetNumberOfSides(std::max(3, sides));
        base->SetRadius(radius);
        base->SetCenter(0, 0, 0);
        base->Update();
        vtkSmartPointer<vtkPoints> pts = base->GetOutput()->GetPoints();
        vtkIdType n = pts->GetNumberOfPoints();
        auto allPts = vtkSmartPointer<vtkPoints>::New();
        auto polys = vtkSmartPointer<vtkCellArray>::New();
        for (vtkIdType i = 0; i < n; ++i) {
            double p[3]; pts->GetPoint(i, p);
            allPts->InsertNextPoint(p);
        }
        vtkIdType apexId = allPts->InsertNextPoint(0, 0, height);
        for (vtkIdType i = 0; i < n; ++i) {
            vtkIdType j = (i + 1) % n;
            vtkIdType tri[3] = { i, j, apexId };
            polys->InsertNextCell(3, tri);
        }
        for (vtkIdType i = 1; i + 1 < n; ++i) {
            vtkIdType tri2[3] = { 0, i, i + 1 };
            polys->InsertNextCell(3, tri2);
        }
        auto pd = vtkSmartPointer<vtkPolyData>::New();
        pd->SetPoints(allPts);
        pd->SetPolys(polys);
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputData(pd);
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.9, 0.6, 0.2);
        a->SetPosition(cx, cy, cz - height / 2.0);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto add = [&](const QString& k, const QString& v){ auto* it = new QTreeWidgetItem(tree); it->setText(0,k); it->setText(1,v); tree->addTopLevelItem(it); };
        add(QStringLiteral("高度"), QString::number(height));
        add(QStringLiteral("边长"), QString::number(side));
        add(QStringLiteral("棱数"), QString::number(sides));
        add(QStringLiteral("中心"), QString("(%1,%2,%3)").arg(cx).arg(cy).arg(cz));
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new PyramidObject(m_name, sides, side, height, cx, cy, cz));
    }
    int sides; double side; double height; double cx, cy, cz;
};

class CircularConeObject : public SceneObject {
public:
    CircularConeObject(const QString& name, double height, double radius, double cx, double cy, double cz)
        : SceneObject(name, QStringLiteral("圆锥体"), Kind::CircularCone), height(height), radius(radius), cx(cx), cy(cy), cz(cz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto src = vtkSmartPointer<vtkConeSource>::New();
        src->SetHeight(height);
        src->SetRadius(radius);
        src->SetCenter(cx, cy, cz);
        src->SetResolution(32);
        src->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(src->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.8, 0.3, 0.3);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto add = [&](const QString& k, const QString& v){ auto* it = new QTreeWidgetItem(tree); it->setText(0,k); it->setText(1,v); tree->addTopLevelItem(it); };
        add(QStringLiteral("高度"), QString::number(height));
        add(QStringLiteral("半径"), QString::number(radius));
        add(QStringLiteral("中心"), QString("(%1,%2,%3)").arg(cx).arg(cy).arg(cz));
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new CircularConeObject(m_name, height, radius, cx, cy, cz));
    }
    double height, radius, cx, cy, cz;
};

class RegularPolyhedronObject : public SceneObject {
public:
    RegularPolyhedronObject(const QString& name, const QString& polyType, double edge, double cx, double cy, double cz)
        : SceneObject(name, QStringLiteral("正多面体"), Kind::RegularPolyhedron), polyType(polyType), edge(edge), cx(cx), cy(cy), cz(cz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto src = vtkSmartPointer<vtkSphereSource>::New();
        src->SetRadius(edge);
        src->SetCenter(cx, cy, cz);
        src->SetThetaResolution(20);
        src->SetPhiResolution(20);
        src->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(src->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.3, 0.6, 0.9);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto add = [&](const QString& k, const QString& v){ auto* it = new QTreeWidgetItem(tree); it->setText(0,k); it->setText(1,v); tree->addTopLevelItem(it); };
        add(QStringLiteral("多面体"), polyType);
        add(QStringLiteral("边长"), QString::number(edge));
        add(QStringLiteral("中心"), QString("(%1,%2,%3)").arg(cx).arg(cy).arg(cz));
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new RegularPolyhedronObject(m_name, polyType, edge, cx, cy, cz));
    }
    QString polyType; double edge, cx, cy, cz;
};

class SphereObject : public SceneObject {
public:
    SphereObject(const QString& name, double radius, double cx, double cy, double cz)
        : SceneObject(name, QStringLiteral("球体"), Kind::Sphere), radius(radius), cx(cx), cy(cy), cz(cz) {}
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto src = vtkSmartPointer<vtkSphereSource>::New();
        src->SetRadius(radius);
        src->SetCenter(cx, cy, cz);
        src->SetThetaResolution(32);
        src->SetPhiResolution(32);
        src->Update();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(src->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.4, 0.8, 0.9);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto add = [&](const QString& k, const QString& v){ auto* it = new QTreeWidgetItem(tree); it->setText(0,k); it->setText(1,v); tree->addTopLevelItem(it); };
        add(QStringLiteral("半径"), QString::number(radius));
        add(QStringLiteral("中心"), QString("(%1,%2,%3)").arg(cx).arg(cy).arg(cz));
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new SphereObject(m_name, radius, cx, cy, cz));
    }
    double radius, cx, cy, cz;
};

// 更新：圆（仅边框，不填充）
class CircleObject : public SceneObject {
public:
    CircleObject(const QString& name, double cx, double cy, double radius)
        : SceneObject(name, QStringLiteral("圆"), Kind::Circle), cx(cx), cy(cy), radius(radius) {}
    double getRadius() const { return radius; }
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto poly = vtkSmartPointer<vtkRegularPolygonSource>::New();
        poly->SetNumberOfSides(128);
        poly->SetRadius(radius);
        poly->SetCenter(cx, cy, 0.0);
        poly->GeneratePolygonOff(); // 不生成面
        poly->Update();

        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(poly->GetOutputPort());
        auto a = vtkSmartPointer<vtkActor>::New();
        a->SetMapper(mapper);
        a->GetProperty()->SetColor(0.2, 0.5, 0.9);
        a->GetProperty()->SetLineWidth(2.0);
        return a;
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto* it = new QTreeWidgetItem(tree);
        it->setText(0, QStringLiteral("直径"));
        it->setText(1, QString::number(2.0 * radius));
        tree->addTopLevelItem(it);
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new CircleObject(m_name, cx, cy, radius));
    }
    double cx, cy, radius;
};

// 更新：多边形（厚度=0时，仅边框，不填充）
class PolygonObject : public SceneObject {
public:
    PolygonObject(const QString& name, const QVector<QPointF>& pts, double thickness = 0.0)
        : SceneObject(name, QStringLiteral("多边形"), Kind::Polygon), pts(pts), thickness(thickness) {}
    const QVector<QPointF>& points() const { return pts; }
protected:
    vtkSmartPointer<vtkActor> buildActor() const override {
        auto vtkPts = vtkSmartPointer<vtkPoints>::New();
        vtkIdType n = static_cast<vtkIdType>(pts.size());
        for (const auto& p : pts) {
            vtkPts->InsertNextPoint(p.x(), p.y(), 0.0);
        }

        if (thickness > 0.0) {
            auto poly = vtkSmartPointer<vtkPolygon>::New();
            poly->GetPointIds()->SetNumberOfIds(n);
            for (vtkIdType i = 0; i < n; ++i) {
                poly->GetPointIds()->SetId(i, i);
            }
            auto cells = vtkSmartPointer<vtkCellArray>::New();
            cells->InsertNextCell(poly);
            auto pd = vtkSmartPointer<vtkPolyData>::New();
            pd->SetPoints(vtkPts);
            pd->SetPolys(cells);

            auto extr = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
            extr->SetInputData(pd);
            extr->SetExtrusionTypeToVectorExtrusion();
            extr->SetVector(0, 0, thickness);
            extr->Update();
            auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            mapper->SetInputConnection(extr->GetOutputPort());
            auto a = vtkSmartPointer<vtkActor>::New();
            a->SetMapper(mapper);
            a->GetProperty()->SetColor(0.6, 0.6, 0.9);
            return a;
        } else {
            // 仅边框：使用PolyLine
            auto lines = vtkSmartPointer<vtkCellArray>::New();
            auto pd = vtkSmartPointer<vtkPolyData>::New();
            pd->SetPoints(vtkPts);

            // 一个闭合的polyline（n+1个点，最后回到起点）
            lines->InsertNextCell(n + 1);
            for (vtkIdType i = 0; i < n; ++i) {
                lines->InsertCellPoint(i);
            }
            lines->InsertCellPoint(0);
            pd->SetLines(lines);

            auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            mapper->SetInputData(pd);
            auto a = vtkSmartPointer<vtkActor>::New();
            a->SetMapper(mapper);
            a->GetProperty()->SetColor(0.2, 0.6, 0.9);
            a->GetProperty()->SetLineWidth(2.0);
            return a;
        }
    }
    void fillProperties(QTreeWidget* tree) const override {
        SceneObject::fillProperties(tree);
        auto* it = new QTreeWidgetItem(tree);
        it->setText(0, QStringLiteral("顶点数"));
        it->setText(1, QString::number(pts.size()));
        tree->addTopLevelItem(it);
    }
    QSharedPointer<SceneObject> clone() const override {
        return QSharedPointer<SceneObject>(new PolygonObject(m_name, pts, thickness));
    }
    QVector<QPointF> pts; double thickness;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT
private slots:
    void on_elementTree_itemClicked(QTreeWidgetItem *item, int column);
    void on_searchElement_textChanged(const QString &arg1);
    void on_openFile_triggered();
    void on_addButton_clicked();
    void on_deleteButton_clicked();
    void on_searchButton_clicked();
    void on_switchviewButton_clicked();
    void onPathLineEditReturnPressed();
    // DockWidget 菜单槽函数
    void toggleElementListDock();
    void toggleFileListDock();
    void toggleActionsDock();
    void togglePropertiesDock();
    void toggleVtkDock();
    void toggleGraphicsViewDock();

    // 属性面板相关槽
    void onPropertiesContextMenuRequested(const QPoint &pos);

private:
    Ui::MainWindow *ui;
    // 元素数据结构
    enum ElementType { POINT_CLOUD, MESH, MEASUREMENT };

    // 用于属性面板记录的元素类型（保留以兼容旧逻辑，如有需要）
    enum class ElementKind {
        Point,
        Line,
        Plane,
        Prism,
        Cylinder,
        Pyramid,
        CircularCone,
        RegularPolyhedron,
        Sphere
    };

    // QSplitter 布局相关成员变量
    QSplitter *mainSplitter;        // 主分割器（水平）
    QSplitter *rightSplitter;       // 右侧分割器（垂直）
    QSplitter *rightTopSplitter;    // 右上分割器（垂直）
    QSplitter *rightBottomSplitter; // 右下分割器（水平）

    // 文件管理器相关成员变量
    enum class ClipboardOperation {
        None,
        Copy,
        Cut
    };
    
    QString m_currentPath;           // 当前目录路径
    QString m_clipboardPath;         // 剪贴板中的文件路径
    ClipboardOperation m_clipboardOperation; // 剪贴板操作类型
    QLineEdit* m_pathLineEdit;       // 路径显示控件
    QListWidget* m_fileListWidget;   // 文件列表控件
    QFileSystemWatcher* m_fileSystemWatcher; // 文件系统监视器
    QPushButton* m_driveMenuButton;  // 驱动器选择菜单按钮

    // ====== STL 文档 ======
    QString m_currentStlPath;        // 当前STL文件路径（新建或打开后设置）

    // 元素管理方法
    void setupElementTree();
    QTreeWidgetItem* addPointCloudElement(const QString& name, const QString& filename, pcl::PointCloud<pcl::PointXYZ>::Ptr cloud);
    void toggleElementVisibility(QTreeWidgetItem* item, bool visible);
    void filterElements(const QString &keyword);
    void deleteSelectedElements();
    void openSelectedElementDetails();
    
    // 文件管理器方法
    void setupFileExplorer();
    void setupFileListWidget();
    void createPathNavigationBar(QVBoxLayout* parentLayout);
    void createFileListView(QVBoxLayout* parentLayout);
    void loadDirectory(const QString& path);
    void updatePathNavigation();
    void onFileItemDoubleClicked(QListWidgetItem* item);
    void showFileContextMenu(const QPoint& pos);
    void navigateUp();
    void copyToClipboard(const QString& path);
    void cutToClipboard(const QString& path);
    void pasteFromClipboard();
    bool copyFileOrDirectory(const QString& source, const QString& target);
    bool copyDirectory(const QString& source, const QString& target);
    bool moveFileOrDirectory(const QString& source, const QString& target);
    void renameFile(const QString& path);
    void deleteFile(const QString& path);
    void openInSystemExplorer(const QString& path);
    void setSortOrder(QDir::SortFlag sortFlag);
    void createNewFolder();
    void createNewFile();
    void onDirectoryChanged(const QString& path);
    
    // 驱动器相关方法
    void showDriveMenu();
    void switchToDrive(const QString& drivePath);
    QStringList getAvailableDrives();
    QString formatByteSize(qint64 bytes);  // 添加字节大小格式化方法

    // 成员变量（点云管理）
    QMap<QTreeWidgetItem*, pcl::PointCloud<pcl::PointXYZ>::Ptr> cloudMap;
    QMap<QTreeWidgetItem*, QString> filenameMap;  // 存储文件路径
    QMap<QTreeWidgetItem*, bool> visibilityMap;
    QMap<QTreeWidgetItem*, PointCloudViewer*> viewerMap; // 存储查看器窗口

    // DockWidget 初始位置记录
    QMap<QDockWidget*, Qt::DockWidgetArea> dockOriginalAreas;
    QMap<QDockWidget*, bool> dockWasFloating;

    // VTK渲染相关
    vtkSmartPointer<vtkRenderer> render;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renWin;
    vtkSmartPointer<vtkRenderWindowInteractor> interactor;
    vtkSmartPointer<vtkAxesActor> iconActor;
    vtkSmartPointer<vtkActor> actor;
    vtkSmartPointer<vtkOrientationMarkerWidget> orientationMarkerWidget;
    vtkSmartPointer<vtkAxesActor> axes;
    vtkSmartPointer<vtkCallbackCommand> m_leftBtnCallback; // 左键回调

    vtkSmartPointer<vtkPolyDataMapper> mapper1;
    vtkSmartPointer<vtkPolyDataMapper> mapper2;
    vtkSmartPointer<vtkPolyDataMapper> mapper3;
    vtkSmartPointer<vtkActor> actor1;
    vtkSmartPointer<vtkActor> actor2;
    vtkSmartPointer<vtkActor> actor3;
    vtkSmartPointer<vtkPolyData> cylinderdata1;
    vtkSmartPointer<vtkPolyData> cylinderdata2;
    vtkSmartPointer<vtkPolyData> cylinderdata3;

    vtkSmartPointer<vtkCylinderSource> cylinder1;
    vtkSmartPointer<vtkCylinderSource> cylinder2;
    vtkSmartPointer<vtkCylinderSource> cylinder3;

	// VTK操作相关成员变量（原有）
    QVBoxLayout* actionsLayout = new QVBoxLayout();
    QPushButton* addButton = new QPushButton("添加");
    QMenu* addMenu = new QMenu(this);
    QAction* add_Point_to_VTK = new QAction("添加点", this);
    QAction* add_Line_to_VTK = new QAction("添加线", this);
    QAction* add_Plane_to_VTK = new QAction("添加平面", this);
    QMenu* add_Solid_to_VTK = new QMenu("添加体", this);
    QMenu* add_Cylinder_to_VTK = new QMenu("添加柱体", this);
    QAction* add_prism_to_VTK = new QAction("添加棱柱", this);
    QAction* add_Circular_Cylinder_to_VTK = new QAction("添加圆柱体", this);
    QMenu* add_Cone_to_VTK = new QMenu("添加锥体", this);
    QAction* add_Pyramid_to_VTK = new QAction("添加棱锥", this);
    QAction* add_Circular_Cone_to_VTK = new QAction("添加圆锥体", this);
    QAction* add_Regular_Polyhedron_to_VTK = new QAction("添加正多面体", this);
    QAction* add_Sphere_to_VTK = new QAction("添加球体", this);
    QPushButton* deleteButton = new QPushButton("删除");
    QPushButton* clearButton = new QPushButton("清除所有");

    // 属性面板控件与数据
    QTreeWidget* m_propertiesTree = nullptr; // 属性列表（两列：名称、类型）
    QMap<QTreeWidgetItem*, QSharedPointer<SceneObject>> m_objectMap; // 项->对象
    QMap<vtkActor*, QTreeWidgetItem*> m_actorToItem;         // 演员->项

	// 设置操作面板
    void setupActionsDock();
	void clearAllVTKActors();
    void addPoint();
	void addLine();
	void addPlane();
	void addPrism();
	void addCircularCylinder();
    void addPyramid();
    void addCircularCone();
    void addRegularPolyhedron();
    void addSphere();
    
    void deleteElement();

	void initPropertiesDock();

    // 属性面板辅助方法
    QTreeWidgetItem* addObjectToPropertiesList(const QSharedPointer<SceneObject>& obj);
    void showElementProperties(QTreeWidgetItem* item);
    void copyElement(QTreeWidgetItem* item);
    QString generateCopyName(const QString& baseName) const;

    // 统一添加入口（基于多态对象）
    void addSceneObject(const QSharedPointer<SceneObject>& obj);

    // ====== STL 文档：接口 ======
    void newStlDocument();                 // 新建（只允许STL）
    bool saveStl();                        // 保存，如果没有路径则弹出另存为
    bool saveStlAs();                      // 另存为
    bool exportSceneToStl(const QString& filePath); // 导出当前场景到STL

    // 关于对话框
    void showAboutDialog();

public:
    // 静态VTK事件回调
    static void VtkLeftButtonPressCallback(vtkObject* caller, unsigned long eventId, void* clientData, void* callData);

    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void initRender3D();
    void initializeVTKComponents();
    void updateWindow();
    void clearWindow();
    void signalsAndSlotsConnection();
    bool isPointCloudFile(const QString &suffix);
    bool isMeshFile(const QString &suffix);
    bool isImageFile(const QString &suffix);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void adjustLayoutProportions();

    // ====== 停靠窗口特性设置 ======
    void setupDockFeatures();

    // ====== 应用样式表 ======
    void applyStyles();

    // ====== 连接信号槽 ======
    void setupConnections();

    // ====== 初始化状态 ======
    void initializeState();

    // DockWidget 管理方法
    void setupDockWidgetManagement();
    void recordDockOriginalPositions();
    void resetDockToOriginalPosition(QDockWidget* dock);

    // QSplitter 布局方法
    void setupSplitterLayout();
    void setupSplitterStyles();
    void saveSplitterState();
    void restoreSplitterState();
    void resetSplitterToDefault();

    void loadPointCloudFile(const QString &filename);
    void loadMeshFile(const QString& filename);
    void loadImageFile(const QString &filename);

    // 事件过滤器（用于图片视图交互与文件列表点击）
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    // ===== 模式与绘制工具栏 =====
    enum class WorkMode { None, Calibration, Measurement };
    enum class ShapeMode { None, Point, Line, Circle, Triangle, Square, Rectangle, RegularPolygon, OtherPolygon };

    // 计数命名
    int m_seqPoint = 0;
    int m_seqLine = 0;
    int m_seqCircle = 0;
    int m_seqPolygon = 0;

    // 形状动作
    QAction* m_actPoint = nullptr;
    QAction* m_actLine = nullptr;
    QAction* m_actCircle = nullptr;
    QAction* m_actPolygon = nullptr;
    QMenu* m_polygonMenu = nullptr;
    QAction* m_actTriangle = nullptr;
    QAction* m_actSquare = nullptr;
    QAction* m_actRectangle = nullptr;
    QAction* m_actRegularPolygon = nullptr;
    QAction* m_actOtherPolygon = nullptr;
    QActionGroup* m_shapeActionGroup = nullptr;

    // 模式菜单
    QMenu* m_modeMenu = nullptr;
    QAction* m_actCalibration = nullptr;
    QAction* m_actMeasurement = nullptr;

    // 工具栏原始动作缓存
    QList<QAction*> m_defaultToolBarActions;

    // 当前模式/形状
    WorkMode m_workMode = WorkMode::None;
    ShapeMode m_shapeMode = ShapeMode::None;

    // 标定比例（单位/像素）
    double m_unitsPerPixel = 1.0; // 默认1

    // 图片视图与标注
    QGraphicsScene* m_imageScene = nullptr;
    QGraphicsView* m_imageView = nullptr;
    QGraphicsPixmapItem* m_pixItem = nullptr;
    QList<QGraphicsItem*> m_overlayItems; // 点与编号
    QVector<QPointF> m_clickedPoints;
    int m_expectedPoints = -1; // -1表示未知，需点击首点闭合
    int m_regPolygonSides = 0; // 正多边形边数

    // 右键拖动平移支持
    bool m_panning = false;
    QPoint m_lastPanPos;

    // 工具栏与模式构建
    void setupModeMenu();
    void buildShapeToolBar();
    void restoreDefaultToolBar();
    void enterCalibrationMode();
    void enterMeasurementMode();

    // 图片装载与交互
    void openImageInGraphicsDock(const QImage& img);
    void resetImageAnnotations();
    void onImageViewClicked(const QPointF& scenePos);
    void finalizeCurrentShape();

    // OpenCV原图（RGB）存储，供边缘检测使用
    cv::Mat m_cvImage; // 8UC3, RGB order

    // 导出
    void exportObjectsToExcelCsv();

    // 边缘检测细化
    bool refineCircleWithEdges(const QPointF& p1, const QPointF& p2, const QPointF& p3, QPointF& outCenter, double& outRadiusPix);
    bool refinePolygonWithEdges(const QVector<QPointF>& approxPtsPix, QVector<QPointF>& refinedPtsPix);

    // 辅助计算
    static double distance2D(const QPointF& a, const QPointF& b) { double dx=a.x()-b.x(); double dy=a.y()-b.y(); return std::sqrt(dx*dx+dy*dy); }
    static bool computeCircleFrom3Points(const QPointF& p1, const QPointF& p2, const QPointF& p3, QPointF& center, double& radius);
};

#endif // MAINWINDOW_H
