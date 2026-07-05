#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Scene
    scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(scene);

    rubberBand = new QRubberBand(QRubberBand::Rectangle,
                                 ui->graphicsView->viewport());

    ui->graphicsView->viewport()->installEventFilter(this);

    ui->graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
    ui->graphicsView->setTransformationAnchor(
        QGraphicsView::AnchorUnderMouse);

    scene->clear();
    scene->setSceneRect(0, 0, 650, 430);

    // Dark background
    scene->setBackgroundBrush(QColor("#2B2B2B"));

    QRectF rect = scene->sceneRect();

    QFont welcomeFont("Segoe UI", 22, QFont::Bold);
    QFont titleFont("Segoe UI", 16, QFont::Bold);
    QFont textFont("Segoe UI", 11);

    // Welcome
    QGraphicsTextItem *welcome =
        scene->addText("Welcome", welcomeFont);

    welcome->setDefaultTextColor(QColor("#4FC3F7"));

    // No Image
    QGraphicsTextItem *title =
        scene->addText("No Image Selected", titleFont);

    title->setDefaultTextColor(Qt::white);

    // Instructions
    QGraphicsTextItem *info =
        scene->addText(
            "1. Click Menu\n\n"
            "2. Select Image or Upload Image",
            textFont);

    info->setDefaultTextColor(QColor("#D0D0D0"));

    // Hint
    QGraphicsTextItem *hint =
        scene->addText(
            "Ready to load CT images",
            QFont("Segoe UI",10));

    hint->setDefaultTextColor(QColor("#9E9E9E"));

    // Center everything
    welcome->setPos(
        (rect.width() - welcome->boundingRect().width())/2,
        110);

    title->setPos(
        (rect.width() - title->boundingRect().width())/2,
        170);

    info->setPos(
        (rect.width() - info->boundingRect().width())/2,
        230);

    hint->setPos(
        (rect.width() - hint->boundingRect().width())/2,
        330);
    ui->graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // ------------------------
    // Labels
    // ------------------------
    ui->HeadingLabel->setText("Mini CT Viewer");
    ui->HeadingLabel->setAlignment(Qt::AlignCenter);

    ui->lblStatus->setText("Status : Ready");
    ui->lblZoom->setText("Zoom : 100%");
    ui->sliceLabel->setText("No Image");

    // ------------------------
    // Sliders
    // ------------------------
    ui->brightnessSlider->setRange(-100,100);
    ui->brightnessSlider->setValue(0);

    ui->contrastSlider->setRange(-100,100);
    ui->contrastSlider->setValue(0);

    ui->sliceSlider->setEnabled(false);
    ui->brightnessSlider->setEnabled(false);
    ui->contrastSlider->setEnabled(false);

    // ------------------------
    // Hide Menu Buttons
    // ------------------------
    ui->Menu_2->hide();
    ui->Menu_3->hide();
    ui->Menu_4->hide();
    ui->ZoomIn->hide();
    ui->Zoomout->hide();
    ui->annotationButton->hide();

    // ------------------------
    // Load Stored Images
    // ------------------------
    loadUploadedImages();

    if(!uploadedImages.isEmpty())
    {
        ui->sliceSlider->setMinimum(0);
        ui->sliceSlider->setMaximum(uploadedImages.size()-1);

        // DON'T call showImage(0)
        // Only enable the slider.
        ui->sliceSlider->setEnabled(true);

        ui->lblStatus->setText(
            QString("%1 stored image(s) found. Click 'Select Image'.")
                .arg(uploadedImages.size()));
    }
    ui->Menu->setIcon(QIcon(":/menu.png"));

    ui->Menu->setIconSize(QSize(24,24));

    // Upload
    ui->Menu_2->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));

    // Select Image
    ui->Menu_3->setIcon(style()->standardIcon(QStyle::SP_FileIcon));

    // About
    ui->Menu_4->setIcon(style()->standardIcon(QStyle::SP_TitleBarContextHelpButton));
    // Zoom In
    ui->ZoomIn->setIcon(style()->standardIcon(QStyle::SP_ArrowUp));

    // Zoom Out
    ui->Zoomout->setIcon(style()->standardIcon(QStyle::SP_ArrowDown));
    // annotion
    ui->annotationButton->setIcon(
        style()->standardIcon(QStyle::SP_FileDialogContentsView));
    resize(1200,750);
    setMinimumSize(950,650);

    resizeEvent(nullptr);

}
MainWindow::~MainWindow()
{
    delete ui;
}
bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if(obj != ui->graphicsView->viewport())
        return QMainWindow::eventFilter(obj,event);

    if(!annotationMode)
        return QMainWindow::eventFilter(obj,event);

    //-------------------------------------------------
    // Mouse Press
    //-------------------------------------------------
    if(event->type()==QEvent::MouseButtonPress)
    {
        QMouseEvent *mouse =
            static_cast<QMouseEvent*>(event);

        startPos = mouse->pos();

        rubberBand->setGeometry(QRect(startPos,QSize()));

        rubberBand->show();

        return true;
    }

    //-------------------------------------------------
    // Mouse Move
    //-------------------------------------------------
    if(event->type()==QEvent::MouseMove)
    {
        QMouseEvent *mouse =
            static_cast<QMouseEvent*>(event);

        rubberBand->setGeometry(
            QRect(startPos,
                  mouse->pos()).normalized());

        return true;
    }

    //-------------------------------------------------
    // Mouse Release
    //-------------------------------------------------
    if(event->type()==QEvent::MouseButtonRelease)
    {
        rubberBand->hide();

        QMouseEvent *mouse =
            static_cast<QMouseEvent*>(event);

        endPos = mouse->pos();

        QPointF p1 =
            ui->graphicsView->mapToScene(startPos);

        QPointF p2 =
            ui->graphicsView->mapToScene(endPos);

        double dx = fabs(p2.x()-p1.x());
        double dy = fabs(p2.y()-p1.y());

        //-------------------------------------------------
        // Remove annotation if clicked
        //-------------------------------------------------

        if(dx<5 && dy<5)
        {
            QGraphicsItem *clicked =
                scene->itemAt(p1,QTransform());

            if(clicked &&
                !qgraphicsitem_cast<QGraphicsPixmapItem*>(clicked))
            {
                scene->removeItem(clicked);
                delete clicked;
            }

            return true;
        }

        //-------------------------------------------------
        // Draw Line
        //-------------------------------------------------

        if(dx > dy)
        {
            scene->addLine(QLineF(p1,p2),
                           QPen(Qt::red,2));

            double len = QLineF(p1,p2).length();

            QGraphicsSimpleTextItem *txt =
                scene->addSimpleText(
                    QString("%1 px")
                        .arg(len,0,'f',1));

            txt->setBrush(Qt::yellow);

            txt->setPos(p2);
        }

        //-------------------------------------------------
        // Draw Rectangle
        //-------------------------------------------------

        else
        {
            QRectF rect(p1,p2);

            scene->addRect(rect.normalized(),
                           QPen(Qt::green,2));

            QGraphicsSimpleTextItem *txt =
                scene->addSimpleText(
                    QString("%1 x %2 px")
                        .arg(rect.width(),0,'f',1)
                        .arg(rect.height(),0,'f',1));

            txt->setBrush(Qt::yellow);

            txt->setPos(p2);
        }

        return true;
    }

    return QMainWindow::eventFilter(obj,event);
}

void MainWindow::loadUploadedImages()
{
    uploadedImages.clear();
    imageNames.clear();

    QString uploadFolder = QCoreApplication::applicationDirPath() + "/uploads";

    QDir dir(uploadFolder);

    if(!dir.exists())
        dir.mkpath(uploadFolder);

    QStringList filters;
    filters << "*.png"
            << "*.jpg"
            << "*.jpeg"
            << "*.bmp";

    QFileInfoList files = dir.entryInfoList(filters, QDir::Files);

    for(const QFileInfo &info : files)
    {
        uploadedImages.append(info.absoluteFilePath());

        imageNames.append(info.fileName());
    }

}

void MainWindow::showImage(int index)
{
    if(index < 0 || index >= uploadedImages.size())
        return;

    currentSlice = index;

    currentPixmap.load(uploadedImages[index]);

    originalImage = currentPixmap.toImage().convertToFormat(QImage::Format_RGB32);

    scene->clear();

    imageItem = scene->addPixmap(QPixmap::fromImage(originalImage));

    scene->setSceneRect(originalImage.rect());

    ui->graphicsView->fitInView(scene->sceneRect(),
                                Qt::KeepAspectRatio);

    ui->sliceSlider->setEnabled(true);
    ui->brightnessSlider->setEnabled(true);
    ui->contrastSlider->setEnabled(true);

    ui->sliceSlider->setValue(index);

    ui->sliceLabel->setText(
        QString("Slice : %1 / %2")
            .arg(index+1)
            .arg(uploadedImages.size()));

    ui->lblStatus->setText(
        QString("Viewing : %1")
            .arg(imageNames[index]));

    // Reset sliders
    ui->brightnessSlider->blockSignals(true);
    ui->contrastSlider->blockSignals(true);

    ui->brightnessSlider->setValue(0);
    ui->contrastSlider->setValue(0);

    ui->brightnessSlider->blockSignals(false);
    ui->contrastSlider->blockSignals(false);

    updateImage();
}

void MainWindow::updateImage()
{
    if(originalImage.isNull() || imageItem == nullptr)
        return;

    QImage img = originalImage.copy();

    int brightness = ui->brightnessSlider->value();
    int contrast   = ui->contrastSlider->value();

    double factor =
        (259.0 * (contrast + 255.0)) /
        (255.0 * (259.0 - contrast));

    for(int y=0; y<img.height(); y++)
    {
        QRgb *line = reinterpret_cast<QRgb*>(img.scanLine(y));

        for(int x=0; x<img.width(); x++)
        {
            QColor c(line[x]);

            int r = qBound(0,
                           int(factor*(c.red()-128)+128+brightness),
                           255);

            int g = qBound(0,
                           int(factor*(c.green()-128)+128+brightness),
                           255);

            int b = qBound(0,
                           int(factor*(c.blue()-128)+128+brightness),
                           255);

            line[x]=qRgb(r,g,b);
        }
    }

    imageItem->setPixmap(QPixmap::fromImage(img));

    scene->setSceneRect(img.rect());
}

void MainWindow::on_Menu_clicked()
{
    if(Status){
    ui->Menu_2->show();
    ui->Menu_3->show();
    ui->Menu_4->show();
    ui->ZoomIn->show();
    ui->Zoomout->show();
    ui->annotationButton->show();
    Status = false;
    }
    else{
        Status = true;
        ui->Menu_2->close();
        ui->Menu_3->close();
        ui->Menu_4->close();
        ui->ZoomIn->close();
        ui->Zoomout->close();
        ui->annotationButton->close();
    }

}


void MainWindow::on_Menu_2_clicked()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        "Upload Images",
        QDir::homePath(),
        "Images (*.png *.jpg *.jpeg *.bmp)");

    if(files.isEmpty())
        return;

    QString uploadFolder =
        QCoreApplication::applicationDirPath() + "/uploads";

    QDir().mkpath(uploadFolder);

    int uploadedCount = 0;

    for(const QString &file : files)
    {
        QFileInfo info(file);

        QString destination =
            uploadFolder + "/" + info.fileName();

        // Replace existing file if needed
        if(QFile::exists(destination))
            QFile::remove(destination);

        if(QFile::copy(file, destination))
        {
            if(!uploadedImages.contains(destination))
            {
                uploadedImages.append(destination);
                imageNames.append(info.fileName());
                ui->sliceSlider->setMaximum(uploadedImages.size()-1);

                ui->sliceLabel->setText(
                    QString("1 / %1")
                        .arg(uploadedImages.size()));
                uploadedCount++;
            }
        }
    }

    QMessageBox::information(
        this,
        "Upload",
        QString("%1 image(s) uploaded successfully.")
            .arg(uploadedCount));

    ui->lblStatus->setText(
        QString("Status : %1 image(s) uploaded")
            .arg(uploadedCount));
}

void MainWindow::on_Menu_3_clicked()
{
    if(imageNames.isEmpty())
    {
        QMessageBox::warning(
            this,
            "No Images",
            "Please upload images first.");
        return;
    }

    bool ok;

    QString selectedName = QInputDialog::getItem(
        this,
        "Select Image",
        "Choose an image:",
        imageNames,
        0,
        false,
        &ok);

    if(!ok || selectedName.isEmpty())
        return;

    // Find selected image index
    int index = imageNames.indexOf(selectedName);

    if(index < 0)
        return;

    // Display image
    showImage(index);

    // Update status
    ui->lblStatus->setText(
        QString("Status : %1 loaded")
            .arg(selectedName));
}

void MainWindow::on_sliceSlider_valueChanged(int value)
{
    showImage(value);
}


void MainWindow::on_brightnessSlider_valueChanged(int value)
{

    updateImage();

    ui->lblStatus->setText(
        QString("Brightness : %1")
            .arg(value));
}

void MainWindow::on_contrastSlider_valueChanged(int value)
{
    updateImage();

    ui->lblStatus->setText(
        QString("Contrast : %1")
            .arg(value));
}

void MainWindow::on_ZoomIn_clicked()
{
    ui->graphicsView->scale(1.2,1.2);

    zoomValue += 20;

    ui->lblZoom->setText(QString("Zoom : %1%").arg(zoomValue));
    ui->lblStatus->setText("Status : Zoom In");
}


void MainWindow::on_Zoomout_clicked()
{
    ui->graphicsView->scale(0.8,0.8);

    zoomValue -= 20;

    if(zoomValue < 20)
        zoomValue = 20;

    ui->lblZoom->setText(QString("Zoom : %1%").arg(zoomValue));
    ui->lblStatus->setText("Status : Zoom Out");

}


void MainWindow::on_Menu_4_clicked()
{
    QDialog about(this);
    about.setWindowTitle("About Mini CT Viewer");
    about.setFixedSize(420,330);

    QVBoxLayout *layout = new QVBoxLayout(&about);
    layout->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("Mini CT Viewer");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size:24px;"
        "font-weight:bold;"
        "color:#1976D2;");

    QLabel *version = new QLabel("Version 1.0");
    version->setAlignment(Qt::AlignCenter);
    version->setStyleSheet(
        "font-size:14px;"
        "font-weight:bold;");

    QLabel *desc = new QLabel(
        "Desktop application developed using<br>"
        "<b>Qt & C++</b>");
    desc->setAlignment(Qt::AlignCenter);
    desc->setTextFormat(Qt::RichText);
    desc->setStyleSheet("font-size:12px;");

    QLabel *features = new QLabel(
        "<b>Features</b><br><br>"
        "✔ Upload & Store Images<br>"
        "✔ Slice Navigation<br>"
        "✔ Zoom In / Zoom Out<br>"
        "✔ Brightness & Contrast<br>"
        "✔ Annotation & Measurement");
    features->setAlignment(Qt::AlignCenter);
    features->setTextFormat(Qt::RichText);
    features->setStyleSheet("font-size:12px;");

    QPushButton *ok = new QPushButton("OK");
    ok->setFixedSize(100,35);
    ok->setStyleSheet(
        "QPushButton{"
        "background:#1976D2;"
        "color:white;"
        "border-radius:6px;"
        "font-weight:bold;}"
        "QPushButton:hover{"
        "background:#1565C0;}");

    connect(ok,&QPushButton::clicked,&about,&QDialog::accept);

    layout->addSpacing(10);
    layout->addWidget(title);
    layout->addWidget(version);
    layout->addSpacing(10);
    layout->addWidget(desc);
    layout->addSpacing(15);
    layout->addWidget(features);
    layout->addStretch();
    layout->addSpacing(10);
    layout->addWidget(ok,0,Qt::AlignCenter);

    about.setStyleSheet(
        "QDialog{background:white;}");

    about.exec();

    ui->lblStatus->setText("Status : About opened");
}


void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    int w = this->width();
    int h = this->height();

    //========================
    // Header
    //========================
    ui->HeadingLabel->setGeometry(20,10,w-40,50);

    //========================
    // Left Menu Buttons
    //========================
    int menuX = 20;

    ui->Menu_4->setGeometry(menuX,90,120,35);
    ui->annotationButton->setGeometry(menuX,140,120,35);
    ui->Zoomout->setGeometry(menuX,190,120,35);
    ui->ZoomIn->setGeometry(menuX,240,120,35);
    ui->Menu_3->setGeometry(menuX,290,120,35);
    ui->Menu_2->setGeometry(menuX,340,120,35);
    ui->Menu->setGeometry(menuX,h-90,120,40);

    //========================
    // Graphics View (Centered)
    //========================

    int gvWidth  = w - 260;      // leave space for left menu
    int gvHeight = h - 220;

    if(gvWidth < 450)
        gvWidth = 450;

    if(gvHeight < 300)
        gvHeight = 300;

    // Center horizontally
    int gvX = (w - gvWidth) / 2 + 60;

    // Keep below heading
    int gvY = 75;

    ui->graphicsView->setGeometry(
        gvX,
        gvY,
        gvWidth,
        gvHeight);

    //========================
    // Slice
    //========================
    int gy = ui->graphicsView->geometry().bottom()+15;

    ui->sliceLabel->setGeometry(
        gvX,
        gy,
        130,
        28);

    ui->sliceSlider->setGeometry(
        gvX + 140,
        gy + 4,
        250,
        22);

    ui->BrightnessLabel->setGeometry(
        gvX,
        gy + 42,
        90,
        22);

    ui->brightnessSlider->setGeometry(
        gvX + 95,
        gy + 45,
        220,
        22);

    ui->ContrastLabel->setGeometry(
        gvX + 340,
        gy + 42,
        90,
        22);

    ui->contrastSlider->setGeometry(
        gvX + 435,
        gy + 45,
        220,
        22);

    //========================
    // Status & Zoom Labels
    //========================

    int statusY = ui->graphicsView->geometry().bottom() + 85;

    ui->lblStatus->setGeometry(
        gvX,
        statusY,
        (gvWidth / 2) - 10,
        35);

    ui->lblZoom->setGeometry(
        gvX + (gvWidth / 2) + 10,
        statusY,
        (gvWidth / 2) - 10,
        35);
    //========================
    // Resize Scene
    //========================
    if(imageItem)
    {
        ui->graphicsView->fitInView(
            imageItem,
            Qt::KeepAspectRatio);
    }
    else
    {
        scene->setSceneRect(
            QRectF(QPointF(0,0),
                   QSizeF(ui->graphicsView->viewport()->size())));
    }
}


void MainWindow::on_annotationButton_clicked()
{
    annotationMode = !annotationMode;

    if(annotationMode)
    {
        ui->annotationButton->setText("Annotation");

        ui->annotationButton->setStyleSheet(
            "background:#43A047;color:white;border-radius:6px;");
    }
    else
    {
        ui->annotationButton->setStyleSheet(
            "background:#1976D2;color:white;border-radius:6px;");
    }
}

