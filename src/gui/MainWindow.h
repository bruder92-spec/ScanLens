#pragma once
#include <QMainWindow>
#include <QListWidget>
#include <QTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QComboBox>
#include <QSplitter>
#include <QPushButton>
#include <QHash>
#include <memory>
#include "../ocr/OcrPipeline.h"
#include "../ocr/EngineFactory.h"
#include "../utils/AppConfig.h"
#include "BatchWorker.h"
#include "ImageViewer.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    enum class FileStatus { Pending, Active, Ok, Error };

    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;
    void closeEvent(QCloseEvent* e) override;

private slots:
    void onOpenFiles();
    void onOpenPdf();
    void onRemoveSelected();
    void onClearFiles();
    void onEngineChanged(int index);
    void onFileSelected(QListWidgetItem* current, QListWidgetItem* previous);
    void onRecognize();
    void onStop();
    void onSaveResult(const QString& fmt);
    void onOpenSettings();
    void onOpenAbout();
    void onProgressUpdated(int current, int total, const QString& msg);
    void onResultReady(const QString& file, const QString& text, float confidence);
    void onFileProcessed(const QString& file, bool success, float confidence);
    void onAllDone(int success, int fail);
    void onErrorOccurred(const QString& error);

private:
    QWidget*     buildToolbar();
    QSplitter*   buildBody();
    QWidget*     buildSidebar();
    QWidget*     buildRightPanel();
    QWidget*     buildBottomBar();
    void         buildMenu();

    void addFile(const QString& path);
    void addFiles(const QStringList& paths);
    void setItemStatus(const QString& path, FileStatus status);
    void refreshListColors();
    void setProcessingState(bool processing);
    void applyTheme();
    ProcessingOptions            buildOptions() const;
    std::shared_ptr<OcrPipeline> getOrCreatePipeline();

    static QString statusPrefix(FileStatus s);
    static QString statusToStr(FileStatus s);

    // Config
    AppConfig config_;

    // Engine (lazy)
    std::shared_ptr<IOcrEngine>  currentEngine_;
    std::shared_ptr<OcrPipeline> pipeline_;

    // File data
    QHash<QString, FileStatus> fileStatuses_;
    QHash<QString, QString>    resultTexts_;
    QHash<QString, float>      resultConfs_;

    // Widgets
    QComboBox*    engineCombo_   = nullptr;
    ImageViewer*  imageViewer_   = nullptr;
    QTextEdit*    resultEdit_    = nullptr;
    QLabel*       resultHeader_  = nullptr;
    QListWidget*  fileList_      = nullptr;
    QProgressBar* progressBar_   = nullptr;
    QLabel*       progressLabel_ = nullptr;
    QPushButton*  btnRecognize_  = nullptr;
    QPushButton*  btnStop_       = nullptr;

    // Worker
    std::unique_ptr<BatchWorker> worker_;
};
