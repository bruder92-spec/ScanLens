# Проект: Russian Document OCR Desktop App (C++)

## Цель
Создать полностью **оффлайн** десктопное приложение на C++ для высококачественного распознавания **русскоязычных документов** (сканы, фото, PDF-страницы).

## Единственный OCR-движок: Tesseract 5+
- Только **Tesseract** — надёжный, зрелый, с отличной поддержкой кириллицы.
- Никакого PaddleOCR: готовых ONNX-моделей с кириллицей нет, дообучение вне scope.
- Никакого GPU, никакого интернета.

## Ключевые требования
| Требование | Детали |
|---|---|
| Язык OCR | русский (`rus`) + русский+английский (`rus+eng`) |
| Движок | Tesseract 5+ с `tessdata_best` |
| Предобработка | OpenCV 4.x |
| Ввод | JPG, PNG, BMP, TIFF, PDF (через Poppler) |
| Экспорт | TXT (UTF-8) + DOCX (через libzip/OOXML) |
| GUI | Qt6 Widgets |
| Платформы | Windows 10+, Linux (Ubuntu 20.04+) |
| Сборка | CMake 3.22+, vcpkg |
| Portable | Все модели и данные внутри папки приложения |

## Структура проекта
```
RussianOCR/
├── CMakeLists.txt
├── vcpkg.json
├── README.md
├── src/
│   ├── main.cpp
│   ├── ocr/
│   │   ├── IOcrEngine.h          # Абстрактный интерфейс
│   │   ├── TesseractEngine.h/.cpp
│   │   └── OcrPipeline.h/.cpp    # Главный pipeline
│   ├── preprocessing/
│   │   ├── ImagePreprocessor.h/.cpp
│   │   └── PdfRenderer.h/.cpp    # PDF → изображения (Poppler)
│   ├── export/
│   │   ├── TxtExporter.h/.cpp
│   │   └── DocxExporter.h/.cpp   # OOXML через libzip
│   ├── gui/
│   │   ├── MainWindow.h/.cpp
│   │   ├── ImageViewer.h/.cpp    # Просмотр + overlay bbox
│   │   └── BatchWorker.h/.cpp    # QThread для пакетной обработки
│   └── utils/
│       ├── LeptonicaRAII.h       # RAII для Pix*
│       └── Logger.h/.cpp
├── include/                      # Публичные заголовки
├── models/
│   └── tessdata/                 # rus.traineddata, eng.traineddata
├── resources/
│   └── icons/
└── third_party/                  # Только header-only или нет в vcpkg
```

## Архитектурные принципы
1. **Интерфейс `IOcrEngine`** — все движки за одним контрактом (расширяемость).
2. **RAII везде** — `Pix*` через `unique_ptr`, файлы через RAII-обёртки.
3. **Worker thread** — вся тяжёлая обработка в `QThread`, UI не блокируется.
4. **Pipeline** — `Image → Preprocess → OCR → Postprocess → Export`.
