# OCR Pipeline и многопоточность

## Главный Pipeline

```cpp
// src/ocr/OcrPipeline.h
#pragma once
#include "IOcrEngine.h"
#include "../preprocessing/ImagePreprocessor.h"
#include "../preprocessing/PdfRenderer.h"
#include <functional>
#include <string>
#include <vector>

struct ProcessingOptions {
    std::string lang = "rus+eng";
    PresetMode preprocessMode = PresetMode::Auto;
    bool autoBestPreset = true; // Перебрать все пресеты, взять лучший
    int pdfDpi = 300;
    int psmMode = 3; // PSM_AUTO
};

// Результат по одному файлу (может быть многостраничным для PDF)
struct FileOcrResult {
    std::string sourceFile;
    std::vector<OcrResult> pages;  // один элемент для изображений
    bool success = false;
    std::string errorMessage;

    // Слияние всех страниц в один текст
    std::string mergedText() const;
    float averageConfidence() const;
};

class OcrPipeline {
public:
    explicit OcrPipeline(std::shared_ptr<IOcrEngine> engine);

    // Прогресс: (current, total, message)
    using ProgressCallback = std::function<void(int, int, const std::string&)>;
    void setProgressCallback(ProgressCallback cb) { progressCb_ = std::move(cb); }

    // Обработка одного файла (изображение или PDF)
    FileOcrResult processFile(const std::string& path,
                               const ProcessingOptions& opts = {});

    // Пакетная обработка
    std::vector<FileOcrResult> processBatch(const std::vector<std::string>& paths,
                                             const ProcessingOptions& opts = {});

private:
    std::shared_ptr<IOcrEngine> engine_;
    ImagePreprocessor preprocessor_;
    PdfRenderer pdfRenderer_;
    ProgressCallback progressCb_;

    OcrResult recognizeWithBestPreset(const cv::Mat& image);
    bool isPdf(const std::string& path);
    bool isImage(const std::string& path);
};
```

```cpp
// src/ocr/OcrPipeline.cpp
#include "OcrPipeline.h"
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

OcrPipeline::OcrPipeline(std::shared_ptr<IOcrEngine> engine)
    : engine_(std::move(engine)), pdfRenderer_(300) {}

bool OcrPipeline::isPdf(const std::string& path) {
    return fs::path(path).extension() == ".pdf";
}

bool OcrPipeline::isImage(const std::string& path) {
    auto ext = fs::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png"
        || ext == ".bmp"  || ext == ".tiff" || ext == ".tif";
}

OcrResult OcrPipeline::recognizeWithBestPreset(const cv::Mat& image) {
    auto variants = preprocessor_.processAllPresets(image);
    OcrResult best;
    best.meanConfidence = -1.f;
    for (auto& variant : variants) {
        auto result = engine_->recognize(variant);
        if (result.meanConfidence > best.meanConfidence) {
            best = std::move(result);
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
            pdfRenderer_ = PdfRenderer(opts.pdfDpi);
            images = pdfRenderer_.renderAllPages(path);
        } else if (isImage(path)) {
            cv::Mat img = cv::imread(path, cv::IMREAD_COLOR);
            if (img.empty()) throw std::runtime_error("Cannot read image: " + path);
            images.push_back(img);
        } else {
            throw std::runtime_error("Unsupported format: " + path);
        }

        engine_->setLanguage(opts.lang);

        for (size_t i = 0; i < images.size(); ++i) {
            if (progressCb_)
                progressCb_(static_cast<int>(i), static_cast<int>(images.size()),
                            "Страница " + std::to_string(i+1) + "/" + std::to_string(images.size()));

            OcrResult pageResult = opts.autoBestPreset
                ? recognizeWithBestPreset(images[i])
                : engine_->recognize(preprocessor_.process(images[i], opts.preprocessMode));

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
            progressCb_(static_cast<int>(i), static_cast<int>(paths.size()),
                        "Файл: " + fs::path(paths[i]).filename().string());
        results.push_back(processFile(paths[i], opts));
    }
    return results;
}

std::string FileOcrResult::mergedText() const {
    std::string merged;
    for (size_t i = 0; i < pages.size(); ++i) {
        if (pages.size() > 1)
            merged += "─── Страница " + std::to_string(i+1) + " ───\n\n";
        merged += pages[i].fullText + "\n\n";
    }
    return merged;
}

float FileOcrResult::averageConfidence() const {
    if (pages.empty()) return 0.f;
    float sum = 0.f;
    for (auto& p : pages) sum += p.meanConfidence;
    return sum / static_cast<float>(pages.size());
}
```

---

## Многопоточность: QThread Worker

**Правило**: вся обработка в `BatchWorker` (QThread), GUI только принимает сигналы.

```cpp
// src/gui/BatchWorker.h
#pragma once
#include <QThread>
#include <QStringList>
#include "../ocr/OcrPipeline.h"
#include "../export/TxtExporter.h"
#include "../export/DocxExporter.h"

class BatchWorker : public QThread {
    Q_OBJECT
public:
    explicit BatchWorker(std::shared_ptr<OcrPipeline> pipeline, QObject* parent = nullptr);

    void setFiles(const QStringList& files);
    void setOutputDir(const QString& dir);
    void setOptions(const ProcessingOptions& opts);
    void setExportFormats(bool txt, bool docx);
    void requestStop();

signals:
    void progressUpdated(int current, int total, const QString& message);
    void fileProcessed(const QString& file, bool success, float confidence);
    void allDone(int successCount, int failCount);
    void errorOccurred(const QString& error);

protected:
    void run() override;

private:
    std::shared_ptr<OcrPipeline> pipeline_;
    QStringList files_;
    QString outputDir_;
    ProcessingOptions options_;
    bool exportTxt_ = true;
    bool exportDocx_ = true;
    std::atomic<bool> stopRequested_{false};
};
```

```cpp
// src/gui/BatchWorker.cpp
#include "BatchWorker.h"
#include <QFileInfo>
#include <filesystem>

BatchWorker::BatchWorker(std::shared_ptr<OcrPipeline> pipeline, QObject* parent)
    : QThread(parent), pipeline_(std::move(pipeline)) {}

void BatchWorker::setFiles(const QStringList& files) { files_ = files; }
void BatchWorker::setOutputDir(const QString& dir) { outputDir_ = dir; }
void BatchWorker::setOptions(const ProcessingOptions& opts) { options_ = opts; }
void BatchWorker::setExportFormats(bool txt, bool docx) {
    exportTxt_ = txt; exportDocx_ = docx;
}
void BatchWorker::requestStop() { stopRequested_ = true; }

void BatchWorker::run() {
    int success = 0, fail = 0;
    pipeline_->setProgressCallback([this](int cur, int tot, const std::string& msg) {
        emit progressUpdated(cur, tot, QString::fromStdString(msg));
    });

    for (int i = 0; i < files_.size(); ++i) {
        if (stopRequested_) break;

        const QString& file = files_[i];
        emit progressUpdated(i, files_.size(), "Обработка: " + QFileInfo(file).fileName());

        auto result = pipeline_->processFile(file.toStdString(), options_);

        if (result.success) {
            std::string stem = std::filesystem::path(file.toStdString()).stem().string();
            std::string outDir = outputDir_.toStdString();
            std::string text = result.mergedText();

            try {
                if (exportTxt_)
                    TxtExporter::save(text, outDir + "/" + stem + ".txt");
                if (exportDocx_)
                    DocxExporter::saveStructured(result.pages.empty()
                        ? OcrResult{} : result.pages[0],
                        outDir + "/" + stem + ".docx",
                        file.toStdString());
                emit fileProcessed(file, true, result.averageConfidence());
                ++success;
            } catch (const std::exception& e) {
                emit errorOccurred(QString::fromStdString(e.what()));
                ++fail;
            }
        } else {
            emit fileProcessed(file, false, 0.f);
            emit errorOccurred(QString::fromStdString(result.errorMessage));
            ++fail;
        }
    }
    emit allDone(success, fail);
}
```
