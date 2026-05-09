# Рендеринг PDF (Poppler → OpenCV)

## Зачем это нужно
PROJECT_BRIEF упоминает "PDF-страницы" как источник. Tesseract не читает PDF напрямую.
Решение: **Poppler** рендерит каждую страницу в изображение → передаём в OCR pipeline.

## Зависимость
```bash
# vcpkg
vcpkg install poppler

# Ubuntu/Debian
sudo apt install libpoppler-cpp-dev
```

## Класс PdfRenderer

```cpp
// src/preprocessing/PdfRenderer.h
#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

class PdfRenderer {
public:
    // dpi: 150 — быстро, 300 — стандарт для OCR, 600 — максимум
    explicit PdfRenderer(int dpi = 300);

    // Возвращает вектор изображений (одно на страницу)
    std::vector<cv::Mat> renderAllPages(const std::string& pdf_path);

    // Рендер одной страницы (0-based)
    cv::Mat renderPage(const std::string& pdf_path, int page_index);

    int pageCount(const std::string& pdf_path);

private:
    int dpi_;
    cv::Mat popplerImageToMat(void* poppler_image); // внутренняя конвертация
};
```

```cpp
// src/preprocessing/PdfRenderer.cpp
#include "PdfRenderer.h"
#include <poppler/cpp/poppler-document.h>
#include <poppler/cpp/poppler-page.h>
#include <poppler/cpp/poppler-page-renderer.h>
#include <poppler/cpp/poppler-image.h>
#include <stdexcept>

PdfRenderer::PdfRenderer(int dpi) : dpi_(dpi) {}

int PdfRenderer::pageCount(const std::string& pdf_path) {
    auto doc = std::unique_ptr<poppler::document>(
        poppler::document::load_from_file(pdf_path));
    if (!doc) throw std::runtime_error("Cannot open PDF: " + pdf_path);
    return doc->pages();
}

cv::Mat PdfRenderer::renderPage(const std::string& pdf_path, int page_index) {
    auto doc = std::unique_ptr<poppler::document>(
        poppler::document::load_from_file(pdf_path));
    if (!doc) throw std::runtime_error("Cannot open PDF: " + pdf_path);
    if (page_index < 0 || page_index >= doc->pages())
        throw std::out_of_range("Page index out of range");

    auto page = std::unique_ptr<poppler::page>(doc->create_page(page_index));
    poppler::page_renderer renderer;
    renderer.set_render_hint(poppler::page_renderer::antialiasing, true);
    renderer.set_render_hint(poppler::page_renderer::text_antialiasing, true);

    poppler::image img = renderer.render_page(page.get(), dpi_, dpi_);
    if (!img.is_valid()) throw std::runtime_error("Render failed for page " + std::to_string(page_index));

    // poppler::image::format_rgb32 → cv::Mat BGR
    cv::Mat mat(img.height(), img.width(), CV_8UC4,
                reinterpret_cast<void*>(const_cast<char*>(img.const_data())));
    cv::Mat bgr;
    cv::cvtColor(mat, bgr, cv::COLOR_BGRA2BGR);
    return bgr.clone(); // clone важен — img уничтожается при выходе
}

std::vector<cv::Mat> PdfRenderer::renderAllPages(const std::string& pdf_path) {
    int n = pageCount(pdf_path);
    std::vector<cv::Mat> pages;
    pages.reserve(n);
    for (int i = 0; i < n; ++i) {
        pages.push_back(renderPage(pdf_path, i));
    }
    return pages;
}
```

## Рекомендации по DPI

| DPI | Качество | Скорость | Память (A4) |
|---|---|---|---|
| 150 | Приемлемо | Быстро | ~2 MB |
| 300 | **Оптимально для OCR** | Средне | ~8 MB |
| 600 | Максимальное | Медленно | ~32 MB |

**Default: 300 DPI** — стандарт для текстовых документов.
Для сканов низкого качества пробовать 600.
