#pragma once
#include "../ocr/IOcrEngine.h"
#include <string>
#include <vector>

class DocxExporter {
public:
    static void save(const std::string& text, const std::string& output_path);
    static void saveStructured(const OcrResult& result,
                                const std::string& output_path,
                                const std::string& source_file = "");

private:
    static std::string buildDocumentXml(const std::vector<std::string>& paragraphs);
    static std::string escapeXml(const std::string& text);
    static std::vector<std::string> splitIntoParagraphs(const std::string& text);

    static const char* CONTENT_TYPES_XML;
    static const char* RELS_XML;
    static const char* DOCUMENT_RELS_XML;
    static const char* STYLES_XML;
};
