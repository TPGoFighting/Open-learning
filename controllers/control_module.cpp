#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMenu>
#include <QTreeWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <cmath>

#include <vtkVertexGlyphFilter.h>
#include <vtkRegularPolygonSource.h>
#include <vtkLinearExtrusionFilter.h>
#include <vtkConeSource.h>
#include <vtkSphereSource.h>
#include <vtkCylinderSource.h>
#include <vtkPlaneSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkActor.h>
#include <vtkPoints.h>
#include <vtkLine.h>
#include <vtkCellArray.h>
#include <vtkPolyData.h>
#include <vtkActorCollection.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkMatrix4x4.h>
#include <vtkAppendPolyData.h>
#include <vtkSTLWriter.h>

// define PI constant
static constexpr double PI_D = 3.14159265358979323846;

// Anonymous namespace for factories to avoid header bloat
namespace {

class ISceneObjectFactory {
public:
    virtual ~ISceneObjectFactory() = default;
    virtual QString actionText() const = 0; // e.g. "添加线"
    virtual QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const = 0;
};

class PointFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加点"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加点"));
        dlg.resize(300, 120);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("点的名称:"), &dlg);
        auto* nameEdit = new QLineEdit(&dlg);
        nameEdit->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请输入点坐标:"), &dlg);
        auto* row = new QHBoxLayout();
        auto* xEdit = new QLineEdit(&dlg); xEdit->setPlaceholderText(QStringLiteral("X坐标"));
        auto* yEdit = new QLineEdit(&dlg); yEdit->setPlaceholderText(QStringLiteral("Y坐标"));
        auto* zEdit = new QLineEdit(&dlg); zEdit->setPlaceholderText(QStringLiteral("Z坐标"));
        row->addWidget(xEdit); row->addWidget(yEdit); row->addWidget(zEdit);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel);
        layout->addWidget(nameEdit);
        layout->addWidget(label);
        layout->addLayout(row);
        layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = nameEdit->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("点");
        double x = xEdit->text().toDouble();
        double y = yEdit->text().toDouble();
        double z = zEdit->text().toDouble();
        return QSharedPointer<SceneObject>(new PointObject(nm, x, y, z));
    }
};

class LineFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加线"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加线"));
        dlg.resize(360, 160);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("线的名称:"), &dlg);
        auto* nameEdit = new QLineEdit(&dlg);
        nameEdit->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* l1 = new QLabel(QStringLiteral("请输入线的起点坐标:"), &dlg);
        auto* row1 = new QHBoxLayout();
        auto* sx = new QLineEdit(&dlg); sx->setPlaceholderText(QStringLiteral("起点X坐标"));
        auto* sy = new QLineEdit(&dlg); sy->setPlaceholderText(QStringLiteral("起点Y坐标"));
        auto* sz = new QLineEdit(&dlg); sz->setPlaceholderText(QStringLiteral("起点Z坐标"));
        row1->addWidget(sx); row1->addWidget(sy); row1->addWidget(sz);
        auto* l2 = new QLabel(QStringLiteral("请输入线的终点坐标:"), &dlg);
        auto* row2 = new QHBoxLayout();
        auto* ex = new QLineEdit(&dlg); ex->setPlaceholderText(QStringLiteral("终点X坐标"));
        auto* ey = new QLineEdit(&dlg); ey->setPlaceholderText(QStringLiteral("终点Y坐标"));
        auto* ez = new QLineEdit(&dlg); ez->setPlaceholderText(QStringLiteral("终点Z坐标"));
        row2->addWidget(ex); row2->addWidget(ey); row2->addWidget(ez);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel);
        layout->addWidget(nameEdit);
        layout->addWidget(l1);
        layout->addLayout(row1);
        layout->addWidget(l2);
        layout->addLayout(row2);
        layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = nameEdit->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("线");
        return QSharedPointer<SceneObject>(new LineObject(
            nm,
            sx->text().toDouble(), sy->text().toDouble(), sz->text().toDouble(),
            ex->text().toDouble(), ey->text().toDouble(), ez->text().toDouble()
        ));
    }
};

class PlaneFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加平面"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加平面"));
        dlg.resize(360, 160);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("面的名称:"), &dlg);
        auto* nameEdit = new QLineEdit(&dlg);
        nameEdit->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* l = new QLabel(QStringLiteral("请输入平面法向量和点坐标:"), &dlg);
        auto* rowN = new QHBoxLayout();
        auto* nx = new QLineEdit(&dlg); nx->setPlaceholderText(QStringLiteral("法向量X分量"));
        auto* ny = new QLineEdit(&dlg); ny->setPlaceholderText(QStringLiteral("法向量Y分量"));
        auto* nz = new QLineEdit(&dlg); nz->setPlaceholderText(QStringLiteral("法向量Z分量"));
        rowN->addWidget(nx); rowN->addWidget(ny); rowN->addWidget(nz);
        auto* rowO = new QHBoxLayout();
        auto* ox = new QLineEdit(&dlg); ox->setPlaceholderText(QStringLiteral("点X坐标"));
        auto* oy = new QLineEdit(&dlg); oy->setPlaceholderText(QStringLiteral("点Y坐标"));
        auto* oz = new QLineEdit(&dlg); oz->setPlaceholderText(QStringLiteral("点Z坐标"));
        rowO->addWidget(ox); rowO->addWidget(oy); rowO->addWidget(oz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel);
        layout->addWidget(nameEdit);
        layout->addWidget(l);
        layout->addLayout(rowN);
        layout->addLayout(rowO);
        layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = nameEdit->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("平面");
        return QSharedPointer<SceneObject>(new PlaneObject(
            nm,
            nx->text().toDouble(), ny->text().toDouble(), nz->text().toDouble(),
            ox->text().toDouble(), oy->text().toDouble(), oz->text().toDouble()
        ));
    }
};

class PrismFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加正多棱柱"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加正多棱柱"));
        dlg.resize(420, 200);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("棱柱的名称:"), &dlg);
        auto* name = new QLineEdit(&dlg); name->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请输入棱柱的高度、边长、棱条数和中心:"), &dlg);
        auto* row1 = new QHBoxLayout();
        auto* height = new QLineEdit(&dlg); height->setPlaceholderText(QStringLiteral("高度"));
        auto* side = new QLineEdit(&dlg); side->setPlaceholderText(QStringLiteral("边长"));
        auto* sides = new QLineEdit(&dlg); sides->setPlaceholderText(QStringLiteral("棱条数(>=3)"));
        row1->addWidget(height); row1->addWidget(side); row1->addWidget(sides);
        auto* row2 = new QHBoxLayout();
        auto* cx = new QLineEdit(&dlg); cx->setPlaceholderText(QStringLiteral("中心X"));
        auto* cy = new QLineEdit(&dlg); cy->setPlaceholderText(QStringLiteral("中心Y"));
        auto* cz = new QLineEdit(&dlg); cz->setPlaceholderText(QStringLiteral("中心Z"));
        row2->addWidget(cx); row2->addWidget(cy); row2->addWidget(cz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label); layout->addLayout(row1); layout->addLayout(row2); layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        int nsides = std::max(3, sides->text().toInt());
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("正多棱柱");
        return QSharedPointer<SceneObject>(new PrismObject(nm, nsides, side->text().toDouble(), height->text().toDouble(),
                                                          cx->text().toDouble(), cy->text().toDouble(), cz->text().toDouble()));
    }
};

class CylinderFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加圆柱体"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加圆柱"));
        dlg.resize(380, 180);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("圆柱的名称:"), &dlg);
        auto* name = new QLineEdit(&dlg); name->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请输入圆柱的高度、半径和中心:"), &dlg);
        auto* row1 = new QHBoxLayout();
        auto* height = new QLineEdit(&dlg); height->setPlaceholderText(QStringLiteral("高度"));
        auto* radius = new QLineEdit(&dlg); radius->setPlaceholderText(QStringLiteral("半径"));
        row1->addWidget(height); row1->addWidget(radius);
        auto* row2 = new QHBoxLayout();
        auto* cx = new QLineEdit(&dlg); cx->setPlaceholderText(QStringLiteral("中心X"));
        auto* cy = new QLineEdit(&dlg); cy->setPlaceholderText(QStringLiteral("中心Y"));
        auto* cz = new QLineEdit(&dlg); cz->setPlaceholderText(QStringLiteral("中心Z"));
        row2->addWidget(cx); row2->addWidget(cy); row2->addWidget(cz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label); layout->addLayout(row1); layout->addLayout(row2); layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("圆柱");
        return QSharedPointer<SceneObject>(new CylinderObject(nm, height->text().toDouble(), radius->text().toDouble(),
                                                              cx->text().toDouble(), cy->text().toDouble(), cz->text().toDouble()));
    }
};

class PyramidFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加正多棱锥"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加正多棱锥"));
        dlg.resize(420, 200);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("棱锥的名称:"), &dlg);
        auto* name = new QLineEdit(&dlg); name->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请输入棱锥的高度、边长、棱条数和中心:"), &dlg);
        auto* row1 = new QHBoxLayout();
        auto* height = new QLineEdit(&dlg); height->setPlaceholderText(QStringLiteral("高度"));
        auto* side = new QLineEdit(&dlg); side->setPlaceholderText(QStringLiteral("边长"));
        auto* sides = new QLineEdit(&dlg); sides->setPlaceholderText(QStringLiteral("棱条数(>=3)"));
        row1->addWidget(height); row1->addWidget(side); row1->addWidget(sides);
        auto* row2 = new QHBoxLayout();
        auto* cx = new QLineEdit(&dlg); cx->setPlaceholderText(QStringLiteral("中心X"));
        auto* cy = new QLineEdit(&dlg); cy->setPlaceholderText(QStringLiteral("中心Y"));
        auto* cz = new QLineEdit(&dlg); cz->setPlaceholderText(QStringLiteral("中心Z"));
        row2->addWidget(cx); row2->addWidget(cy); row2->addWidget(cz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label); layout->addLayout(row1); layout->addLayout(row2); layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        int nsides = std::max(3, sides->text().toInt());
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("正多棱锥");
        return QSharedPointer<SceneObject>(new PyramidObject(nm, nsides, side->text().toDouble(), height->text().toDouble(),
                                                             cx->text().toDouble(), cy->text().toDouble(), cz->text().toDouble()));
    }
};

class CircularConeFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加圆锥体"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加圆锥体"));
        dlg.resize(380, 180);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("圆锥的名称:"), &dlg);
        auto* name = new QLineEdit(&dlg); name->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请输入圆锥的高度、半径和中心:"), &dlg);
        auto* row1 = new QHBoxLayout();
        auto* height = new QLineEdit(&dlg); height->setPlaceholderText(QStringLiteral("高度"));
        auto* radius = new QLineEdit(&dlg); radius->setPlaceholderText(QStringLiteral("半径"));
        row1->addWidget(height); row1->addWidget(radius);
        auto* row2 = new QHBoxLayout();
        auto* cx = new QLineEdit(&dlg); cx->setPlaceholderText(QStringLiteral("中心X"));
        auto* cy = new QLineEdit(&dlg); cy->setPlaceholderText(QStringLiteral("中心Y"));
        auto* cz = new QLineEdit(&dlg); cz->setPlaceholderText(QStringLiteral("中心Z"));
        row2->addWidget(cx); row2->addWidget(cy); row2->addWidget(cz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label); layout->addLayout(row1); layout->addLayout(row2); layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("圆锥体");
        return QSharedPointer<SceneObject>(new CircularConeObject(nm, height->text().toDouble(), radius->text().toDouble(),
                                                                  cx->text().toDouble(), cy->text().toDouble(), cz->text().toDouble()));
    }
};

class RegularPolyhedronFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加正多面体"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加正多面体"));
        dlg.resize(420, 200);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("多面体名称:"), &dlg);
        auto* name = new QLineEdit(&dlg); name->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请选择类型并输入边长与中心:"), &dlg);
        auto* row1 = new QHBoxLayout();
        auto* typeCombo = new QComboBox(&dlg);
        typeCombo->addItems({QStringLiteral("四面体"), QStringLiteral("六面体"), QStringLiteral("八面体"), QStringLiteral("十二面体"), QStringLiteral("二十面体")});
        auto* edge = new QLineEdit(&dlg); edge->setPlaceholderText(QStringLiteral("边长"));
        row1->addWidget(typeCombo); row1->addWidget(edge);
        auto* row2 = new QHBoxLayout();
        auto* cx = new QLineEdit(&dlg); cx->setPlaceholderText(QStringLiteral("中心X"));
        auto* cy = new QLineEdit(&dlg); cy->setPlaceholderText(QStringLiteral("中心Y"));
        auto* cz = new QLineEdit(&dlg); cz->setPlaceholderText(QStringLiteral("中心Z"));
        row2->addWidget(cx); row2->addWidget(cy); row2->addWidget(cz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label); layout->addLayout(row1); layout->addLayout(row2); layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("正多面体");
        return QSharedPointer<SceneObject>(new RegularPolyhedronObject(nm, typeCombo->currentText(), edge->text().toDouble(),
                                                                       cx->text().toDouble(), cy->text().toDouble(), cz->text().toDouble()));
    }
};

class SphereFactory : public ISceneObjectFactory {
public:
    QString actionText() const override { return QStringLiteral("添加球体"); }
    QSharedPointer<SceneObject> create(QWidget* parent, vtkRenderer* renderer, vtkRenderWindow* renWin) const override {
        Q_UNUSED(renderer);
        Q_UNUSED(renWin);
        QDialog dlg(parent);
        dlg.setWindowTitle(QStringLiteral("添加球体"));
        dlg.resize(360, 160);
        auto* layout = new QVBoxLayout(&dlg);
        auto* nameLabel = new QLabel(QStringLiteral("球体名称:"), &dlg);
        auto* name = new QLineEdit(&dlg); name->setPlaceholderText(QStringLiteral("请输入名称"));
        auto* label = new QLabel(QStringLiteral("请输入半径和中心:"), &dlg);
        auto* rrow = new QHBoxLayout();
        auto* radius = new QLineEdit(&dlg); radius->setPlaceholderText(QStringLiteral("半径"));
        rrow->addWidget(radius);
        auto* row2 = new QHBoxLayout();
        auto* cx = new QLineEdit(&dlg); cx->setPlaceholderText(QStringLiteral("中心X"));
        auto* cy = new QLineEdit(&dlg); cy->setPlaceholderText(QStringLiteral("中心Y"));
        auto* cz = new QLineEdit(&dlg); cz->setPlaceholderText(QStringLiteral("中心Z"));
        row2->addWidget(cx); row2->addWidget(cy); row2->addWidget(cz);
        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label); layout->addLayout(rrow); layout->addLayout(row2); layout->addWidget(btns);
        QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted) return nullptr;
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("球体");
        return QSharedPointer<SceneObject>(new SphereObject(nm, radius->text().toDouble(),
                                                            cx->text().toDouble(), cy->text().toDouble(), cz->text().toDouble()));
    }
};

} // namespace

void MainWindow::setupActionsDock()
{
    // 添加布局
    QVBoxLayout* actionsLayout = new QVBoxLayout();

    // vtk添加按钮所需变量
    QPushButton* addButton = new QPushButton("添加");
    QMenu* addMenu = new QMenu(this);

    // Build sub-menus structure
    QMenu* add_Solid_to_VTK = new QMenu("添加体", this);
    QMenu* add_Cylinder_to_VTK = new QMenu("添加柱体", this);
    QMenu* add_Cone_to_VTK = new QMenu("添加锥体", this);

    // Factories
    auto pointFactory = std::make_shared<PointFactory>();
    auto lineFactory = std::make_shared<LineFactory>();
    auto planeFactory = std::make_shared<PlaneFactory>();
    auto prismFactory = std::make_shared<PrismFactory>();
    auto cylinderFactory = std::make_shared<CylinderFactory>();
    auto pyramidFactory = std::make_shared<PyramidFactory>();
    auto circularConeFactory = std::make_shared<CircularConeFactory>();
    auto regularPolyhedronFactory = std::make_shared<RegularPolyhedronFactory>();
    auto sphereFactory = std::make_shared<SphereFactory>();

    // Create actions from factories and connect to a single add method
    auto addActionForFactory = [this](QMenu* menu, const std::shared_ptr<ISceneObjectFactory>& factory) {
        QAction* act = new QAction(factory->actionText(), menu);
        QObject::connect(act, &QAction::triggered, this, [this, factory]() {
            if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); return; }
            auto obj = factory->create(this, render, renWin);
            if (obj) {
                addSceneObject(obj);
            }
        });
        menu->addAction(act);
        return act;
    };

    // Top-level primitive creators
    addActionForFactory(addMenu, pointFactory);
    addActionForFactory(addMenu, lineFactory);
    addActionForFactory(addMenu, planeFactory);

    // Solids
    addActionForFactory(add_Cylinder_to_VTK, prismFactory);
    addActionForFactory(add_Cylinder_to_VTK, cylinderFactory);

    addActionForFactory(add_Cone_to_VTK, pyramidFactory);
    addActionForFactory(add_Cone_to_VTK, circularConeFactory);

    add_Solid_to_VTK->addMenu(add_Cylinder_to_VTK);
    add_Solid_to_VTK->addMenu(add_Cone_to_VTK);
    addActionForFactory(add_Solid_to_VTK, regularPolyhedronFactory);
    addActionForFactory(add_Solid_to_VTK, sphereFactory);

    // Compose final menu
    addMenu->addMenu(add_Solid_to_VTK);

    QPushButton* deleteButton = new QPushButton("删除");
    QPushButton* clearButton = new QPushButton("清除所有");

    actionsLayout->addWidget(addButton);
    actionsLayout->addWidget(deleteButton);
    actionsLayout->addWidget(clearButton);

    addButton->setMenu(addMenu);
    ui->actionsWidget->setLayout(actionsLayout);

    QObject::connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteElement(); });
    QObject::connect(clearButton, &QPushButton::clicked, this, [this]() { clearAllVTKActors(); });

    // Ensure axes at origin
    if (render && !axes) {
        axes = vtkSmartPointer<vtkAxesActor>::New();
        axes->SetTotalLength(50.0, 50.0, 50.0);
        render->AddActor(axes);
        if (renWin) renWin->Render();
    }
}

void MainWindow::initPropertiesDock()
{
    // 在属性Dock中创建一个两列的树列表：名称、类型
    QWidget* container = ui->properties;
    if (!container) return;

    // 清理旧布局
    if (container->layout()) {
        QLayoutItem* it;
        while ((it = container->layout()->takeAt(0)) != nullptr) {
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        delete container->layout();
    }

    QVBoxLayout* l = new QVBoxLayout(container);
    m_propertiesTree = new QTreeWidget(container);
    m_propertiesTree->setColumnCount(2);
    m_propertiesTree->setHeaderLabels({"名称", "类型"});
    m_propertiesTree->header()->setStretchLastSection(true);
    m_propertiesTree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_propertiesTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    l->addWidget(m_propertiesTree);
    container->setLayout(l);

    connect(m_propertiesTree, &QTreeWidget::customContextMenuRequested,
            this, &MainWindow::onPropertiesContextMenuRequested);
}

QTreeWidgetItem* MainWindow::addObjectToPropertiesList(const QSharedPointer<SceneObject>& obj)
{
    if (!m_propertiesTree) initPropertiesDock();
    if (!m_propertiesTree || !obj) return nullptr;

    auto* item = new QTreeWidgetItem(m_propertiesTree);
    item->setText(0, obj->name());
    item->setText(1, obj->typeText());

    vtkSmartPointer<vtkActor> a = obj->actor();
    m_objectMap.insert(item, obj);
    if (a) m_actorToItem.insert(a.GetPointer(), item);

    m_propertiesTree->addTopLevelItem(item);
    m_propertiesTree->setCurrentItem(item);
    return item;
}

void MainWindow::onPropertiesContextMenuRequested(const QPoint &pos)
{
    if (!m_propertiesTree) return;
    QTreeWidgetItem* item = m_propertiesTree->itemAt(pos);

    QMenu menu(this);
    if (!item) {
        // 空白区域：排序方式
        QMenu* sortMenu = menu.addMenu("排序方式");
        QAction* sortByName = sortMenu->addAction("按名称");
        QAction* sortByType = sortMenu->addAction("按类型");
        connect(sortByName, &QAction::triggered, this, [this]() {
            m_propertiesTree->sortItems(0, Qt::AscendingOrder);
        });
        connect(sortByType, &QAction::triggered, this, [this]() {
            m_propertiesTree->sortItems(1, Qt::AscendingOrder);
        });
    } else {
        QAction* copyAct = menu.addAction("复制");
        QAction* delAct = menu.addAction("删除");
        QAction* propAct = menu.addAction("属性");
        connect(copyAct, &QAction::triggered, this, [this, item]() {
            copyElement(item);
        });
        connect(delAct, &QAction::triggered, this, [this]() {
            deleteElement();
        });
        connect(propAct, &QAction::triggered, this, [this, item]() {
            showElementProperties(item);
        });
    }

    menu.exec(m_propertiesTree->viewport()->mapToGlobal(pos));
}

void MainWindow::showElementProperties(QTreeWidgetItem* item)
{
    if (!item || !m_objectMap.contains(item)) return;
    QSharedPointer<SceneObject> obj = m_objectMap.value(item);

    QDialog dlg(this);
    dlg.setWindowTitle(QString("属性 - %1").arg(obj->name()));
    dlg.resize(420, 300);
    QVBoxLayout* v = new QVBoxLayout(&dlg);
    QTreeWidget* tw = new QTreeWidget(&dlg);
    tw->setColumnCount(2);
    tw->setHeaderLabels({"属性", "值"});
    tw->header()->setStretchLastSection(true);

    obj->fillProperties(tw);

    v->addWidget(tw);
    dlg.exec();
}

QString MainWindow::generateCopyName(const QString& baseName) const
{
    // 查找现有以 baseName 或 baseName_# 的数量，返回下一个序号
    int maxIndex = 1;
    const int count = m_propertiesTree ? m_propertiesTree->topLevelItemCount() : 0;
    for (int i = 0; i < count; ++i) {
        QTreeWidgetItem* it = m_propertiesTree->topLevelItem(i);
        QString n = it->text(0);
        if (n == baseName) {
            maxIndex = std::max(maxIndex, 2);
        } else if (n.startsWith(baseName + "_")) {
            bool ok = false;
            int idx = n.mid(baseName.size() + 1).toInt(&ok);
            if (ok) maxIndex = std::max(maxIndex, idx + 1);
        }
    }
    if (maxIndex == 1) return baseName + "_2";
    return baseName + "_" + QString::number(maxIndex);
}

void MainWindow::copyElement(QTreeWidgetItem* item)
{
    if (!item || !m_objectMap.contains(item)) return;
    const QSharedPointer<SceneObject> obj = m_objectMap.value(item);
    QString newName = generateCopyName(obj->name());

    QSharedPointer<SceneObject> newObj = obj->clone();
    newObj->setName(newName);
    vtkSmartPointer<vtkActor> newActor = newObj->actor();
    if (!newActor) return;

    render->AddActor(newActor);

    auto* newItem = addObjectToPropertiesList(newObj);
    Q_UNUSED(newItem);

    render->ResetCamera();
    if (renWin) renWin->Render();
    updateWindow();
}

void MainWindow::addPoint()
{
    QDialog* pointDialog = new QDialog(this);
    pointDialog->setWindowTitle("添加点");
    pointDialog->resize(300, 100);
    QLabel* nameLabel = new QLabel("点的名称:", pointDialog);
    QLineEdit* name = new QLineEdit(pointDialog);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入点坐标:", pointDialog);
    QLineEdit* xInput = new QLineEdit(pointDialog);
    QLineEdit* yInput = new QLineEdit(pointDialog);
    QLineEdit* zInput = new QLineEdit(pointDialog);
    QPushButton* addButton = new QPushButton("添加", pointDialog);
    QPushButton* cancelButton = new QPushButton("取消", pointDialog);
    QVBoxLayout* layout = new QVBoxLayout(pointDialog);
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label);
    QHBoxLayout* inputLayout = new QHBoxLayout();
    inputLayout->addWidget(xInput);
    xInput->setPlaceholderText("X坐标");
    inputLayout->addWidget(yInput);
    yInput->setPlaceholderText("Y坐标");
    inputLayout->addWidget(zInput);
    zInput->setPlaceholderText("Z坐标");
    layout->addLayout(inputLayout);
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(cancelButton);
    layout->addLayout(buttonLayout);
    nameLabel->setAlignment(Qt::AlignLeft);
    label->setAlignment(Qt::AlignLeft);
    buttonLayout->setAlignment(Qt::AlignRight);

    connect(cancelButton, &QPushButton::clicked, pointDialog, &QDialog::reject);

    connect(addButton, &QPushButton::clicked, this, [this, xInput, yInput, zInput, name, pointDialog]() {
        if (!render || !renWin) {
            QMessageBox::warning(this, "错误", "VTK渲染器未初始化");
            pointDialog->reject();
            return;
        }

        double x = xInput->text().toDouble();
        double y = yInput->text().toDouble();
        double z = zInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "点";
        auto obj = QSharedPointer<SceneObject>(new PointObject(nm, x, y, z));
        render->AddActor(obj->actor());
        render->ResetCamera();
        renWin->Render();
        pointDialog->accept();
        updateWindow();

        addObjectToPropertiesList(obj);
    });
    pointDialog->exec();
    pointDialog->deleteLater();
}

void MainWindow::addLine()
{
    QDialog* lineDialog = new QDialog(this);
    lineDialog->setWindowTitle("添加线");
    lineDialog->resize(300, 100);
    QLabel* nameLabel = new QLabel("线的名称:", lineDialog);
    QLineEdit* name = new QLineEdit(lineDialog);
    name->setPlaceholderText("请输入名称");
    QLabel* label1 = new QLabel("请输入线的起点坐标:", lineDialog);
    QLabel* label2 = new QLabel("请输入线的终点坐标:", lineDialog);
    QLineEdit* startXInput = new QLineEdit(lineDialog);
    QLineEdit* startYInput = new QLineEdit(lineDialog);
    QLineEdit* startZInput = new QLineEdit(lineDialog);
    QLineEdit* endXInput = new QLineEdit(lineDialog);
    QLineEdit* endYInput = new QLineEdit(lineDialog);
    QLineEdit* endZInput = new QLineEdit(lineDialog);
    QPushButton* addButton = new QPushButton("添加", lineDialog);
    QPushButton* cancelButton = new QPushButton("取消", lineDialog);
    QVBoxLayout* layout = new QVBoxLayout(lineDialog);
    QHBoxLayout* startLayout = new QHBoxLayout();
    QHBoxLayout* endLayout = new QHBoxLayout();
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label1);
    startLayout->addWidget(startXInput);
    startXInput->setPlaceholderText("起点X坐标");
    startLayout->addWidget(startYInput);
    startYInput->setPlaceholderText("起点Y坐标");
    startLayout->addWidget(startZInput);
    startZInput->setPlaceholderText("起点Z坐标");
    layout->addLayout(startLayout);
    layout->addWidget(label2);
    endLayout->addWidget(endXInput);
    endXInput->setPlaceholderText("终点X坐标");
    endLayout->addWidget(endYInput);
    endYInput->setPlaceholderText("终点Y坐标");
    endLayout->addWidget(endZInput);
    endZInput->setPlaceholderText("终点Z坐标");
    layout->addLayout(endLayout);
    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(cancelButton);
    layout->addLayout(buttonLayout);
    nameLabel->setAlignment(Qt::AlignLeft);
    label1->setAlignment(Qt::AlignLeft);
    label2->setAlignment(Qt::AlignLeft);
    buttonLayout->setAlignment(Qt::AlignRight);
    connect(cancelButton, &QPushButton::clicked, lineDialog, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, startXInput, startYInput, startZInput, endXInput, endYInput, endZInput, name, lineDialog]() {
        if (!render || !renWin) {
            QMessageBox::warning(this, "错误", "VTK渲染器未初始化");
            lineDialog->reject();
            return;
        }
        double startX = startXInput->text().toDouble();
        double startY = startYInput->text().toDouble();
        double startZ = startZInput->text().toDouble();
        double endX = endXInput->text().toDouble();
        double endY = endYInput->text().toDouble();
        double endZ = endZInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "线";
        auto obj = QSharedPointer<SceneObject>(new LineObject(nm, startX, startY, startZ, endX, endY, endZ));
        render->AddActor(obj->actor());
        render->ResetCamera();
        renWin->Render();
        lineDialog->accept();
        updateWindow();
        addObjectToPropertiesList(obj);
    });
    lineDialog->exec();
    lineDialog->deleteLater();
}

void MainWindow::addPlane()
{
    QDialog* planeDialog = new QDialog(this);
    planeDialog->setWindowTitle("添加平面");
    planeDialog->resize(300, 100);
    QLabel* nameLabel = new QLabel("面的名称:", planeDialog);
    QLineEdit* name = new QLineEdit(planeDialog);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入平面法向量和点坐标:", planeDialog);
    QLineEdit* normalXInput = new QLineEdit(planeDialog);
    QLineEdit* normalYInput = new QLineEdit(planeDialog);
    QLineEdit* normalZInput = new QLineEdit(planeDialog);
    QLineEdit* pointXInput = new QLineEdit(planeDialog);
    QLineEdit* pointYInput = new QLineEdit(planeDialog);
    QLineEdit* pointZInput = new QLineEdit(planeDialog);
    QPushButton* addButton = new QPushButton("添加", planeDialog);
    QPushButton* cancelButton = new QPushButton("取消", planeDialog);
    QVBoxLayout* layout = new QVBoxLayout(planeDialog);
    QHBoxLayout* normalLayout = new QHBoxLayout();
    QHBoxLayout* pointLayout = new QHBoxLayout();
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label);
    normalLayout->addWidget(normalXInput);
    normalXInput->setPlaceholderText("法向量X分量");
    normalLayout->addWidget(normalYInput);
    normalYInput->setPlaceholderText("法向量Y分量");
    normalLayout->addWidget(normalZInput);
    normalZInput->setPlaceholderText("法向量Z分量");
    layout->addLayout(normalLayout);
    pointLayout->addWidget(pointXInput);
    pointXInput->setPlaceholderText("点X坐标");
    pointLayout->addWidget(pointYInput);
    pointYInput->setPlaceholderText("点Y坐标");
    pointLayout->addWidget(pointZInput);
    pointZInput->setPlaceholderText("点Z坐标");
    layout->addLayout(pointLayout);
    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(cancelButton);
    layout->addLayout(buttonLayout);
    nameLabel->setAlignment(Qt::AlignLeft);
    label->setAlignment(Qt::AlignLeft);
    buttonLayout->setAlignment(Qt::AlignRight);
    connect(cancelButton, &QPushButton::clicked, planeDialog, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, normalXInput, normalYInput, normalZInput, pointXInput, pointYInput, pointZInput, name, planeDialog]() {
        if (!render || !renWin) {
            QMessageBox::warning(this, "错误", "VTK渲染器未初始化");
            planeDialog->reject();
            return;
        }
        double normalX = normalXInput->text().toDouble();
        double normalY = normalYInput->text().toDouble();
        double normalZ = normalZInput->text().toDouble();
        double pointX = pointXInput->text().toDouble();
        double pointY = pointYInput->text().toDouble();
        double pointZ = pointZInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "平面";
        auto obj = QSharedPointer<SceneObject>(new PlaneObject(nm, normalX, normalY, normalZ, pointX, pointY, pointZ));
        render->AddActor(obj->actor());
        render->ResetCamera();
        renWin->Render();
        planeDialog->accept();
        updateWindow();
        addObjectToPropertiesList(obj);
    });
    planeDialog->exec();
    planeDialog->deleteLater();
}

void MainWindow::addPrism() //还要补上坐标
{
    QDialog* prismDialog = new QDialog(this);
    prismDialog->setWindowTitle("添加正多棱柱");
    prismDialog->resize(420, 200);
    QLabel* nameLabel = new QLabel("棱柱的名称:", prismDialog);
    QLineEdit* name = new QLineEdit(prismDialog);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入棱柱的高度、边长、棱条数和中心:", prismDialog);
    QLineEdit* heightInput = new QLineEdit(prismDialog);
    QLineEdit* sideInput = new QLineEdit(prismDialog);
    QLineEdit* sidesInput = new QLineEdit(prismDialog);
    QLineEdit* cxInput = new QLineEdit(prismDialog);
    QLineEdit* cyInput = new QLineEdit(prismDialog);
    QLineEdit* czInput = new QLineEdit(prismDialog);
    heightInput->setPlaceholderText("高度");
    sideInput->setPlaceholderText("边长");
    sidesInput->setPlaceholderText("棱条数(>=3)");
    cxInput->setPlaceholderText("中心X");
    cyInput->setPlaceholderText("中心Y");
    czInput->setPlaceholderText("中心Z");
    QPushButton* addButton = new QPushButton("添加", prismDialog);
    QPushButton* cancelButton = new QPushButton("取消", prismDialog);

    QVBoxLayout* layout = new QVBoxLayout(prismDialog);
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label);
    QHBoxLayout* inputLayout = new QHBoxLayout();
    inputLayout->addWidget(heightInput);
    inputLayout->addWidget(sideInput);
    inputLayout->addWidget(sidesInput);
    layout->addLayout(inputLayout);
    QHBoxLayout* centerLayout = new QHBoxLayout();
    centerLayout->addWidget(cxInput);
    centerLayout->addWidget(cyInput);
    centerLayout->addWidget(czInput);
    layout->addLayout(centerLayout);
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(cancelButton);
    layout->addLayout(buttonLayout);

    connect(cancelButton, &QPushButton::clicked, prismDialog, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, name, heightInput, sideInput, sidesInput, cxInput, cyInput, czInput, prismDialog]() {
        if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); prismDialog->reject(); return; }
        double height = heightInput->text().toDouble();
        double side = sideInput->text().toDouble();
        int sides = sidesInput->text().toInt();
        if (sides < 3) sides = 3;
        double cx = cxInput->text().toDouble();
        double cy = cyInput->text().toDouble();
        double cz = czInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "正多棱柱";
        auto obj = QSharedPointer<SceneObject>(new PrismObject(nm, sides, side, height, cx, cy, cz));
        render->AddActor(obj->actor());
        render->ResetCamera();
        renWin->Render();
        prismDialog->accept();
        updateWindow();
        addObjectToPropertiesList(obj);
    });

    prismDialog->exec();
    prismDialog->deleteLater();
}

void MainWindow::addCircularCylinder()
{
    QDialog* dlg = new QDialog(this);
    dlg->setWindowTitle("添加圆柱");
    dlg->resize(380, 180);
    QLabel* nameLabel = new QLabel("圆柱的名称:", dlg);
    QLineEdit* name = new QLineEdit(dlg);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入圆柱的高度、半径和中心:", dlg);
    QLineEdit* heightInput = new QLineEdit(dlg);
    QLineEdit* radiusInput = new QLineEdit(dlg);
    QLineEdit* cxInput = new QLineEdit(dlg);
    QLineEdit* cyInput = new QLineEdit(dlg);
    QLineEdit* czInput = new QLineEdit(dlg);
    heightInput->setPlaceholderText("高度");
    radiusInput->setPlaceholderText("半径");
    cxInput->setPlaceholderText("中心X");
    cyInput->setPlaceholderText("中心Y");
    czInput->setPlaceholderText("中心Z");
    QPushButton* addButton = new QPushButton("添加", dlg);
    QPushButton* cancelButton = new QPushButton("取消", dlg);

    QVBoxLayout* layout = new QVBoxLayout(dlg);
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label);
    QHBoxLayout* inputs = new QHBoxLayout();
    inputs->addWidget(heightInput);
    inputs->addWidget(radiusInput);
    layout->addLayout(inputs);
    QHBoxLayout* centerLayout = new QHBoxLayout();
    centerLayout->addWidget(cxInput);
    centerLayout->addWidget(cyInput);
    centerLayout->addWidget(czInput);
    layout->addLayout(centerLayout);
    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->addWidget(addButton);
    buttons->addWidget(cancelButton);
    layout->addLayout(buttons);

    connect(cancelButton, &QPushButton::clicked, dlg, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, name, heightInput, radiusInput, cxInput, cyInput, czInput, dlg]() {
        if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); dlg->reject(); return; }
        double height = heightInput->text().toDouble();
        double radius = radiusInput->text().toDouble();
        double cx = cxInput->text().toDouble();
        double cy = cyInput->text().toDouble();
        double cz = czInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "圆柱";
        auto obj = QSharedPointer<SceneObject>(new CylinderObject(nm, height, radius, cx, cy, cz));
        render->AddActor(obj->actor());
        render->ResetCamera();
        renWin->Render();
        dlg->accept();
        updateWindow();
        addObjectToPropertiesList(obj);
    });

    dlg->exec();
    dlg->deleteLater();
}

void MainWindow::addPyramid()//三个属性：高度、边长和棱条数
{
    QDialog* dlg = new QDialog(this);
    dlg->setWindowTitle("添加正多棱锥");
    dlg->resize(420, 200);
    QLabel* nameLabel = new QLabel("棱锥的名称:", dlg);
    QLineEdit* name = new QLineEdit(dlg);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入棱锥的高度、边长、棱条数和中心:", dlg);
    QLineEdit* heightInput = new QLineEdit(dlg);
    QLineEdit* sideInput = new QLineEdit(dlg);
    QLineEdit* sidesInput = new QLineEdit(dlg);
    QLineEdit* cxInput = new QLineEdit(dlg);
    QLineEdit* cyInput = new QLineEdit(dlg);
    QLineEdit* czInput = new QLineEdit(dlg);
    heightInput->setPlaceholderText("高度");
    sideInput->setPlaceholderText("边长");
    sidesInput->setPlaceholderText("棱条数(>=3)");
    cxInput->setPlaceholderText("中心X");
    cyInput->setPlaceholderText("中心Y");
    czInput->setPlaceholderText("中心Z");
    QPushButton* addButton = new QPushButton("添加", dlg);
    QPushButton* cancelButton = new QPushButton("取消", dlg);

    QVBoxLayout* layout = new QVBoxLayout(dlg);
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label);
    QHBoxLayout* inputs = new QHBoxLayout();
    inputs->addWidget(heightInput);
    inputs->addWidget(sideInput);
    inputs->addWidget(sidesInput);
    layout->addLayout(inputs);
    QHBoxLayout* centerLayout = new QHBoxLayout();
    centerLayout->addWidget(cxInput);
    centerLayout->addWidget(cyInput);
    centerLayout->addWidget(czInput);
    layout->addLayout(centerLayout);
    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->addWidget(addButton);
    buttons->addWidget(cancelButton);
    layout->addLayout(buttons);

    connect(cancelButton, &QPushButton::clicked, dlg, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, name, heightInput, sideInput, sidesInput, cxInput, cyInput, czInput, dlg]() {
        if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); dlg->reject(); return; }
        double height = heightInput->text().toDouble();
        double side = sideInput->text().toDouble();
        int sides = sidesInput->text().toInt();
        if (sides < 3) sides = 3;
        double cx = cxInput->text().toDouble();
        double cy = cyInput->text().toDouble();
        double cz = czInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "正多棱锥";
        auto obj = QSharedPointer<SceneObject>(new PyramidObject(nm, sides, side, height, cx, cy, cz));
        render->AddActor(obj->actor());
        render->ResetCamera();
        renWin->Render();
        dlg->accept();
        updateWindow();
        addObjectToPropertiesList(obj);
    });

    dlg->exec();
    dlg->deleteLater();
}

void MainWindow::addCircularCone()//两个属性：高度和半径
{
    QDialog* dlg = new QDialog(this);
    dlg->setWindowTitle("添加圆锥体");
    dlg->resize(380, 180);
    QLabel* nameLabel = new QLabel("圆锥的名称:", dlg);
    QLineEdit* name = new QLineEdit(dlg);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入圆锥的高度、半径和中心:", dlg);
    QLineEdit* heightInput = new QLineEdit(dlg);
    QLineEdit* radiusInput = new QLineEdit(dlg);
    QLineEdit* cxInput = new QLineEdit(dlg);
    QLineEdit* cyInput = new QLineEdit(dlg);
    QLineEdit* czInput = new QLineEdit(dlg);
    heightInput->setPlaceholderText("高度");
    radiusInput->setPlaceholderText("半径");
    cxInput->setPlaceholderText("中心X");
    cyInput->setPlaceholderText("中心Y");
    czInput->setPlaceholderText("中心Z");
    QPushButton* addButton = new QPushButton("添加", dlg);
    QPushButton* cancelButton = new QPushButton("取消", dlg);

    QVBoxLayout* layout = new QVBoxLayout(dlg);
    layout->addWidget(nameLabel);
    layout->addWidget(name);
    layout->addWidget(label);
    QHBoxLayout* inputs = new QHBoxLayout();
    inputs->addWidget(heightInput);
    inputs->addWidget(radiusInput);
    layout->addLayout(inputs);
    QHBoxLayout* centerLayout = new QHBoxLayout();
    centerLayout->addWidget(cxInput);
    centerLayout->addWidget(cyInput);
    centerLayout->addWidget(czInput);
    layout->addLayout(centerLayout);
    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->addWidget(addButton);
    buttons->addWidget(cancelButton);
    layout->addLayout(buttons);

    connect(cancelButton, &QPushButton::clicked, dlg, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, name, heightInput, radiusInput, cxInput, cyInput, czInput, dlg]() {
        if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); dlg->reject(); return; }
        double height = heightInput->text().toDouble();
        double radius = radiusInput->text().toDouble();
        double cx = cxInput->text().toDouble();
        double cy = cyInput->text().toDouble();
        double cz = czInput->text().toDouble();
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "圆锥体";
        auto obj = QSharedPointer<SceneObject>(new CircularConeObject(nm, height, radius, cx, cy, cz));
        render->AddActor(obj->actor());
        render->ResetCamera(); if (renWin) renWin->Render(); dlg->accept(); updateWindow();
        addObjectToPropertiesList(obj);
    });

    dlg->exec();
    dlg->deleteLater();
}

void MainWindow::addRegularPolyhedron()//两个属性：正几面体和边长长度
{
    QDialog* dlg = new QDialog(this);
    dlg->setWindowTitle("添加正多面体");
    dlg->resize(420, 200);
    QLabel* nameLabel = new QLabel("多面体名称:", dlg);
    QLineEdit* name = new QLineEdit(dlg);
    name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请选择类型并输入边长与中心:", dlg);
    QComboBox* typeCombo = new QComboBox(dlg);
    typeCombo->addItems({"四面体", "六面体", "八面体", "十二面体", "二十面体"});
    QLineEdit* edgeInput = new QLineEdit(dlg); edgeInput->setPlaceholderText("边长");
    QLineEdit* cxInput = new QLineEdit(dlg); cxInput->setPlaceholderText("中心X");
    QLineEdit* cyInput = new QLineEdit(dlg); cyInput->setPlaceholderText("中心Y");
    QLineEdit* czInput = new QLineEdit(dlg); czInput->setPlaceholderText("中心Z");
    QPushButton* addButton = new QPushButton("添加",dlg);
    QPushButton* cancelButton = new QPushButton("取消", dlg);

    QVBoxLayout* layout = new QVBoxLayout(dlg);
    layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label);
    QHBoxLayout* inputs = new QHBoxLayout(); inputs->addWidget(typeCombo); inputs->addWidget(edgeInput); layout->addLayout(inputs);
    QHBoxLayout* centerLayout = new QHBoxLayout(); centerLayout->addWidget(cxInput); centerLayout->addWidget(cyInput); centerLayout->addWidget(czInput); layout->addLayout(centerLayout);
    QHBoxLayout* buttons = new QHBoxLayout(); buttons->addWidget(addButton); buttons->addWidget(cancelButton); layout->addLayout(buttons);

    connect(cancelButton, &QPushButton::clicked, dlg, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, name, typeCombo, edgeInput, cxInput, cyInput, czInput, dlg]() {
        if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); dlg->reject(); return; }
        QString polyType = typeCombo->currentText();
        double edge = edgeInput->text().toDouble();
        double cx = cxInput->text().toDouble();
        double cy = cyInput->text().toDouble();
        double cz = czInput->text().toDouble();

        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = QStringLiteral("正多面体");
        auto obj = QSharedPointer<SceneObject>(new RegularPolyhedronObject(nm, polyType, edge, cx, cy, cz));
        render->AddActor(obj->actor()); render->ResetCamera(); if (renWin) renWin->Render(); dlg->accept(); updateWindow();
        addObjectToPropertiesList(obj);
    });

    dlg->exec();
    dlg->deleteLater();
}

void MainWindow::addSphere()//一个属性：
{
    QDialog* dlg = new QDialog(this);
    dlg->setWindowTitle("添加球体");
    dlg->resize(360, 160);
    QLabel* nameLabel = new QLabel("球体名称:", dlg);
    QLineEdit* name = new QLineEdit(dlg); name->setPlaceholderText("请输入名称");
    QLabel* label = new QLabel("请输入半径和中心:", dlg);
    QLineEdit* radiusInput = new QLineEdit(dlg); radiusInput->setPlaceholderText("半径");
    QLineEdit* cxInput = new QLineEdit(dlg); cxInput->setPlaceholderText("中心X");
    QLineEdit* cyInput = new QLineEdit(dlg); cyInput->setPlaceholderText("中心Y");
    QLineEdit* czInput = new QLineEdit(dlg); czInput->setPlaceholderText("中心Z");
    QPushButton* addButton = new QPushButton("添加", dlg);
    QPushButton* cancelButton = new QPushButton("取消", dlg);

    QVBoxLayout* layout = new QVBoxLayout(dlg);
    layout->addWidget(nameLabel); layout->addWidget(name); layout->addWidget(label);
    QHBoxLayout* rrow = new QHBoxLayout(); rrow->addWidget(radiusInput); layout->addLayout(rrow);
    QHBoxLayout* centerLayout = new QHBoxLayout(); centerLayout->addWidget(cxInput); centerLayout->addWidget(cyInput); centerLayout->addWidget(czInput); layout->addLayout(centerLayout);
    QHBoxLayout* buttons = new QHBoxLayout(); buttons->addWidget(addButton); buttons->addWidget(cancelButton); layout->addLayout(buttons);

    connect(cancelButton, &QPushButton::clicked, dlg, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, [this, name, radiusInput, cxInput, cyInput, czInput, dlg]() {
        if (!render || !renWin) { QMessageBox::warning(this, "错误", "VTK渲染器未初始化"); dlg->reject(); return; }
        double radius = radiusInput->text().toDouble();
        double cx = cxInput->text().toDouble();
        double cy = cyInput->text().toDouble();
        double cz = czInput->text().toDouble();
        QString nm = name->text().trimmed(); if (nm.isEmpty()) nm = "球体";
        auto obj = QSharedPointer<SceneObject>(new SphereObject(nm, radius, cx, cy, cz));
        render->AddActor(obj->actor()); render->ResetCamera(); if (renWin) renWin->Render(); dlg->accept(); updateWindow();
        addObjectToPropertiesList(obj);
    });

    dlg->exec();
    dlg->deleteLater();
}

void MainWindow::clearAllVTKActors()
{
    if (!render) return;
    // 移除所有与列表关联的actor
    for (auto it = m_objectMap.begin(); it != m_objectMap.end(); ++it) {
        const QSharedPointer<SceneObject>& obj = it.value();
        if (obj && obj->actor()) {
            render->RemoveActor(obj->actor());
        }
    }
    if (actor) {
        render->RemoveActor(actor);
        actor = nullptr;
    }
    if (renWin) renWin->Render();

    // 清空属性列表与映射
    m_objectMap.clear();
    m_actorToItem.clear();
    if (m_propertiesTree) m_propertiesTree->clear();
}

void MainWindow::deleteElement()
{
    if (!m_propertiesTree) return;
    auto items = m_propertiesTree->selectedItems();
    if (items.isEmpty()) return;

    for (QTreeWidgetItem* item : items) {
        if (!m_objectMap.contains(item)) continue;
        QSharedPointer<SceneObject> obj = m_objectMap.take(item);
        if (obj) {
            if (obj->actor() && render) {
                render->RemoveActor(obj->actor());
            }
            if (obj->actor()) m_actorToItem.remove(obj->actor().GetPointer());
        }
        delete item;
    }
    if (renWin) renWin->Render();
    updateWindow();
}

// ====== 通用添加入口 ======
void MainWindow::addSceneObject(const QSharedPointer<SceneObject>& obj)
{
    if (!obj) return;
    if (!render || !renWin) {
        QMessageBox::warning(this, "错误", "VTK渲染器未初始化");
        return;
    }
    render->AddActor(obj->actor());
    addObjectToPropertiesList(obj);
    render->ResetCamera();
    renWin->Render();
    updateWindow();
}

// ====== STL 文档 ======
void MainWindow::newStlDocument()
{
    QString filePath = QFileDialog::getSaveFileName(this, "新建STL", QDir::homePath(), "STL 文件 (*.stl)");
    if (filePath.isEmpty()) return;
    if (!filePath.toLower().endsWith(".stl")) filePath += ".stl";

    // 清空当前场景
    clearAllVTKActors();
    if (render) {
        // 保守起见，移除可能残留的其他可见对象
        // axes 等辅助对象继续保留
    }

    m_currentStlPath = filePath;
    statusBar()->showMessage(QString("已新建: %1").arg(m_currentStlPath), 3000);
}

bool MainWindow::saveStl()
{
    if (m_currentStlPath.isEmpty()) {
        return saveStlAs();
    }
    bool ok = exportSceneToStl(m_currentStlPath);
    if (ok) statusBar()->showMessage(QString("已保存: %1").arg(m_currentStlPath), 3000);
    return ok;
}

bool MainWindow::saveStlAs()
{
    QString filePath = QFileDialog::getSaveFileName(this, "另存为STL", m_currentStlPath.isEmpty() ? QDir::homePath() : m_currentStlPath, "STL 文件 (*.stl)");
    if (filePath.isEmpty()) return false;
    if (!filePath.toLower().endsWith(".stl")) filePath += ".stl";
    m_currentStlPath = filePath;
    return saveStl();
}

bool MainWindow::exportSceneToStl(const QString& filePath)
{
    if (!render) return false;

    auto append = vtkSmartPointer<vtkAppendPolyData>::New();

    // 遍历渲染器中的所有actor
    vtkActorCollection* actors = render->GetActors();
    actors->InitTraversal();
    while (vtkActor* a = actors->GetNextActor()) {
        vtkMapper* mapper = a->GetMapper();
        if (!mapper) continue;
        mapper->Update();
        vtkPolyData* pd = vtkPolyData::SafeDownCast(mapper->GetInput());
        if (!pd) continue;

        // 应用actor的变换
        vtkSmartPointer<vtkTransform> tf = vtkSmartPointer<vtkTransform>::New();
        tf->SetMatrix(a->GetMatrix());
        auto tfilter = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
        tfilter->SetTransform(tf);
        tfilter->SetInputData(pd);
        tfilter->Update();
        append->AddInputData(tfilter->GetOutput());
    }

    append->Update();

    auto writer = vtkSmartPointer<vtkSTLWriter>::New();
    writer->SetFileName(filePath.toUtf8().constData());
    writer->SetInputData(append->GetOutput());
    return writer->Write() == 1;
}

void MainWindow::showAboutDialog()
{
    QMessageBox::about(this, "关于", "基于 Qt + VTK 的三维编辑器\n\n支持新建/保存 STL。");
}