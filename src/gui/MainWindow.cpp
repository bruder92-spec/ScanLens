#include "MainWindow.h"
#include "Theme.h"
#include "SettingsDialog.h"
#include "AboutDialog.h"
#include "../export/TxtExporter.h"
#include "../export/DocxExporter.h"
#include "../preprocessing/ImagePreprocessor.h"
#include "../preprocessing/PdfRenderer.h"
#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QFrame>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QCloseEvent>
#include <QUrl>
#include <QStatusBar>

// ─── Constructor / Destructor ─────────────────────────────────────────────────

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    config_.load();
    setAcceptDrops(true);
    setWindowTitle("ScanLensCS2 — Распознавание документов");
    setMinimumSize(960, 640);
    resize(1280, 800);

    buildMenu();

    auto* central    = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(buildToolbar());
    rootLayout->addWidget(buildBody(), 1);
    rootLayout->addWidget(buildBottomBar());
    setCentralWidget(central);

    applyTheme();
}

MainWindow::~MainWindow() {
    if (worker_ && worker_->isRunning()) {
        worker_->requestStop();
        worker_->wait(3000);
    }
}

// ─── Menu ─────────────────────────────────────────────────────────────────────

void MainWindow::buildMenu() {
    auto* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction("Открыть изображения...", this, &MainWindow::onOpenFiles);
    fileMenu->addAction("Открыть PDF...",          this, &MainWindow::onOpenPdf);
    fileMenu->addSeparator();
    fileMenu->addAction("Выход", this, &QWidget::close);

    auto* settingsMenu = menuBar()->addMenu("Настройки");
    settingsMenu->addAction("Параметры...", this, &MainWindow::onOpenSettings);

    auto* helpMenu = menuBar()->addMenu("Справка");
    helpMenu->addAction("О программе...", this, &MainWindow::onOpenAbout);
}

// ─── Toolbar ──────────────────────────────────────────────────────────────────

QWidget* MainWindow::buildToolbar() {
    auto* bar    = new QWidget();
    bar->setObjectName("toolbar");
    bar->setFixedHeight(52);
    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(8);

    auto* btnFiles = new QPushButton("Открыть изображение");
    auto* btnPdf   = new QPushButton("Открыть PDF");
    connect(btnFiles, &QPushButton::clicked, this, &MainWindow::onOpenFiles);
    connect(btnPdf,   &QPushButton::clicked, this, &MainWindow::onOpenPdf);
    layout->addWidget(btnFiles);
    layout->addWidget(btnPdf);
    layout->addStretch();

    auto* lblEngine = new QLabel("Движок");
    lblEngine->setProperty("dim", "true");
    layout->addWidget(lblEngine);

    engineCombo_ = new QComboBox();
    for (const auto& info : EngineFactory::instance().availableEngines()) {
        engineCombo_->addItem(QString::fromStdString(info.displayName),
                              QString::fromStdString(info.id));
    }
    int idx = engineCombo_->findData(config_.engine);
    engineCombo_->setCurrentIndex(idx >= 0 ? idx : 0);
    connect(engineCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onEngineChanged);
    layout->addWidget(engineCombo_);

    auto* lblCpu = new QLabel("CPU");
    lblCpu->setProperty("dim", "true");
    layout->addWidget(lblCpu);

    return bar;
}

// ─── Body ─────────────────────────────────────────────────────────────────────

QSplitter* MainWindow::buildBody() {
    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(buildSidebar());
    splitter->addWidget(buildRightPanel());
    splitter->setSizes({240, 1040});
    return splitter;
}

QWidget* MainWindow::buildSidebar() {
    auto* panel  = new QWidget();
    panel->setMinimumWidth(180);
    panel->setMaximumWidth(300);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(8, 8, 4, 8);
    layout->setSpacing(6);

    auto* hdr = new QLabel("ФАЙЛЫ");
    hdr->setObjectName("sidebar_header");
    layout->addWidget(hdr);

    fileList_ = new QListWidget();
    fileList_->setSpacing(0);
    connect(fileList_, &QListWidget::currentItemChanged,
            this, &MainWindow::onFileSelected);
    layout->addWidget(fileList_, 1);

    auto* btnRemove = new QPushButton("Удалить");
    auto* btnClear  = new QPushButton("Очистить список");
    connect(btnRemove, &QPushButton::clicked, this, &MainWindow::onRemoveSelected);
    connect(btnClear,  &QPushButton::clicked, this, &MainWindow::onClearFiles);
    layout->addWidget(btnRemove);
    layout->addWidget(btnClear);

    return panel;
}

QWidget* MainWindow::buildRightPanel() {
    auto* panel  = new QWidget();
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(4, 0, 0, 0);
    layout->setSpacing(0);

    auto* hSplit = new QSplitter(Qt::Horizontal);
    hSplit->setChildrenCollapsible(false);

    // Preview
    auto* prevWrap   = new QWidget();
    auto* prevLayout = new QVBoxLayout(prevWrap);
    prevLayout->setContentsMargins(0, 8, 8, 4);
    prevLayout->setSpacing(4);
    auto* prevHdr = new QLabel("ПРЕДПРОСМОТР");
    prevHdr->setObjectName("sidebar_header");
    prevLayout->addWidget(prevHdr);
    imageViewer_ = new ImageViewer();
    prevLayout->addWidget(imageViewer_);
    hSplit->addWidget(prevWrap);

    // Result
    auto* resWrap   = new QWidget();
    auto* resLayout = new QVBoxLayout(resWrap);
    resLayout->setContentsMargins(0, 4, 8, 8);
    resLayout->setSpacing(0);
    resultHeader_ = new QLabel("Результат");
    resultHeader_->setObjectName("result_header");
    resLayout->addWidget(resultHeader_);
    resultEdit_ = new QTextEdit();
    resultEdit_->setPlaceholderText(
        "Здесь появится распознанный текст.\n\n"
        "Перетащите файлы в окно или используйте «Открыть изображение».");
    resLayout->addWidget(resultEdit_, 1);
    hSplit->addWidget(resWrap);

    hSplit->setSizes({560, 560});
    layout->addWidget(hSplit);
    return panel;
}

// ─── Bottom bar ───────────────────────────────────────────────────────────────

QWidget* MainWindow::buildBottomBar() {
    auto* bar    = new QWidget();
    bar->setObjectName("bottom_bar");
    auto* outer  = new QVBoxLayout(bar);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // Progress row
    auto* progRow    = new QWidget();
    progRow->setFixedHeight(28);
    auto* progLayout = new QHBoxLayout(progRow);
    progLayout->setContentsMargins(12, 4, 12, 0);
    progLayout->setSpacing(8);
    progressBar_ = new QProgressBar();
    progressBar_->setFixedHeight(6);
    progressBar_->setVisible(false);
    progressBar_->setTextVisible(false);
    progLayout->addWidget(progressBar_, 1);
    progressLabel_ = new QLabel();
    progressLabel_->setObjectName("progress_label");
    progLayout->addWidget(progressLabel_);
    outer->addWidget(progRow);

    // Action row
    auto* actionRow    = new QWidget();
    actionRow->setFixedHeight(52);
    auto* actionLayout = new QHBoxLayout(actionRow);
    actionLayout->setContentsMargins(12, 8, 12, 8);
    actionLayout->setSpacing(8);

    btnRecognize_ = new QPushButton("Распознать всё");
    btnRecognize_->setProperty("primary", "true");
    btnRecognize_->setMinimumWidth(130);
    btnStop_ = new QPushButton("Стоп");
    btnStop_->setEnabled(false);
    connect(btnRecognize_, &QPushButton::clicked, this, &MainWindow::onRecognize);
    connect(btnStop_,      &QPushButton::clicked, this, &MainWindow::onStop);
    actionLayout->addWidget(btnRecognize_);
    actionLayout->addWidget(btnStop_);
    actionLayout->addStretch();

    auto* sep = new QFrame();
    sep->setFrameShape(QFrame::VLine);
    sep->setFixedWidth(1);
    actionLayout->addWidget(sep);

    auto* lblSave = new QLabel("Сохранить:");
    lblSave->setProperty("dim", "true");
    actionLayout->addWidget(lblSave);

    for (const auto& [fmt, label] : std::initializer_list<std::pair<const char*, const char*>>{
        {"txt", "TXT"}, {"docx", "DOCX"}
    }) {
        auto* btn = new QPushButton(label);
        btn->setMinimumWidth(60);
        QString f = fmt;
        connect(btn, &QPushButton::clicked, this, [this, f] { onSaveResult(f); });
        actionLayout->addWidget(btn);
    }

    outer->addWidget(actionRow);
    return bar;
}

// ─── Theme ────────────────────────────────────────────────────────────────────

void MainWindow::applyTheme() {
    setStyleSheet(getQss(config_.theme));
    refreshListColors();
}

void MainWindow::refreshListColors() {
    for (int i = 0; i < fileList_->count(); ++i) {
        auto* item = fileList_->item(i);
        QString path = item->data(Qt::UserRole).toString();
        auto status  = fileStatuses_.value(path, FileStatus::Pending);
        item->setForeground(statusColor(config_.theme, statusToStr(status)));
    }
}

// ─── File management ─────────────────────────────────────────────────────────

QString MainWindow::statusPrefix(FileStatus s) {
    switch (s) {
        case FileStatus::Pending: return "  ";
        case FileStatus::Active:  return "▸ ";
        case FileStatus::Ok:      return "✓ ";
        case FileStatus::Error:   return "✗ ";
    }
    return "  ";
}

QString MainWindow::statusToStr(FileStatus s) {
    switch (s) {
        case FileStatus::Ok:     return "ok";
        case FileStatus::Error:  return "err";
        case FileStatus::Active: return "active";
        default:                 return "pending";
    }
}

void MainWindow::addFile(const QString& path) {
    for (int i = 0; i < fileList_->count(); ++i) {
        if (fileList_->item(i)->data(Qt::UserRole).toString() == path)
            return;
    }
    fileStatuses_[path] = FileStatus::Pending;
    auto* item = new QListWidgetItem(
        statusPrefix(FileStatus::Pending) + QFileInfo(path).fileName());
    item->setData(Qt::UserRole, path);
    item->setToolTip(path);
    item->setForeground(statusColor(config_.theme, "pending"));
    fileList_->addItem(item);
}

void MainWindow::addFiles(const QStringList& paths) {
    static const QStringList exts = {
        "jpg","jpeg","png","bmp","tiff","tif","pdf"
    };
    for (const QString& p : paths) {
        if (exts.contains(QFileInfo(p).suffix().toLower()))
            addFile(p);
    }
}

void MainWindow::setItemStatus(const QString& path, FileStatus status) {
    fileStatuses_[path] = status;
    for (int i = 0; i < fileList_->count(); ++i) {
        auto* item = fileList_->item(i);
        if (item->data(Qt::UserRole).toString() == path) {
            item->setText(statusPrefix(status) + QFileInfo(path).fileName());
            item->setForeground(statusColor(config_.theme, statusToStr(status)));
            break;
        }
    }
}

// ─── Engine ───────────────────────────────────────────────────────────────────

std::shared_ptr<OcrPipeline> MainWindow::getOrCreatePipeline() {
    if (!pipeline_) {
        QString engineId = engineCombo_->currentData().toString();
        try {
            currentEngine_ = EngineFactory::instance().create(
                engineId.toStdString(), config_.language.toStdString());
            pipeline_ = std::make_shared<OcrPipeline>(currentEngine_);
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Ошибка движка",
                QString::fromStdString(e.what()));
            return nullptr;
        }
    }
    return pipeline_;
}

ProcessingOptions MainWindow::buildOptions() const {
    ProcessingOptions opts;
    opts.lang           = config_.language.toStdString();
    opts.psmMode        = 3;    // always PSM_AUTO
    opts.pdfDpi         = config_.pdfDpi;
    opts.skipPreprocess = true; // raw image → Tesseract, no preprocessing
    opts.autoBestPreset = false;
    return opts;
}

void MainWindow::setProcessingState(bool processing) {
    btnRecognize_->setEnabled(!processing);
    btnStop_->setEnabled(processing);
    engineCombo_->setEnabled(!processing);
    progressBar_->setVisible(processing);
    if (!processing) {
        progressLabel_->clear();
        progressBar_->setValue(0);
    }
}

// ─── Slots ────────────────────────────────────────────────────────────────────

void MainWindow::onOpenFiles() {
    QStringList paths = QFileDialog::getOpenFileNames(
        this, "Открыть изображения", config_.lastOpenDir,
        "Изображения (*.jpg *.jpeg *.png *.bmp *.tiff *.tif);;Все файлы (*)");
    if (!paths.isEmpty()) {
        config_.lastOpenDir = QFileInfo(paths.first()).absolutePath();
        addFiles(paths);
    }
}

void MainWindow::onOpenPdf() {
    QString path = QFileDialog::getOpenFileName(
        this, "Открыть PDF", config_.lastOpenDir, "PDF файлы (*.pdf)");
    if (!path.isEmpty()) {
        config_.lastOpenDir = QFileInfo(path).absolutePath();
        addFile(path);
    }
}

void MainWindow::onRemoveSelected() {
    int row = fileList_->currentRow();
    if (row < 0) return;
    auto* item = fileList_->takeItem(row);
    if (!item) return;
    QString path = item->data(Qt::UserRole).toString();
    fileStatuses_.remove(path);
    resultTexts_.remove(path);
    resultConfs_.remove(path);
    delete item;
}

void MainWindow::onClearFiles() {
    fileList_->clear();
    fileStatuses_.clear();
    resultTexts_.clear();
    resultConfs_.clear();
    resultEdit_->clear();
    resultHeader_->setText("Результат");
    imageViewer_->clearImage();
}

void MainWindow::onEngineChanged(int) {
    pipeline_.reset();
    currentEngine_.reset();
}

void MainWindow::onFileSelected(QListWidgetItem* current, QListWidgetItem*) {
    if (!current) return;
    QString path = current->data(Qt::UserRole).toString();

    // Show result text if available
    if (resultTexts_.contains(path)) {
        resultEdit_->setPlainText(resultTexts_[path]);
        resultHeader_->setText(
            QString("Результат  —  %1  •  %2%")
                .arg(engineCombo_->currentText())
                .arg(static_cast<double>(resultConfs_.value(path, 0.f)), 0, 'f', 1));
    } else {
        resultEdit_->clear();
        resultHeader_->setText("Результат");
    }

    // Show image preview
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) {
        QPixmap px(path);
        if (!px.isNull())
            imageViewer_->setPixmap(px);
        else
            imageViewer_->clearImage();
    } else {
        try {
            PdfRenderer renderer(150);
            cv::Mat page = renderer.renderPage(path.toStdString(), 0);
            if (!page.empty()) {
                cv::Mat rgb;
                cv::cvtColor(page, rgb, cv::COLOR_BGR2RGB);
                QImage img(rgb.data, rgb.cols, rgb.rows,
                           static_cast<int>(rgb.step), QImage::Format_RGB888);
                imageViewer_->setPixmap(QPixmap::fromImage(img.copy()));
            } else {
                imageViewer_->clearImage();
            }
        } catch (...) {
            imageViewer_->clearImage();
        }
    }
}

void MainWindow::onRecognize() {
    if (fileList_->count() == 0) {
        QMessageBox::information(this, "Нет файлов",
                                 "Добавьте файлы для распознавания.");
        return;
    }

    QStringList files;
    for (int i = 0; i < fileList_->count(); ++i)
        files.append(fileList_->item(i)->data(Qt::UserRole).toString());

    pipeline_.reset();
    currentEngine_.reset();
    QString engineId = engineCombo_->currentData().toString();
    QString lang = config_.language;

    worker_ = std::make_unique<BatchWorker>([engineId, lang]() {
        auto engine = EngineFactory::instance().create(
            engineId.toStdString(), lang.toStdString());
        return std::make_shared<OcrPipeline>(engine);
    }, this);
    worker_->setFiles(files);
    worker_->setOptions(buildOptions());
    worker_->setExportFormats(false, false);

    connect(worker_.get(), &BatchWorker::progressUpdated,
            this, &MainWindow::onProgressUpdated);
    connect(worker_.get(), &BatchWorker::resultReady,
            this, &MainWindow::onResultReady);
    connect(worker_.get(), &BatchWorker::fileProcessed,
            this, &MainWindow::onFileProcessed);
    connect(worker_.get(), &BatchWorker::allDone,
            this, &MainWindow::onAllDone);
    connect(worker_.get(), &BatchWorker::errorOccurred,
            this, &MainWindow::onErrorOccurred);

    progressBar_->setRange(0, files.size());
    setProcessingState(true);
    worker_->start();
}

void MainWindow::onStop() {
    if (worker_) worker_->requestStop();
    statusBar()->showMessage("Остановка...");
}

void MainWindow::onSaveResult(const QString& fmt) {
    auto* current = fileList_->currentItem();
    QString path  = current ? current->data(Qt::UserRole).toString() : QString();

    QString text;
    if (!path.isEmpty() && resultTexts_.contains(path))
        text = resultTexts_[path];
    else if (!resultTexts_.isEmpty())
        text = resultTexts_.begin().value();

    if (text.isEmpty()) {
        QMessageBox::information(this, "Нет данных",
                                 "Сначала распознайте хотя бы один файл.");
        return;
    }

    QString filter = fmt == "txt"
        ? "TXT файл (*.txt)"
        : "Word документ (*.docx)";
    QString savePath = QFileDialog::getSaveFileName(
        this, "Сохранить результат", config_.lastSaveDir, filter);
    if (savePath.isEmpty()) return;
    config_.lastSaveDir = QFileInfo(savePath).absolutePath();

    try {
        if (fmt == "txt") {
            TxtExporter::save(text.toStdString(), savePath.toStdString());
        } else {
            OcrResult dummy;
            dummy.fullText = text.toStdString();
            DocxExporter::saveStructured(dummy, savePath.toStdString(),
                                         path.toStdString());
        }
        config_.save();
        statusBar()->showMessage("Сохранено: " + savePath);
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка сохранения",
                              QString::fromStdString(e.what()));
    }
}

void MainWindow::onOpenSettings() {
    SettingsDialog dlg(config_, this);
    if (dlg.exec() == QDialog::Accepted) {
        applyTheme();
        pipeline_.reset();
        currentEngine_.reset();
        // Re-sync engine combo
        int idx = engineCombo_->findData(config_.engine);
        if (idx >= 0) engineCombo_->setCurrentIndex(idx);
    }
}

void MainWindow::onOpenAbout() {
    AboutDialog dlg(this);
    dlg.exec();
}

void MainWindow::onProgressUpdated(int current, int total, const QString& msg) {
    progressBar_->setRange(0, total);
    progressBar_->setValue(current);
    progressLabel_->setText(
        QString("%1 / %2  %3").arg(current + 1).arg(total).arg(msg));
    statusBar()->showMessage(msg);
}

void MainWindow::onResultReady(const QString& file, const QString& text, float conf) {
    resultTexts_[file] = text;
    resultConfs_[file]  = conf;
    // If this file is currently selected, show result immediately
    auto* cur = fileList_->currentItem();
    if (cur && cur->data(Qt::UserRole).toString() == file) {
        resultEdit_->setPlainText(text);
        resultHeader_->setText(
            QString("Результат  —  %1  •  %2%")
                .arg(engineCombo_->currentText())
                .arg(static_cast<double>(conf), 0, 'f', 1));
    }
}

void MainWindow::onFileProcessed(const QString& file, bool success, float) {
    setItemStatus(file, success ? FileStatus::Ok : FileStatus::Error);
}

void MainWindow::onAllDone(int success, int fail) {
    setProcessingState(false);
    progressBar_->setValue(progressBar_->maximum());
    QString msg = QString("Готово: %1 распознано").arg(success);
    if (fail > 0) msg += QString(", %1 с ошибками").arg(fail);
    statusBar()->showMessage(msg);
    config_.save();
}

void MainWindow::onErrorOccurred(const QString& error) {
    statusBar()->showMessage("Ошибка: " + error);
}

// ─── Drag & Drop ──────────────────────────────────────────────────────────────

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e) {
    QStringList paths;
    for (const QUrl& url : e->mimeData()->urls()) {
        QString p = url.toLocalFile();
        QFileInfo fi(p);
        if (fi.isDir()) {
            QDir dir(p);
            for (const QFileInfo& f : dir.entryInfoList(
                {"*.jpg","*.jpeg","*.png","*.bmp","*.tiff","*.tif","*.pdf"},
                QDir::Files))
                paths.append(f.absoluteFilePath());
        } else {
            paths.append(p);
        }
    }
    addFiles(paths);
}

void MainWindow::closeEvent(QCloseEvent* e) {
    if (worker_ && worker_->isRunning()) {
        worker_->requestStop();
        worker_->wait(3000);
    }
    config_.save();
    e->accept();
}
