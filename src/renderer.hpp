#pragma once

#include "themes.hpp"

#include <QByteArray>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QImage>
#include <QPainter>
#include <QSize>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace gw
{

// The default family (DejaVu Sans Mono) is usually missing on Windows/macOS:
// fall back to the platform's monospace font instead of a proportional one.
inline QString resolveMonoFamily(const QString& family)
{
    if (QFontDatabase::hasFamily(family))
        return family;
    return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
}

struct Glyph
{
    QChar character;

    QByteArray mask;

    double density = 0.0;
};

struct Atlas
{
    int width = 0;
    int height = 0;

    QVector<Glyph> glyphs;
};

using AtlasPtr = std::shared_ptr<const Atlas>;

// ============================================================
// Создание атласа символов
// Вызывается при смене шрифта или набора символов.
// ============================================================

inline AtlasPtr createAtlas(const Options& options)
{
    auto atlas = std::make_shared<Atlas>();

    QFont font(resolveMonoFamily(options.fontFamily));

    font.setStyleHint(QFont::Monospace);
    font.setFixedPitch(true);
    font.setKerning(false);
    font.setPixelSize(options.fontSize);

    font.setStyleStrategy(
        QFont::PreferAntialias
    );

    const QFontMetrics metrics(font);

    atlas->width = std::max(
        1,
        metrics.horizontalAdvance(QLatin1Char('M'))
    );

    atlas->height = std::max(
        1,
        metrics.height()
    );

    const QString chars =
        charsets()[options.charset].characters;

    for (QChar ch : chars)
    {
        QImage image(
            atlas->width,
            atlas->height,
            QImage::Format_ARGB32_Premultiplied
        );

        image.fill(Qt::transparent);

        {
            QPainter p(&image);

            p.setFont(font);
            p.setPen(Qt::white);

            p.setRenderHint(
                QPainter::TextAntialiasing,
                true
            );

            const int x =
                (atlas->width -
                 metrics.horizontalAdvance(ch)) / 2;

            p.drawText(
                x,
                metrics.ascent(),
                QString(ch)
            );
        }

        Glyph glyph;

        glyph.character = ch;

        glyph.mask.resize(
            atlas->width * atlas->height
        );

        long long sum = 0;

        for (int y = 0; y < atlas->height; ++y)
        {
            const QRgb* row =
                reinterpret_cast<const QRgb*>(
                    image.constScanLine(y)
                );

            for (int x = 0; x < atlas->width; ++x)
            {
                const int alpha = qAlpha(row[x]);

                glyph.mask[
                    y * atlas->width + x
                ] = char(alpha);

                sum += alpha;
            }
        }

        glyph.density =
            double(sum) /
            (255.0 * atlas->width * atlas->height);

        atlas->glyphs.push_back(
            std::move(glyph)
        );
    }

    if (options.sortGlyphs)
    {
        std::stable_sort(
            atlas->glyphs.begin(),
            atlas->glyphs.end(),
            [](const Glyph& a, const Glyph& b)
            {
                return a.density < b.density;
            }
        );
    }

    return atlas;
}

// ============================================================
// Результат фонового рендера
// ============================================================

struct RenderResult
{
    QImage image;

    QStringList text;

    int columns = 0;
    int rows = 0;

    quint64 revision = 0;
};

// ============================================================
// Байеровская матрица 4x4
// ============================================================

inline constexpr int bayer[4][4] =
{
    {  0,  8,  2, 10 },
    { 12,  4, 14,  6 },
    {  3, 11,  1,  9 },
    { 15,  7, 13,  5 }
};

inline int luma(QRgb pixel)
{
    return (
        54 * qRed(pixel) +
        183 * qGreen(pixel) +
        19 * qBlue(pixel)
    ) >> 8;
}

inline QRgb blendPixel(
    QRgb background,
    QRgb foreground,
    int alpha
)
{
    if (alpha <= 0)
        return background;

    if (alpha >= 255)
        return foreground;

    const int inv = 255 - alpha;

    return qRgb(
        (
            qRed(background) * inv +
            qRed(foreground) * alpha + 127
        ) / 255,

        (
            qGreen(background) * inv +
            qGreen(foreground) * alpha + 127
        ) / 255,

        (
            qBlue(background) * inv +
            qBlue(foreground) * alpha + 127
        ) / 255
    );
}

// ============================================================
// Основной рендер
// Здесь нет обращений к QWidget и GUI-объектам.
// ============================================================

inline RenderResult render(
    const QImage& source,
    QSize canvas,
    const Options& options,
    const AtlasPtr& atlas,
    quint64 revision
)
{
    RenderResult output;

    output.revision = revision;

    if (source.isNull() ||
        canvas.isEmpty() ||
        !atlas ||
        atlas->glyphs.isEmpty())
    {
        return output;
    }

    const Theme& theme =
        themes()[options.theme];

    const QRgb background =
        theme.background.rgb();

    const int cw = atlas->width;
    const int ch = atlas->height;

    if (cw > canvas.width() ||
        ch > canvas.height())
    {
        return output;
    }

    const QSize fitted = source.size().scaled(
        canvas,
        Qt::KeepAspectRatio
    );

    const int cols = std::max(
        1,
        fitted.width() / cw
    );

    const int rows = std::max(
        1,
        fitted.height() / ch
    );

    output.columns = cols;
    output.rows = rows;

    const int offsetX =
        (canvas.width() - cols * cw) / 2;

    const int offsetY =
        (canvas.height() - rows * ch) / 2;

    QImage small = source.scaled(
        cols,
        rows,
        Qt::IgnoreAspectRatio,
        options.smooth
            ? Qt::SmoothTransformation
            : Qt::FastTransformation
    ).convertToFormat(QImage::Format_RGB32);

    if (small.isNull())
        return output;

    output.image = QImage(
        canvas,
        QImage::Format_RGB32
    );

    if (output.image.isNull())
        return output;

    output.image.fill(background);

    output.text.reserve(rows);

    // --------------------------------------------------------
    // LUT: гамма, яркость и контраст.
    // --------------------------------------------------------

    std::array<int, 256> tone{};
    std::array<QRgb, 256> colors{};

    for (int i = 0; i < 256; ++i)
    {
        double value = i / 255.0;

        value =
            (value - 0.5) *
            options.contrast + 0.5;

        value += options.brightness;

        value = std::clamp(
            value,
            0.0,
            1.0
        );

        value = std::pow(
            value,
            1.0 / options.gamma
        );

        tone[i] = std::clamp(
            int(value * 255.0 + 0.5),
            0,
            255
        );

        colors[i] = paletteColor(
            theme,
            i
        );
    }

    // --------------------------------------------------------
    // Карта яркости
    // --------------------------------------------------------

    QVector<uchar> luminance(cols * rows);

    for (int y = 0; y < rows; ++y)
    {
        const QRgb* pixels =
            reinterpret_cast<const QRgb*>(
                small.constScanLine(y)
            );

        for (int x = 0; x < cols; ++x)
        {
            luminance[y * cols + x] =
                uchar(luma(pixels[x]));
        }
    }

    const int maxGlyph =
        int(atlas->glyphs.size()) - 1;

    const int stride =
        output.image.bytesPerLine() /
        int(sizeof(QRgb));

    QRgb* destination =
        reinterpret_cast<QRgb*>(
            output.image.bits()
        );

    // --------------------------------------------------------
    // Рендер ASCII-ячеек
    // --------------------------------------------------------

    for (int y = 0; y < rows; ++y)
    {
        const QRgb* pixels =
            reinterpret_cast<const QRgb*>(
                small.constScanLine(y)
            );

        QString line;
        line.reserve(cols);

        const int previousY =
            std::max(0, y - 1);

        const int nextY =
            std::min(rows - 1, y + 1);

        const double ny =
            2.0 * (y + 0.5) / rows - 1.0;

        for (int x = 0; x < cols; ++x)
        {
            const int index = y * cols + x;

            int value = luminance[index];

            // Контуры
            if (options.edges > 0.001)
            {
                const int left =
                    luminance[
                        y * cols + std::max(0, x - 1)
                    ];

                const int right =
                    luminance[
                        y * cols + std::min(cols - 1, x + 1)
                    ];

                const int top =
                    luminance[previousY * cols + x];

                const int bottom =
                    luminance[nextY * cols + x];

                const int gradient =
                    std::abs(right - left) +
                    std::abs(bottom - top);

                value = std::min(
                    255,
                    value +
                    int(gradient * options.edges * 0.5)
                );
            }

            value = tone[value];

            // Ordered dithering
            if (options.dither > 0.001)
            {
                const double noise =
                    (
                        bayer[y & 3][x & 3] -
                        7.5
                    ) / 16.0;

                value += int(
                    noise *
                    options.dither *
                    128.0
                );
            }

            value = std::clamp(
                value,
                0,
                255
            );

            if (options.inverted)
                value = 255 - value;

            // Виньетка
            if (options.vignette > 0.001)
            {
                const double nx =
                    2.0 * (x + 0.5) / cols - 1.0;

                const double distance =
                    (nx * nx + ny * ny) * 0.5;

                value = std::clamp(
                    int(
                        value *
                        (1.0 -
                         options.vignette * distance)
                    ),
                    0,
                    255
                );
            }

            const int glyphIndex =
                (value * maxGlyph + 127) / 255;

            const Glyph& glyph =
                atlas->glyphs[glyphIndex];

            line.append(glyph.character);

            if (glyph.character == QLatin1Char(' '))
                continue;

            QRgb foreground = colors[value];

            // Оригинальный цвет видео
            if (theme.trueColor)
            {
                const QRgb original = pixels[x];

                const double gain =
                    std::clamp(
                        (value + 24.0) /
                        (luminance[index] + 24.0),
                        0.25,
                        2.5
                    );

                foreground = qRgb(
                    std::clamp(
                        int(qRed(original) * gain),
                        0,
                        255
                    ),
                    std::clamp(
                        int(qGreen(original) * gain),
                        0,
                        255
                    ),
                    std::clamp(
                        int(qBlue(original) * gain),
                        0,
                        255
                    )
                );
            }

            const int startX =
                offsetX + x * cw;

            const int startY =
                offsetY + y * ch;

            const uchar* mask =
                reinterpret_cast<const uchar*>(
                    glyph.mask.constData()
                );

            for (int gy = 0; gy < ch; ++gy)
            {
                QRgb* row =
                    destination +
                    (startY + gy) * stride +
                    startX;

                const uchar* glyphRow =
                    mask + gy * cw;

                const int scanlineFactor =
                    ((startY + gy) & 1)
                        ? int(
                            255.0 *
                            (1.0 - options.scanlines)
                          )
                        : 255;

                for (int gx = 0; gx < cw; ++gx)
                {
                    int alpha = glyphRow[gx];

                    if (!alpha)
                        continue;

                    if (scanlineFactor != 255)
                    {
                        alpha =
                            alpha * scanlineFactor / 255;
                    }

                    row[gx] = blendPixel(
                        background,
                        foreground,
                        alpha
                    );
                }
            }
        }

        output.text.push_back(
            std::move(line)
        );
    }

    return output;
}

} // namespace gw

