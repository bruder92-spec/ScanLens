#pragma once
#include <string>
#include <vector>

// Forward declare cv::Mat to avoid including heavy OpenCV header here
namespace cv { class Mat; }

struct OcrWord {
    std::string text;
    int x, y, w, h;   // bounding box
    float confidence;  // 0.0 - 100.0
};

struct OcrResult {
    std::string fullText;
    std::vector<OcrWord> words;
    float meanConfidence = 0.f;
};

class IOcrEngine {
public:
    virtual ~IOcrEngine() = default;
    virtual OcrResult recognize(const cv::Mat& image) = 0;
    virtual void setLanguage(const std::string& lang) = 0;
    virtual void setPageSegMode(int mode) = 0;
    virtual std::string engineName() const = 0;
};
