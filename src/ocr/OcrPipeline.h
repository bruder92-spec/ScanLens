#pragma once
#include "IOcrEngine.h"
#include "../preprocessing/ImagePreprocessor.h"
#include "../preprocessing/PdfRenderer.h"
#include <functional>
#include <string>
#include <vector>
#include <memory>

struct ProcessingOptions {
    std::string lang = "rus+eng";
    PresetMode preprocessMode = PresetMode::Photo;
    bool autoBestPreset = false;
    bool skipPreprocess = false; // pass raw image directly to Tesseract
    int pdfDpi = 300;
    int psmMode = 3; // PSM_AUTO
};

struct FileOcrResult {
    std::string sourceFile;
    std::vector<OcrResult> pages;
    bool success = false;
    std::string errorMessage;

    std::string mergedText() const;
    float averageConfidence() const;
};

class OcrPipeline {
public:
    explicit OcrPipeline(std::shared_ptr<IOcrEngine> engine);

    using ProgressCallback = std::function<void(int, int, const std::string&)>;
    using StopCallback     = std::function<bool()>;
    void setProgressCallback(ProgressCallback cb) { progressCb_ = std::move(cb); }
    void setStopCallback(StopCallback cb)          { stopCb_     = std::move(cb); }

    FileOcrResult processFile(const std::string& path,
                               const ProcessingOptions& opts = {});
    std::vector<FileOcrResult> processBatch(const std::vector<std::string>& paths,
                                             const ProcessingOptions& opts = {});

private:
    std::shared_ptr<IOcrEngine> engine_;
    ImagePreprocessor preprocessor_;
    PdfRenderer pdfRenderer_;
    ProgressCallback progressCb_;
    StopCallback     stopCb_;

    OcrResult recognizeWithBestPreset(const cv::Mat& image);
    static bool isPdf(const std::string& path);
    static bool isImage(const std::string& path);
};
