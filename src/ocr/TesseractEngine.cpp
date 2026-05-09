#include "TesseractEngine.h"
#include <opencv2/opencv.hpp>
#include <tesseract/resultiterator.h>
#include <stdexcept>

TesseractEngine::TesseractEngine(const std::string& tessdata_path,
                                  const std::string& lang)
    : tessdata_path_(tessdata_path), lang_(lang),
      api_(std::make_unique<tesseract::TessBaseAPI>())
{
    reinitialize();
}

TesseractEngine::~TesseractEngine() {
    if (api_) api_->End();
}

void TesseractEngine::reinitialize() {
    api_->End();
    if (api_->Init(tessdata_path_.c_str(), lang_.c_str()) != 0) {
        throw std::runtime_error(
            "Tesseract init failed. Check tessdata path: " + tessdata_path_);
    }
    api_->SetPageSegMode(psm_);
    api_->SetVariable("preserve_interword_spaces", "1");
    api_->SetVariable("tessedit_do_invert", "0");
    api_->SetVariable("language_model_penalty_non_dict_word", "0.5");
    api_->SetVariable("language_model_penalty_non_freq_dict_word", "0.1");
}

void TesseractEngine::setLanguage(const std::string& lang) {
    if (lang_ == lang) return;
    lang_ = lang;
    reinitialize();
}

void TesseractEngine::setPageSegMode(int mode) {
    auto newPsm = static_cast<tesseract::PageSegMode>(mode);
    if (psm_ == newPsm) return;
    psm_ = newPsm;
    api_->SetPageSegMode(psm_);
}

OcrResult TesseractEngine::recognize(const cv::Mat& image) {
    cv::Mat buf;
    int nch = image.channels();
    if (nch == 3) {
        cv::cvtColor(image, buf, cv::COLOR_BGR2RGB);
    } else {
        buf = image;
    }
    if (!buf.isContinuous())
        buf = buf.clone();

    api_->SetImage(buf.data, buf.cols, buf.rows, nch,
                   static_cast<int>(buf.step));
    api_->Recognize(nullptr);

    OcrResult result;

    std::unique_ptr<char[]> text(api_->GetUTF8Text());
    if (text) result.fullText = text.get();

    result.meanConfidence = static_cast<float>(api_->MeanTextConf());

    tesseract::ResultIterator* ri = api_->GetIterator();
    if (ri) {
        do {
            if (ri->IsAtBeginningOf(tesseract::RIL_WORD)) {
                const char* word = ri->GetUTF8Text(tesseract::RIL_WORD);
                if (word) {
                    OcrWord w;
                    w.text = word;
                    w.confidence = ri->Confidence(tesseract::RIL_WORD);
                    int x2 = 0, y2 = 0;
                    ri->BoundingBox(tesseract::RIL_WORD, &w.x, &w.y, &x2, &y2);
                    w.w = x2 - w.x;
                    w.h = y2 - w.y;
                    result.words.push_back(w);
                    delete[] word;
                }
            }
        } while (ri->Next(tesseract::RIL_WORD));
        delete ri;
    }

    api_->Clear();
    return result;
}
