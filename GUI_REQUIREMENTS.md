# Требования к GUI (Qt6 Widgets)

## Главное окно (MainWindow)

```
┌─────────────────────────────────────────────────────────────┐
│  Russian OCR  [Файл] [Настройки] [Справка]                  │
├──────────────────────────┬──────────────────────────────────┤
│  ЛЕВАЯ ПАНЕЛЬ            │  ПРАВАЯ ПАНЕЛЬ                   │
│  ┌────────────────────┐  │  ┌────────────────────────────┐  │
│  │ Просмотр           │  │  │ Результат OCR (QTextEdit)  │  │
│  │ изображения        │  │  │                            │  │
│  │ (ImageViewer)      │  │  │ [редактируемый текст]      │  │
│  │                    │  │  │                            │  │
│  │ overlay bboxes     │  │  │                            │  │
│  │ по словам          │  │  │                            │  │
│  └────────────────────┘  │  └────────────────────────────┘  │
│                          │  Уверенность: 87.3%              │
│  [Добавить файлы]        │  [Сохранить TXT] [Сохранить DOCX]│
│  [Добавить папку]        │                                  │
│  [Очистить список]       │                                  │
├──────────────────────────┴──────────────────────────────────┤
│  Список файлов (QListWidget)                                │
│  ✓ document1.pdf     94.1%  │ ✗ scan_bad.jpg   Ошибка      │
│  ◷ scan2.png         ...    │                               │
├─────────────────────────────────────────────────────────────┤
│  [════════════════════  45%  ════════  ] Страница 3/7        │
│  [РАСПОЗНАТЬ] [СТОП]          Движок: Tesseract 5 | rus+eng │
└─────────────────────────────────────────────────────────────┘
```

## Структура классов GUI

```cpp
// src/gui/MainWindow.h
#pragma once
#include <QMainWindow>
#include <QListWidget>
#include <QTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QComboBox>
#include <QCheckBox>
#include <memory>
#include "../ocr/OcrPipeline.h"
#include "BatchWorker.h"
#include "ImageViewer.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onAddFiles();
    void onAddFolder();
    void onClearList();
    void onRecognize();
    void onStop();
    void onSaveTxt();
    void onSaveDocx();
    void onFileSelected(QListWidgetItem* item);
    void onProgressUpdated(int cur, int total, const QString& msg);
    void onFileProcessed(const QString& file, bool success, float confidence);
    void onAllDone(int success, int fail);

    // Drag & Drop
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;

private:
    void setupUi();
    void setupMenu();
    void connectSignals();
    void setProcessingState(bool processing);
    QString getOutputDir();

    // Виджеты
    ImageViewer* imageViewer_;
    QTextEdit* resultEdit_;
    QListWidget* fileList_;
    QProgressBar* progressBar_;
    QLabel* statusLabel_;
    QLabel* confidenceLabel_;
    QComboBox* langCombo_;      // rus / rus+eng / eng
    QComboBox* psmCombo_;       // AUTO / SINGLE_COLUMN / UNIFORM_BLOCK
    QComboBox* presetCombo_;    // Auto / Scan / Photo / LowQuality
    QCheckBox* exportTxtCheck_;
    QCheckBox* exportDocxCheck_;

    // OCR
    std::shared_ptr<OcrPipeline> pipeline_;
    std::unique_ptr<BatchWorker> worker_;

    // Результаты (для сохранения)
    QString lastResultText_;
    OcrResult lastOcrResult_;
};
```

## ImageViewer с overlay bounding boxes

```cpp
// src/gui/ImageViewer.h
#pragma once
#include <QWidget>
#include <QImage>
#include <vector>
#include "../ocr/IOcrEngine.h"

class ImageViewer : public QWidget {
    Q_OBJECT
public:
    explicit ImageViewer(QWidget* parent = nullptr);

    void setImage(const QImage& image);
    void setWords(const std::vector<OcrWord>& words);
    void clearOverlay();

protected:
    void paintEvent(QPaintEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    QImage image_;
    std::vector<OcrWord> words_;
    double scale_ = 1.0;

    QRectF mapWordRect(const OcrWord& w) const;
};
```

```cpp
// src/gui/ImageViewer.cpp
#include "ImageViewer.h"
#include <QPainter>
#include <QPen>

ImageViewer::ImageViewer(QWidget* parent) : QWidget(parent) {
    setMinimumSize(400, 300);
}

void ImageViewer::setImage(const QImage& image) {
    image_ = image;
    update();
}

void ImageViewer::setWords(const std::vector<OcrWord>& words) {
    words_ = words;
    update();
}

void ImageViewer::clearOverlay() {
    words_.clear();
    update();
}

QRectF ImageViewer::mapWordRect(const OcrWord& w) const {
    return QRectF(w.x * scale_, w.y * scale_, w.w * scale_, w.h * scale_);
}

void ImageViewer::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    if (!image_.isNull()) {
        scale_ = std::min((double)width() / image_.width(),
                          (double)height() / image_.height());
        QSize scaled = image_.size() * scale_;
        QPoint offset((width() - scaled.width()) / 2,
                      (height() - scaled.height()) / 2);
        p.drawImage(offset, image_.scaled(scaled, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));

        // Overlay bounding boxes
        p.translate(offset);
        for (const auto& w : words_) {
            // Цвет зависит от confidence
            QColor color = w.confidence > 80 ? Qt::green
                         : w.confidence > 50 ? Qt::yellow
                         : Qt::red;
            color.setAlpha(120);
            QPen pen(color, 1.5);
            p.setPen(pen);
            p.drawRect(mapWordRect(w));
        }
    } else {
        p.drawText(rect(), Qt::AlignCenter, "Перетащите файлы сюда\n(JPG, PNG, PDF)");
    }
}
```

## Настройки (через QSettings)

```cpp
// Сохранять между сессиями:
QSettings settings("RussianOCR", "App");
settings.setValue("last_output_dir", outputDir);
settings.setValue("lang", langCombo_->currentText());
settings.setValue("psm", psmCombo_->currentIndex());
settings.setValue("export_txt", exportTxtCheck_->isChecked());
settings.setValue("export_docx", exportDocxCheck_->isChecked());
```

## Drag & Drop

```cpp
void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e) {
    for (const QUrl& url : e->mimeData()->urls()) {
        QString path = url.toLocalFile();
        QFileInfo fi(path);
        if (fi.isDir()) {
            // Добавить все поддерживаемые файлы из папки
            QDir dir(path);
            auto files = dir.entryInfoList(
                {"*.jpg","*.jpeg","*.png","*.bmp","*.tiff","*.tif","*.pdf"},
                QDir::Files);
            for (const auto& f : files)
                fileList_->addItem(f.absoluteFilePath());
        } else {
            fileList_->addItem(path);
        }
    }
}
```

## Поддерживаемые форматы в диалоге открытия

```cpp
QString filter = "Документы (*.jpg *.jpeg *.png *.bmp *.tiff *.tif *.pdf);;"
                 "Изображения (*.jpg *.jpeg *.png *.bmp *.tiff *.tif);;"
                 "PDF (*.pdf);;"
                 "Все файлы (*)";
```
