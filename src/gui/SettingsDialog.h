#pragma once
#include <QDialog>
#include <QButtonGroup>
#include <QComboBox>
#include <QCheckBox>
#include "../utils/AppConfig.h"

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(AppConfig& config, QWidget* parent = nullptr);

private:
    void setupUi();
    void apply();

    AppConfig&    config_;
    QButtonGroup* engineGroup_ = nullptr;
    QComboBox*    langCombo_   = nullptr;
    QComboBox*    dpiCombo_    = nullptr;
    QComboBox*    themeCombo_  = nullptr;
};
