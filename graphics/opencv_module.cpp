#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <opencv2/opencv.hpp>
#include <QMessageBox>
#include <QFileInfo>
#include <QPixmap>
#include <QLabel>
#include <QVBoxLayout>
#include <QLayoutItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>

void MainWindow::loadImageFile(const QString& filename)
{
    if (filename.isEmpty()) {
        QMessageBox::warning(this, "错误", "文件路径为空");
        return;
    }
    
    QFileInfo fileInfo(filename);
    if (!fileInfo.exists()) {
        QMessageBox::warning(this, "错误", "文件不存在：" + filename);
        return;
    }
    
    QString suffix = fileInfo.suffix().toLower();
    cv::Mat image;
    
    try {
        if (suffix == "jpg" || suffix == "jpeg" || suffix == "png" || suffix == "bmp") {
            image = cv::imread(filename.toStdString());
            if (image.empty()) {
                throw std::runtime_error("无法加载图像文件");
            }
        } else {
            throw std::runtime_error("不支持的图像格式");
        }
        
        // 转换为Qt可显示的格式
        cv::Mat rgbImage;
        if (image.channels() == 3) {
            cv::cvtColor(image, rgbImage, cv::COLOR_BGR2RGB);
        } else if (image.channels() == 4) {
            cv::cvtColor(image, rgbImage, cv::COLOR_BGRA2RGBA);
        } else {
            rgbImage = image.clone();
        }
        
        // 创建QImage
        QImage qimage;
        if (rgbImage.channels() == 3) {
            qimage = QImage(rgbImage.data, rgbImage.cols, rgbImage.rows, rgbImage.step, QImage::Format_RGB888);
        } else if (rgbImage.channels() == 4) {
            qimage = QImage(rgbImage.data, rgbImage.cols, rgbImage.rows, rgbImage.step, QImage::Format_RGBA8888);
        } else {
            qimage = QImage(rgbImage.data, rgbImage.cols, rgbImage.rows, rgbImage.step, QImage::Format_Grayscale8);
        }
        
        // 在graphics widget中显示图像
        if (!ui->graphics) {
            QMessageBox::warning(this, "错误", "图像显示容器不存在");
            return;
        }
        
        // 创建QLabel来显示图像
        QLabel* imageLabel = new QLabel(ui->graphics);
        QPixmap pixmap = QPixmap::fromImage(qimage);
        
        // 根据容器大小调整图像
        QSize containerSize = ui->graphics->size();
        if (containerSize.width() > 100 && containerSize.height() > 100) {
            pixmap = pixmap.scaled(containerSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        
        imageLabel->setPixmap(pixmap);
        imageLabel->setAlignment(Qt::AlignCenter);
        imageLabel->setScaledContents(false);
        
        // 清理之前的布局和控件
        QLayout* layout = ui->graphics->layout();
        if (layout) {
            QLayoutItem* item;
            while ((item = layout->takeAt(0)) != nullptr) {
                if (item->widget()) {
                    item->widget()->deleteLater();
                }
                delete item;
            }
        } else {
            // 如果没有布局，创建一个新的
            layout = new QVBoxLayout(ui->graphics);
            layout->setContentsMargins(5, 5, 5, 5);
        }
        
        // 添加图像标签到布局
        layout->addWidget(imageLabel);
        
        // 确保graphics dock可见
        ui->graphicsView->show();
        ui->graphicsView->raise();
        
        QMessageBox::information(this, "成功", 
                               QString("成功加载图像文件: %1\n尺寸: %2x%3")
                               .arg(fileInfo.fileName())
                               .arg(image.cols)
                               .arg(image.rows));
        
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "加载错误", 
                            QString("加载图像文件失败: %1").arg(e.what()));
    }
}

