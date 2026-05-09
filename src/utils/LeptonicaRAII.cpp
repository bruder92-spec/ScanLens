#include "LeptonicaRAII.h"
#include <opencv2/opencv.hpp>

PixPtr matToPix(const cv::Mat& mat) {
    cv::Mat rgb;
    if (mat.channels() == 1) {
        cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);
    } else {
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
    }

    Pix* pix = pixCreate(rgb.cols, rgb.rows, 24);
    for (int y = 0; y < rgb.rows; ++y) {
        const uchar* row = rgb.ptr<uchar>(y);
        for (int x = 0; x < rgb.cols; ++x) {
            l_uint32 pixel = (static_cast<l_uint32>(row[x * 3])     << 24)
                           | (static_cast<l_uint32>(row[x * 3 + 1]) << 16)
                           | (static_cast<l_uint32>(row[x * 3 + 2]) << 8);
            pixSetPixel(pix, x, y, pixel);
        }
    }
    return PixPtr(pix);
}
