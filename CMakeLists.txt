cmake_minimum_required(VERSION 3.20)
project(ScanLens VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# vcpkg toolchain — передавать при конфигурации:
# cmake -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake ..

# ─── Зависимости ──────────────────────────────────────────────────────────────
find_package(OpenCV REQUIRED COMPONENTS core imgproc highgui imgcodecs photo)
find_package(Tesseract REQUIRED)
find_package(libzip REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Pdf)

qt_standard_project_setup()

# ─── Исходники ────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/ocr/TesseractEngine.cpp
    src/ocr/OcrPipeline.cpp
    src/ocr/EngineFactory.cpp
    src/preprocessing/ImagePreprocessor.cpp
    src/preprocessing/PdfRenderer.cpp
    src/export/TxtExporter.cpp
    src/export/DocxExporter.cpp
    src/gui/MainWindow.cpp
    src/gui/ImageViewer.cpp
    src/gui/BatchWorker.cpp
    src/gui/Theme.cpp
    src/gui/SettingsDialog.cpp
    src/gui/AboutDialog.cpp
    src/utils/LeptonicaRAII.cpp
    src/utils/Logger.cpp
    src/utils/AppConfig.cpp
)

set(HEADERS
    src/ocr/IOcrEngine.h
    src/ocr/TesseractEngine.h
    src/ocr/OcrPipeline.h
    src/ocr/EngineFactory.h
    src/preprocessing/ImagePreprocessor.h
    src/preprocessing/PdfRenderer.h
    src/export/TxtExporter.h
    src/export/DocxExporter.h
    src/gui/MainWindow.h
    src/gui/ImageViewer.h
    src/gui/BatchWorker.h
    src/gui/Theme.h
    src/gui/SettingsDialog.h
    src/gui/AboutDialog.h
    src/utils/LeptonicaRAII.h
    src/utils/Logger.h
    src/utils/AppConfig.h
)

# ─── Иконка (Windows) ────────────────────────────────────────────────────────
if(WIN32)
    set(APP_ICON_RC "${CMAKE_SOURCE_DIR}/assets/app.rc")
endif()

# ─── Исполняемый файл ─────────────────────────────────────────────────────────
qt_add_executable(ScanLens ${SOURCES} ${HEADERS} ${APP_ICON_RC})

# ─── Подключение библиотек ────────────────────────────────────────────────────
target_link_libraries(ScanLens PRIVATE
    ${OpenCV_LIBS}
    Tesseract::libtesseract
    libzip::zip
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Pdf
)

target_include_directories(ScanLens PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    src/
)

# ─── Portable: путь к tessdata относительно exe ───────────────────────────────
target_compile_definitions(ScanLens PRIVATE
    DEFAULT_TESSDATA_PATH="./models/tessdata"
)

# ─── Копирование tessdata при сборке ─────────────────────────────────────────
add_custom_command(TARGET ScanLens POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/models/tessdata"
        "$<TARGET_FILE_DIR:ScanLens>/models/tessdata"
    COMMENT "Копирование tessdata..."
)

add_custom_command(TARGET ScanLens POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/NOTICES.txt"
        "$<TARGET_FILE_DIR:ScanLens>/NOTICES.txt"
    COMMENT "Копирование NOTICES.txt..."
)

# ─── Windows: убрать консоль в Release ───────────────────────────────────────
if(WIN32)
    set_target_properties(ScanLens PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>)
endif()
