#pragma once
#include "../ocr/IOcrEngine.h"
#include <string>

class TxtExporter {
public:
    static void save(const std::string& text, const std::string& output_path);
    static void saveWithMeta(const OcrResult& result,
                              const std::string& output_path,
                              const std::string& source_file = "");
};
