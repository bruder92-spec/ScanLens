#include "ImagePreprocessor.h"
#include <cmath>

cv::Mat ImagePreprocessor::process(const cv::Mat& src, PresetMode mode) {
    switch (mode) {
        case PresetMode::Scan:       return applyPresetScan(src);
        case PresetMode::Photo:      return applyPresetPhoto(src);
        case PresetMode::LowQuality: return applyPresetLowQuality(src);
        default:                     return applyPresetScan(src);
    }
}

std::vector<cv::Mat> ImagePreprocessor::processAllPresets(const cv::Mat& src) {
    return {
        applyPresetScan(src),
        applyPresetPhoto(src),
        applyPresetLowQuality(src)
    };
}

// ─── PRESETS ─────────────────────────────────────────────────────────────────

cv::Mat ImagePreprocessor::applyPresetScan(const cv::Mat& src) {
    cv::Mat gray = toGrayscale(src);
    cv::Mat clahe = applyCLAHE(gray);
    cv::Mat blurred;
    cv::GaussianBlur(clahe, blurred, cv::Size(3, 3), 0);
    cv::Mat binary = adaptiveThreshold(blurred);
    return deskew(binary);
}

cv::Mat ImagePreprocessor::applyPresetPhoto(const cv::Mat& src) {
    cv::Mat gray = toGrayscale(src);
    cv::Mat noShadow = removeShadows(gray);
    return applyCLAHE(noShadow);
}

cv::Mat ImagePreprocessor::applyPresetLowQuality(const cv::Mat& src) {
    cv::Mat gray = toGrayscale(src);
    cv::Mat scaled = scaleUp(gray, 2.5);
    cv::Mat denoised = denoise(scaled, true);
    cv::Mat clahe = applyCLAHE(denoised);
    return adaptiveThreshold(clahe);
}

// ─── STEPS ───────────────────────────────────────────────────────────────────

cv::Mat ImagePreprocessor::toGrayscale(const cv::Mat& src) {
    if (src.channels() == 1) return src.clone();
    cv::Mat gray;
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
    return gray;
}

cv::Mat ImagePreprocessor::removeShadows(const cv::Mat& gray) {
    cv::Mat bg;
    cv::dilate(gray, bg,
        cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(21, 21)));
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
        11, 2);
    return binary;
}

double ImagePreprocessor::detectSkewAngle(const cv::Mat& binary) {
    cv::Mat inv;
    cv::bitwise_not(binary, inv);

    std::vector<cv::Vec4i> lines;
    cv::HoughLinesP(inv, lines, 1, CV_PI / 180, 80, 50, 10);

    if (lines.empty()) return 0.0;

    double angle_sum = 0.0;
    int count = 0;
    for (const auto& line : lines) {
        double angle = std::atan2(line[3] - line[1],
                                  line[2] - line[0]) * 180.0 / CV_PI;
        if (std::abs(angle) < 45.0) {
            angle_sum += angle;
            ++count;
        }
    }
    return count > 0 ? angle_sum / count : 0.0;
}

cv::Mat ImagePreprocessor::deskew(const cv::Mat& binary) {
    double angle = detectSkewAngle(binary);
    if (std::abs(angle) < 0.5) return binary;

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
