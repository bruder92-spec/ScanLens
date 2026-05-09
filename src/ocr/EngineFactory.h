#pragma once
#include "IOcrEngine.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct EngineInfo {
    std::string id;
    std::string displayName;
    std::string description;
};

using EngineCreatorFn = std::function<std::shared_ptr<IOcrEngine>(const std::string& lang)>;

class EngineFactory {
public:
    static EngineFactory& instance();

    void registerEngine(const EngineInfo& info, EngineCreatorFn creator);
    std::shared_ptr<IOcrEngine> create(const std::string& id, const std::string& lang) const;
    std::vector<EngineInfo> availableEngines() const;

private:
    EngineFactory() = default;
    EngineFactory(const EngineFactory&) = delete;
    EngineFactory& operator=(const EngineFactory&) = delete;

    struct Entry { EngineInfo info; EngineCreatorFn creator; };
    std::vector<Entry> entries_;
};
