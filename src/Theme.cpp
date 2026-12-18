#include "Theme.h"

#include <QApplication>
#include <QPalette>

namespace {

// @-токены заменяются цветами темы в apply().
const char* const StyleSheet = R"(
* { outline: 0; }
QToolButton, QPushButton, QComboBox { border: none; border-radius: 6px; background: transparent; color: @text; }
QToolButton:hover, QComboBox:hover { background: @surface0; }
QToolButton:pressed { background: @surface1; }
QToolButton#openButton, QPushButton:default { background: @accent; color: @base; }
QPushButton { padding: 6px 16px; background: @surface0; }
QComboBox { padding: 0 10px; background: @surface0; }
QComboBox::drop-down { border: none; width: 20px; }
QComboBox QAbstractItemView, QMenu, QToolTip { border: none; padding: 4px; background: @mantle; color: @text; }
QComboBox QAbstractItemView { selection-background-color: @surface0; selection-color: @text; }
QMenu::item { padding: 6px 18px; border-radius: 4px; }
QMenu::item:selected { background: @surface0; }
QLabel#summaryLabel, QLabel#usageLabel { color: @overlay0; }
QProgressBar { border: none; border-radius: 2px; background: @surface0; }
QProgressBar::chunk { border-radius: 2px; background: @accent; }
QProgressBar#activityBar { border-radius: 0; background: transparent; }
QTreeView, QTableView { border: none; background: @base; }
QTreeView::item, QTableView::item { padding: 3px 0; }
QTreeView::item:selected, QTableView::item:selected { background: @surface0; color: @text; }
QHeaderView::section { border: none; padding: 6px 8px; background: @base; color: @overlay0; }
QSplitter::handle { background: @mantle; }
QScrollBar { border: none; background: transparent; width: 10px; height: 10px; }
QScrollBar::handle { background: @surface1; border-radius: 4px; margin: 2px; min-height: 24px; min-width: 24px; }
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page { width: 0; height: 0; background: none; }
)";

}

const Theme& Theme::latte()
{
    static const Theme theme {
        .base = QColor(0xeff1f5),
        .mantle = QColor(0xe6e9ef),
        .surface0 = QColor(0xccd0da),
        .surface1 = QColor(0xbcc0cc),
        .overlay0 = QColor(0x9ca0b0),
        .text = QColor(0x4c4f69),
        .accent = QColor(0x8839ef),
        .palette = { QColor(0x1e66f5), QColor(0xfe640b), QColor(0x40a02b), QColor(0xd20f39), QColor(0x179299),
                     QColor(0xdf8e1d), QColor(0xea76cb), QColor(0x209fb5), QColor(0x7287fd), QColor(0xdd7878) },
    };
    return theme;
}

const Theme& Theme::mocha()
{
    static const Theme theme {
        .base = QColor(0x1e1e2e),
        .mantle = QColor(0x181825),
        .surface0 = QColor(0x313244),
        .surface1 = QColor(0x45475a),
        .overlay0 = QColor(0x6c7086),
        .text = QColor(0xcdd6f4),
        .accent = QColor(0xcba6f7),
        .palette = { QColor(0x89b4fa), QColor(0xfab387), QColor(0xa6e3a1), QColor(0xf38ba8), QColor(0x94e2d5),
                     QColor(0xf9e2af), QColor(0xf5c2e7), QColor(0x74c7ec), QColor(0xb4befe), QColor(0xf2cdcd) },
    };
    return theme;
}

void Theme::apply() const
{
    QPalette colors(surface0, base);
    for (const auto role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::HighlightedText })
        colors.setColor(role, text);
    for (const auto role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText })
        colors.setColor(QPalette::Disabled, role, overlay0);
    colors.setColor(QPalette::Base, base);
    colors.setColor(QPalette::Highlight, surface0);
    colors.setColor(QPalette::PlaceholderText, overlay0);
    QApplication::setPalette(colors);

    QString styleSheet = QString::fromLatin1(StyleSheet);
    const std::pair<const char*, QColor> tokens[] { { "@base", base },         { "@mantle", mantle },
                                                    { "@surface0", surface0 }, { "@surface1", surface1 },
                                                    { "@overlay0", overlay0 }, { "@text", text },
                                                    { "@accent", accent } };
    for (const auto& [token, color] : tokens)
        styleSheet.replace(QLatin1String(token), color.name());
    qApp->setStyleSheet(styleSheet);
}
