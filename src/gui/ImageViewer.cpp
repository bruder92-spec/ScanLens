#include "ImageViewer.h"
#include <QWheelEvent>
#include <QResizeEvent>
#include <QGraphicsRectItem>
#include <QPen>
#include <QColor>
#include <QPainter>

ImageViewer::ImageViewer(QWidget* parent)
    : QGraphicsView(parent)
{
    scene_ = new QGraphicsScene(this);
    setScene(scene_);

    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
}

void ImageViewer::setImage(const QImage& img) {
    setPixmapInternal(QPixmap::fromImage(img));
}

void ImageViewer::setPixmap(const QPixmap& px) {
    setPixmapInternal(px);
}

void ImageViewer::clearImage() {
    scene_->clear();
    imageItem_ = nullptr;
    overlayItems_.clear();
    userZoomed_ = false;
}

void ImageViewer::clearOverlay() {
    for (auto* item : overlayItems_)
        scene_->removeItem(item);
    overlayItems_.clear();
}

void ImageViewer::setWords(const std::vector<OcrWord>& words) {
    clearOverlay();
    buildOverlay(words);
}

void ImageViewer::setPixmapInternal(const QPixmap& px) {
    scene_->clear();
    imageItem_ = nullptr;
    overlayItems_.clear();
    userZoomed_ = false;

    if (px.isNull()) return;

    imageItem_ = scene_->addPixmap(px);
    scene_->setSceneRect(imageItem_->boundingRect());
    fit();
}

void ImageViewer::fit() {
    if (!imageItem_) return;
    fitInView(scene_->sceneRect(), Qt::KeepAspectRatio);
}

void ImageViewer::buildOverlay(const std::vector<OcrWord>& words) {
    if (!imageItem_) return;

    for (const auto& w : words) {
        QColor color;
        if (w.confidence > 80.f)      color = QColor(0,   200, 80,  110);
        else if (w.confidence > 50.f) color = QColor(255, 200, 0,   110);
        else                          color = QColor(220, 50,  50,  110);

        auto* rect = scene_->addRect(
            QRectF(w.x, w.y, w.w, w.h),
            QPen(color, 1.5),
            QBrush(Qt::NoBrush));
        overlayItems_.push_back(rect);
    }
}

void ImageViewer::wheelEvent(QWheelEvent* e) {
    userZoomed_ = true;
    const double factor = e->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    scale(factor, factor);
}

void ImageViewer::resizeEvent(QResizeEvent* e) {
    QGraphicsView::resizeEvent(e);
    if (!userZoomed_)
        fit();
}
