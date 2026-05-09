#pragma once
#include "IOcrEngine.h"
#include <tesseract/baseapi.h>
#include <memory>
#include <string>

class TesseractEngine : public IOcrEngine {
public:
    // tessdata_path — absolute path to the folder containing .traineddata files
    explicit TesseractEngine(const std::string& tessdata_path,
                              const std::string& lang = "rus+eng");
    ~TesseractEngine() override;

    OcrResult recognize(const cv::Mat& image) override;
    void setLanguage(const std::string& lang) override;
    void setPageSegMode(int mode) override;
    std::string engineName() const override { return "Tesseract 5"; }

private:
    std::unique_ptr<tesseract::TessBaseAPI> api_;
    std::string tessdata_path_;
    std::string lang_;
    tesseract::PageSegMode psm_ = tesseract::PSM_AUTO;

    void reinitialize();
};
