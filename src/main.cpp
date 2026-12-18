#include "renderer.hpp"
#include "themes.hpp"

#include <QApplication>
#include <QAudioOutput>
#include <QCloseEvent>
#include <QCommandLineParser>
#include <QDateTime>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFutureWatcher>
#include <QKeyEvent>
#include <QMediaPlayer>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoSink>
#include <QWheelEvent>
#include <QWidget>

#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <cstdio>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

#ifndef GLYPHWAVE_VERSION
#define GLYPHWAVE_VERSION "1.0.0"
#endif

// ============================================================
// Конфигурация
// ============================================================

static QString configPath()
{
    const QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::GenericConfigLocation
        ) + "/glyphwave";

    QDir().mkpath(directory);

    return directory + "/glyphwave.ini";
}

static gw::Options readConfig()
{
    gw::Options o;

    QSettings s(
        configPath(),
        QSettings::IniFormat
    );

    const int theme = gw::themeIndex(
        s.value("appearance/theme", "mocha").toString()
    );

    const int charset = gw::charsetIndex(
        s.value("appearance/charset", "classic").toString()
    );

    if (theme >= 0)
        o.theme = theme;

    if (charset >= 0)
        o.charset = charset;

    o.fontFamily = s.value(
        "appearance/font",
        o.fontFamily
    ).toString();

    o.fontSize = s.value(
        "appearance/font_size",
        o.fontSize
    ).toInt();

    o.sortGlyphs = s.value(
        "appearance/sort_glyphs",
        o.sortGlyphs
    ).toBool();

    o.fps = s.value(
        "playback/fps",
        o.fps
    ).toInt();

    o.volume = s.value(
        "playback/volume",
        o.volume
    ).toInt();

    o.loop = s.value(
        "playback/loop",
        o.loop
    ).toBool();

    o.gamma = s.value(
        "image/gamma",
        o.gamma
    ).toDouble();

    o.contrast = s.value(
        "image/contrast",
        o.contrast
    ).toDouble();

    o.brightness = s.value(
        "image/brightness",
        o.brightness
    ).toDouble();

    o.edges = s.value(
        "image/edges",
        o.edges
    ).toDouble();

    o.dither = s.value(
        "image/dither",
        o.dither
    ).toDouble();

    o.scanlines = s.value(
        "image/scanlines",
        o.scanlines
    ).toDouble();

    o.vignette = s.value(
        "image/vignette",
        o.vignette
    ).toDouble();

    o.inverted = s.value(
        "image/inverted",
        o.inverted
    ).toBool();

    o.smooth = s.value(
        "image/smooth",
        o.smooth
    ).toBool();

    o.hud = s.value(
        "window/hud",
        o.hud
    ).toBool();

    o.borderless = s.value(
        "window/borderless",
        o.borderless
    ).toBool();

    o.clean = s.value(
        "window/clean",
        o.clean
    ).toBool();

    gw::normalize(o);

    return o;
}

static bool writeConfig(const gw::Options& o)
{
    QSettings s(
        configPath(),
        QSettings::IniFormat
    );

    s.setValue(
        "appearance/theme",
        gw::themes()[o.theme].name
    );

    s.setValue(
        "appearance/charset",
        gw::charsets()[o.charset].name
    );

    s.setValue("appearance/font", o.fontFamily);
    s.setValue("appearance/font_size", o.fontSize);
    s.setValue("appearance/sort_glyphs", o.sortGlyphs);

    s.setValue("playback/fps", o.fps);
    s.setValue("playback/volume", o.volume);
    s.setValue("playback/loop", o.loop);

    s.setValue("image/gamma", o.gamma);
    s.setValue("image/contrast", o.contrast);
    s.setValue("image/brightness", o.brightness);
    s.setValue("image/edges", o.edges);
    s.setValue("image/dither", o.dither);
    s.setValue("image/scanlines", o.scanlines);
    s.setValue("image/vignette", o.vignette);
    s.setValue("image/inverted", o.inverted);
    s.setValue("image/smooth", o.smooth);

    s.setValue("window/hud", o.hud);
    s.setValue("window/borderless", o.borderless);
    s.setValue("window/clean", o.clean);

    s.sync();

    return s.status() == QSettings::NoError;
}

// ============================================================
// Плеер
// ============================================================

class Glyphwave final : public QWidget
{
private:
    gw::Options options;

    gw::AtlasPtr atlas;

    QAudioOutput audio;
    QVideoSink sink;
    QMediaPlayer player;

    QFutureWatcher<gw::RenderResult> watcher;

    QTimer renderTimer;
    QTimer statisticsTimer;
    QTimer notificationTimer;
    QTimer cursorTimer;

    QElapsedTimer frameClock;
    QElapsedTimer statsClock;

    QImage sourceImage;

    gw::RenderResult frame;

    QString fileName;
    QString notification;
    QString errorText;

    quint64 revision = 0;

    bool busy = false;
    bool pendingVideo = false;
    bool dirty = false;

    bool helpVisible = false;
    bool shuttingDown = false;

    int renderedFrames = 0;

    double actualFPS = 0.0;

    qint64 lastRenderNs = -1000000000LL;

public:
    explicit Glyphwave(
        gw::Options initial,
        QWidget* parent = nullptr
    )
        : QWidget(parent),
          options(std::move(initial))
    {
        gw::normalize(options);

        setWindowTitle("glyphwave");

        resize(1280, 720);
        setMinimumSize(320, 200);

        setAcceptDrops(true);
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);

        setAttribute(
            Qt::WA_OpaquePaintEvent,
            true
        );

        setWindowFlag(
            Qt::FramelessWindowHint,
            options.borderless
        );

        player.setAudioOutput(&audio);
        player.setVideoSink(&sink);

        audio.setVolume(
            options.volume / 100.0f
        );

        updateLoop();

        atlas = gw::createAtlas(options);

        frameClock.start();
        statsClock.start();

        renderTimer.setSingleShot(true);
        renderTimer.setTimerType(Qt::PreciseTimer);

        notificationTimer.setSingleShot(true);
        cursorTimer.setSingleShot(true);

        connect(
            &sink,
            &QVideoSink::videoFrameChanged,
            this,
            [this](const QVideoFrame& videoFrame)
            {
                if (!videoFrame.isValid() ||
                    shuttingDown)
                {
                    return;
                }

                pendingVideo = true;

                scheduleRender();
            }
        );

        connect(
            &renderTimer,
            &QTimer::timeout,
            this,
            [this]()
            {
                startRender();
            }
        );

        connect(
            &watcher,
            &QFutureWatcher<gw::RenderResult>::finished,
            this,
            [this]()
            {
                busy = false;

                const auto result = watcher.result();

                if (!shuttingDown &&
                    result.revision == revision &&
                    !result.image.isNull() &&
                    result.image.size() == size())
                {
                    frame = result;

                    ++renderedFrames;

                    update();
                }

                if (!shuttingDown)
                    scheduleRender();
            }
        );

        connect(
            &statisticsTimer,
            &QTimer::timeout,
            this,
            [this]()
            {
                const qint64 elapsed =
                    statsClock.restart();

                if (elapsed > 0)
                {
                    actualFPS =
                        renderedFrames *
                        1000.0 / elapsed;
                }

                renderedFrames = 0;

                if (options.hud && !options.clean)
                    update();
            }
        );

        connect(
            &notificationTimer,
            &QTimer::timeout,
            this,
            [this]()
            {
                notification.clear();

                update();
            }
        );

        connect(
            &cursorTimer,
            &QTimer::timeout,
            this,
            [this]()
            {
                if (player.isPlaying() &&
                    !helpVisible)
                {
                    setCursor(Qt::BlankCursor);
                }
            }
        );

        connect(
            &player,
            &QMediaPlayer::playbackStateChanged,
            this,
            [this](QMediaPlayer::PlaybackState state)
            {
                if (state == QMediaPlayer::PlayingState)
                {
                    statsClock.restart();

                    renderedFrames = 0;

                    statisticsTimer.start(1000);
                    cursorTimer.start(1800);
                }
                else
                {
                    statisticsTimer.stop();

                    actualFPS = 0.0;

                    unsetCursor();
                }

                update();
            }
        );

        connect(
            &player,
            &QMediaPlayer::mediaStatusChanged,
            this,
            [this](QMediaPlayer::MediaStatus status)
            {
                if (status == QMediaPlayer::EndOfMedia)
                {
                    notify("END OF MEDIA");
                }

                update();
            }
        );

        connect(
            &player,
            &QMediaPlayer::errorOccurred,
            this,
            [this](
                QMediaPlayer::Error,
                const QString& message
            )
            {
                errorText = message;

                qWarning().noquote()
                    << "glyphwave:" << message;

                update();
            }
        );
    }

    ~Glyphwave() override
    {
        shuttingDown = true;

        renderTimer.stop();

        player.stop();

        watcher.waitForFinished();
    }

    // ========================================================
    // Воспроизведение
    // ========================================================

    void openVideo(QString path = {})
    {
        if (path.isEmpty())
        {
            path = QFileDialog::getOpenFileName(
                this,
                "Open video",
                QDir::homePath(),
                "Video files "
                "(*.mp4 *.mkv *.avi *.mov *.webm "
                "*.m4v *.wmv *.flv *.mpg *.mpeg "
                "*.ts *.m2ts *.ogv *.3gp);;"
                "All files (*)"
            );
        }

        if (path.isEmpty())
            return;

        const QFileInfo info(path);

        if (!info.exists() ||
            !info.isFile() ||
            !info.isReadable())
        {
            QMessageBox::warning(
                this,
                "glyphwave",
                "Cannot read file:\n" + path
            );

            return;
        }

        ++revision;

        player.stop();

        renderTimer.stop();

        pendingVideo = false;
        dirty = false;

        frame = {};
        sourceImage = {};

        notification.clear();
        errorText.clear();

        fileName = info.fileName();

        setWindowTitle(
            fileName + " — glyphwave"
        );

        player.setSource(
            QUrl::fromLocalFile(
                info.absoluteFilePath()
            )
        );

        player.play();

        update();
    }

    void setMuted(bool muted)
    {
        audio.setMuted(muted);
    }

private:
    // ========================================================
    // Планирование рендера
    // ========================================================

    void scheduleRender()
    {
        if (shuttingDown ||
            busy ||
            renderTimer.isActive())
        {
            return;
        }

        if (!pendingVideo && !dirty)
            return;

        if (!pendingVideo && sourceImage.isNull())
            return;

        const qint64 now =
            frameClock.nsecsElapsed();

        const qint64 interval =
            1000000000LL / options.fps;

        const qint64 remaining =
            lastRenderNs + interval - now;

        int delay = 0;

        if (remaining > 0 && !dirty)
        {
            delay = int(
                (remaining + 999999LL) /
                1000000LL
            );
        }

        renderTimer.start(delay);
    }

    void startRender()
    {
        if (busy || shuttingDown)
            return;

        if (pendingVideo)
        {
            pendingVideo = false;

            const QVideoFrame videoFrame =
                sink.videoFrame();

            if (videoFrame.isValid())
            {
                QImage image = videoFrame.toImage();

                if (!image.isNull())
                    sourceImage = std::move(image);
            }
        }

        if (sourceImage.isNull())
        {
            dirty = false;
            return;
        }

        dirty = false;
        busy = true;

        lastRenderNs =
            frameClock.nsecsElapsed();

        const QImage source = sourceImage;

        const QSize canvas = size();

        const gw::Options settings = options;

        const gw::AtlasPtr glyphAtlas = atlas;

        const quint64 currentRevision = revision;

        watcher.setFuture(
            QtConcurrent::run(
                [
                    source,
                    canvas,
                    settings,
                    glyphAtlas,
                    currentRevision
                ]()
                {
                    return gw::render(
                        source,
                        canvas,
                        settings,
                        glyphAtlas,
                        currentRevision
                    );
                }
            )
        );
    }

    void refresh(bool rebuildAtlas = false)
    {
        gw::normalize(options);

        ++revision;

        if (rebuildAtlas)
            atlas = gw::createAtlas(options);

        dirty = true;

        renderTimer.stop();

        scheduleRender();

        update();
    }

    // ========================================================
    // Управление параметрами
    // ========================================================

    void updateLoop()
    {
        player.setLoops(
            options.loop
                ? QMediaPlayer::Infinite
                : QMediaPlayer::Once
        );
    }

    void notify(const QString& message)
    {
        if (options.clean)
            return;

        notification = message;

        notificationTimer.start(1400);

        update();
    }

    void changeTheme(int index)
    {
        const int count =
            int(gw::themes().size());

        options.theme =
            (index % count + count) % count;

        refresh();

        notify(
            "THEME  /  " +
            gw::themes()[options.theme]
                .name.toUpper()
        );
    }

    void changeCharset(int index)
    {
        const int count =
            int(gw::charsets().size());

        options.charset =
            (index % count + count) % count;

        refresh(true);

        notify(
            "GLYPHS  /  " +
            gw::charsets()[options.charset]
                .name.toUpper()
        );
    }

    void changeFontSize(int delta)
    {
        options.fontSize = std::clamp(
            options.fontSize + delta,
            5,
            48
        );

        refresh(true);

        notify(
            QString("FONT  /  %1 px")
                .arg(options.fontSize)
        );
    }

    void changeFPS(int fps)
    {
        options.fps = std::clamp(
            fps,
            1,
            144
        );

        renderTimer.stop();

        scheduleRender();

        notify(
            QString("LIMIT  /  %1 FPS")
                .arg(options.fps)
        );
    }

    void changeVolume(int delta)
    {
        options.volume = std::clamp(
            options.volume + delta,
            0,
            100
        );

        audio.setMuted(false);

        audio.setVolume(
            options.volume / 100.0f
        );

        notify(
            QString("VOLUME  /  %1%")
                .arg(options.volume)
        );
    }

    void changeValue(
        double& value,
        double delta,
        const QString& name
    )
    {
        value += delta;

        gw::normalize(options);

        refresh();

        notify(
            QString("%1  /  %2")
                .arg(name)
                .arg(value, 0, 'f', 2)
        );
    }

    void togglePlayback()
    {
        if (player.source().isEmpty())
        {
            openVideo();
            return;
        }

        if (player.isPlaying())
        {
            player.pause();

            notify("PAUSED");
        }
        else
        {
            if (player.mediaStatus() ==
                QMediaPlayer::EndOfMedia)
            {
                player.setPosition(0);
            }

            player.play();

            notify("PLAYING");
        }
    }

    void seek(qint64 delta)
    {
        if (!player.isSeekable())
            return;

        qint64 position =
            std::max<qint64>(
                0,
                player.position() + delta
            );

        if (player.duration() > 0)
        {
            position = std::min(
                position,
                player.duration()
            );
        }

        player.setPosition(position);

        notify(
            formatTime(position) +
            "  /  " +
            formatTime(player.duration())
        );
    }

    void toggleFullscreen()
    {
        if (isFullScreen())
            showNormal();
        else
            showFullScreen();
    }

    void toggleBorderless()
    {
        const bool full = isFullScreen();

        const QRect oldGeometry = geometry();

        options.borderless =
            !options.borderless;

        setWindowFlag(
            Qt::FramelessWindowHint,
            options.borderless
        );

        if (full)
        {
            showFullScreen();
        }
        else
        {
            showNormal();
            setGeometry(oldGeometry);
        }

        notify(
            options.borderless
                ? "BORDERLESS  /  ON"
                : "BORDERLESS  /  OFF"
        );
    }

    void resetImage()
    {
        const gw::Options defaults;

        options.gamma = defaults.gamma;
        options.contrast = defaults.contrast;
        options.brightness = defaults.brightness;

        options.edges = defaults.edges;
        options.dither = defaults.dither;
        options.vignette = defaults.vignette;
        options.scanlines = defaults.scanlines;

        options.inverted = false;
        options.smooth = true;

        refresh();

        notify("IMAGE  /  RESET");
    }

    // ========================================================
    // Экспорт
    // ========================================================

    QString exportDirectory() const
    {
        QString directory =
            QStandardPaths::writableLocation(
                QStandardPaths::PicturesLocation
            );

        if (directory.isEmpty())
            directory = QDir::homePath();

        directory += "/glyphwave";

        QDir().mkpath(directory);

        return directory;
    }

    void exportFrame(bool asText)
    {
        if (frame.image.isNull())
        {
            notify("NO FRAME");
            return;
        }

        const QString stamp =
            QDateTime::currentDateTime().toString(
                "yyyy-MM-dd_HH-mm-ss-zzz"
            );

        const QString path =
            exportDirectory() +
            "/glyphwave_" +
            stamp +
            (asText ? ".txt" : ".png");

        bool success = false;

        if (asText)
        {
            QSaveFile output(path);

            if (output.open(QIODevice::WriteOnly))
            {
                const QByteArray content =
                    (
                        frame.text.join('\n') +
                        '\n'
                    ).toUtf8();

                success =
                    output.write(content) ==
                    content.size() &&
                    output.commit();
            }
        }
        else
        {
            success = frame.image.save(
                path,
                "PNG"
            );
        }

        if (success)
        {
            qInfo().noquote() << path;

            notify(
                asText
                    ? "EXPORTED  /  TXT"
                    : "SAVED  /  PNG"
            );
        }
        else
        {
            notify("EXPORT FAILED");

            qWarning().noquote()
                << "Cannot save:" << path;
        }
    }

    // ========================================================
    // Интерфейс
    // ========================================================

    static QString formatTime(qint64 ms)
    {
        const qint64 seconds =
            std::max<qint64>(0, ms / 1000);

        const qint64 hours =
            seconds / 3600;

        const qint64 minutes =
            (seconds / 60) % 60;

        const qint64 rest =
            seconds % 60;

        if (hours > 0)
        {
            return QString("%1:%2:%3")
                .arg(hours)
                .arg(minutes, 2, 10, QChar('0'))
                .arg(rest, 2, 10, QChar('0'));
        }

        return QString("%1:%2")
            .arg(minutes, 2, 10, QChar('0'))
            .arg(rest, 2, 10, QChar('0'));
    }

    QFont uiFont(int pixels, bool bold = false) const
    {
        QFont font(gw::resolveMonoFamily(options.fontFamily));

        font.setStyleHint(QFont::Monospace);
        font.setPixelSize(pixels);
        font.setBold(bold);

        return font;
    }

    void drawWelcome(QPainter& painter)
    {
        const auto& theme =
            gw::themes()[options.theme];

        const int centerX = width() / 2;
        const int centerY = height() / 2;

        const int titleSize = std::clamp(
            width() / 17,
            24,
            64
        );

        painter.setFont(
            uiFont(titleSize, true)
        );

        painter.setPen(theme.highlight);

        painter.drawText(
            QRect(
                0,
                centerY - 90,
                width(),
                80
            ),
            Qt::AlignCenter,
            "glyphwave"
        );

        painter.setPen(theme.accent);

        painter.fillRect(
            centerX - 24,
            centerY,
            48,
            2,
            theme.accent
        );

        painter.setFont(uiFont(13));

        painter.setPen(theme.middle);

        QString message =
            "drop a video  /  press O to open";

        if (!errorText.isEmpty())
            message = errorText;
        else if (!fileName.isEmpty())
            message = "loading  /  " + fileName;

        message =
            painter.fontMetrics().elidedText(
                message,
                Qt::ElideMiddle,
                width() - 32
            );

        painter.drawText(
            QRect(
                8,
                centerY + 15,
                width() - 16,
                30
            ),
            Qt::AlignCenter,
            message
        );

        painter.setFont(uiFont(11));

        painter.setPen(theme.shadow);

        painter.drawText(
            QRect(
                0,
                centerY + 48,
                width(),
                24
            ),
            Qt::AlignCenter,
            "T themes    A glyphs    ? help"
        );

        painter.drawText(
            rect().adjusted(0, 0, 0, -18),
            Qt::AlignHCenter | Qt::AlignBottom,
            "v" GLYPHWAVE_VERSION
        );
    }

    void drawHud(QPainter& painter)
    {
        if (width() < 340)
            return;

        const auto& theme =
            gw::themes()[options.theme];

        painter.save();

        const int margin = 16;

        const QRect box(
            margin,
            height() - 74,
            width() - margin * 2,
            58
        );

        QColor background =
            theme.background;

        background.setAlpha(232);

        painter.setRenderHint(
            QPainter::Antialiasing,
            true
        );

        painter.setBrush(background);
        painter.setPen(Qt::NoPen);

        painter.drawRoundedRect(box, 8, 8);

        const QRect line =
            box.adjusted(14, 7, -14, -24);

        painter.setFont(uiFont(12, true));

        const QString time =
            formatTime(player.position()) +
            " / " +
            formatTime(player.duration());

        const int timeWidth =
            painter.fontMetrics()
                .horizontalAdvance(time);

        const QString name =
            painter.fontMetrics().elidedText(
                fileName,
                Qt::ElideMiddle,
                std::max(
                    20,
                    line.width() - timeWidth - 30
                )
            );

        painter.setPen(theme.highlight);

        painter.drawText(
            line,
            Qt::AlignVCenter | Qt::AlignLeft,
            name
        );

        painter.setPen(theme.accent);

        painter.drawText(
            line,
            Qt::AlignVCenter | Qt::AlignRight,
            time
        );

        painter.setFont(uiFont(10));

        QString details = QString(
            "%1  /  %2  /  %3x%4  /  "
            "%5 fps  /  %6%  /  %7x"
        )
        .arg(
            player.isPlaying()
                ? "PLAY"
                : "PAUSE"
        )
        .arg(theme.name.toUpper())
        .arg(frame.columns)
        .arg(frame.rows)
        .arg(actualFPS, 0, 'f', 1)
        .arg(
            audio.isMuted()
                ? 0
                : options.volume
        )
        .arg(player.playbackRate(), 0, 'f', 2);

        if (options.loop)
            details += "  /  LOOP";

        details =
            painter.fontMetrics().elidedText(
                details,
                Qt::ElideRight,
                box.width() - 28
            );

        painter.setPen(theme.middle);

        painter.drawText(
            box.adjusted(14, 29, -14, -8),
            Qt::AlignVCenter | Qt::AlignLeft,
            details
        );

        const QRect track(
            box.left() + 14,
            box.bottom() - 5,
            box.width() - 28,
            2
        );

        painter.fillRect(
            track,
            theme.shadow
        );

        if (player.duration() > 0)
        {
            const double progress =
                std::clamp(
                    double(player.position()) /
                    player.duration(),
                    0.0,
                    1.0
                );

            painter.fillRect(
                QRect(
                    track.x(),
                    track.y(),
                    int(track.width() * progress),
                    track.height()
                ),
                theme.accent
            );
        }

        painter.restore();
    }

    void drawNotification(QPainter& painter)
    {
        if (notification.isEmpty())
            return;

        const auto& theme =
            gw::themes()[options.theme];

        painter.save();

        painter.setFont(uiFont(12, true));

        const QString text =
            painter.fontMetrics().elidedText(
                notification,
                Qt::ElideRight,
                width() - 60
            );

        const int textWidth =
            painter.fontMetrics()
                .horizontalAdvance(text);

        const QRect box(
            (width() - textWidth - 32) / 2,
            20,
            textWidth + 32,
            34
        );

        QColor background = theme.background;

        background.setAlpha(235);

        painter.setRenderHint(
            QPainter::Antialiasing,
            true
        );

        painter.setBrush(background);
        painter.setPen(Qt::NoPen);

        painter.drawRoundedRect(box, 7, 7);

        painter.setPen(theme.accent);

        painter.drawText(
            box,
            Qt::AlignCenter,
            text
        );

        painter.restore();
    }

    void drawHelp(QPainter& painter)
    {
        const auto& theme =
            gw::themes()[options.theme];

        painter.save();

        QColor veil = theme.background;

        veil.setAlpha(238);

        painter.fillRect(rect(), veil);

        const QStringList entries =
        {
            "SPACE       play / pause",
            "O           open video",
            "T / Shift+T next / previous theme",
            "A / Shift+A next / previous charset",
            "C B G       color / mono / matrix",
            "+ -         detail",
            "[ ]         fps limit",
            "1 ... 6     fps presets",
            "LEFT RIGHT  seek",
            "UP DOWN     volume",
            "M L         mute / loop",
            "I D E       invert / dither / edges",
            "V X         vignette / scanlines",
            "J K         gamma",
            "U Y         contrast",
            ", .         brightness",
            "Z           reset image",
            "PageUp/Dn   playback speed",
            "H Tab       HUD / clean mode",
            "F W         fullscreen / borderless",
            "S Shift+S   PNG / TXT export",
            "Ctrl+S      save configuration",
            "R           restart",
            "?           close help",
            "Q Esc       quit / back"
        };

        const int fontSize = std::clamp(
            std::min(
                (height() - 50) /
                    int(entries.size() + 2),
                width() / 26
            ),
            7,
            15
        );

        painter.setFont(uiFont(fontSize));

        const QFontMetrics metrics(
            painter.font()
        );

        const int lineHeight =
            metrics.height() + 2;

        const int totalHeight =
            lineHeight *
            int(entries.size() + 2);

        int x = std::max(
            10,
            (width() -
             metrics.horizontalAdvance(
                 "T / Shift+T next / previous charset"
             )) / 2
        );

        int y = std::max(
            lineHeight,
            (height() - totalHeight) / 2 +
                lineHeight
        );

        painter.setPen(theme.accent);

        painter.drawText(
            x,
            y,
            "glyphwave  /  keyboard"
        );

        y += lineHeight * 2;

        for (const QString& entry : entries)
        {
            painter.setPen(theme.highlight);

            painter.drawText(
                x,
                y,
                entry
            );

            y += lineHeight;
        }

        painter.restore();
    }

protected:
    // ========================================================
    // Отображение
    // ========================================================

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);

        const auto& theme =
            gw::themes()[options.theme];

        painter.fillRect(
            rect(),
            theme.background
        );

        if (frame.image.isNull())
        {
            drawWelcome(painter);
        }
        else
        {
            if (frame.image.size() == size())
            {
                painter.drawImage(
                    0,
                    0,
                    frame.image
                );
            }
            else
            {
                const QSize fitted =
                    frame.image.size().scaled(
                        size(),
                        Qt::KeepAspectRatio
                    );

                const QRect target(
                    (width() - fitted.width()) / 2,
                    (height() - fitted.height()) / 2,
                    fitted.width(),
                    fitted.height()
                );

                painter.drawImage(
                    target,
                    frame.image
                );
            }

            if (options.hud && !options.clean)
                drawHud(painter);
        }

        if (!options.clean)
            drawNotification(painter);

        if (helpVisible)
            drawHelp(painter);
    }

    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);

        if (!sourceImage.isNull())
            refresh();
    }

    // ========================================================
    // Drag and drop
    // ========================================================

    void dragEnterEvent(QDragEnterEvent* event) override
    {
        if (!event->mimeData()->hasUrls())
            return;

        for (const QUrl& url :
             event->mimeData()->urls())
        {
            if (url.isLocalFile())
            {
                event->acceptProposedAction();
                return;
            }
        }
    }

    void dropEvent(QDropEvent* event) override
    {
        for (const QUrl& url :
             event->mimeData()->urls())
        {
            if (url.isLocalFile())
            {
                openVideo(url.toLocalFile());

                event->acceptProposedAction();

                return;
            }
        }
    }

    // ========================================================
    // Мышь
    // ========================================================

    void mouseMoveEvent(QMouseEvent* event) override
    {
        unsetCursor();

        if (player.isPlaying())
            cursorTimer.start(1800);

        QWidget::mouseMoveEvent(event);
    }

    void mouseDoubleClickEvent(
        QMouseEvent* event
    ) override
    {
        if (event->button() == Qt::LeftButton)
        {
            toggleFullscreen();

            event->accept();

            return;
        }

        QWidget::mouseDoubleClickEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::MiddleButton)
        {
            togglePlayback();
            return;
        }

        if (event->button() == Qt::RightButton)
        {
            openVideo();
            return;
        }

        if (event->button() == Qt::LeftButton)
        {
            if (options.hud &&
                !options.clean &&
                event->position().y() >= height() - 40 &&
                player.isSeekable() &&
                player.duration() > 0)
            {
                const double factor = std::clamp(
                    (event->position().x() - 30.0) /
                        std::max(1, width() - 60),
                    0.0,
                    1.0
                );

                player.setPosition(
                    qint64(
                        player.duration() *
                        factor
                    )
                );

                return;
            }

            if (frame.image.isNull() &&
                fileName.isEmpty())
            {
                openVideo();
                return;
            }
        }

        QWidget::mousePressEvent(event);
    }

    void wheelEvent(QWheelEvent* event) override
    {
        const int delta =
            event->angleDelta().y();

        if (!delta)
            return;

        const int sign = delta > 0 ? 1 : -1;

        if (event->modifiers() & Qt::ControlModifier)
        {
            changeFontSize(-sign);
        }
        else if (
            event->modifiers() &
            Qt::ShiftModifier
        )
        {
            seek(sign * 5000);
        }
        else
        {
            changeVolume(sign * 5);
        }

        event->accept();
    }

    // Tab обычно перехватывается QWidget
    // для перемещения фокуса.

    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::KeyPress)
        {
            auto* key =
                static_cast<QKeyEvent*>(event);

            if (key->key() == Qt::Key_Tab)
            {
                if (!key->isAutoRepeat())
                {
                    options.clean = !options.clean;

                    notification.clear();

                    update();
                }

                return true;
            }
        }

        return QWidget::event(event);
    }

    // ========================================================
    // Клавиатура
    // ========================================================

    void keyPressEvent(QKeyEvent* event) override
    {
        const bool shift =
            event->modifiers() &
            Qt::ShiftModifier;

        const bool ctrl =
            event->modifiers() &
            Qt::ControlModifier;

        const int key = event->key();

        if (helpVisible &&
            key == Qt::Key_Escape)
        {
            helpVisible = false;
            update();

            return;
        }

        if (ctrl && key == Qt::Key_S)
        {
            const bool saved =
                writeConfig(options);

            notify(
                saved
                    ? "CONFIG  /  SAVED"
                    : "CONFIG  /  ERROR"
            );

            return;
        }

        if (event->isAutoRepeat())
        {
            switch (key)
            {
                case Qt::Key_Left:
                case Qt::Key_Right:
                case Qt::Key_Up:
                case Qt::Key_Down:
                case Qt::Key_Plus:
                case Qt::Key_Equal:
                case Qt::Key_Minus:
                case Qt::Key_BracketLeft:
                case Qt::Key_BracketRight:
                case Qt::Key_BraceLeft:
                case Qt::Key_BraceRight:
                case Qt::Key_J:
                case Qt::Key_K:
                case Qt::Key_U:
                case Qt::Key_Y:
                case Qt::Key_Comma:
                case Qt::Key_Period:
                    break;

                default:
                    return;
            }
        }

        switch (key)
        {
            case Qt::Key_Space:
                togglePlayback();
                break;

            case Qt::Key_O:
                openVideo();
                break;

            case Qt::Key_T:
                changeTheme(
                    options.theme +
                    (shift ? -1 : 1)
                );
                break;

            case Qt::Key_A:
                changeCharset(
                    options.charset +
                    (shift ? -1 : 1)
                );
                break;

            case Qt::Key_C:
                changeTheme(
                    options.theme ==
                        gw::themeIndex("truecolor")
                    ? gw::themeIndex("mono")
                    : gw::themeIndex("truecolor")
                );
                break;

            case Qt::Key_B:
                changeTheme(
                    gw::themeIndex("mono")
                );
                break;

            case Qt::Key_G:
                changeTheme(
                    gw::themeIndex("matrix")
                );
                break;

            case Qt::Key_Plus:
            case Qt::Key_Equal:
                changeFontSize(-1);
                break;

            case Qt::Key_Minus:
                changeFontSize(1);
                break;

            case Qt::Key_BracketLeft:
            case Qt::Key_BraceLeft:
                changeFPS(
                    options.fps -
                    (shift ? 1 : 5)
                );
                break;

            case Qt::Key_BracketRight:
            case Qt::Key_BraceRight:
                changeFPS(
                    options.fps +
                    (shift ? 1 : 5)
                );
                break;

            case Qt::Key_1:
                changeFPS(10);
                break;

            case Qt::Key_2:
                changeFPS(15);
                break;

            case Qt::Key_3:
                changeFPS(24);
                break;

            case Qt::Key_4:
                changeFPS(30);
                break;

            case Qt::Key_5:
                changeFPS(60);
                break;

            case Qt::Key_6:
                changeFPS(120);
                break;

            case Qt::Key_Left:
                seek(
                    shift
                        ? -30000
                        : ctrl ? -1000 : -5000
                );
                break;

            case Qt::Key_Right:
                seek(
                    shift
                        ? 30000
                        : ctrl ? 1000 : 5000
                );
                break;

            case Qt::Key_Up:
                changeVolume(5);
                break;

            case Qt::Key_Down:
                changeVolume(-5);
                break;

            case Qt::Key_M:
                audio.setMuted(!audio.isMuted());

                notify(
                    audio.isMuted()
                        ? "MUTED"
                        : "UNMUTED"
                );
                break;

            case Qt::Key_L:
                options.loop = !options.loop;

                updateLoop();

                notify(
                    options.loop
                        ? "LOOP  /  ON"
                        : "LOOP  /  OFF"
                );
                break;

            case Qt::Key_I:
                options.inverted =
                    !options.inverted;

                refresh();

                notify(
                    options.inverted
                        ? "INVERT  /  ON"
                        : "INVERT  /  OFF"
                );
                break;

            case Qt::Key_D:
                options.dither =
                    options.dither > 0.01
                        ? 0.0
                        : 0.35;

                refresh();

                notify(
                    options.dither > 0
                        ? "DITHER  /  ON"
                        : "DITHER  /  OFF"
                );
                break;

            case Qt::Key_E:
                options.edges =
                    options.edges > 0.01
                        ? 0.0
                        : 0.65;

                refresh();

                notify(
                    options.edges > 0
                        ? "EDGES  /  ON"
                        : "EDGES  /  OFF"
                );
                break;

            case Qt::Key_V:
                options.vignette =
                    options.vignette > 0.01
                        ? 0.0
                        : 0.35;

                refresh();

                notify(
                    options.vignette > 0
                        ? "VIGNETTE  /  ON"
                        : "VIGNETTE  /  OFF"
                );
                break;

            case Qt::Key_X:
                options.scanlines =
                    options.scanlines > 0.01
                        ? 0.0
                        : 0.32;

                refresh();

                notify(
                    options.scanlines > 0
                        ? "SCANLINES  /  ON"
                        : "SCANLINES  /  OFF"
                );
                break;

            case Qt::Key_J:
                changeValue(
                    options.gamma,
                    -0.05,
                    "GAMMA"
                );
                break;

            case Qt::Key_K:
                changeValue(
                    options.gamma,
                    0.05,
                    "GAMMA"
                );
                break;

            case Qt::Key_U:
                changeValue(
                    options.contrast,
                    -0.05,
                    "CONTRAST"
                );
                break;

            case Qt::Key_Y:
                changeValue(
                    options.contrast,
                    0.05,
                    "CONTRAST"
                );
                break;

            case Qt::Key_Comma:
                changeValue(
                    options.brightness,
                    -0.03,
                    "BRIGHTNESS"
                );
                break;

            case Qt::Key_Period:
                changeValue(
                    options.brightness,
                    0.03,
                    "BRIGHTNESS"
                );
                break;

            case Qt::Key_Z:
                resetImage();
                break;

            case Qt::Key_PageUp:
            case Qt::Key_PageDown:
            {
                const double rate =
                    std::clamp(
                        player.playbackRate() +
                        (key == Qt::Key_PageUp
                            ? 0.25
                            : -0.25),
                        0.25,
                        3.0
                    );

                player.setPlaybackRate(rate);

                notify(
                    QString("SPEED  /  %1x")
                        .arg(rate, 0, 'f', 2)
                );

                break;
            }

            case Qt::Key_H:
                options.hud = !options.hud;
                break;

            case Qt::Key_F:
            case Qt::Key_F11:
                toggleFullscreen();
                break;

            case Qt::Key_W:
                toggleBorderless();
                break;

            case Qt::Key_R:
                player.setPosition(0);
                player.play();
                break;

            case Qt::Key_S:
                exportFrame(shift);
                break;

            case Qt::Key_Question:
            case Qt::Key_F1:
                helpVisible = !helpVisible;

                unsetCursor();
                break;

            case Qt::Key_Q:
                close();
                break;

            case Qt::Key_Escape:
                if (isFullScreen())
                    showNormal();
                else
                    close();

                break;

            default:
                QWidget::keyPressEvent(event);
                return;
        }

        update();
    }

    void closeEvent(QCloseEvent* event) override
    {
        shuttingDown = true;

        renderTimer.stop();
        statisticsTimer.stop();

        player.stop();

        event->accept();
    }
};

// ============================================================
// Командная строка
// ============================================================

int main(int argc, char* argv[])
{
#ifdef _WIN32
    // GUI-subsystem exe: reuse the console we were started from, if any,
    // so --help / --version / --list-* print to the terminal.
    // Keep stdout as-is when it is already redirected to a file/pipe.
    {
        const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        const bool redirected = out && out != INVALID_HANDLE_VALUE
            && GetFileType(out) != FILE_TYPE_UNKNOWN;

        if (!redirected && AttachConsole(ATTACH_PARENT_PROCESS))
        {
            std::freopen("CONOUT$", "w", stdout);
            std::freopen("CONOUT$", "w", stderr);
        }
    }
#endif

    QApplication app(argc, argv);

    QCoreApplication::setApplicationName(
        "glyphwave"
    );

    QCoreApplication::setApplicationVersion(
        GLYPHWAVE_VERSION
    );

    QGuiApplication::setDesktopFileName(
        "glyphwave"
    );

    QCommandLineParser parser;

    parser.setApplicationDescription(
        "Minimalist ASCII video player"
    );

    parser.addHelpOption();
    parser.addVersionOption();

    parser.addPositionalArgument(
        "video",
        "Video file to play.",
        "[video]"
    );

    parser.addPositionalArgument(
        "fps",
        "Optional legacy FPS limit.",
        "[fps]"
    );

    parser.addOptions(
    {
        {
            {"t", "theme"},
            "Color theme.",
            "name"
        },

        {
            {"a", "charset"},
            "Character set.",
            "name"
        },

        {
            "font",
            "Monospace font family.",
            "family"
        },

        {
            {"s", "font-size"},
            "Font size in pixels.",
            "pixels"
        },

        {
            "fps",
            "Maximum render FPS.",
            "number"
        },

        {
            "volume",
            "Audio volume, 0-100.",
            "number"
        },

        {
            "gamma",
            "Gamma correction.",
            "number"
        },

        {
            "contrast",
            "Contrast.",
            "number"
        },

        {
            "brightness",
            "Brightness offset.",
            "number"
        },

        {
            "edges",
            "Edge enhancement.",
            "number"
        },

        {
            "dither",
            "Dithering amount.",
            "number"
        },

        {
            "scanlines",
            "CRT scanline strength.",
            "number"
        },

        {
            "vignette",
            "Vignette strength.",
            "number"
        },

        {
            "size",
            "Initial window dimensions.",
            "WIDTHxHEIGHT"
        },

        {
            {"f", "fullscreen"},
            "Start fullscreen."
        },

        {
            {"b", "borderless"},
            "Disable window decorations."
        },

        {
            {"m", "mute"},
            "Start muted."
        },

        {
            {"l", "loop"},
            "Loop playback."
        },

        {
            "no-loop",
            "Disable looping."
        },

        {
            "hud",
            "Show information overlay."
        },

        {
            "clean",
            "Hide HUD and notifications."
        },

        {
            "invert",
            "Invert brightness."
        },

        {
            "fast",
            "Use nearest-neighbor downscaling."
        },

        {
            "no-sort",
            "Keep the original character order."
        },

        {
            "no-config",
            "Ignore the user's configuration."
        },

        {
            "list-themes",
            "List available themes."
        },

        {
            "list-charsets",
            "List available character sets."
        }
    });

    parser.process(app);

    if (parser.isSet("list-themes"))
    {
        QTextStream out(stdout);

        for (const auto& theme : gw::themes())
            out << theme.name << '\n';

        return 0;
    }

    if (parser.isSet("list-charsets"))
    {
        QTextStream out(stdout);

        for (const auto& set : gw::charsets())
        {
            out << set.name
                << "  "
                << set.characters
                << '\n';
        }

        return 0;
    }

    gw::Options options =
        parser.isSet("no-config")
            ? gw::Options{}
            : readConfig();

    const QStringList positional =
        parser.positionalArguments();

    if (positional.size() > 2)
        parser.showHelp(2);

    if (parser.isSet("theme"))
    {
        const int index = gw::themeIndex(
            parser.value("theme")
        );

        if (index < 0)
        {
            qCritical().noquote()
                << "Unknown theme:"
                << parser.value("theme");

            return 2;
        }

        options.theme = index;
    }

    if (parser.isSet("charset"))
    {
        const int index = gw::charsetIndex(
            parser.value("charset")
        );

        if (index < 0)
        {
            qCritical().noquote()
                << "Unknown charset:"
                << parser.value("charset");

            return 2;
        }

        options.charset = index;
    }

    if (parser.isSet("font"))
        options.fontFamily = parser.value("font");

    bool valid = true;

    auto readInt = [&](
        const QString& name,
        int& target
    )
    {
        if (!parser.isSet(name))
            return;

        bool ok = false;

        const int value =
            parser.value(name).toInt(&ok);

        if (!ok)
        {
            qCritical().noquote()
                << "Invalid number for --" + name;

            valid = false;
            return;
        }

        target = value;
    };

    auto readDouble = [&](
        const QString& name,
        double& target
    )
    {
        if (!parser.isSet(name))
            return;

        bool ok = false;

        const double value =
            parser.value(name).toDouble(&ok);

        if (!ok || !std::isfinite(value))
        {
            qCritical().noquote()
                << "Invalid number for --" + name;

            valid = false;
            return;
        }

        target = value;
    };

    if (positional.size() == 2)
    {
        bool ok = false;

        options.fps =
            positional[1].toInt(&ok);

        if (!ok)
        {
            qCritical()
                << "Invalid FPS value.";

            return 2;
        }
    }

    readInt("font-size", options.fontSize);
    readInt("fps", options.fps);
    readInt("volume", options.volume);

    readDouble("gamma", options.gamma);
    readDouble("contrast", options.contrast);
    readDouble("brightness", options.brightness);
    readDouble("edges", options.edges);
    readDouble("dither", options.dither);
    readDouble("scanlines", options.scanlines);
    readDouble("vignette", options.vignette);

    if (!valid)
        return 2;

    if (parser.isSet("loop"))
        options.loop = true;

    if (parser.isSet("no-loop"))
        options.loop = false;

    if (parser.isSet("borderless"))
        options.borderless = true;

    if (parser.isSet("hud"))
        options.hud = true;

    if (parser.isSet("clean"))
        options.clean = true;

    if (parser.isSet("invert"))
        options.inverted = true;

    if (parser.isSet("fast"))
        options.smooth = false;

    if (parser.isSet("no-sort"))
        options.sortGlyphs = false;

    gw::normalize(options);

    Glyphwave window(options);

    if (parser.isSet("size"))
    {
        const QStringList dimensions =
            parser.value("size")
                .toLower()
                .split('x');

        bool widthOK = false;
        bool heightOK = false;

        const int width =
            dimensions.value(0).toInt(&widthOK);

        const int height =
            dimensions.value(1).toInt(&heightOK);

        if (dimensions.size() != 2 ||
            !widthOK ||
            !heightOK ||
            width < 320 ||
            height < 200 ||
            width > 16384 ||
            height > 16384)
        {
            qCritical()
                << "Invalid size. Use WIDTHxHEIGHT.";

            return 2;
        }

        window.resize(width, height);
    }

    window.setMuted(
        parser.isSet("mute")
    );

    if (parser.isSet("fullscreen"))
        window.showFullScreen();
    else
        window.show();

    if (!positional.isEmpty())
        window.openVideo(positional.first());

    return app.exec();
}

