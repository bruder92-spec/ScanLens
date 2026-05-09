#include "AboutDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QDesktopServices>
#include <QUrl>
#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>

AboutDialog::AboutDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("ScanLens — О программе");
    setFixedWidth(420);
    setModal(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 28, 28, 24);
    layout->setSpacing(0);

    // App name
    auto* lblName = new QLabel("ScanLens");
    QFont nameFont = lblName->font();
    nameFont.setPointSize(18);
    nameFont.setBold(true);
    lblName->setFont(nameFont);
    layout->addWidget(lblName);
    layout->addSpacing(6);

    // Version
    auto* lblVersion = new QLabel(
        QString("Версия %1").arg(QCoreApplication::applicationVersion()));
    lblVersion->setProperty("dim", "true");
    layout->addWidget(lblVersion);
    layout->addSpacing(4);

    // Description
    auto* lblDesc = new QLabel("Распознавание текста на изображениях и PDF");
    lblDesc->setProperty("dim", "true");
    layout->addWidget(lblDesc);
    layout->addSpacing(4);

    // Copyright
    auto* lblCopy = new QLabel("© 2026 Varzakov Stanislav");
    lblCopy->setProperty("dim", "true");
    layout->addWidget(lblCopy);
    layout->addSpacing(16);

    // Separator
    auto* sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    sep->setFrameShadow(QFrame::Sunken);
    layout->addWidget(sep);
    layout->addSpacing(14);

    // Engine info
    auto* lblEngine = new QLabel(
        "Движок: Tesseract 5 LSTM  ·  tessdata_best");
    lblEngine->setProperty("dim", "true");
    layout->addWidget(lblEngine);
    layout->addSpacing(20);

    // Notices button
    auto* btnNotices = new QPushButton(
        "Лицензии сторонних компонентов (NOTICES.txt)");
    connect(btnNotices, &QPushButton::clicked, this, [this] {
        QString path = QDir(QCoreApplication::applicationDirPath())
                           .filePath("NOTICES.txt");
        if (QFileInfo::exists(path))
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        else
            QMessageBox::warning(this, "Файл не найден",
                "Файл NOTICES.txt не найден рядом с исполняемым файлом.");
    });
    layout->addWidget(btnNotices);
    layout->addSpacing(20);

    // Close button
    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto* btnClose = new QPushButton("Закрыть");
    btnClose->setMinimumWidth(90);
    btnClose->setDefault(true);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    btnRow->addWidget(btnClose);
    layout->addLayout(btnRow);
}
