#include "EngineFactory.h"
#include <stdexcept>

EngineFactory& EngineFactory::instance() {
    static EngineFactory factory;
    return factory;
}

void EngineFactory::registerEngine(const EngineInfo& info, EngineCreatorFn creator) {
    entries_.push_back({info, std::move(creator)});
}

std::shared_ptr<IOcrEngine> EngineFactory::create(const std::string& id,
                                                    const std::string& lang) const {
    for (const auto& e : entries_) {
        if (e.info.id == id)
            return e.creator(lang);
    }
    throw std::runtime_error("Unknown OCR engine: " + id);
}

std::vector<EngineInfo> EngineFactory::availableEngines() const {
    std::vector<EngineInfo> result;
    result.reserve(entries_.size());
    for (const auto& e : entries_)
        result.push_back(e.info);
    return result;
}
