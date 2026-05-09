#include "SettingsDialog.h"
#include "../ocr/EngineFactory.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QRadioButton>
#include <QLabel>
#include <QDialogButtonBox>

SettingsDialog::SettingsDialog(AppConfig& config, QWidget* parent)
    : QDialog(parent), config_(config)
{
    setWindowTitle("Настройки");
    setMinimumWidth(440);
    setModal(true);
    setupUi();
}

void SettingsDialog::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    // ── OCR Engine ────────────────────────────────────────────────────────────
    auto* engineGroup = new QGroupBox("OCR движок");
    auto* egLayout    = new QVBoxLayout(engineGroup);
    egLayout->setSpacing(6);
    engineGroup_ = new QButtonGroup(this);

    for (const auto& info : EngineFactory::instance().availableEngines()) {
        auto* rb = new QRadioButton(QString::fromStdString(info.displayName));
        rb->setProperty("engine_id", QString::fromStdString(info.id));
        if (config_.engine == QString::fromStdString(info.id))
            rb->setChecked(true);
        engineGroup_->addButton(rb);

        auto* row  = new QHBoxLayout();
        auto* hint = new QLabel(QString::fromStdString(info.description));
        hint->setProperty("dim", "true");
        row->addWidget(rb);
        row->addStretch();
        row->addWidget(hint);
        egLayout->addLayout(row);
    }
    layout->addWidget(engineGroup);

    // ── Language ──────────────────────────────────────────────────────────────
    auto* langGroup = new QGroupBox("Язык распознавания");
    auto* lgLayout  = new QHBoxLayout(langGroup);
    langCombo_ = new QComboBox();
    langCombo_->addItem("Русский + English", "rus+eng");
    langCombo_->addItem("Только русский",    "rus");
    langCombo_->addItem("Только English",    "eng");
    int li = langCombo_->findData(config_.language);
    langCombo_->setCurrentIndex(li >= 0 ? li : 0);
    lgLayout->addWidget(langCombo_);
    lgLayout->addStretch();
    layout->addWidget(langGroup);

    // ── PDF DPI ───────────────────────────────────────────────────────────────
    auto* pdfGroup  = new QGroupBox("Качество конвертации PDF");
    auto* pdfLayout = new QHBoxLayout(pdfGroup);
    pdfLayout->addWidget(new QLabel("DPI:"));
    dpiCombo_ = new QComboBox();
    dpiCombo_->addItem("150", 150);
    dpiCombo_->addItem("200", 200);
    dpiCombo_->addItem("300", 300);
    dpiCombo_->addItem("600", 600);
    int di = dpiCombo_->findData(config_.pdfDpi);
    dpiCombo_->setCurrentIndex(di >= 0 ? di : 2);
    auto* dpiHint = new QLabel("300 — оптимально для большинства документов");
    dpiHint->setProperty("dim", "true");
    pdfLayout->addWidget(dpiCombo_);
    pdfLayout->addWidget(dpiHint);
    pdfLayout->addStretch();
    layout->addWidget(pdfGroup);

    // ── Theme ─────────────────────────────────────────────────────────────────
    auto* themeGroup  = new QGroupBox("Интерфейс");
    auto* themeLayout = new QHBoxLayout(themeGroup);
    themeLayout->addWidget(new QLabel("Тема:"));
    themeCombo_ = new QComboBox();
    themeCombo_->addItem("Тёмная", "dark");
    themeCombo_->addItem("Светлая", "light");
    int ti = themeCombo_->findData(config_.theme);
    themeCombo_->setCurrentIndex(ti >= 0 ? ti : 0);
    themeLayout->addWidget(themeCombo_);
    themeLayout->addStretch();
    layout->addWidget(themeGroup);

    // ── Buttons ───────────────────────────────────────────────────────────────
    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { apply(); accept(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void SettingsDialog::apply() {
    for (auto* btn : engineGroup_->buttons()) {
        if (btn->isChecked()) {
            config_.engine = btn->property("engine_id").toString();
            break;
        }
    }
    config_.language = langCombo_->currentData().toString();
    config_.pdfDpi   = dpiCombo_->currentData().toInt();
    config_.theme    = themeCombo_->currentData().toString();
    config_.save();
}
