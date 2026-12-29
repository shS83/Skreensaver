#include <QPixmap>
#include "visual.h"
#include "milkdrop.h"
#include "milk_order.h"
#include <QPointer>
#include "crawler_scene.h"
#include "golden_torus_scene.h"
#include "idle_monitor.h"
#include "gamepad_monitor.h"
#include <QElapsedTimer>
#include "playback_audio.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QCloseEvent>
#include <QDebug>
#include <QKeyEvent>
#include <QLineEdit>
#include <QOpenGLContext>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QOpenGLWidget>
#include <QPaintEvent>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScreen>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStyle>
#include <QSurfaceFormat>
#include <QSystemTrayIcon>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
#include <algorithm>
#include <cmath>
#include <clocale>
#include <memory>
#include <utility>
#include <vector>

namespace {
constexpr auto service = "fi.musik.Skreensaver";
constexpr auto settingsPath = "/Settings";
constexpr auto lockService = "org.freedesktop.ScreenSaver";
constexpr auto lockPath = "/ScreenSaver";

constexpr int Random = -1;
constexpr int legacyR4Preset = -2;
constexpr int Crawler = 11;
enum VisualizerSource { BuiltInSource, MilkDropSource, R4Source };
constexpr auto noMilkFavorites =
    "Favorites only requires a favorite in this folder. Clear the checkbox and press F on a preset in Preview.";

QString defaultR4Executable() {
    const QDir application(QCoreApplication::applicationDirPath());
    const auto local = QDir::cleanPath(application.filePath("../local-r4/R4.exe"));
    return QFileInfo(local).isFile() ? local : QString();
}

QString r4ConfigurationError(const QString &executable) {
    if (!QFileInfo(executable).isFile())
        return "Choose R4.exe from the extracted R4 installation folder.";
#ifndef Q_OS_WIN
    if (QStandardPaths::findExecutable("wine").isEmpty())
        return "R4 requires Wine on Linux.";
    if (qEnvironmentVariableIsEmpty("DISPLAY"))
        return "R4 requires an X11 or XWayland display on Linux.";
#endif
    return {};
}

bool validR4SceneId(const QString &id) {
    static const QRegularExpression specialCharacters(QStringLiteral(R"([\[\]\\/\x00-\x1f])"));
    return !id.isEmpty() && !id.contains(specialCharacters)
        && QString::fromLatin1(id.toLatin1()) == id;
}

bool saveR4Preferences(const QString &path, const QByteArrayList &lines) {
    const QByteArray contents = lines.join('\n');
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size() && file.commit();
}

QByteArray readR4SceneHeader(const QString &path) {
    QFile input(path);
    return input.open(QIODevice::ReadOnly) ? input.read(1024).trimmed() : QByteArray();
}

bool isR4ScenePreference(const QByteArray &line) {
    constexpr auto prefix = "sys/scene/";
    if (!line.startsWith(prefix))
        return false;
    const auto key = line.sliced(int(sizeof("sys/scene/") - 1)).split('\t').front();
    return key == "count" || (!key.isEmpty() && std::all_of(key.begin(), key.end(),
        [](char c) { return c >= '0' && c <= '9'; }));
}

struct Preferences {
    bool enabled = false;
    int seconds = 300;
    int preset = Crawler;
    bool reactToAudio = false;
    int switchSeconds = 60;
    bool rotate = false;
    bool detectGamepad = true;
    VisualizerSource source = BuiltInSource;
    QString milkFolder = Milk::defaultFolder();
    QString milkPreset;
    bool milkFavoritesOnly = false;
    QString r4Executable;
    QString r4Scene;

    static Preferences load() {
        QSettings settings;
        const int preset = settings.value("effectIndex",
            QList<int>{Crawler, 13, Random}.value(settings.value("preset", 0).toInt(), Crawler)).toInt();
        VisualizerSource source = BuiltInSource;
#ifdef SKREENSAVER_PROJECTM
        if (settings.value("milk/enabled", false).toBool())
            source = MilkDropSource;
#endif
        if (settings.value("r4/enabled", source == BuiltInSource && preset == legacyR4Preset).toBool())
            source = R4Source;
        return {
            settings.value("enabled", false).toBool(),
            std::clamp(settings.value("timeoutSeconds", 300).toInt(), 5, 3600),
            preset == legacyR4Preset ? Crawler : preset,
            settings.value("reactToAudio", false).toBool(),
            std::clamp(settings.value("switchSeconds", 60).toInt(), 1, 3600),
            settings.value("rotate", false).toBool(),
            settings.value("detectGamepad", true).toBool(),
            source,
            Milk::existingFolder(settings.value("milk/folder").toString()),
            settings.value("milk/preset").toString(),
            settings.value("milk/favoritesOnly", false).toBool(),
            settings.value("r4/executable", defaultR4Executable()).toString(),
            settings.value("r4/scene").toString()
        };
    }

    bool save() const {
        QSettings settings;
        settings.setValue("enabled", enabled);
        settings.setValue("timeoutSeconds", seconds);
        settings.setValue("effectIndex", preset);
        settings.setValue("switchSeconds", switchSeconds);
        settings.setValue("rotate", rotate);
        settings.setValue("detectGamepad", detectGamepad);
        settings.setValue("reactToAudio", reactToAudio);
        settings.setValue("r4/enabled", source == R4Source);
        settings.setValue("r4/executable", r4Executable);
        settings.setValue("r4/scene", r4Scene);
#ifdef SKREENSAVER_PROJECTM
        settings.setValue("milk/enabled", source == MilkDropSource);
        settings.setValue("milk/folder",milkFolder);
        settings.setValue("milk/preset",milkPreset);
        settings.setValue("milk/favoritesOnly", milkFavoritesOnly);
#endif
        settings.sync();
        return settings.status() == QSettings::NoError;
    }
};

bool configureAutostart(bool enabled) {
#ifdef Q_OS_WIN
    QSettings run("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    if (enabled)
        run.setValue("Skreensaver", QString("\"%1\" --background").arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath())));
    else
        run.remove("Skreensaver");
    run.sync();
    return run.status() == QSettings::NoError;
#else
    const QDir config(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation));
    const QString path = config.filePath("autostart/fi.musik.Skreensaver.desktop");
    if (!enabled)
        return !QFile::exists(path) || QFile::remove(path);
    if (!config.mkpath("autostart"))
        return false;

    QString executable = QCoreApplication::applicationFilePath();
    executable.replace("\\", "\\\\").replace("\"", "\\\"").replace("$", "\\$").replace("`", "\\`");
    QString exec = "\"" + executable + "\" --background";
    // The desktop entry's string escaping runs before its Exec quoting parser.
    exec.replace("\\", "\\\\").replace("%", "%%").replace("\n", "\\n").replace("\r", "\\r");
    const QByteArray entry = QString("[Desktop Entry]\nType=Application\n"
        "Name=Skreensaver\nOnlyShowIn=KDE;\nTerminal=false\nExec=%1\n").arg(exec).toUtf8();
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(entry) == entry.size() && file.commit();
#endif
}

class SaverWindow : public Visual {
    Q_OBJECT
public:
    SaverWindow(int effect, bool preview) : preview_(preview) {
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setCursor(Qt::BlankCursor);
        setFocusPolicy(Qt::StrongFocus);
        setEffect(effect);
        elapsed_.start();
    }

    void usePlayback(const PlaybackLevels &levels) {
        setSound({levels.energy, levels.mid, levels.treble, levels.kick, levels.bass});
        setWaveform(levels.waveform);
        setSpectrum(levels.spectrum, PlaybackAudio::sampleRate);
        if(levels.beatSerial && levels.beatSerial != previousBeatSerial_){
            beat();
            previousBeatSerial_=levels.beatSerial;
        }
    }

signals:
    void dismissed();
    void renderFailed();

protected:
    void renderFailure() override { emit renderFailed(); }
    void keyPressEvent(QKeyEvent *event) override {
        if (!preview_ || event->key() == Qt::Key_Escape)
            emit dismissed();
        else Visual::keyPressEvent(event);
    }

    void mousePressEvent(QMouseEvent *) override {
        if (!preview_)
            emit dismissed();
    }

    void closeEvent(QCloseEvent *event) override {
        QOpenGLWidget::closeEvent(event);
        if (event->isAccepted())
            emit dismissed();
    }

private:
    bool preview_;
    QElapsedTimer elapsed_;
    quint64 previousBeatSerial_ = 0;
};
}

class Saver : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "fi.musik.Skreensaver.Settings")

public:
    Saver() : idle_(this), gamepad_(this), audio_(this), preferences_(Preferences::load()) {
        #ifndef Q_OS_WIN
        auto bus = QDBusConnection::sessionBus();
        bus.connect(lockService, lockPath, lockService, "ActiveChanged", this, SLOT(lockChanged(bool)));
        auto *lockWatcher = new QDBusServiceWatcher(lockService, bus,
            QDBusServiceWatcher::WatchForOwnerChange, this);
        connect(lockWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] {
            stop();
            restartIdleTimer();
        });
        #endif
        idleRetry_.setSingleShot(true);
        connect(&idleRetry_, &QTimer::timeout, this, &Saver::maybeStartIdleSaver);
        connect(&gamepad_, &GamepadMonitor::activity, this, [this] {
            lastGamepadActivity_.restart();
            if (running())
                stop();
            if (desktopIdle_)
                maybeStartIdleSaver();
        });
        connect(&idle_, &IdleMonitor::idled, this, [this] {
            desktopIdle_ = true;
            maybeStartIdleSaver();
        });
        connect(&idle_, &IdleMonitor::resumed, this, [this] {
            desktopIdle_ = false;
            idleRetry_.stop();
            if (!preview_)
                stop();
        });
        connect(&idle_, &IdleMonitor::availabilityChanged, this, [this] {
            if (!idle_.available()) {
                desktopIdle_ = false;
                idleRetry_.stop();
                if (!preview_)
                    stop();
            }
            updateStatus();
        });
        connect(qApp, &QGuiApplication::screenRemoved, this, [this] { stop(); });
        connect(qApp, &QGuiApplication::screenAdded, this, [this] { stop(); });
        connect(qApp, &QCoreApplication::aboutToQuit, this, &Saver::stop);
        r4Process_.setProcessChannelMode(QProcess::ForwardedChannels);
        connect(&r4Process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (r4Running_ && error == QProcess::FailedToStart)
                finishR4(r4Process_.errorString());
        });
        connect(&r4Process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            if (!r4Running_)
                return;
            finishR4(status == QProcess::CrashExit || code != 0
                ? QString("R4 stopped with exit code %1.").arg(code) : QString());
        });
        connect(&rotation_, &QTimer::timeout, this, [this] {
#ifdef SKREENSAVER_PROJECTM
            if (milkHold_)
                return;
            if (!playlist_.isEmpty()) {
                if (playablePresets_.isEmpty())
                    return;
                int next = milkOrder_.next();
                if (milkFavoritesOnly_) {
                    while (!playablePresets_.contains(playlist_.at(next)) ||
                           (playablePresets_.size() > 1 && builtinCount_ + next == currentEffect_))
                        next = milkOrder_.next();
                    next += builtinCount_;
                    if (next == currentEffect_)
                        return;
                }
                if (next<builtinCount_ && !windows_.empty()) {
                    for (auto &window:windows_) window->setEffect(next);
                } else if (next>=builtinCount_ && !milkWindows_.empty()) {
                    loadMilkPreset(next);
                } else {
                    // Switch GL surface types without interrupting capture or timers.
                    openWindows(activeScreens_,next,preview_);
                }
                currentEffect_=next;
                return;
            }
#endif
            const int count = int(Visual::names().size());
            currentEffect_ = (currentEffect_ + 1 + QRandomGenerator::global()->bounded(count-1)) % count;
            for (auto &window : windows_)
                window->setEffect(currentEffect_);
        });
        connect(&animation_, &QTimer::timeout, this, [this] {
            const PlaybackLevels levels = audio_.levels();
#ifdef SKREENSAVER_PROJECTM
            for (auto &window:milkWindows_) window->audio(levels.waveform);
#endif
            for (auto &window : windows_)
                window->usePlayback(levels);
        });
        tray_.setIcon(QIcon::fromTheme("preferences-desktop-screensaver",
                                     qApp->style()->standardIcon(QStyle::SP_DesktopIcon)));
        tray_.setToolTip("Skreensaver");
        trayMenu_.addAction("Settings", this, &Saver::Show);
        trayMenu_.addAction("Preview", this, [this] {
            stop();
            start(preferences_, true);
        });
        trayMenu_.addSeparator();
        trayMenu_.addAction("Quit", qApp, &QApplication::quit);
        tray_.setContextMenu(&trayMenu_);
        connect(&tray_, &QSystemTrayIcon::activated, this, [this](auto reason) {
            if (reason == QSystemTrayIcon::Trigger)
                Show();
        });
        tray_.show();
        restartIdleTimer();
    }

public slots:
    Q_SCRIPTABLE void Show() {
        if (!settings_) {
            settingsOwner_ = std::make_unique<QDialog>();
            settings_ = settingsOwner_.get();
            settings_->setWindowTitle("Skreensaver");
            auto *layout = new QVBoxLayout(settings_);
            auto *logo = new QLabel(settings_);
            const QPixmap original(":/assets/skreensaver.png");
            const auto dpr = settings_->devicePixelRatioF();
            auto header = original.scaledToWidth(qRound(640 * dpr),
                                                  Qt::SmoothTransformation);
            header.setDevicePixelRatio(dpr);
            logo->setPixmap(header);
            logo->setAccessibleName("Skreensaver");
            layout->addWidget(logo, 0, Qt::AlignHCenter);
            auto *form = new QFormLayout;
            enabled_ = new QCheckBox("Enable automatic screensaver");
            enabled_->setChecked(preferences_.enabled);
            source_ = new QComboBox;
            source_->addItem("Built-in", int(BuiltInSource));
#ifdef SKREENSAVER_PROJECTM
            source_->addItem("MilkDrop", int(MilkDropSource));
#endif
            source_->addItem("R4", int(R4Source));
            source_->setCurrentIndex(source_->findData(int(preferences_.source)));
            preset_ = new QComboBox;
            const auto names = Visual::names();
            for (int i = 0; i < names.size(); ++i)
                preset_->addItem(names.at(i), i);
            preset_->addItem("Random", Random);
            preset_->setCurrentIndex(preset_->findData(preferences_.preset));
            auto *r4Picker = new QWidget;
            auto *r4Layout = new QHBoxLayout(r4Picker);
            r4Layout->setContentsMargins(0, 0, 0, 0);
            r4Executable_ = new QLineEdit(preferences_.r4Executable);
            r4Executable_->setPlaceholderText("Path to R4.exe");
            r4Scene_ = new QComboBox;
            r4Scene_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            r4Scene_->setMinimumContentsLength(24);
            updateR4Scenes(preferences_.r4Scene);
            connect(r4Executable_, &QLineEdit::editingFinished, this, [this] {
                updateR4Scenes(r4Scene_->currentData().toString());
            });
            auto *r4Browse = new QPushButton("Browse…");
            r4Layout->addWidget(r4Executable_);
            r4Layout->addWidget(r4Browse);
            connect(r4Browse, &QPushButton::clicked, this, [this] {
                const auto current = r4Executable_->text().trimmed();
                const auto path = QFileDialog::getOpenFileName(settings_, "Select R4 executable",
                    current.isEmpty() ? defaultR4Executable() : current,
                    "Windows executables (*.exe *.EXE);;All files (*)");
                if (!path.isEmpty()) {
                    r4Executable_->setText(path);
                    updateR4Scenes(r4Scene_->currentData().toString());
                }
            });
            delay_ = new QSpinBox;
            delay_->setRange(5, 3600);
            delay_->setSuffix(" s");
            delay_->setValue(preferences_.seconds);
            playback_ = new QCheckBox("React to system audio");
            playback_->setChecked(preferences_.reactToAudio);
            status_ = new QLabel;
            status_->setWordWrap(true);
            form->addRow(enabled_);
            form->addRow("Visualizer source", source_);
            form->addRow("Visualizer", preset_);
            form->addRow("R4 executable", r4Picker);
            form->addRow("R4 scene", r4Scene_);
            rotate_ = new QCheckBox("Switch visualizers automatically");
            rotate_->setChecked(preferences_.rotate);
            interval_ = new QSpinBox;
            interval_->setRange(1, 3600);
            interval_->setSuffix(" s");
            interval_->setValue(preferences_.switchSeconds);
            form->addRow(rotate_);
            form->addRow("Switch interval", interval_);
            form->addRow("Idle timeout", delay_);
            form->addRow(playback_);
            gamepadOption_ = new QCheckBox("Detect gamepad activity");
            gamepadOption_->setChecked(preferences_.detectGamepad);
            form->addRow(gamepadOption_);
            auto *columns = new QHBoxLayout;
            columns->addLayout(form);
            milk_ = new Milk::Panel(preferences_.milkFolder, preferences_.milkPreset,
                                    preferences_.milkFavoritesOnly);
            columns->addWidget(milk_);
            const auto updateSourceControls = [this, r4Picker, form] {
                const int source = source_->currentData().toInt();
                milk_->setVisible(source == MilkDropSource);
                form->setRowVisible(preset_, source == BuiltInSource);
                const bool r4Selected = source == R4Source;
                form->setRowVisible(r4Picker, r4Selected);
                form->setRowVisible(r4Scene_, r4Selected);
                rotate_->setDisabled(r4Selected);
                interval_->setDisabled(r4Selected);
                playback_->setDisabled(r4Selected);
            };
            connect(source_, &QComboBox::currentIndexChanged, this, updateSourceControls);
            updateSourceControls();
            layout->addLayout(columns);
            layout->addWidget(status_);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Close);
            auto *apply = buttons->button(QDialogButtonBox::Apply);
            auto *close = buttons->button(QDialogButtonBox::Close);
            apply->setText("Apply");
            close->setText("Close");
            auto *previewButton = buttons->addButton("Preview", QDialogButtonBox::ActionRole);
			auto *about = buttons->addButton("About", QDialogButtonBox::HelpRole);
				connect(about, &QPushButton::clicked, settings_, [this] {
			    QMessageBox dialog(settings_);
			    dialog.setWindowTitle("About Skreensaver");
			    dialog.setTextFormat(Qt::PlainText);
			    dialog.setText("Skreensaver v" SKREENSAVER_VERSION "\n"
                   "Planning: shS\n"
                   "Coding: shS & Astra\n"
                   "Implementation: shS\n"
                   "Enjoy!");
			    dialog.setStandardButtons(QMessageBox::Ok);
			    dialog.exec();
			});
            layout->addWidget(buttons);
            connect(apply, &QPushButton::clicked, this, &Saver::apply);
            connect(close, &QPushButton::clicked, settings_, &QDialog::close);
            connect(previewButton, &QPushButton::clicked, this, [this] {
                stop();
                start(draft(), true);
            });
            connect(playback_, &QCheckBox::toggled, this, &Saver::updateStatus);
            settings_->setMinimumWidth(410);
        }
        updateStatus();
        settings_->showNormal();
        settings_->raise();
        settings_->activateWindow();
    }

private slots:
    void lockChanged(bool active) {
        if (active) {
            desktopIdle_ = false;
            idleRetry_.stop();
            stop();
        } else
            restartIdleTimer();
    }

private:
    bool plasmaUnlocked() const {
#ifdef Q_OS_WIN
        HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
        if (!desktop)
            return false;
        wchar_t name[256]{};
        const BOOL ok = GetUserObjectInformationW(desktop, UOI_NAME, name, sizeof(name), nullptr);
        CloseDesktop(desktop);
        return ok && QString::fromWCharArray(name).compare("Default", Qt::CaseInsensitive) == 0;
#else
        auto call = QDBusMessage::createMethodCall(lockService, lockPath, lockService, "GetActive");
        QDBusReply<bool> reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 500);
        return reply.isValid() && !reply.value();
#endif
    }

    Preferences draft() const {
        return {enabled_->isChecked(), delay_->value(),
                preset_->currentData().isValid() ? preset_->currentData().toInt() : Crawler,
                playback_->isChecked(), interval_->value(), rotate_->isChecked(),
                gamepadOption_->isChecked(), VisualizerSource(source_->currentData().toInt()), milk_->folder(),
                milk_->preset(), milk_->favoritesOnly(), r4Executable_->text().trimmed(),
                r4Scene_->currentData().toString()};
    }

    void updateR4Scenes(const QString &selected) {
        r4Scene_->clear();
        r4Scene_->addItem("Random", QString());
        const QFileInfo executable(r4Executable_->text().trimmed());
        if (!executable.isFile())
            return;
        const QDir folder(executable.dir().filePath("data/predefine"));
        static const QRegularExpression sceneHeader(
            QStringLiteral(R"(^\s*scene\s*\()"), QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression displayName(
            QStringLiteral("\"name\"\\s*=\\s*\"([^\"]+)\""), QRegularExpression::CaseInsensitiveOption);
        for (const auto &file : folder.entryInfoList({"*.r4"}, QDir::Files | QDir::Readable,
                                                      QDir::Name | QDir::IgnoreCase)) {
            const auto id = file.completeBaseName();
            if (!validR4SceneId(id))
                continue;
            const auto header = QString::fromLatin1(readR4SceneHeader(file.absoluteFilePath()));
            if (!sceneHeader.match(header).hasMatch())
                continue;
            const auto name = displayName.match(header).captured(1);
            r4Scene_->addItem(name.isEmpty() ? id : name, id);
        }
        r4Scene_->setCurrentIndex(qMax(0, r4Scene_->findData(selected)));
    }

    void apply() {
        const auto next = draft();
        if (next.source == R4Source) {
            const auto error = r4ConfigurationError(next.r4Executable);
            if (!error.isEmpty()) {
                QMessageBox::information(settings_, "R4", error);
                return;
            }
        }
        if (next.source == MilkDropSource && milk_->catalog().isEmpty()) {
            QMessageBox::information(settings_, "MilkDrop", "Select a folder containing .milk presets.");
            return;
        }
        if (next.source == MilkDropSource && next.milkFavoritesOnly) {
            auto files = milk_->catalog();
            if (Milk::favoritesFirst(files) == 0) {
                QMessageBox::information(settings_, "MilkDrop", noMilkFavorites);
                return;
            }
        }
        if (!configureAutostart(next.enabled)) {
            QMessageBox::warning(settings_, "Skreensaver", "Could not save the autostart settings.");
            return;
        }
        if (!next.save()) {
            configureAutostart(preferences_.enabled);
            QMessageBox::warning(settings_, "Skreensaver", "Could not save your settings.");
            return;
        }
        preferences_ = next;
        stop();
        restartIdleTimer();
        renderProblem_ = false;
        updateStatus();
    }

    void restartIdleTimer() {
        desktopIdle_ = false;
        idleRetry_.stop();
        lastGamepadActivity_.invalidate();
        gamepad_.setEnabled(preferences_.detectGamepad);
        idle_.setTimeout(preferences_.enabled ? preferences_.seconds * 1000 : 0);
    }

    void maybeStartIdleSaver() {
        idleRetry_.stop();
        if (!desktopIdle_ || !idle_.available() || !preferences_.enabled)
            return;
        if (preferences_.detectGamepad && lastGamepadActivity_.isValid()) {
            const qint64 remaining = qint64(preferences_.seconds) * 1000 -
                                     lastGamepadActivity_.elapsed();
            if (remaining > 0) {
                idleRetry_.start(int(remaining));
                return;
            }
        }
        if (running() || !plasmaUnlocked())
            return;
        if (idle_.activationInhibited()) {
            idleRetry_.start(1000);
            return;
        }
        start(preferences_, false);
    }

    void updateStatus() {
        if (!status_)
            return;
        QStringList notices;
        if (!idle_.available())
            notices << "Automatic activation requires a Plasma Wayland session.";
        if (preferences_.detectGamepad && !gamepad_.available())
            notices << "Gamepad detection could not be initialized.";
        if (renderProblem_)
            notices << "Rendering requires an OpenGL 3.3 Core context. See the startup log for details.";
        if (playback_->isChecked() && !PlaybackAudio::available())
            notices << "System audio requires parec. On Arch Linux, install libpulse.";
        status_->setText(notices.join('\n'));
        status_->setVisible(!notices.isEmpty());
    }

    bool running() const {
        if (r4Running_)
            return true;
#ifdef SKREENSAVER_PROJECTM
        if (!milkWindows_.empty()) return true;
#endif
        return !windows_.empty();
    }

    void start(const Preferences &options, bool preview) {
        if (running()) stop();
        if (options.source == R4Source) {
            startR4(options.r4Executable, options.r4Scene, preview);
            return;
        }
        auto screens = QGuiApplication::screens();
        if (preview) {
            auto *screen = settings_ && settings_->isVisible()
                ? settings_->screen() : QGuiApplication::screenAt(QCursor::pos());
            if (!screen)
                screen = QGuiApplication::primaryScreen();
            if (!screen)
                return;
            screens = {screen};
        }
        if (screens.isEmpty())
            return;
#ifdef SKREENSAVER_PROJECTM
        if (options.source == MilkDropSource) {
            playlist_ = milk_ && milk_->folder()==options.milkFolder
                ? milk_->catalog() : Milk::scan(options.milkFolder);
            milkFavoritesOnly_ = options.milkFavoritesOnly;
            if (milkFavoritesOnly_) {
                const auto favoriteCount = Milk::favoritesFirst(playlist_);
                playlist_.resize(favoriteCount);
                if (playlist_.isEmpty()) {
                    if (preview)
                        QMessageBox::information(settings_, "MilkDrop", noMilkFavorites);
                    return;
                }
            }
            if (playlist_.isEmpty() && preview) {
                QMessageBox::information(settings_,"MilkDrop","Select a folder containing .milk presets and click Refresh.");
                return;
            }
            activeFolder_ = options.milkFolder;
            milkSearch_ = preview && milk_ && milk_->folder() == activeFolder_
                ? milk_->searchText() : QString();
            updateMilkPresetLists();
        }
#endif
        preview_ = preview;
        renderProblem_ = false;
        int preset = options.preset == Random
            ? QRandomGenerator::global()->bounded(int(Visual::names().size())) : options.preset;
#ifdef SKREENSAVER_PROJECTM
        activeScreens_=screens;
        if (!playlist_.isEmpty()) {
            // Built-ins occupy [0, builtinCount_); files follow in catalog order.
            const int selected=int(playlist_.indexOf(options.milkPreset));
            const int n=int(playlist_.size());
            if (options.rotate && milkFavoritesOnly_)
                preset = builtinCount_ + milkOrder_.start(n, selected);
            else if (options.rotate)
                preset=milkOrder_.start(builtinCount_+n,selected<0?-1:builtinCount_+selected);
            else
                preset=builtinCount_+(selected<0?QRandomGenerator::global()->bounded(n):selected);
        }
#endif
        openWindows(screens,preset,preview);
        if (options.reactToAudio && PlaybackAudio::available())
            audio_.start();
        currentEffect_ = preset;
        if (options.rotate)
            rotation_.start(options.switchSeconds * 1000);
        animation_.setTimerType(Qt::PreciseTimer);
        animation_.start(10);
    }

    void startR4(const QString &executable, const QString &scene, bool preview) {
        preview_ = preview;
        const auto error = r4ConfigurationError(executable);
        if (!error.isEmpty()) {
            finishR4(error);
            return;
        }
        const QFileInfo file(executable);
        if (!scene.isEmpty() && !configureR4StartupScene(file.dir(), scene)) {
            finishR4("Could not set the selected R4 scene. Check that the scene exists and the R4 folder is writable.");
            return;
        }
        r4Process_.setWorkingDirectory(file.absolutePath());
#ifdef Q_OS_WIN
        r4Process_.setProgram(file.absoluteFilePath());
        r4Process_.setArguments({});
#else
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.remove("WAYLAND_DISPLAY");
        environment.remove("WAYLAND_SOCKET");
        environment.insert("__GLX_VENDOR_LIBRARY_NAME", "mesa");
        environment.insert("LIBGL_ALWAYS_SOFTWARE", "1");
        r4Process_.setProcessEnvironment(environment);
        r4Process_.setProgram(QStandardPaths::findExecutable("wine"));
        r4Process_.setArguments({file.absoluteFilePath()});
#endif
        r4Running_ = true;
        r4Process_.start();
    }

    bool configureR4StartupScene(const QDir &folder, const QString &scene) {
        if (!validR4SceneId(scene))
            return false;
        const QDir catalog(folder.filePath("data/predefine"));
        const auto selected = catalog.filePath(scene + ".r4");
        if (!QFileInfo(selected).isFile())
            return false;
        auto sceneFolder = std::make_unique<QTemporaryDir>(catalog.filePath("skreensaver-XXXXXX"));
        if (!sceneFolder->isValid() || !QFile::copy(selected, sceneFolder->filePath(scene + ".r4")))
            return false;
        for (const auto &file : catalog.entryInfoList({"*.r4"}, QDir::Files | QDir::Readable)) {
            const auto header = readR4SceneHeader(file.absoluteFilePath()).left(8).toLower();
            if ((header.startsWith("fade") || header.startsWith("overlay")) &&
                !QFile::copy(file.absoluteFilePath(), sceneFolder->filePath(file.fileName())))
                return false;
        }
        const auto path = folder.filePath("data/prefs.txt");
        QFile input(path);
        QByteArrayList lines;
        if (input.exists()) {
            if (!input.open(QIODevice::ReadOnly))
                return false;
            lines = input.readAll().split('\n');
            input.close();
        }
        QByteArrayList previous;
        for (const auto &line : std::as_const(lines))
            if (isR4ScenePreference(line))
                previous.append(line);
        lines.removeIf(isR4ScenePreference);
        if (!lines.isEmpty() && lines.back().isEmpty())
            lines.removeLast();
        const auto directory = QFileInfo(sceneFolder->path()).fileName().toLatin1();
        const auto setting = "sys/scene/0\t" + directory + "\\\t\r";
        lines.append("sys/scene/count\t1\t\r");
        lines.append(setting);
        lines.append(QByteArray());
        if (!saveR4Preferences(path, lines))
            return false;
        r4SceneFolder_ = std::move(sceneFolder);
        r4StartupPath_ = path;
        r4StartupSetting_ = setting;
        r4PreviousSceneSettings_ = previous;
        return true;
    }

    void restoreR4StartupScene() {
        if (r4StartupPath_.isEmpty())
            return;
        QFile input(r4StartupPath_);
        if (input.open(QIODevice::ReadOnly)) {
            auto lines = input.readAll().split('\n');
            input.close();
            const auto setting = std::find_if(lines.begin(), lines.end(), [this](const QByteArray &line) {
                return line.trimmed() == r4StartupSetting_.trimmed();
            });
            if (setting != lines.end()) {
                lines.removeIf(isR4ScenePreference);
                for (auto it = r4PreviousSceneSettings_.crbegin(); it != r4PreviousSceneSettings_.crend(); ++it)
                    lines.prepend(*it);
                if (!saveR4Preferences(r4StartupPath_, lines)) {
                    qWarning() << "Could not restore the R4 startup scene in" << r4StartupPath_;
                    return;
                }
            }
        }
        r4StartupPath_.clear();
        r4SceneFolder_.reset();
    }

    void finishR4(const QString &error) {
        const bool notify = preview_;
        r4Running_ = false;
        restoreR4StartupScene();
        preview_ = false;
        if (error.isEmpty())
            return;
        qWarning().noquote() << error;
        if (notify)
            QMessageBox::warning(settings_, "R4", error);
    }

#ifdef SKREENSAVER_PROJECTM
    void updateMilkPresetLists() {
        playablePresets_ = playlist_;
        const auto favoriteCount = Milk::favoritesFirst(playablePresets_);
        if (milkFavoritesOnly_)
            playablePresets_.resize(favoriteCount);
        browseList_ = playablePresets_;
        if (!milkSearch_.isEmpty()) {
            const QDir folder(activeFolder_);
            browseList_.removeIf([&](const QString &file) {
                return !folder.relativeFilePath(file).contains(milkSearch_, Qt::CaseInsensitive);
            });
            if (browseList_.isEmpty())
                browseList_ = playablePresets_;
        }
    }

    void setMilkFavorite(bool favorite) {
        QSettings settings;
        const auto path = playlist_.at(currentEffect_ - builtinCount_);
        auto favorites = settings.value("milk/favorites").toStringList();
        if (favorites.contains(path) == favorite)
            return;
        if (favorite)
            favorites.append(path);
        else
            favorites.removeAll(path);
        settings.setValue("milk/favorites", favorites);
        settings.sync();
        if (settings.status() != QSettings::NoError)
            qWarning() << "Could not update MilkDrop favorites:" << path;

        if (milk_)
            milk_->refreshPresetOrder();
        updateMilkPresetLists();
        if (milkFavoritesOnly_ && !favorite)
            std::erase(milkHistory_, currentEffect_);
    }

    void toggleMilkHold() {
        milkHold_ = !milkHold_;
        if (!milkHold_ && rotation_.isActive())
            rotation_.start();
        for (auto &window : milkWindows_)
            window->showHoldNotice(milkHold_);
    }

    void rememberMilkPreset(int preset) {
        if (milkHistory_.empty() || milkHistory_.back() != preset)
            milkHistory_.push_back(preset);
    }

    void loadMilkPreset(int preset, bool manual = false) {
        if (preview_)
            rememberMilkPreset(preset);
        currentEffect_ = preset;
        const auto &path = playlist_.at(preset - builtinCount_);
        for (auto &window : milkWindows_)
            window->load(path);
        if (manual && rotation_.isActive())
            rotation_.start();
    }
#endif

    void openWindows(const QList<QScreen*> &screens, int preset, bool preview) {
        windows_.clear();
#ifdef SKREENSAVER_PROJECTM
        milkWindows_.clear();
        if (preview && !playlist_.isEmpty() && preset >= builtinCount_)
            rememberMilkPreset(preset);
#endif
        for (auto *screen : screens) {
#ifdef SKREENSAVER_PROJECTM
            if (!playlist_.isEmpty() && preset>=builtinCount_) {
                auto window=std::make_unique<Milk::Window>(activeFolder_,playlist_.at(preset-builtinCount_),preview);
                auto *source=window.get();
                const QPointer<Milk::Window> guard(source);
                window->setNameVisible(showMilkName_);
                connect(source, &Milk::Window::setFavorite, this, &Saver::setMilkFavorite);
                connect(source, &Milk::Window::toggleHold, this, &Saver::toggleMilkHold);
                connect(source,&Milk::Window::toggleName,this,[this]{
                    showMilkName_=!showMilkName_;
                    for (auto &w:milkWindows_) w->setNameVisible(showMilkName_);
                });
                connect(source,&Milk::Window::browse,this,[this](int delta){
                    if (milkHold_ || browseList_.isEmpty()) return;
                    const int index=currentEffect_-builtinCount_;
                    const int at=int(browseList_.indexOf(playlist_.value(index)));
                    const int n=int(browseList_.size());
                    const int next=at<0 ? (delta>0?0:n-1) : (at+delta+n)%n;
                    loadMilkPreset(builtinCount_ + int(playlist_.indexOf(browseList_.at(next))), true);
                });
                connect(source, &Milk::Window::randomPreset, this, [this] {
                    if (milkHold_ || playablePresets_.isEmpty())
                        return;
                    const int current = int(playablePresets_.indexOf(playlist_.at(currentEffect_ - builtinCount_)));
                    const int count = int(playablePresets_.size()) - (current >= 0 ? 1 : 0);
                    if (count == 0)
                        return;
                    int next = QRandomGenerator::global()->bounded(count);
                    if (current >= 0 && next >= current)
                        ++next;
                    loadMilkPreset(builtinCount_ + int(playlist_.indexOf(playablePresets_.at(next))), true);
                });
                connect(source, &Milk::Window::previousPreset, this, [this] {
                    if (milkHold_ || milkHistory_.empty())
                        return;
                    if (milkHistory_.back() == currentEffect_) {
                        if (milkHistory_.size() == 1)
                            return;
                        milkHistory_.pop_back();
                    }
                    loadMilkPreset(milkHistory_.back(), true);
                });
                connect(source,&Milk::Window::dismiss,this,[this,guard]{if (guard) stop();},Qt::QueuedConnection);
                connect(source,&Milk::Window::problem,this,[this,guard](const QString &message){
                    if (!guard) return;
                    const bool notify=preview_;
                    qWarning() << "MilkDrop:" << message;
                    stop();
                    if (notify) QMessageBox::warning(settings_,"MilkDrop",message);
                },Qt::QueuedConnection);
                window->setScreen(screen);
                window->setGeometry(screen->geometry());
                window->showFullScreen();
                if (preview) window->requestActivate();
                milkWindows_.push_back(std::move(window));
                continue;
            }
#endif
            auto window = std::make_unique<SaverWindow>(preset, preview);
            auto *source = window.get();
            const QPointer<SaverWindow> guard(source);
            connect(source, &SaverWindow::dismissed, this, [this,guard] { if (guard) stop(); }, Qt::QueuedConnection);
            connect(source, &SaverWindow::renderFailed, this, [this,guard] {
                if (!guard) return;
                stop();
                renderProblem_ = true;
                updateStatus();
            }, Qt::QueuedConnection);
            window->setScreen(screen);
            window->showFullScreen();
            if (preview)
                window->activateWindow();
            windows_.push_back(std::move(window));
        }
    }

    void stop() {
        r4Running_ = false;
        if (r4Process_.state() != QProcess::NotRunning) {
            r4Process_.kill();
            r4Process_.waitForFinished(1000);
        }
        restoreR4StartupScene();
        rotation_.stop();
        animation_.stop();
#ifdef SKREENSAVER_PROJECTM
        milkWindows_.clear();
        playlist_.clear();
        playablePresets_.clear();
        browseList_.clear();
        milkHistory_.clear();
        milkHold_ = false;
        milkFavoritesOnly_ = false;
        activeScreens_.clear();
#endif
        windows_.clear();
        audio_.stop();
        preview_ = false;
    }

    QMenu trayMenu_;
    QSystemTrayIcon tray_;
    IdleMonitor idle_;
    GamepadMonitor gamepad_;
    QElapsedTimer lastGamepadActivity_;
    QTimer idleRetry_;
    bool desktopIdle_ = false;
    PlaybackAudio audio_;
    Preferences preferences_;
    QTimer animation_, rotation_;
    int currentEffect_ = Crawler;
    QCheckBox *rotate_ = nullptr;
    QSpinBox *interval_ = nullptr;
    bool preview_ = false;
    bool renderProblem_ = false;
    QProcess r4Process_;
    QString r4StartupPath_;
    QByteArray r4StartupSetting_;
    QByteArrayList r4PreviousSceneSettings_;
    std::unique_ptr<QTemporaryDir> r4SceneFolder_;
    bool r4Running_ = false;
    Milk::Panel *milk_ = nullptr;
#ifdef SKREENSAVER_PROJECTM
    std::vector<std::unique_ptr<Milk::Window>> milkWindows_;
    std::vector<int> milkHistory_;
    QStringList playlist_, playablePresets_, browseList_;
    bool showMilkName_=false;
    bool milkHold_ = false;
    bool milkFavoritesOnly_ = false;
    const int builtinCount_=int(Visual::names().size());
    QList<QScreen*> activeScreens_;
    QString activeFolder_, milkSearch_;
    Milk::Order milkOrder_;
#endif
    std::vector<std::unique_ptr<SaverWindow>> windows_;
    std::unique_ptr<QDialog> settingsOwner_;
    QDialog *settings_ = nullptr;
    QCheckBox *enabled_ = nullptr;
    QCheckBox *playback_ = nullptr;
    QCheckBox *gamepadOption_ = nullptr;
    QComboBox *source_ = nullptr;
    QComboBox *preset_ = nullptr;
    QLineEdit *r4Executable_ = nullptr;
    QComboBox *r4Scene_ = nullptr;
    QSpinBox *delay_ = nullptr;
    QLabel *status_ = nullptr;
};

int main(int argc, char **argv) {
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
#ifdef SKREENSAVER_PROJECTM
    // Keep decimal points in preset equations independent of the desktop locale.
    std::setlocale(LC_NUMERIC, "C");
#endif
    app.setOrganizationName("Skreensaver");
    app.setApplicationName("Skreensaver");
    app.setDesktopFileName("skreensaver");
    app.setQuitOnLastWindowClosed(false);
    const bool background = app.arguments().contains("--background");
    #ifndef Q_OS_WIN
    if (background && !QGuiApplication::platformName().startsWith("wayland"))
        return 0;

    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerService(service)) {
        if (background)
            return 0;
        QDBusInterface instance(service, settingsPath, "fi.musik.Skreensaver.Settings", bus);
        instance.setTimeout(1500);
        const QDBusMessage result = instance.call("Show");
        if (result.type() == QDBusMessage::ReplyMessage)
            return 0;
        qCritical().noquote() << result.errorMessage();
        return 1;
    }
    Saver saver;
    if (!bus.registerObject(settingsPath, &saver, QDBusConnection::ExportScriptableSlots)) {
        qCritical("Could not register the Skreensaver settings object on the session bus.");
        return 1;
    }
    #else
    // A per-session mutex prevents duplicate tray processes and idle monitors.
    HANDLE instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\Skreensaver.SingleInstance");
    if (!instanceMutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (instanceMutex) CloseHandle(instanceMutex);
        return 0;
    }
    Saver saver;
    #endif
    if (!background)
        saver.Show();
    return app.exec();
}

#include "main.moc"
