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
#include <QPalette>
#include <QColor>
#include <QDBusVariant>
#include <QCheckBox>
#include <QComboBox>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <cstdio>
#include <cstring>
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
struct LockEndpoint { const char *service; const char *path; };
constexpr LockEndpoint lockers[] = {
    {"org.freedesktop.ScreenSaver", "/ScreenSaver"},
    {"org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver"},
    {"org.gnome.ScreenSaver", "/org/gnome/ScreenSaver"},
    {"org.xfce.ScreenSaver", "/org/xfce/ScreenSaver"}
};

constexpr int Random = -1;
constexpr int legacyR4Preset = -2;
constexpr int Crawler = 11;
enum VisualizerSource { BuiltInSource, MilkDropSource, PhospheneSource };
constexpr auto noMilkFavorites =
    "Favorites only requires a favorite in this folder. Clear the checkbox and press F on a preset in Preview.";

#ifdef Q_OS_WIN
constexpr auto phosphenePlayer = "phosphene-player.exe";
#else
constexpr auto phosphenePlayer = "phosphene-player";
#endif

QDir phospheneDirectory() {
    const QDir app(QCoreApplication::applicationDirPath());
    const QDir installed(app.filePath("skreensaver-phosphene"));
    if (installed.exists(phosphenePlayer))
        return installed;
    return QDir(app.filePath("phosphene/player"));
}

bool hasPhospheneData(const QString &path) {
    return !path.isEmpty() && QDir(path).exists("scenes/bin/your_logo.pur3s");
}

QString defaultPhospheneData() {
    const QDir app(QCoreApplication::applicationDirPath());
    const QStringList candidates{
        qEnvironmentVariable("R5_ROOT"), app.filePath("../share/skreensaver/local-r5"),
        app.filePath("../local-r5"),
        app.filePath("local-r5"), QDir::home().filePath("Code/Skreensaver/local-r5")};
    for (const auto &path : candidates)
        if (hasPhospheneData(path))
            return QDir(path).absolutePath();
    return {};
}

QString phosphenePlaylist(const QString &data) {
    return phospheneDirectory().filePath(hasPhospheneData(data) ? "all.tsv" : "native.tsv");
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
    QString phospheneData;
    QString phospheneScene;

    static Preferences load() {
        QSettings settings;
        const int preset = settings.value("effectIndex",
            QList<int>{Crawler, 13, Random}.value(settings.value("preset", 0).toInt(), Crawler)).toInt();
        VisualizerSource source = BuiltInSource;
#ifdef SKREENSAVER_PROJECTM
        if (settings.value("milk/enabled", false).toBool())
            source = MilkDropSource;
#endif
#ifdef SKREENSAVER_PHOSPHENE
        const bool legacy = settings.value("r4/enabled",
            source == BuiltInSource && preset == legacyR4Preset).toBool();
        if (settings.value("phosphene/enabled", legacy).toBool())
            source = PhospheneSource;
#endif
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
            [&settings] {
                const auto saved = settings.value("phosphene/data", defaultPhospheneData()).toString();
                // AppImage mount directories change on every launch.
                if (!saved.isEmpty() && !hasPhospheneData(saved) && saved.endsWith("/local-r5")) {
                    const auto current = defaultPhospheneData();
                    if (!current.isEmpty()) return current;
                }
                return saved;
            }(),
            settings.value("phosphene/scene", "liquid_genesis").toString()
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
#ifdef SKREENSAVER_PHOSPHENE
        settings.setValue("phosphene/enabled", source == PhospheneSource);
        settings.setValue("phosphene/data", phospheneData);
        settings.setValue("phosphene/scene", phospheneScene);
#endif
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
        "Name=Skreensaver\nTerminal=false\nExec=%1\n").arg(exec).toUtf8();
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

#ifdef Q_OS_LINUX
static void useDarkPalette();
#endif
class Saver : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "fi.musik.Skreensaver.Settings")

public:
    Saver() : idle_(this), gamepad_(this), audio_(this), preferences_(Preferences::load()) {
        #ifndef Q_OS_WIN
        auto bus = QDBusConnection::sessionBus();
        auto *lockWatcher = new QDBusServiceWatcher(this);
        lockWatcher->setConnection(bus);
        lockWatcher->setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
        for (const auto &locker : lockers) {
            bus.connect(locker.service, locker.path, locker.service, "ActiveChanged",
                        this, SLOT(lockChanged(bool)));
            if (!lockWatcher->watchedServices().contains(locker.service))
                lockWatcher->addWatchedService(locker.service);
        }
        connect(lockWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] {
            stop();
            restartIdleTimer();
        });
        // Some desktops expose only logind's LockedHint, without ActiveChanged.
        lockCheck_.setInterval(2000);
        connect(&lockCheck_, &QTimer::timeout, this, [this] {
            if (!preview_ && running() && !sessionUnlocked())
                stop();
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
#ifdef Q_OS_WIN
        // The Windows GUI has no console. Keep a bounded diagnostic for Preview.
        phospheneProcess_.setProcessChannelMode(QProcess::ForwardedOutputChannel);
        connect(&phospheneProcess_, &QProcess::readyReadStandardError, this, [this] {
            playerLog_ = (playerLog_ + phospheneProcess_.readAllStandardError()).right(1024);
        });
#else
        phospheneProcess_.setProcessChannelMode(QProcess::ForwardedChannels);
#endif
        connect(&phospheneProcess_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (phospheneRunning_ && error == QProcess::FailedToStart)
                finishPhosphene(phospheneProcess_.errorString());
        });
        connect(&phospheneProcess_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            if (!phospheneRunning_)
                return;
            QString error;
            if (status == QProcess::CrashExit || code != 0) {
                error = QString("Phosphene stopped with exit code %1.").arg(code);
#ifdef Q_OS_WIN
                const auto log = (playerLog_ + phospheneProcess_.readAllStandardError()).right(1024);
                if (!log.isEmpty()) error += "\n" + QString::fromLocal8Bit(log).trimmed();
#endif
            }
            finishPhosphene(error);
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
    Q_SCRIPTABLE void Present(bool dark) {
#ifdef Q_OS_LINUX
        if (dark)
            useDarkPalette();
#else
        Q_UNUSED(dark);
#endif
        // Acknowledge the caller before scanning large preset directories.
        QTimer::singleShot(0, this, &Saver::Show);
    }
    Q_SCRIPTABLE void Show() {
        if (!settings_) {
            settingsOwner_ = std::make_unique<QDialog>();
            settings_ = settingsOwner_.get();
            settings_->setWindowTitle("Skreensaver");
            if (qApp->property("standalone").toBool())
                connect(settings_, &QDialog::finished, qApp, &QCoreApplication::quit);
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
#ifdef SKREENSAVER_PHOSPHENE
            source_->addItem("Phosphene", int(PhospheneSource));
#endif
            source_->setCurrentIndex(source_->findData(int(preferences_.source)));
            preset_ = new QComboBox;
            const auto names = Visual::names();
            for (int i = 0; i < names.size(); ++i)
                preset_->addItem(names.at(i), i);
            preset_->addItem("Random", Random);
            preset_->setCurrentIndex(preset_->findData(preferences_.preset));
            auto *dataPicker = new QWidget;
            auto *dataLayout = new QHBoxLayout(dataPicker);
            dataLayout->setContentsMargins(0, 0, 0, 0);
            phospheneData_ = new QLineEdit(preferences_.phospheneData);
            phospheneData_->setPlaceholderText("Optional local-r5 folder");
            phospheneScene_ = new QComboBox;
            phospheneScene_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            phospheneScene_->setMinimumContentsLength(25);
            updatePhospheneScenes(preferences_.phospheneScene);
            connect(phospheneData_, &QLineEdit::editingFinished, this, [this] {
                updatePhospheneScenes(phospheneScene_->currentData().toString());
            });
            auto *browse = new QPushButton("Browse…");
            dataLayout->addWidget(phospheneData_);
            dataLayout->addWidget(browse);
            connect(browse, &QPushButton::clicked, this, [this] {
                const auto folder = QFileDialog::getExistingDirectory(settings_,
                    "Select local-r5 folder", phospheneData_->text().trimmed());
                if (!folder.isEmpty()) {
                    phospheneData_->setText(folder);
                    updatePhospheneScenes(phospheneScene_->currentData().toString());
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
            form->addRow("Phosphene data", dataPicker);
            form->addRow("Phosphene scene", phospheneScene_);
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
            auto *controlsHint = new QLabel("F1 key for visualisator controls");
            controlsHint->setAlignment(Qt::AlignCenter);
            const auto updateSourceControls = [this, dataPicker, form, controlsHint] {
                const int source = source_->currentData().toInt();
                controlsHint->setVisible(source == MilkDropSource || source == PhospheneSource);
                milk_->setVisible(source == MilkDropSource);
                form->setRowVisible(preset_, source == BuiltInSource);
                const bool showPhosphene = source == PhospheneSource;
                form->setRowVisible(dataPicker, showPhosphene);
                form->setRowVisible(phospheneScene_, showPhosphene);
            };
            connect(source_, &QComboBox::currentIndexChanged, this, updateSourceControls);
            updateSourceControls();
            layout->addLayout(columns);
            layout->addWidget(controlsHint);
            layout->addWidget(status_);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Close);
            if (!QSystemTrayIcon::isSystemTrayAvailable() && !qApp->property("standalone").toBool()) {
                auto *quit = buttons->addButton("Quit", QDialogButtonBox::ActionRole);
                connect(quit, &QPushButton::clicked, qApp, &QCoreApplication::quit);
            }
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
    bool sessionUnlocked() const {
#ifdef Q_OS_WIN
        HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
        if (!desktop)
            return false;
        wchar_t name[256]{};
        const BOOL ok = GetUserObjectInformationW(desktop, UOI_NAME, name, sizeof(name), nullptr);
        CloseDesktop(desktop);
        return ok && QString::fromWCharArray(name).compare("Default", Qt::CaseInsensitive) == 0;
#else
        const auto bus = QDBusConnection::sessionBus();
        for (const auto &locker : lockers) {
            auto call = QDBusMessage::createMethodCall(locker.service, locker.path,
                                                        locker.service, "GetActive");
            call.setAutoStartService(false);
            const QDBusReply<bool> reply = bus.call(call, QDBus::Block, 250);
            if (reply.isValid())
                return !reply.value();
        }
        auto query = QDBusMessage::createMethodCall("org.freedesktop.login1",
            "/org/freedesktop/login1/session/auto", "org.freedesktop.DBus.Properties", "Get");
        query << QStringLiteral("org.freedesktop.login1.Session") << QStringLiteral("LockedHint");
        const QDBusReply<QDBusVariant> state =
            QDBusConnection::systemBus().call(query, QDBus::Block, 300);
        return state.isValid() && state.value().variant().metaType().id() == QMetaType::Bool
               && !state.value().variant().toBool();
#endif
    }

    Preferences draft() const {
        return {enabled_->isChecked(), delay_->value(),
                preset_->currentData().isValid() ? preset_->currentData().toInt() : Crawler,
                playback_->isChecked(), interval_->value(), rotate_->isChecked(),
                gamepadOption_->isChecked(), VisualizerSource(source_->currentData().toInt()), milk_->folder(),
                milk_->preset(), milk_->favoritesOnly(), phospheneData_->text().trimmed(),
                phospheneScene_->currentData().toString()};
    }

    void updatePhospheneScenes(const QString &selected) {
        phospheneScene_->clear();
        phospheneScene_->addItem("Random", QString());
        QFile list(phosphenePlaylist(phospheneData_->text().trimmed()));
        if (!list.open(QIODevice::ReadOnly | QIODevice::Text))
            return;
        while (!list.atEnd()) {
            const auto row = QString::fromUtf8(list.readLine()).trimmed().split('\t');
            const auto id = row.first();
            if (id.isEmpty()) continue;
            auto title = id;
            if (id.startsWith("r4_")) {
                title = row.value(1, id);
            } else {
                auto words = id.split('_');
                for (auto &word : words)
                    if (!word.isEmpty()) word[0] = word.at(0).toUpper();
                title = words.join(' ');
            }
            phospheneScene_->addItem(title, id);
        }
        phospheneScene_->setCurrentIndex(qMax(0, phospheneScene_->findData(selected)));
    }

    QString phospheneError(const Preferences &options) const {
        const QFileInfo player(phospheneDirectory().filePath(phosphenePlayer));
        if (!player.isFile() || !player.isExecutable())
            return "Phosphene player is missing. Reinstall Skreensaver with Phosphene enabled.";
        if (!options.phospheneData.isEmpty() && !hasPhospheneData(options.phospheneData))
            return "Choose the local-r5 folder or clear the path for the native scenes.";
        if (!QFileInfo(phosphenePlaylist(options.phospheneData)).isReadable())
            return "The Phosphene playlist is missing.";
        return {};
    }

    void apply() {
        const auto next = draft();
        if (next.source == PhospheneSource) {
            const auto error = phospheneError(next);
            if (!error.isEmpty()) {
                QMessageBox::information(settings_, "Phosphene", error);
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
        if (running())
            return;
        if (!sessionUnlocked()) {
            idleRetry_.start(5000);
            return;
        }
        if (idle_.activationInhibited()) {
            idleRetry_.start(1000);
            return;
        }
        start(preferences_, false);
#ifndef Q_OS_WIN
        if (running())
            lockCheck_.start();
#endif
    }

    void updateStatus() {
        if (!status_)
            return;
        QStringList notices;
        if (!idle_.available())
            notices << "Automatic activation unavailable: no desktop idle monitor detected.";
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
        if (phospheneRunning_)
            return true;
#ifdef SKREENSAVER_PROJECTM
        if (!milkWindows_.empty()) return true;
#endif
        return !windows_.empty();
    }

    void start(const Preferences &options, bool preview) {
        if (running()) stop();
        if (options.source == PhospheneSource) {
            startPhosphene(options, preview);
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

    void startPhosphene(const Preferences &options, bool preview) {
        preview_ = preview;
        const auto error = phospheneError(options);
        if (!error.isEmpty()) {
            finishPhosphene(error);
            return;
        }
        const auto dir = phospheneDirectory();
        const QString root = options.phospheneData.isEmpty()
            ? dir.absolutePath() : QDir(options.phospheneData).absolutePath();
        QStringList args{root, "--playlist", phosphenePlaylist(options.phospheneData),
                         "--cycle", "--seconds", QString::number(options.rotate ? options.switchSeconds : 0),
                         "--fullscreen"};
        if (!options.reactToAudio)
            args << "--demo";
        auto env = QProcessEnvironment::systemEnvironment();
        env.remove("OPENMORPHYRE_FULLSCREEN_STATE");
        env.remove("START_SCENE");
        auto scene = options.phospheneScene;
        if (scene.isEmpty()) {
            QFile list(phosphenePlaylist(options.phospheneData));
            if (list.open(QIODevice::ReadOnly)) {
                const auto rows = list.readAll().trimmed().split('\n');
                if (!rows.isEmpty())
                    scene = QString::fromUtf8(rows.at(QRandomGenerator::global()->bounded(int(rows.size()))).split('\t').first());
            }
        }
        if (!scene.isEmpty()) env.insert("START_SCENE", scene);
        phospheneProcess_.setWorkingDirectory(dir.absolutePath());
#ifdef Q_OS_WIN
        playerLog_.clear();
        // Also make the app's shared runtime DLLs available to the child.
        env.insert("PATH", QDir::toNativeSeparators(QCoreApplication::applicationDirPath())
                           + ";" + env.value("PATH"));
#endif
        phospheneProcess_.setProcessEnvironment(env);
        phospheneProcess_.setProgram(dir.filePath(phosphenePlayer));
        phospheneProcess_.setArguments(args);
        phospheneRunning_ = true;
        phospheneProcess_.start();
    }

    void finishPhosphene(const QString &error) {
        const bool notify = preview_;
        phospheneRunning_ = false;

        preview_ = false;
        if (error.isEmpty())
            return;
        qWarning().noquote() << error;
        if (notify)
            QMessageBox::warning(settings_, "Phosphene", error);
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
#ifndef Q_OS_WIN
        lockCheck_.stop();
#endif
        phospheneRunning_ = false;
        if (phospheneProcess_.state() != QProcess::NotRunning) {
            phospheneProcess_.terminate();
            if (!phospheneProcess_.waitForFinished(450)) {
                phospheneProcess_.kill();
                phospheneProcess_.waitForFinished(1000);
            }
        }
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
#ifndef Q_OS_WIN
    QTimer lockCheck_;
#endif
    bool desktopIdle_ = false;
    PlaybackAudio audio_;
    Preferences preferences_;
    QTimer animation_, rotation_;
    int currentEffect_ = Crawler;
    QCheckBox *rotate_ = nullptr;
    QSpinBox *interval_ = nullptr;
    bool preview_ = false;
    bool renderProblem_ = false;
    QProcess phospheneProcess_;
#ifdef Q_OS_WIN
    QByteArray playerLog_;
#endif

    bool phospheneRunning_ = false;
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
    QLineEdit *phospheneData_ = nullptr;
    QComboBox *phospheneScene_ = nullptr;
    QSpinBox *delay_ = nullptr;
    QLabel *status_ = nullptr;
};

#ifdef Q_OS_LINUX
static bool pantheonPrefersDark()
{
    if (!qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(':').contains(
            QStringLiteral("Pantheon"), Qt::CaseInsensitive))
        return false;

    auto request = QDBusMessage::createMethodCall(
        "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Settings", "ReadOne");
    request << QStringLiteral("org.freedesktop.appearance") << QStringLiteral("color-scheme");
    const QDBusReply<QDBusVariant> reply =
        QDBusConnection::sessionBus().call(request, QDBus::Block, 400);
    if (reply.isValid() && reply.value().variant().toUInt() != 0)
        return reply.value().variant().toUInt() == 1;

    // An isolated session bus may not have a settings portal.
    QProcess reader;
    reader.start(QStringLiteral("gsettings"), {QStringLiteral("get"),
        QStringLiteral("org.gnome.desktop.interface"), QStringLiteral("color-scheme")});
    return reader.waitForFinished(500) && reader.exitCode() == 0 &&
           reader.readAllStandardOutput().trimmed() == "'prefer-dark'";
}

static void useDarkPalette()
{
    QApplication::setStyle(QStringLiteral("Fusion"));
    QPalette p = QApplication::palette();
    const QColor text(233, 236, 245);
    p.setColor(QPalette::Window, QColor(33, 36, 46));
    p.setColor(QPalette::Base, QColor(22, 25, 34));
    p.setColor(QPalette::AlternateBase, QColor(41, 45, 59));
    p.setColor(QPalette::Button, QColor(53, 58, 74));
    p.setColor(QPalette::ToolTipBase, QColor(41, 45, 59));
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText}) {
        p.setColor(role, text);
        p.setColor(QPalette::Disabled, role, QColor(148, 153, 170));
    }
    p.setColor(QPalette::PlaceholderText, QColor(166, 173, 195));
    p.setColor(QPalette::Highlight, QColor(85, 67, 175));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, QColor(146, 183, 255));
    p.setColor(QPalette::LinkVisited, QColor(195, 164, 255));
    QApplication::setPalette(p);
}
#endif

int main(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0) {
            std::puts("Skreensaver " SKREENSAVER_VERSION);
            return 0;
        }
    }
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
    const bool standalone = app.arguments().contains("--standalone");
    if (standalone && background) {
        qCritical() << "Use --standalone without --background.";
        return 2;
    }
    app.setProperty("standalone", standalone);
    auto bus = QDBusConnection::sessionBus();
    if (!standalone) {
        if (!bus.isConnected() || !bus.interface()) {
            qCritical() << "No session bus:" << bus.lastError() << "Try skreensaver --standalone";
            return 1;
        }
        const auto registration = bus.interface()->registerService(service);
        if (!registration.isValid()) {
            qCritical() << "Cannot register Skreensaver:" << registration.error()
                        << "Try skreensaver --standalone";
            return 1;
        }
        if (registration.value() != QDBusConnectionInterface::ServiceRegistered) {
            if (background)
                return 0;
            auto call = QDBusMessage::createMethodCall(service, settingsPath,
                "fi.musik.Skreensaver.Settings", "Present");
            call.setAutoStartService(false);
            call << app.arguments().contains("--dark");
            auto result = bus.call(call, QDBus::Block, 2000);
            if (result.errorName() == "org.freedesktop.DBus.Error.UnknownMethod") {
                call = QDBusMessage::createMethodCall(service, settingsPath,
                    "fi.musik.Skreensaver.Settings", "Show");
                result = bus.call(call, QDBus::Block, 5000);
            }
            if (result.type() == QDBusMessage::ReplyMessage)
                return 0;
            qCritical().noquote() << "Existing Skreensaver did not open settings:"
                << result.errorName() << result.errorMessage()
                << "Try skreensaver --standalone or quit the running copy.";
            return 1;
        }
    }
#ifdef Q_OS_LINUX
    if (app.arguments().contains("--dark") || pantheonPrefersDark())
        useDarkPalette();
#endif
    Saver saver;
    if (!standalone && !bus.registerObject(settingsPath, &saver, QDBusConnection::ExportScriptableSlots)) {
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
#ifndef Q_OS_WIN
    if (!background)
        QTimer::singleShot(0, &saver, &Saver::Show);
#else
    if (!background)
        saver.Show();
#endif
    return app.exec();
}

#include "main.moc"
