# Предобработка изображений (OpenCV 4.x)

## Принцип: несколько пресетов + выбор по confidence

Запускаем несколько вариантов предобработки, выбираем тот,
который даёт максимальный `meanConfidence` от Tesseract.

## Класс ImagePreprocessor

```cpp
// src/preprocessing/ImagePreprocessor.h
#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

enum class PresetMode {
    Auto,       // Запустить все, выбрать лучший
    Scan,       // Чистый скан, равномерное освещение
    Photo,      // Фото документа, тени, перспектива
    LowQuality  // Плохое качество, шум, низкое разрешение
};

class ImagePreprocessor {
public:
    // Главный метод: применяет пресет и возвращает готовое изображение
    cv::Mat process(const cv::Mat& src, PresetMode mode = PresetMode::Auto);

    // Для режима Auto: возвращает все варианты (OCR выберет лучший)
    std::vector<cv::Mat> processAllPresets(const cv::Mat& src);

private:
    cv::Mat applyPresetScan(const cv::Mat& src);
    cv::Mat applyPresetPhoto(const cv::Mat& src);
    cv::Mat applyPresetLowQuality(const cv::Mat& src);

    // Отдельные шаги
    cv::Mat toGrayscale(const cv::Mat& src);
    cv::Mat removeShadows(const cv::Mat& gray);
    cv::Mat applyCLAHE(const cv::Mat& gray);
    cv::Mat denoise(const cv::Mat& gray, bool strong = false);
    cv::Mat adaptiveThreshold(const cv::Mat& gray);
    cv::Mat otsuThreshold(const cv::Mat& gray);
    cv::Mat deskew(const cv::Mat& binary);
    cv::Mat scaleUp(const cv::Mat& src, double factor = 2.0);
    double detectSkewAngle(const cv::Mat& binary);
};
```

```cpp
// src/preprocessing/ImagePreprocessor.cpp
#include "ImagePreprocessor.h"
#include <cmath>

cv::Mat ImagePreprocessor::process(const cv::Mat& src, PresetMode mode) {
    switch (mode) {
        case PresetMode::Scan:       return applyPresetScan(src);
        case PresetMode::Photo:      return applyPresetPhoto(src);
        case PresetMode::LowQuality: return applyPresetLowQuality(src);
        default:                     return applyPresetScan(src); // fallback
    }
}

std::vector<cv::Mat> ImagePreprocessor::processAllPresets(const cv::Mat& src) {
    return {
        applyPresetScan(src),
        applyPresetPhoto(src),
        applyPresetLowQuality(src)
    };
}

// ─── ПРЕСЕТ: СКАН ────────────────────────────────────────────────────────────
// Для чистых сканов с равномерным фоном
cv::Mat ImagePreprocessor::applyPresetScan(const cv::Mat& src) {
    cv::Mat gray = toGrayscale(src);
    cv::Mat clahe = applyCLAHE(gray);
    cv::Mat blurred;
    cv::GaussianBlur(clahe, blurred, cv::Size(3, 3), 0);
    cv::Mat binary = adaptiveThreshold(blurred);
    cv::Mat deskewed = deskew(binary);
    return deskewed;
}

// ─── ПРЕСЕТ: ФОТО ────────────────────────────────────────────────────────────
// Для фото с тенями, неравномерным освещением
cv::Mat ImagePreprocessor::applyPresetPhoto(const cv::Mat& src) {
    cv::Mat gray = toGrayscale(src);
    cv::Mat noShadow = removeShadows(gray);
    cv::Mat clahe = applyCLAHE(noShadow);
    cv::Mat denoised = denoise(clahe, false);
    cv::Mat binary = adaptiveThreshold(denoised);
    cv::Mat deskewed = deskew(binary);
    return deskewed;
}

// ─── ПРЕСЕТ: НИЗКОЕ КАЧЕСТВО ─────────────────────────────────────────────────
// Для замыленных/шумных изображений — сначала масштабируем
cv::Mat ImagePreprocessor::applyPresetLowQuality(const cv::Mat& src) {
    cv::Mat gray = toGrayscale(src);
    cv::Mat scaled = scaleUp(gray, 2.5); // Увеличиваем для лучшего OCR
    cv::Mat denoised = denoise(scaled, true);
    cv::Mat clahe = applyCLAHE(denoised);
    cv::Mat binary = adaptiveThreshold(clahe);
    return binary;
}

// ─── ШАГИ ────────────────────────────────────────────────────────────────────

cv::Mat ImagePreprocessor::toGrayscale(const cv::Mat& src) {
    if (src.channels() == 1) return src.clone();
    cv::Mat gray;
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
    return gray;
}

// Удаление теней: разница с размытым (морфологическим) фоном
cv::Mat ImagePreprocessor::removeShadows(const cv::Mat& gray) {
    cv::Mat bg;
    cv::dilate(gray, bg, cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(21, 21)));
    cv::GaussianBlur(bg, bg, cv::Size(21, 21), 0);
    cv::Mat result;
    cv::divide(gray, bg, result, 255.0);
    return result;
}

cv::Mat ImagePreprocessor::applyCLAHE(const cv::Mat& gray) {
    auto clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
    cv::Mat result;
    clahe->apply(gray, result);
    return result;
}

cv::Mat ImagePreprocessor::denoise(const cv::Mat& gray, bool strong) {
    cv::Mat result;
    if (strong) {
        cv::fastNlMeansDenoising(gray, result, 15, 7, 21);
    } else {
        cv::medianBlur(gray, result, 3);
    }
    return result;
}

cv::Mat ImagePreprocessor::adaptiveThreshold(const cv::Mat& gray) {
    cv::Mat binary;
    cv::adaptiveThreshold(gray, binary, 255,
        cv::ADAPTIVE_THRESH_GAUSSIAN_C,
        cv::THRESH_BINARY,
        11, 2); // blockSize=11, C=2 — хорошо для документов
    return binary;
}

cv::Mat ImagePreprocessor::otsuThreshold(const cv::Mat& gray) {
    cv::Mat binary;
    cv::threshold(gray, binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    return binary;
}

// ─── ВЫПРЯМЛЕНИЕ (DESKEW) ────────────────────────────────────────────────────
double ImagePreprocessor::detectSkewAngle(const cv::Mat& binary) {
    // Инвертируем: текст должен быть белым для HoughLines
    cv::Mat inv;
    cv::bitwise_not(binary, inv);

    std::vector<cv::Vec4i> lines;
    cv::HoughLinesP(inv, lines, 1, CV_PI / 180, 80, 50, 10);

    if (lines.empty()) return 0.0;

    double angle_sum = 0.0;
    int count = 0;
    for (const auto& line : lines) {
        double angle = std::atan2(line[3] - line[1], line[2] - line[0]) * 180.0 / CV_PI;
        if (std::abs(angle) < 45.0) { // Игнорируем вертикальные линии
            angle_sum += angle;
            ++count;
        }
    }
    return count > 0 ? angle_sum / count : 0.0;
}

cv::Mat ImagePreprocessor::deskew(const cv::Mat& binary) {
    double angle = detectSkewAngle(binary);
    if (std::abs(angle) < 0.5) return binary; // Не трогаем если наклон < 0.5°

    cv::Point2f center(binary.cols / 2.0f, binary.rows / 2.0f);
    cv::Mat rot = cv::getRotationMatrix2D(center, angle, 1.0);
    cv::Mat result;
    cv::warpAffine(binary, result, rot, binary.size(),
                   cv::INTER_LINEAR, cv::BORDER_REPLICATE);
    return result;
}

cv::Mat ImagePreprocessor::scaleUp(const cv::Mat& src, double factor) {
    cv::Mat result;
    cv::resize(src, result, cv::Size(), factor, factor, cv::INTER_CUBIC);
    return result;
}
```

## Важные константы и рекомендации

| Параметр | Значение | Обоснование |
|---|---|---|
| CLAHE clipLimit | 2.0 | Не перебарщивать с контрастом |
| CLAHE tileSize | 8×8 | Баланс локальный/глобальный |
| adaptiveThreshold blockSize | 11 | Нечётное, хорошо для текста |
| adaptiveThreshold C | 2 | Субтрактивная константа |
| scaleUp factor | 2.0–2.5 | Tesseract плохо работает с текстом < 30px высотой |
| Deskew threshold | 0.5° | Малый наклон не исправляем — иначе артефакты |

## Минимальный размер текста
Tesseract требует **минимум 20–30 пикселей высоты строки**.
Если `image.rows < 800` и документ A4 — автоматически масштабировать до `1.5×`.
