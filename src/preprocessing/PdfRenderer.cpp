#include "PdfRenderer.h"
#include <QtPdf/QPdfDocument>
#include <QImage>
#include <QPainter>
#include <QSize>
#include <stdexcept>

PdfRenderer::PdfRenderer(int dpi) : dpi_(dpi) {}

// QPdfDocument::render() returns ARGB32 with transparent background.
// Flatten alpha onto white so OpenCV and Tesseract get a proper image.
static cv::Mat qimageToBgr(const QImage& src) {
    QImage flat(src.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    QPainter p(&flat);
    p.drawImage(0, 0, src);
    p.end();

    QImage rgb = flat.convertToFormat(QImage::Format_RGB888);
    cv::Mat tmp(rgb.height(), rgb.width(), CV_8UC3,
                const_cast<uchar*>(rgb.bits()),
                static_cast<size_t>(rgb.bytesPerLine()));
    cv::Mat result;
    cv::cvtColor(tmp, result, cv::COLOR_RGB2BGR);
    return result;
}

int PdfRenderer::pageCount(const std::string& pdf_path) {
    QPdfDocument doc;
    if (doc.load(QString::fromStdString(pdf_path)) != QPdfDocument::Error::None)
        throw std::runtime_error("Cannot open PDF: " + pdf_path);
    return doc.pageCount();
}

cv::Mat PdfRenderer::renderPage(const std::string& pdf_path, int page_index) {
    QPdfDocument doc;
    if (doc.load(QString::fromStdString(pdf_path)) != QPdfDocument::Error::None)
        throw std::runtime_error("Cannot open PDF: " + pdf_path);

    if (page_index < 0 || page_index >= doc.pageCount())
        throw std::runtime_error("Page index out of range: " + std::to_string(page_index));

    QSizeF pageSize = doc.pagePointSize(page_index);
    double scale = dpi_ / 72.0;
    QSize pixelSize(static_cast<int>(pageSize.width()  * scale),
                    static_cast<int>(pageSize.height() * scale));

    QImage img = doc.render(page_index, pixelSize);
    if (img.isNull())
        throw std::runtime_error("Render failed for page " + std::to_string(page_index));

    return qimageToBgr(img);
}

std::vector<cv::Mat> PdfRenderer::renderAllPages(const std::string& pdf_path) {
    QPdfDocument doc;
    if (doc.load(QString::fromStdString(pdf_path)) != QPdfDocument::Error::None)
        throw std::runtime_error("Cannot open PDF: " + pdf_path);

    int n = doc.pageCount();
    double scale = dpi_ / 72.0;
    std::vector<cv::Mat> pages;
    pages.reserve(n);

    for (int i = 0; i < n; ++i) {
        QSizeF pageSize = doc.pagePointSize(i);
        QSize pixelSize(static_cast<int>(pageSize.width()  * scale),
                        static_cast<int>(pageSize.height() * scale));

        QImage img = doc.render(i, pixelSize);
        if (img.isNull())
            throw std::runtime_error("Render failed for page " + std::to_string(i));

        pages.push_back(qimageToBgr(img));
    }
    return pages;
}
