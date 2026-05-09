#pragma once
#include <opencv2/opencv.hpp>
#include <vector>

enum class PresetMode {
    Auto,       // Try all, pick the best (by confidence)
    Scan,       // Clean scan, even lighting
    Photo,      // Photo with shadows
    LowQuality  // Blurry/noisy, low resolution
};

class ImagePreprocessor {
public:
    cv::Mat process(const cv::Mat& src, PresetMode mode = PresetMode::Auto);
    std::vector<cv::Mat> processAllPresets(const cv::Mat& src);

private:
    cv::Mat applyPresetScan(const cv::Mat& src);
    cv::Mat applyPresetPhoto(const cv::Mat& src);
    cv::Mat applyPresetLowQuality(const cv::Mat& src);

    cv::Mat toGrayscale(const cv::Mat& src);
    cv::Mat removeShadows(const cv::Mat& gray);
    cv::Mat applyCLAHE(const cv::Mat& gray);
    cv::Mat denoise(const cv::Mat& gray, bool strong = false);
    cv::Mat adaptiveThreshold(const cv::Mat& gray);
    cv::Mat deskew(const cv::Mat& binary);
    cv::Mat scaleUp(const cv::Mat& src, double factor = 2.0);
    double detectSkewAngle(const cv::Mat& binary);
};
