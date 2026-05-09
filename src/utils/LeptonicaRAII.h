#pragma once
#include <leptonica/allheaders.h>
#include <memory>

namespace cv { class Mat; }

// Never use raw Pix* — only through this type
struct PixDeleter {
    void operator()(Pix* p) const { if (p) pixDestroy(&p); }
};
using PixPtr = std::unique_ptr<Pix, PixDeleter>;

// Convert cv::Mat to Pix* (BGR or gray → RGB for Tesseract)
PixPtr matToPix(const cv::Mat& mat);
