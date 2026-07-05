#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "variables.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:

    void on_Menu_clicked();

    void on_Menu_2_clicked();

    void on_Menu_3_clicked();

    void on_sliceSlider_valueChanged(int value);

    void on_brightnessSlider_valueChanged(int value);

    void on_ZoomIn_clicked();

    void on_Zoomout_clicked();

    void on_contrastSlider_valueChanged(int value);

    void on_Menu_4_clicked();

    void on_annotationButton_clicked();

private:
    Ui::MainWindow *ui;
    menu *Menu;
    bool Status = true ;
    QStringList uploadedImages;
    QString currentImage;
    QGraphicsScene *scene;
    QStringList imageNames;
    QPixmap currentPixmap;
    double zoomFactor = 1.0;
    int currentSlice = 0;
    QImage originalImage;
    int windowLevel = 40;
    int windowWidth = 400;
    QGraphicsPixmapItem *imageItem = nullptr;

    enum DrawMode
    {
        NoDraw,
        DrawLine,
        DrawRectangle
    };

    DrawMode currentDrawMode = NoDraw;

    QPointF startPoint;
    QGraphicsLineItem *lineItem = nullptr;
    QGraphicsRectItem *rectItem = nullptr;
    QGraphicsSimpleTextItem *textItem = nullptr;

    bool annotationMode = false;
    QPoint startPos;
    QPoint endPos;

    QRubberBand *rubberBand = nullptr;
    int zoomValue = 100;

    void loadUploadedImages();
    void showImage(int index);
    void updateImage();
protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void resizeEvent(QResizeEvent *event);


};
#endif // MAINWINDOW_H
