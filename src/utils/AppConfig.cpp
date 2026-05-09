#include "AppConfig.h"
#include <QSettings>
#include <QDir>

void AppConfig::load() {
    QSettings s("ScanLens", "App");
    engine      = s.value("engine",      engine).toString();
    language    = s.value("language",    language).toString();
    psmMode     = s.value("psmMode",     psmMode).toInt();
    preprocess  = s.value("preprocess",  preprocess).toBool();
    pdfDpi      = s.value("pdfDpi",      pdfDpi).toInt();
    theme       = s.value("theme",       theme).toString();
    lastOpenDir = s.value("lastOpenDir", QDir::homePath()).toString();
    lastSaveDir = s.value("lastSaveDir", QDir::homePath()).toString();
}

void AppConfig::save() const {
    QSettings s("ScanLens", "App");
    s.setValue("engine",      engine);
    s.setValue("language",    language);
    s.setValue("psmMode",     psmMode);
    s.setValue("preprocess",  preprocess);
    s.setValue("pdfDpi",      pdfDpi);
    s.setValue("theme",       theme);
    s.setValue("lastOpenDir", lastOpenDir);
    s.setValue("lastSaveDir", lastSaveDir);
}
