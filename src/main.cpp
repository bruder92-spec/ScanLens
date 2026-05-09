#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include "gui/MainWindow.h"
#include "ocr/EngineFactory.h"
#include "ocr/TesseractEngine.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("ScanLens");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("ScanLens");

    // Путь к tessdata относительно исполняемого файла (portable)
    std::string tessdata = QDir(app.applicationDirPath())
                               .filePath("models/tessdata")
                               .toStdString();

    // Проверить наличие tessdata
    if (!QFileInfo(QString::fromStdString(tessdata + "/rus.traineddata")).exists()) {
        QMessageBox::critical(nullptr, "Отсутствуют данные Tesseract",
            QString("Файл rus.traineddata не найден в:\n%1\n\n"
                    "Скачайте tessdata_best и поместите файлы\n"
                    "rus.traineddata и eng.traineddata в указанную папку.\n\n"
                    "https://github.com/tesseract-ocr/tessdata_best")
                .arg(QString::fromStdString(tessdata)));
        return 1;
    }

    // ─── Регистрация OCR движков ───────────────────────────────────────────────
    // Для добавления нового движка: реализовать IOcrEngine + добавить строки ниже

    EngineFactory::instance().registerEngine(
        {"tesseract", "Tesseract 5", "Классический движок, надёжная кириллица"},
        [tessdata](const std::string& lang) {
            return std::make_shared<TesseractEngine>(tessdata, lang);
        }
    );

    // ─── Запуск ───────────────────────────────────────────────────────────────
    MainWindow window;
    window.show();
    return app.exec();
}
