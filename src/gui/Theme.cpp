#include "Theme.h"

const ThemePalette LIGHT_PALETTE = {
    "#F8F9FA", "#FFFFFF", "#FFFFFF", "#F1F3F5",   // bg, bgAlt, surface, surfaceAlt
    "#DEE2E6", "#86B7FE",                           // border, borderFocus
    "#0D6EFD", "#0B5ED7", "#0A58CA", "#FFFFFF",    // primary, primaryHov, primaryPress, primaryFg
    "#FFFFFF",  "#F1F3F5", "#E9ECEF",              // btnBg, btnHov, btnPress
    "#212529", "#495057", "#6C757D",               // text, textMid, textDim
    "#198754", "#DC3545", "#FFC107",               // ok, err, warn
    "#DEE2E6", "#0D6EFD",                          // progressBg, progressFg
    "#CED4DA", "#ADB5BD",                          // scrollbar, scrollbarHov
    "#DEE2E6",                                      // splitter
    "#F1F3F5",                                      // headerBg
    "#F8F9FA", "#E7F1FF", "#0D6EFD",              // sidebarBg, sidebarSel, sidebarSelBorder
    "#FFFFFF",  "#F1F3F5"                           // menubarBg, statusbarBg
};

const ThemePalette DARK_PALETTE = {
    "#1A1B1E", "#141517", "#25262B", "#2C2E33",   // bg, bgAlt, surface, surfaceAlt
    "#373A40", "#3B82F6",                           // border, borderFocus
    "#3B82F6", "#2563EB", "#1D4ED8", "#FFFFFF",    // primary, primaryHov, primaryPress, primaryFg
    "#2C2E33", "#373A40", "#3D4047",               // btnBg, btnHov, btnPress
    "#E9ECEF", "#C9C9C9", "#909296",               // text, textMid, textDim
    "#37B24D", "#F03E3E", "#F59F00",               // ok, err, warn
    "#373A40", "#3B82F6",                          // progressBg, progressFg
    "#373A40", "#4D5059",                          // scrollbar, scrollbarHov
    "#373A40",                                      // splitter
    "#2C2E33",                                      // headerBg
    "#1F2023", "#1C3558", "#3B82F6",              // sidebarBg, sidebarSel, sidebarSelBorder
    "#25262B", "#1F2023"                           // menubarBg, statusbarBg
};

static QString ap(QString s, const ThemePalette& p) {
    s.replace("${bg}",               p.bg);
    s.replace("${bgAlt}",            p.bgAlt);
    s.replace("${surface}",          p.surface);
    s.replace("${surfaceAlt}",       p.surfaceAlt);
    s.replace("${border}",           p.border);
    s.replace("${borderFocus}",      p.borderFocus);
    s.replace("${primary}",          p.primary);
    s.replace("${primaryHov}",       p.primaryHov);
    s.replace("${primaryPress}",     p.primaryPress);
    s.replace("${primaryFg}",        p.primaryFg);
    s.replace("${btnBg}",            p.btnBg);
    s.replace("${btnHov}",           p.btnHov);
    s.replace("${btnPress}",         p.btnPress);
    s.replace("${text}",             p.text);
    s.replace("${textMid}",          p.textMid);
    s.replace("${textDim}",          p.textDim);
    s.replace("${ok}",               p.ok);
    s.replace("${err}",              p.err);
    s.replace("${warn}",             p.warn);
    s.replace("${progressBg}",       p.progressBg);
    s.replace("${progressFg}",       p.progressFg);
    s.replace("${scrollbar}",        p.scrollbar);
    s.replace("${scrollbarHov}",     p.scrollbarHov);
    s.replace("${splitter}",         p.splitter);
    s.replace("${headerBg}",         p.headerBg);
    s.replace("${sidebarBg}",        p.sidebarBg);
    s.replace("${sidebarSel}",       p.sidebarSel);
    s.replace("${sidebarSelBorder}", p.sidebarSelBorder);
    s.replace("${menubarBg}",        p.menubarBg);
    s.replace("${statusbarBg}",      p.statusbarBg);
    return s;
}

QString buildQss(const ThemePalette& p) {
    static const char* tmpl = R"(
QMainWindow, QDialog {
    background: ${bg};
    color: ${text};
    font-family: "Segoe UI", Arial, sans-serif;
    font-size: 13px;
}
QWidget {
    color: ${text};
    font-family: "Segoe UI", Arial, sans-serif;
    font-size: 13px;
}

/* Menu bar */
QMenuBar {
    background: ${menubarBg};
    border-bottom: 1px solid ${border};
    padding: 2px 4px;
}
QMenuBar::item {
    background: transparent;
    padding: 4px 10px;
    border-radius: 4px;
}
QMenuBar::item:selected { background: ${btnHov}; }
QMenu {
    background: ${surface};
    border: 1px solid ${border};
    border-radius: 6px;
    padding: 4px;
}
QMenu::item {
    padding: 6px 24px 6px 12px;
    border-radius: 4px;
}
QMenu::item:selected {
    background: ${sidebarSel};
    color: ${primary};
}
QMenu::separator {
    height: 1px;
    background: ${border};
    margin: 4px 8px;
}

/* Buttons */
QPushButton {
    background: ${btnBg};
    color: ${text};
    border: 1px solid ${border};
    border-radius: 6px;
    padding: 5px 14px;
    font-size: 13px;
}
QPushButton:hover {
    background: ${btnHov};
    border-color: ${borderFocus};
}
QPushButton:pressed { background: ${btnPress}; }
QPushButton:disabled {
    color: ${textDim};
    border-color: ${border};
    background: ${surfaceAlt};
}
QPushButton[primary="true"] {
    background: ${primary};
    color: ${primaryFg};
    border: 1px solid ${primary};
    font-weight: 600;
}
QPushButton[primary="true"]:hover {
    background: ${primaryHov};
    border-color: ${primaryHov};
}
QPushButton[primary="true"]:pressed { background: ${primaryPress}; }
QPushButton[primary="true"]:disabled {
    background: ${textDim};
    border-color: ${textDim};
    color: ${bg};
}

/* ComboBox */
QComboBox {
    background: ${surface};
    color: ${text};
    border: 1px solid ${border};
    border-radius: 6px;
    padding: 4px 8px;
    min-width: 120px;
}
QComboBox:hover { border-color: ${borderFocus}; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox::down-arrow {
    image: none;
    width: 0; height: 0;
    border-left: 4px solid transparent;
    border-right: 4px solid transparent;
    border-top: 5px solid ${textDim};
}
QComboBox QAbstractItemView {
    background: ${surface};
    border: 1px solid ${border};
    border-radius: 6px;
    selection-background-color: ${sidebarSel};
    selection-color: ${primary};
    padding: 2px;
}

/* TextEdit */
QTextEdit {
    background: ${surface};
    color: ${text};
    border: 1px solid ${border};
    border-radius: 6px;
    padding: 8px;
    font-size: 13px;
    selection-background-color: ${sidebarSel};
}
QTextEdit:focus { border-color: ${borderFocus}; }

/* List Widget */
QListWidget {
    background: ${sidebarBg};
    color: ${text};
    border: 1px solid ${border};
    border-radius: 6px;
    padding: 4px;
    outline: none;
}
QListWidget::item {
    padding: 6px 8px;
    border-radius: 4px;
    margin: 1px 0;
}
QListWidget::item:selected {
    background: ${sidebarSel};
    color: ${primary};
    border-left: 2px solid ${sidebarSelBorder};
}
QListWidget::item:hover:!selected { background: ${btnHov}; }

/* Scroll bars */
QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: ${scrollbar};
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover { background: ${scrollbarHov}; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal {
    background: transparent;
    height: 8px;
    margin: 0;
}
QScrollBar::handle:horizontal {
    background: ${scrollbar};
    border-radius: 4px;
    min-width: 24px;
}
QScrollBar::handle:horizontal:hover { background: ${scrollbarHov}; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

/* Graphics View (image viewer) */
QGraphicsView {
    background: ${surface};
    border: 1px solid ${border};
    border-radius: 6px;
}

/* Progress Bar */
QProgressBar {
    background: ${progressBg};
    border: none;
    border-radius: 3px;
    height: 6px;
    text-align: center;
    color: transparent;
}
QProgressBar::chunk {
    background: ${progressFg};
    border-radius: 3px;
}

/* Labels */
QLabel { color: ${text}; background: transparent; }
QLabel[dim="true"] { color: ${textDim}; font-size: 12px; }
QLabel[header="true"] {
    color: ${textMid};
    font-size: 11px;
    font-weight: 600;
    letter-spacing: 0.5px;
}

/* Splitter */
QSplitter::handle { background: ${splitter}; }
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical   { height: 1px; }

/* Status bar */
QStatusBar {
    background: ${statusbarBg};
    border-top: 1px solid ${border};
    color: ${textDim};
    font-size: 12px;
    padding: 2px 8px;
}

/* Group Box */
QGroupBox {
    background: ${surface};
    border: 1px solid ${border};
    border-radius: 8px;
    margin-top: 14px;
    padding: 12px 12px 8px 12px;
    font-weight: 600;
    color: ${text};
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 12px;
    top: -2px;
    padding: 0 4px;
    background: ${bg};
    color: ${textMid};
    font-size: 12px;
    font-weight: 600;
    letter-spacing: 0.3px;
}

/* RadioButton & CheckBox */
QRadioButton, QCheckBox { spacing: 8px; color: ${text}; }
QRadioButton::indicator, QCheckBox::indicator {
    width: 16px; height: 16px;
    border-radius: 8px;
    border: 2px solid ${border};
    background: ${surface};
}
QCheckBox::indicator { border-radius: 4px; }
QRadioButton::indicator:checked, QCheckBox::indicator:checked {
    background: ${primary};
    border-color: ${primary};
}
QRadioButton::indicator:disabled, QCheckBox::indicator:disabled {
    border-color: ${border};
    background: ${surfaceAlt};
}
QRadioButton:disabled, QCheckBox:disabled { color: ${textDim}; }

/* Dialog button box */
QDialogButtonBox QPushButton { min-width: 80px; }

/* Named elements */
#sep_line { background: ${border}; max-height: 1px; min-height: 1px; }
#toolbar {
    background: ${bg};
    border-bottom: 1px solid ${border};
}
#sidebar_header {
    color: ${textDim};
    font-size: 11px;
    font-weight: 600;
    letter-spacing: 0.5px;
    padding: 0 4px;
}
#result_header {
    background: ${headerBg};
    border-bottom: 1px solid ${border};
    border-radius: 0;
    padding: 4px 10px;
    color: ${textDim};
    font-size: 12px;
}
#bottom_bar {
    background: ${bg};
    border-top: 1px solid ${border};
}
#progress_label { color: ${textDim}; font-size: 12px; }
)";
    return ap(QString::fromUtf8(tmpl), p);
}

QString getQss(const QString& theme) {
    return buildQss(theme == "dark" ? DARK_PALETTE : LIGHT_PALETTE);
}

QColor statusColor(const QString& theme, const QString& status) {
    const ThemePalette& p = (theme == "dark") ? DARK_PALETTE : LIGHT_PALETTE;
    if (status == "ok")     return QColor(p.ok);
    if (status == "err")    return QColor(p.err);
    if (status == "active") return QColor(p.primary);
    return QColor(p.textDim);
}
