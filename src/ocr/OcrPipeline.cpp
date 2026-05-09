#include "OcrPipeline.h"
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;

OcrPipeline::OcrPipeline(std::shared_ptr<IOcrEngine> engine)
    : engine_(std::move(engine)), pdfRenderer_(300) {}

bool OcrPipeline::isPdf(const std::string& path) {
    auto ext = fs::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == ".pdf";
}

bool OcrPipeline::isImage(const std::string& path) {
    auto ext = fs::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == ".jpg"  || ext == ".jpeg" || ext == ".png"
        || ext == ".bmp"  || ext == ".tiff" || ext == ".tif";
}

OcrResult OcrPipeline::recognizeWithBestPreset(const cv::Mat& image) {
    auto variants = preprocessor_.processAllPresets(image);
    OcrResult best;
    best.meanConfidence = -1.f;
    for (auto& variant : variants) {
        OcrResult r = engine_->recognize(variant);
        if (r.meanConfidence > best.meanConfidence) {
            best = std::move(r);
        }
    }
    return best;
}

FileOcrResult OcrPipeline::processFile(const std::string& path,
                                        const ProcessingOptions& opts) {
    FileOcrResult fileResult;
    fileResult.sourceFile = path;

    try {
        std::vector<cv::Mat> images;

        if (isPdf(path)) {
            pdfRenderer_.setDpi(opts.pdfDpi);
            images = pdfRenderer_.renderAllPages(path);
        } else if (isImage(path)) {
            cv::Mat img = cv::imread(path, cv::IMREAD_COLOR);
            if (img.empty())
                throw std::runtime_error("Cannot read image: " + path);
            images.push_back(img);
        } else {
            throw std::runtime_error("Unsupported format: " + path);
        }

        engine_->setLanguage(opts.lang);
        engine_->setPageSegMode(opts.psmMode);

        for (size_t i = 0; i < images.size(); ++i) {
            if (stopCb_ && stopCb_()) {
                fileResult.success = false;
                fileResult.errorMessage = "Остановлено";
                return fileResult;
            }

            if (progressCb_)
                progressCb_(static_cast<int>(i),
                            static_cast<int>(images.size()),
                            "Страница " + std::to_string(i + 1) + "/" +
                                std::to_string(images.size()));

            OcrResult pageResult;
            if (opts.skipPreprocess)
                pageResult = engine_->recognize(images[i]);
            else if (opts.autoBestPreset)
                pageResult = recognizeWithBestPreset(images[i]);
            else
                pageResult = engine_->recognize(
                      preprocessor_.process(images[i], opts.preprocessMode));

            fileResult.pages.push_back(std::move(pageResult));
        }

        fileResult.success = true;

    } catch (const std::exception& e) {
        fileResult.success = false;
        fileResult.errorMessage = e.what();
    }
    return fileResult;
}

std::vector<FileOcrResult> OcrPipeline::processBatch(
    const std::vector<std::string>& paths, const ProcessingOptions& opts)
{
    std::vector<FileOcrResult> results;
    results.reserve(paths.size());
    for (size_t i = 0; i < paths.size(); ++i) {
        if (progressCb_)
            progressCb_(static_cast<int>(i),
                        static_cast<int>(paths.size()),
                        "Файл: " + fs::path(paths[i]).filename().string());
        results.push_back(processFile(paths[i], opts));
    }
    return results;
}

std::string FileOcrResult::mergedText() const {
    std::string merged;
    for (size_t i = 0; i < pages.size(); ++i) {
        if (pages.size() > 1)
            merged += "─── Страница " + std::to_string(i + 1) + " ───\n\n";
        merged += pages[i].fullText + "\n\n";
    }
    return merged;
}

float FileOcrResult::averageConfidence() const {
    if (pages.empty()) return 0.f;
    float sum = 0.f;
    for (const auto& p : pages) sum += p.meanConfidence;
    return sum / static_cast<float>(pages.size());
}
