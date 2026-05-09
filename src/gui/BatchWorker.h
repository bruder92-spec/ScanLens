#pragma once
#include <QThread>
#include <QStringList>
#include <atomic>
#include <functional>
#include "../ocr/OcrPipeline.h"
#include "../export/TxtExporter.h"
#include "../export/DocxExporter.h"

class BatchWorker : public QThread {
    Q_OBJECT
public:
    using PipelineFactory = std::function<std::shared_ptr<OcrPipeline>()>;

    explicit BatchWorker(PipelineFactory factory, QObject* parent = nullptr);

    void setFiles(const QStringList& files);
    void setOutputDir(const QString& dir);
    void setOptions(const ProcessingOptions& opts);
    void setExportFormats(bool txt, bool docx);
    void requestStop();

signals:
    void progressUpdated(int current, int total, const QString& message);
    void resultReady(const QString& file, const QString& mergedText, float confidence);
    void fileProcessed(const QString& file, bool success, float confidence);
    void allDone(int successCount, int failCount);
    void errorOccurred(const QString& error);

protected:
    void run() override;

private:
    PipelineFactory pipelineFactory_;
    QStringList files_;
    QString outputDir_;
    ProcessingOptions options_;
    bool exportTxt_ = true;
    bool exportDocx_ = true;
    std::atomic<bool> stopRequested_{false};
};
