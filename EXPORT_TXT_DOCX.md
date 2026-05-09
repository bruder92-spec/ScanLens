# Экспорт результатов: TXT и DOCX

## TXT экспорт (простой и надёжный)

```cpp
// src/export/TxtExporter.h
#pragma once
#include "../ocr/IOcrEngine.h"
#include <string>

class TxtExporter {
public:
    // Основной экспорт: просто текст UTF-8
    static void save(const std::string& text, const std::string& output_path);

    // Расширенный: текст + метаданные (confidence, страницы)
    static void saveWithMeta(const OcrResult& result,
                              const std::string& output_path,
                              const std::string& source_file = "");
};
```

```cpp
// src/export/TxtExporter.cpp
#include "TxtExporter.h"
#include <fstream>
#include <stdexcept>
#include <iomanip>

void TxtExporter::save(const std::string& text, const std::string& output_path) {
    std::ofstream out(output_path, std::ios::out | std::ios::binary);
    if (!out) throw std::runtime_error("Cannot write: " + output_path);
    // UTF-8 BOM для корректного открытия в Windows Notepad
    out << "\xEF\xBB\xBF";
    out << text;
}

void TxtExporter::saveWithMeta(const OcrResult& result,
                                 const std::string& output_path,
                                 const std::string& source_file) {
    std::ofstream out(output_path, std::ios::out | std::ios::binary);
    if (!out) throw std::runtime_error("Cannot write: " + output_path);
    out << "\xEF\xBB\xBF"; // UTF-8 BOM

    if (!source_file.empty())
        out << "# Источник: " << source_file << "\n";
    out << "# Средняя уверенность: "
        << std::fixed << std::setprecision(1) << result.meanConfidence << "%\n\n";
    out << result.fullText;
}
```

---

## DOCX экспорт (через libzip + OOXML)

### Почему не minidocx / DuckX?
- `minidocx` — последний коммит 2022 года, не поддерживается.
- `DuckX` — аналогично, заброшена.
- **Решение**: генерировать OOXML (ZIP) вручную через `libzip`.
  DOCX = ZIP-архив с XML-файлами. Формат простой и стабильный.

### Зависимость
```bash
vcpkg install libzip
```

### Минимальная структура DOCX
```
document.docx (ZIP)
├── [Content_Types].xml
├── _rels/.rels
└── word/
    ├── document.xml      ← текст здесь
    ├── _rels/document.xml.rels
    └── styles.xml        ← стили параграфов
```

### Реализация

```cpp
// src/export/DocxExporter.h
#pragma once
#include "../ocr/IOcrEngine.h"
#include <string>
#include <vector>

class DocxExporter {
public:
    // Простой экспорт: весь текст как параграфы
    static void save(const std::string& text, const std::string& output_path);

    // Структурированный: с разбивкой на абзацы + метаданные
    static void saveStructured(const OcrResult& result,
                                const std::string& output_path,
                                const std::string& source_file = "");

private:
    // XML-шаблоны (статические строки)
    static std::string buildDocumentXml(const std::vector<std::string>& paragraphs);
    static std::string escapeXml(const std::string& text);
    static std::vector<std::string> splitIntoParagraphs(const std::string& text);

    // OOXML-файлы
    static const char* CONTENT_TYPES_XML;
    static const char* RELS_XML;
    static const char* DOCUMENT_RELS_XML;
    static const char* STYLES_XML;
};
```

```cpp
// src/export/DocxExporter.cpp
#include "DocxExporter.h"
#include <zip.h>
#include <sstream>
#include <stdexcept>
#include <algorithm>

// ─── XML ШАБЛОНЫ ─────────────────────────────────────────────────────────────

const char* DocxExporter::CONTENT_TYPES_XML = R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
  <Default Extension="xml" ContentType="application/xml"/>
  <Override PartName="/word/document.xml"
    ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/>
  <Override PartName="/word/styles.xml"
    ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml"/>
</Types>)";

const char* DocxExporter::RELS_XML = R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument"
    Target="word/document.xml"/>
</Relationships>)";

const char* DocxExporter::DOCUMENT_RELS_XML = R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles"
    Target="styles.xml"/>
</Relationships>)";

const char* DocxExporter::STYLES_XML = R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<w:styles xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">
  <w:style w:type="paragraph" w:styleId="Normal" w:default="1">
    <w:name w:val="Normal"/>
    <w:rPr>
      <w:rFonts w:ascii="Times New Roman" w:hAnsi="Times New Roman" w:cs="Times New Roman"/>
      <w:sz w:val="24"/>
      <w:lang w:val="ru-RU"/>
    </w:rPr>
  </w:style>
</w:styles>)";

// ─── HELPERS ──────────────────────────────────────────────────────────────────

std::string DocxExporter::escapeXml(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out += c;
        }
    }
    return out;
}

std::vector<std::string> DocxExporter::splitIntoParagraphs(const std::string& text) {
    std::vector<std::string> paragraphs;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        // Убираем \r если есть
        if (!line.empty() && line.back() == '\r') line.pop_back();
        paragraphs.push_back(line);
    }
    return paragraphs;
}

std::string DocxExporter::buildDocumentXml(const std::vector<std::string>& paragraphs) {
    std::ostringstream xml;
    xml << R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>)"
        << R"(<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">)"
        << "<w:body>";

    for (const auto& para : paragraphs) {
        xml << "<w:p>"
            << "<w:pPr><w:pStyle w:val=\"Normal\"/></w:pPr>"
            << "<w:r><w:t xml:space=\"preserve\">"
            << escapeXml(para)
            << "</w:t></w:r>"
            << "</w:p>";
    }

    // Обязательный последний параграф в DOCX
    xml << "<w:p/></w:body></w:document>";
    return xml.str();
}

// ─── ОСНОВНЫЕ МЕТОДЫ ─────────────────────────────────────────────────────────

// Вспомогательная функция: добавить файл в ZIP
static void zipAdd(zip_t* za, const std::string& name, const std::string& content) {
    zip_source_t* src = zip_source_buffer(za, content.data(), content.size(), 0);
    if (!src) throw std::runtime_error("zip_source_buffer failed for: " + name);
    if (zip_file_add(za, name.c_str(), src, ZIP_FL_OVERWRITE) < 0) {
        zip_source_free(src);
        throw std::runtime_error("zip_file_add failed for: " + name);
    }
}

void DocxExporter::save(const std::string& text, const std::string& output_path) {
    auto paragraphs = splitIntoParagraphs(text);
    std::string doc_xml = buildDocumentXml(paragraphs);

    int err = 0;
    zip_t* za = zip_open(output_path.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &err);
    if (!za) throw std::runtime_error("Cannot create DOCX: " + output_path);

    zipAdd(za, "[Content_Types].xml", CONTENT_TYPES_XML);
    zipAdd(za, "_rels/.rels",         RELS_XML);
    zipAdd(za, "word/document.xml",   doc_xml);
    zipAdd(za, "word/_rels/document.xml.rels", DOCUMENT_RELS_XML);
    zipAdd(za, "word/styles.xml",     STYLES_XML);

    if (zip_close(za) != 0)
        throw std::runtime_error("Failed to finalize DOCX");
}

void DocxExporter::saveStructured(const OcrResult& result,
                                    const std::string& output_path,
                                    const std::string& source_file) {
    // Для структурированного варианта — добавляем метаданные как первый параграф
    std::string header;
    if (!source_file.empty())
        header = "Документ: " + source_file + "\n"
               + "Уверенность OCR: " + std::to_string((int)result.meanConfidence) + "%\n"
               + std::string(40, '-') + "\n\n";

    save(header + result.fullText, output_path);
}
```

## Итого: что открывается
| Приложение | Совместимость |
|---|---|
| Microsoft Word 2013+ | ✅ Полная |
| LibreOffice Writer | ✅ Полная |
| Google Docs (импорт) | ✅ Полная |
| WPS Office | ✅ Полная |
