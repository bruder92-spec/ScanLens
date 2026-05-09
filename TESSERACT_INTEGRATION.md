# Интеграция Tesseract (единственный OCR-движок)

## Версия и данные
- **Tesseract 5.x** (LSTM-движок, существенно лучше v4 для кириллицы).
- Использовать **`tessdata_best`** — максимальное качество на CPU.
- Скачать вручную и положить в `models/tessdata/`:
  - `rus.traineddata` — https://github.com/tesseract-ocr/tessdata_best/raw/main/rus.traineddata
  - `eng.traineddata` — https://github.com/tesseract-ocr/tessdata_best/raw/main/eng.traineddata

## Абстрактный интерфейс

```cpp
// src/ocr/IOcrEngine.h
#pragma once
#include <string>
#include <vector>

struct OcrWord {
    std::string text;
    int x, y, w, h;   // bounding box
    float confidence;  // 0.0 - 100.0
};

struct OcrResult {
    std::string fullText;
    std::vector<OcrWord> words;
    float meanConfidence;
};

class IOcrEngine {
public:
    virtual ~IOcrEngine() = default;
    virtual OcrResult recognize(const cv::Mat& image) = 0;
    virtual void setLanguage(const std::string& lang) = 0;
    virtual std::string engineName() const = 0;
};
```

## RAII-обёртка для Leptonica Pix*

```cpp
// src/utils/LeptonicaRAII.h
#pragma once
#include <leptonica/allheaders.h>
#include <memory>

// Никогда не используй голый Pix* — только через этот тип
struct PixDeleter {
    void operator()(Pix* p) const { if (p) pixDestroy(&p); }
};
using PixPtr = std::unique_ptr<Pix, PixDeleter>;

// Конвертация cv::Mat → Pix* (BGR → RGB)
PixPtr matToPix(const cv::Mat& mat);
```

```cpp
// src/utils/LeptonicaRAII.cpp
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
            l_uint32 pixel = (row[x*3] << 24) | (row[x*3+1] << 16) | (row[x*3+2] << 8);
            pixSetPixel(pix, x, y, pixel);
        }
    }
    return PixPtr(pix);
}
```

## Реализация TesseractEngine

```cpp
// src/ocr/TesseractEngine.h
#pragma once
#include "IOcrEngine.h"
#include <tesseract/baseapi.h>
#include <memory>
#include <string>

class TesseractEngine : public IOcrEngine {
public:
    // tessdata_path — абсолютный путь к папке с .traineddata файлами
    explicit TesseractEngine(const std::string& tessdata_path,
                              const std::string& lang = "rus+eng");
    ~TesseractEngine() override;

    OcrResult recognize(const cv::Mat& image) override;
    void setLanguage(const std::string& lang) override;
    void setPageSegMode(tesseract::PageSegMode mode);
    std::string engineName() const override { return "Tesseract 5"; }

private:
    std::unique_ptr<tesseract::TessBaseAPI> api_;
    std::string tessdata_path_;
    std::string lang_;
    tesseract::PageSegMode psm_ = tesseract::PSM_AUTO;

    void reinitialize();
};
```

```cpp
// src/ocr/TesseractEngine.cpp
#include "TesseractEngine.h"
#include "../utils/LeptonicaRAII.h"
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
        throw std::runtime_error("Tesseract init failed. Check tessdata path: " + tessdata_path_);
    }
    api_->SetPageSegMode(psm_);
    // Важно для качества на документах
    api_->SetVariable("preserve_interword_spaces", "1");
    api_->SetVariable("tessedit_do_invert", "0"); // мы инвертируем сами в preprocessor
}

void TesseractEngine::setLanguage(const std::string& lang) {
    lang_ = lang;
    reinitialize();
}

void TesseractEngine::setPageSegMode(tesseract::PageSegMode mode) {
    psm_ = mode;
    api_->SetPageSegMode(mode);
}

OcrResult TesseractEngine::recognize(const cv::Mat& image) {
    PixPtr pix = matToPix(image);
    api_->SetImage(pix.get());
    api_->Recognize(nullptr);

    OcrResult result;

    // Получение полного текста
    std::unique_ptr<char[]> text(api_->GetUTF8Text());
    if (text) result.fullText = text.get();

    result.meanConfidence = static_cast<float>(api_->MeanTextConf());

    // Получение слов с координатами
    tesseract::ResultIterator* ri = api_->GetIterator();
    if (ri) {
        do {
            if (ri->IsAtBeginningOf(tesseract::RIL_WORD)) {
                const char* word = ri->GetUTF8Text(tesseract::RIL_WORD);
                if (word) {
                    OcrWord w;
                    w.text = word;
                    w.confidence = ri->Confidence(tesseract::RIL_WORD);
                    ri->BoundingBox(tesseract::RIL_WORD, &w.x, &w.y, nullptr, nullptr);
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
```

## Выбор PSM режима (Page Segmentation Mode)

| Режим | Константа | Когда использовать |
|---|---|---|
| `PSM_AUTO` | 3 | Авто-детект (по умолчанию, хорошо для большинства) |
| `PSM_SINGLE_COLUMN` | 4 | Одна колонка, разный размер текста |
| `PSM_UNIFORM_BLOCK` | 6 | Однородный блок текста — для чистых документов |
| `PSM_SINGLE_LINE` | 7 | Одна строка — для полей форм |

**Рекомендация:** предоставить выбор в UI, default = `PSM_AUTO`.

## Настройки качества для русского языка
```cpp
// Дополнительные переменные Tesseract для лучшего результата
api_->SetVariable("preserve_interword_spaces", "1");
api_->SetVariable("language_model_penalty_non_dict_word", "0.5");
api_->SetVariable("language_model_penalty_non_freq_dict_word", "0.1");
```
