#pragma once
#include <QString>
#include <QColor>

struct ThemePalette {
    QString bg, bgAlt, surface, surfaceAlt;
    QString border, borderFocus;
    QString primary, primaryHov, primaryPress, primaryFg;
    QString btnBg, btnHov, btnPress;
    QString text, textMid, textDim;
    QString ok, err, warn;
    QString progressBg, progressFg;
    QString scrollbar, scrollbarHov;
    QString splitter;
    QString headerBg;
    QString sidebarBg, sidebarSel, sidebarSelBorder;
    QString menubarBg, statusbarBg;
};

extern const ThemePalette LIGHT_PALETTE;
extern const ThemePalette DARK_PALETTE;

QString buildQss(const ThemePalette& p);
QString getQss(const QString& theme);
QColor  statusColor(const QString& theme, const QString& status);
