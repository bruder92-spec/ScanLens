#pragma once
#include <QString>

class AppConfig {
public:
    QString engine      = "tesseract";
    QString language    = "rus+eng";
    int     psmMode     = 3;
    bool    preprocess  = true;
    int     pdfDpi      = 300;
    QString theme       = "dark";
    QString lastOpenDir;
    QString lastSaveDir;

    void load();
    void save() const;
};
