#include "BatchWorker.h"
#include <QFileInfo>
#include <filesystem>

BatchWorker::BatchWorker(PipelineFactory factory, QObject* parent)
    : QThread(parent), pipelineFactory_(std::move(factory)) {}

void BatchWorker::setFiles(const QStringList& files) { files_ = files; }
void BatchWorker::setOutputDir(const QString& dir)   { outputDir_ = dir; }
void BatchWorker::setOptions(const ProcessingOptions& opts) { options_ = opts; }
void BatchWorker::setExportFormats(bool txt, bool docx) {
    exportTxt_ = txt;
    exportDocx_ = docx;
}
void BatchWorker::requestStop() { stopRequested_ = true; }

void BatchWorker::run() {
    stopRequested_ = false;
    int success = 0, fail = 0;

    emit progressUpdated(0, files_.size(), "Инициализация движка...");
    std::shared_ptr<OcrPipeline> pipeline;
    try {
        pipeline = pipelineFactory_();
    } catch (const std::exception& e) {
        emit errorOccurred(QString::fromStdString(e.what()));
        emit allDone(0, files_.size());
        return;
    }
    if (!pipeline) {
        emit errorOccurred("Не удалось создать OCR движок");
        emit allDone(0, files_.size());
        return;
    }

    if (stopRequested_) {
        emit allDone(0, 0);
        return;
    }

    pipeline->setProgressCallback([this](int cur, int tot, const std::string& msg) {
        emit progressUpdated(cur, tot, QString::fromStdString(msg));
    });
    pipeline->setStopCallback([this]() { return stopRequested_.load(); });

    for (int i = 0; i < files_.size(); ++i) {
        if (stopRequested_) break;

        const QString& file = files_[i];
        emit progressUpdated(i, files_.size(),
                             "Обработка: " + QFileInfo(file).fileName());

        auto result = pipeline->processFile(file.toStdString(), options_);

        if (result.success) {
            std::string stem = std::filesystem::path(
                file.toStdString()).stem().string();
            std::string outDir = outputDir_.toStdString();
            std::string text = result.mergedText();

            try {
                if (exportTxt_)
                    TxtExporter::save(text, outDir + "/" + stem + ".txt");

                if (exportDocx_) {
                    const OcrResult& firstPage = result.pages.empty()
                        ? OcrResult{} : result.pages[0];
                    DocxExporter::saveStructured(firstPage,
                        outDir + "/" + stem + ".docx",
                        file.toStdString());
                }

                emit resultReady(file, QString::fromStdString(text),
                                result.averageConfidence());
                emit fileProcessed(file, true, result.averageConfidence());
                ++success;
            } catch (const std::exception& e) {
                emit errorOccurred(QString::fromStdString(e.what()));
                emit fileProcessed(file, false, 0.f);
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
