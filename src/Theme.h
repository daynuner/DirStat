#pragma once

#include <QColor>
#include <QList>

struct Theme
{
    QColor base;
    QColor mantle;
    QColor surface0;
    QColor surface1;
    QColor overlay0;
    QColor text;
    QColor accent;
    QList<QColor> palette;

    static const Theme& latte();
    static const Theme& mocha();

    void apply() const;
};
