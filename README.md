# ScanLens

Офлайн-приложение для распознавания текста (OCR) на изображениях и PDF-документах. Работает без подключения к Интернету, не требует установки.

![Platform](https://img.shields.io/badge/platform-Windows%2010%2B-blue)
![License](https://img.shields.io/badge/license-proprietary-lightgrey)
![Qt](https://img.shields.io/badge/Qt-6.7-green)
![Tesseract](https://img.shields.io/badge/Tesseract-5%20LSTM-orange)

---

## Возможности

- Распознавание текста на изображениях (JPG, PNG, BMP, TIFF) и PDF
- Поддержка русского и английского языков (модели tessdata_best)
- Предпросмотр файлов перед обработкой
- Пакетная обработка нескольких файлов
- Экспорт результата в TXT и DOCX
- Тёмная и светлая темы интерфейса
- Настройка DPI для конвертации PDF
- Перетаскивание файлов в окно приложения

## Скриншот

> _Добавь скриншот приложения сюда_

## Системные требования

| | |
|---|---|
| ОС | Windows 10 x64 или новее |
| RAM | 512 МБ (рекомендуется 2 ГБ) |
| Дисковое пространство | ~600 МБ |
| Интернет | Не требуется |

## Запуск

1. Скачай архив из раздела [Releases](../../releases)
2. Распакуй в любую папку
3. Запусти `ScanLens.exe`

> Установка не требуется. Все зависимости включены в дистрибутив.

## Сборка из исходников

### Требования

| Компонент | Версия |
|-----------|--------|
| Windows | 10 x64+ |
| MSVC Build Tools | 2019 (v142) |
| CMake | 3.20+ |
| Qt | 6.7.x (`msvc2019_64`) |
| vcpkg | актуальная |
| Ninja | актуальная |

Qt устанавливается через [aqtinstall](https://github.com/miurahr/aqtinstall):
```bash
pip install aqtinstall
aqt install-qt windows desktop 6.7.3 win64_msvc2019_64
aqt install-qt windows desktop 6.7.3 win64_msvc2019_64 -m qtpdf
```

### Tessdata (языковые модели)

Скачай модели [tessdata_best](https://github.com/tesseract-ocr/tessdata_best) и помести в `models/tessdata/`:
```
models/
  tessdata/
    rus.traineddata
    eng.traineddata
```

### Сборка

```bash
cmake -S . -B build -G Ninja ^
      -DCMAKE_BUILD_TYPE=Release ^
      -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake ^
      -DCMAKE_PREFIX_PATH=C:/Qt/6.7.3/msvc2019_64

cmake --build build --target ScanLens
```

### Дистрибутив

```bash
mkdir Distr
copy build\ScanLens.exe Distr\
windeployqt --release Distr\ScanLens.exe
# скопируй DLL из build\ и папку models\ в Distr\
```

## Структура проекта

```
ScanLensCS2/
├── src/
│   ├── gui/           — MainWindow, диалоги, виджеты
│   ├── ocr/           — интерфейс IOcrEngine, TesseractEngine, OcrPipeline
│   ├── preprocessing/ — ImagePreprocessor, PdfRenderer (Qt PDF)
│   ├── export/        — TxtExporter, DocxExporter
│   └── utils/         — AppConfig, Logger, LeptonicaRAII
├── assets/            — иконка приложения
├── models/tessdata/   — языковые модели Tesseract (не включены в репозиторий)
├── CMakeLists.txt
├── vcpkg.json
└── NOTICES.txt        — лицензии сторонних компонентов
```

## Используемые компоненты

| Компонент | Версия | Лицензия |
|-----------|--------|----------|
| [Qt](https://www.qt.io/) | 6.7 | LGPL 3.0 |
| [OpenCV](https://opencv.org/) | 4.x | Apache 2.0 |
| [Tesseract OCR](https://github.com/tesseract-ocr/tesseract) | 5 LSTM | Apache 2.0 |
| [tessdata_best](https://github.com/tesseract-ocr/tessdata_best) | — | Apache 2.0 |
| [Qt PDF](https://doc.qt.io/qt-6/qtpdf-index.html) (PDFium) | 6.7 | LGPL 3.0 / BSD |
| [libzip](https://libzip.org/) | — | BSD 3-Clause |

Полные тексты лицензий: [NOTICES.txt](NOTICES.txt)

## Лицензия

Исходный код © 2026 Varzakov Stanislav. Все права защищены.

Сторонние компоненты распространяются под своими лицензиями (см. [NOTICES.txt](NOTICES.txt)).
