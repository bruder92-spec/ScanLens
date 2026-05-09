#include "DocxExporter.h"
#include <zip.h>
#include <sstream>
#include <stdexcept>

// ─── XML TEMPLATES ────────────────────────────────────────────────────────────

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

    xml << "<w:p/></w:body></w:document>";
    return xml.str();
}

// ─── ZIP HELPER ───────────────────────────────────────────────────────────────

static void zipAdd(zip_t* za, const std::string& name, const std::string& content) {
    zip_source_t* src = zip_source_buffer(za, content.data(), content.size(), 0);
    if (!src)
        throw std::runtime_error("zip_source_buffer failed for: " + name);
    if (zip_file_add(za, name.c_str(), src, ZIP_FL_OVERWRITE) < 0) {
        zip_source_free(src);
        throw std::runtime_error("zip_file_add failed for: " + name);
    }
}

// ─── PUBLIC METHODS ───────────────────────────────────────────────────────────

void DocxExporter::save(const std::string& text, const std::string& output_path) {
    auto paragraphs = splitIntoParagraphs(text);
    std::string doc_xml = buildDocumentXml(paragraphs);

    int err = 0;
    zip_t* za = zip_open(output_path.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &err);
    if (!za) throw std::runtime_error("Cannot create DOCX: " + output_path);

    zipAdd(za, "[Content_Types].xml",          CONTENT_TYPES_XML);
    zipAdd(za, "_rels/.rels",                  RELS_XML);
    zipAdd(za, "word/document.xml",            doc_xml);
    zipAdd(za, "word/_rels/document.xml.rels", DOCUMENT_RELS_XML);
    zipAdd(za, "word/styles.xml",              STYLES_XML);

    if (zip_close(za) != 0)
        throw std::runtime_error("Failed to finalize DOCX: " + output_path);
}

void DocxExporter::saveStructured(const OcrResult& result,
                                    const std::string& output_path,
                                    const std::string& source_file) {
    std::string header;
    if (!source_file.empty()) {
        header = "Документ: " + source_file + "\n"
               + "Уверенность OCR: " + std::to_string(static_cast<int>(result.meanConfidence)) + "%\n"
               + std::string(40, '-') + "\n\n";
    }
    save(header + result.fullText, output_path);
}
