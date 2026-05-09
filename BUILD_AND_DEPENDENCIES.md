# Сборка и зависимости (CMake + vcpkg)

## Зависимости

| Библиотека | Версия | Назначение | vcpkg |
|---|---|---|---|
| OpenCV | 4.x | Предобработка изображений | `opencv4` |
| Tesseract | 5.x | OCR движок | `tesseract` |
| Leptonica | 1.82+ | Форматы изображений для Tesseract | авто с tesseract |
| Poppler | 23.x | Рендеринг PDF | `poppler` |
| libzip | 1.10+ | Создание DOCX (ZIP/OOXML) | `libzip` |
| Qt6 | 6.4+ | GUI | `qtbase` |
| CMake | 3.22+ | Сборка | — |

## vcpkg.json (манифест)

```json
{
  "name": "russian-ocr",
  "version": "1.0.0",
  "dependencies": [
    {
      "name": "opencv4",
      "features": ["core", "imgproc", "highgui", "imgcodecs"]
    },
    "tesseract",
    "poppler",
    "libzip",
    {
      "name": "qtbase",
      "features": ["widgets", "gui"]
    }
  ]
}
```

## CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.22)
project(RussianOCR VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# vcpkg toolchain (передавать при конфигурации)
# cmake -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake ..

# ─── Поиск зависимостей ───────────────────────────────────────────────────────
find_package(OpenCV REQUIRED COMPONENTS core imgproc highgui imgcodecs)
find_package(Tesseract REQUIRED)
find_package(Poppler REQUIRED COMPONENTS cpp)
find_package(libzip REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

# ─── Исходники ────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/ocr/TesseractEngine.cpp
    src/ocr/OcrPipeline.cpp
    src/preprocessing/ImagePreprocessor.cpp
    src/preprocessing/PdfRenderer.cpp
    src/export/TxtExporter.cpp
    src/export/DocxExporter.cpp
    src/gui/MainWindow.cpp
    src/gui/ImageViewer.cpp
    src/gui/BatchWorker.cpp
    src/utils/LeptonicaRAII.cpp
    src/utils/Logger.cpp
)

set(HEADERS
    src/ocr/IOcrEngine.h
    src/ocr/TesseractEngine.h
    src/ocr/OcrPipeline.h
    src/preprocessing/ImagePreprocessor.h
    src/preprocessing/PdfRenderer.h
    src/export/TxtExporter.h
    src/export/DocxExporter.h
    src/gui/MainWindow.h
    src/gui/ImageViewer.h
    src/gui/BatchWorker.h
    src/utils/LeptonicaRAII.h
    src/utils/Logger.h
)

# ─── Исполняемый файл ─────────────────────────────────────────────────────────
qt_add_executable(RussianOCR ${SOURCES} ${HEADERS})

# ─── Подключение библиотек ────────────────────────────────────────────────────
target_link_libraries(RussianOCR PRIVATE
    ${OpenCV_LIBS}
    Tesseract::libtesseract
    Poppler::cpp
    libzip::zip
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
)

target_include_directories(RussianOCR PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    src/
)

# ─── Копирование tessdata при сборке ─────────────────────────────────────────
add_custom_command(TARGET RussianOCR POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/models/tessdata"
        "$<TARGET_FILE_DIR:RussianOCR>/models/tessdata"
    COMMENT "Копирование tessdata..."
)

# ─── Путь к tessdata по умолчанию (относительный для portable) ───────────────
target_compile_definitions(RussianOCR PRIVATE
    DEFAULT_TESSDATA_PATH="./models/tessdata"
)

# ─── Windows: убрать консоль в Release ───────────────────────────────────────
if(WIN32)
    set_target_properties(RussianOCR PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>)
endif()
```

## Команды сборки

### Windows (с vcpkg)
```powershell
git clone https://github.com/microsoft/vcpkg
cd vcpkg && bootstrap-vcpkg.bat

cd RussianOCR
cmake -B build -S . `
    -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
    -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j4
```

### Linux
```bash
sudo apt install libopencv-dev libtesseract-dev libpoppler-cpp-dev libzip-dev qtbase5-dev
# ИЛИ через vcpkg:
./vcpkg install opencv4 tesseract poppler libzip qtbase

cmake -B build -S . \
    -DCMAKE_TOOLCHAIN_FILE=/opt/vcpkg/scripts/buildsystems/vcpkg.cmake \
    -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## Portable структура после сборки

```
RussianOCR_portable/
├── RussianOCR.exe  (или RussianOCR)
├── models/
│   └── tessdata/
│       ├── rus.traineddata      ← скачать вручную
│       └── eng.traineddata      ← скачать вручную
└── (DLL/SO файлы рядом на Windows)
```

## Скачивание tessdata (обязательно вручную)

```bash
# tessdata_best — лучшее качество
wget https://github.com/tesseract-ocr/tessdata_best/raw/main/rus.traineddata \
     -O models/tessdata/rus.traineddata
wget https://github.com/tesseract-ocr/tessdata_best/raw/main/eng.traineddata \
     -O models/tessdata/eng.traineddata
```

> **Важно**: файл `rus.traineddata` из `tessdata_best` (~35 MB) обязателен.
> Стандартный `tessdata` (~8 MB) даёт существенно хуже результат для кириллицы.
