#pragma once

#include <QColor>
#include <QString>
#include <QVector>

#include <algorithm>
#include <cmath>

namespace gw
{

struct Theme
{
    QString name;

    QColor background;
    QColor shadow;
    QColor middle;
    QColor highlight;
    QColor accent;

    bool trueColor = false;
};

inline const QVector<Theme>& themes()
{
    static const QVector<Theme> list =
    {
        {
            "mocha",
            QColor("#11111b"),
            QColor("#585b70"),
            QColor("#cba6f7"),
            QColor("#f5e0dc"),
            QColor("#89b4fa")
        },

        {
            "tokyo",
            QColor("#0d101b"),
            QColor("#414868"),
            QColor("#7aa2f7"),
            QColor("#c0caf5"),
            QColor("#7dcfff")
        },

        {
            "gruvbox",
            QColor("#1d2021"),
            QColor("#665c54"),
            QColor("#d79921"),
            QColor("#fbf1c7"),
            QColor("#fe8019")
        },

        {
            "nord",
            QColor("#20242e"),
            QColor("#4c566a"),
            QColor("#81a1c1"),
            QColor("#eceff4"),
            QColor("#88c0d0")
        },

        {
            "matrix",
            QColor("#010603"),
            QColor("#075321"),
            QColor("#00dc60"),
            QColor("#c3ffd5"),
            QColor("#39ff88")
        },

        {
            "amber",
            QColor("#0d0803"),
            QColor("#683607"),
            QColor("#ff9700"),
            QColor("#ffe2a3"),
            QColor("#ffb000")
        },

        {
            "cyberpunk",
            QColor("#090515"),
            QColor("#46206e"),
            QColor("#ff3cac"),
            QColor("#68fff1"),
            QColor("#00f5ff")
        },

        {
            "dracula",
            QColor("#191a21"),
            QColor("#6272a4"),
            QColor("#bd93f9"),
            QColor("#f8f8f2"),
            QColor("#ff79c6")
        },

        {
            "mono",
            QColor("#050505"),
            QColor("#555555"),
            QColor("#bbbbbb"),
            QColor("#ffffff"),
            QColor("#eeeeee")
        },

        {
            "truecolor",
            QColor("#070709"),
            QColor("#444444"),
            QColor("#aaaaaa"),
            QColor("#ffffff"),
            QColor("#89dceb"),
            true
        }
    };

    return list;
}

inline int themeIndex(const QString& name)
{
    const auto& list = themes();

    for (int i = 0; i < int(list.size()); ++i)
    {
        if (list[i].name.compare(
                name,
                Qt::CaseInsensitive
            ) == 0)
        {
            return i;
        }
    }

    return -1;
}

struct Charset
{
    QString name;
    QString characters;
};

inline const QVector<Charset>& charsets()
{
    static const QVector<Charset> list =
    {
        {
            "classic",
            QStringLiteral(
                " .'`^\",:;Il!i~+_-?][}{1)(|\\/"
                "tfjrxnuvczXYUJCLQ0OZmwqpdbkhao"
                "*#MW&8%B@$"
            )
        },

        {
            "minimal",
            QStringLiteral(" .:-=+*#%@")
        },

        {
            "blocks",
            QStringLiteral(" ░▒▓█")
        },

        {
            "binary",
            QStringLiteral(" 01")
        },

        {
            "matrix",
            QStringLiteral(
                " .:;/|!+i1z3x7v0Z8#@$"
            )
        },

        {
            "dots",
            QStringLiteral(" .·:•oO●")
        },

        {
            "technical",
            QStringLiteral(
                " .:-=+><[]{}|/\\xX#%@$"
            )
        },

        {
            "dense",
            QStringLiteral(
                " `.-':_,^=;><+!rc*/z?sLTv)"
                "J7(|Fi{C}fI31tlu[neoZ5Yx]"
                "jya2ESwqkP6h9d4VpOGbUAKX"
                "Hm8RD#$Bg0MNWQ%&@"
            )
        }
    };

    return list;
}

inline int charsetIndex(const QString& name)
{
    const auto& list = charsets();

    for (int i = 0; i < int(list.size()); ++i)
    {
        if (list[i].name.compare(
                name,
                Qt::CaseInsensitive
            ) == 0)
        {
            return i;
        }
    }

    return -1;
}

inline QRgb mixColor(
    QRgb a,
    QRgb b,
    double amount
)
{
    amount = std::clamp(amount, 0.0, 1.0);

    const double inv = 1.0 - amount;

    return qRgb(
        int(qRed(a)   * inv + qRed(b)   * amount + 0.5),
        int(qGreen(a) * inv + qGreen(b) * amount + 0.5),
        int(qBlue(a)  * inv + qBlue(b)  * amount + 0.5)
    );
}

inline QRgb paletteColor(
    const Theme& theme,
    int brightness
)
{
    const double t = brightness / 255.0;

    if (t < 0.50)
    {
        return mixColor(
            theme.shadow.rgb(),
            theme.middle.rgb(),
            t * 2.0
        );
    }

    return mixColor(
        theme.middle.rgb(),
        theme.highlight.rgb(),
        (t - 0.50) * 2.0
    );
}

struct Options
{
    int theme = 0;
    int charset = 0;

    QString fontFamily = "DejaVu Sans Mono";

    int fontSize = 10;
    int fps = 60;

    double gamma = 1.10;
    double contrast = 1.15;
    double brightness = 0.0;

    double edges = 0.30;
    double dither = 0.12;

    double scanlines = 0.0;
    double vignette = 0.12;

    bool inverted = false;
    bool smooth = true;
    bool sortGlyphs = true;

    bool loop = true;
    bool hud = false;
    bool borderless = false;
    bool clean = false;

    int volume = 65;
};

inline void normalize(Options& o)
{
    o.theme = std::clamp(
        o.theme,
        0,
        int(themes().size()) - 1
    );

    o.charset = std::clamp(
        o.charset,
        0,
        int(charsets().size()) - 1
    );

    o.fontSize = std::clamp(o.fontSize, 5, 48);
    o.fps = std::clamp(o.fps, 1, 144);

    o.gamma = std::clamp(o.gamma, 0.2, 3.0);
    o.contrast = std::clamp(o.contrast, 0.1, 3.0);
    o.brightness = std::clamp(o.brightness, -1.0, 1.0);

    o.edges = std::clamp(o.edges, 0.0, 2.0);
    o.dither = std::clamp(o.dither, 0.0, 1.0);

    o.scanlines = std::clamp(o.scanlines, 0.0, 0.8);
    o.vignette = std::clamp(o.vignette, 0.0, 0.9);

    o.volume = std::clamp(o.volume, 0, 100);

    if (o.fontFamily.trimmed().isEmpty())
        o.fontFamily = "DejaVu Sans Mono";
}

} // namespace gw

