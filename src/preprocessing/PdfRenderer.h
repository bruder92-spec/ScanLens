#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

class PdfRenderer {
public:
    // dpi: 150 = fast, 300 = standard for OCR, 600 = maximum quality
    explicit PdfRenderer(int dpi = 300);

    std::vector<cv::Mat> renderAllPages(const std::string& pdf_path);
    cv::Mat renderPage(const std::string& pdf_path, int page_index);
    int pageCount(const std::string& pdf_path);

    void setDpi(int dpi) { dpi_ = dpi; }

private:
    int dpi_;
};
