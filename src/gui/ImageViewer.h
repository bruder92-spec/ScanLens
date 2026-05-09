#pragma once
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <vector>
#include "../ocr/IOcrEngine.h"

class ImageViewer : public QGraphicsView {
    Q_OBJECT
public:
    explicit ImageViewer(QWidget* parent = nullptr);

    void setImage(const QImage& img);
    void setPixmap(const QPixmap& px);
    void setWords(const std::vector<OcrWord>& words);
    void clearImage();
    void clearOverlay();

protected:
    void wheelEvent(QWheelEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;

private:
    QGraphicsScene*      scene_;
    QGraphicsPixmapItem* imageItem_    = nullptr;
    std::vector<QGraphicsItem*> overlayItems_;
    bool userZoomed_ = false;

    void setPixmapInternal(const QPixmap& px);
    void fit();
    void buildOverlay(const std::vector<OcrWord>& words);
};
