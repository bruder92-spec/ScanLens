#include "TxtExporter.h"
#include <fstream>
#include <stdexcept>
#include <iomanip>
#include <sstream>

void TxtExporter::save(const std::string& text, const std::string& output_path) {
    std::ofstream out(output_path, std::ios::out | std::ios::binary);
    if (!out) throw std::runtime_error("Cannot write: " + output_path);
    // UTF-8 BOM for correct opening in Windows Notepad
    out << "\xEF\xBB\xBF";
    out << text;
}

void TxtExporter::saveWithMeta(const OcrResult& result,
                                 const std::string& output_path,
                                 const std::string& source_file) {
    std::ofstream out(output_path, std::ios::out | std::ios::binary);
    if (!out) throw std::runtime_error("Cannot write: " + output_path);
    out << "\xEF\xBB\xBF";

    if (!source_file.empty())
        out << "# Источник: " << source_file << "\n";

    std::ostringstream conf;
    conf << std::fixed << std::setprecision(1) << result.meanConfidence;
    out << "# Средняя уверенность: " << conf.str() << "%\n\n";
    out << result.fullText;
}
