#pragma once
#include <QCoreApplication>
#include <QCursor>
#include <QDir>
#include <QCloseEvent>
#include <QVector>
#include <utility>
#include <QCheckBox>
#include <QComboBox>
#include <QDirIterator>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <algorithm>

namespace Milk {
inline QString defaultFolder() {
    const auto user=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/MilkDrop";
    const auto bin=QCoreApplication::applicationDirPath();
    QStringList folders{user,bin+"/MilkDrop"};
#ifdef Q_OS_LINUX
    folders << bin+"/../share/projectM" << "/usr/share/projectM" << "/usr/local/share/projectM";
#endif
    folders << bin+"/../share/skreensaver/MilkDrop";
    for (const auto &path : folders) {
        QDirIterator it(path,{"*.milk"},QDir::Files|QDir::Readable,QDirIterator::Subdirectories);
        if (it.hasNext()) return QDir::cleanPath(path);
    }
    return user;
}
inline QString existingFolder(const QString &saved) {
    return !saved.isEmpty() && QDir(saved).exists() ? saved : defaultFolder();
}
inline QStringList scan(const QString &folder) {
    QStringList result;
    if (folder.isEmpty() || !QDir(folder).exists()) return result;
    QDirIterator it(folder, {"*.milk"}, QDir::Files | QDir::Readable,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) result.append(it.next());
    result.sort(Qt::CaseInsensitive);
    return result;
}

inline qsizetype favoritesFirst(QStringList &paths) {
    const auto saved = QSettings().value("milk/favorites").toStringList();
    const QSet<QString> favorites(saved.cbegin(), saved.cend());
    const auto end = std::stable_partition(paths.begin(), paths.end(),
        [&favorites](const QString &path) { return favorites.contains(path); });
    return end - paths.begin();
}

class Panel final : public QGroupBox {
    QLabel *count = new QLabel;
    QLineEdit *filter = new QLineEdit;
    QComboBox *presets = new QComboBox;
    QCheckBox *onlyFavorites = new QCheckBox("Favorites only");
    QStringList files;
    QString root;
    void populate(QString selected) {
        presets->clear();
        const QDir base(root);
        auto ordered = files;
        const auto favoriteCount = favoritesFirst(ordered);
        if (favoritesOnly())
            ordered.resize(favoriteCount);
        int visibleFavorites = 0;
        for (qsizetype i = 0; i < ordered.size(); ++i) {
            const auto &path = ordered.at(i);
            const QString label = base.relativeFilePath(path);
            if (!label.contains(filter->text(), Qt::CaseInsensitive))
                continue;
            if (i < favoriteCount) {
                presets->addItem(QStringLiteral("★ ") + label.chopped(5), path);
                ++visibleFavorites;
            } else {
                presets->addItem(label.chopped(5), path);
            }
        }
        presets->insertItem(visibleFavorites, "Random", QString());
        const int selectedIndex = presets->findData(selected);
        presets->setCurrentIndex(selectedIndex < 0 ? visibleFavorites : selectedIndex);
        count->setText(favoritesOnly() && ordered.isEmpty()
            ? QStringLiteral("No favorites in this folder")
            : QString("%1 / %2 presets").arg(presets->count()-1).arg(ordered.size()));
        count->setToolTip(root);
        presets->setEnabled(presets->count()>1);
    }
    void reload(const QString &selected) {
        files = scan(root);
        populate(selected);
    }
public:
    Panel(const QString &folder, const QString &selected, bool favoritesOnly)
        : QGroupBox("MilkDrop presets"), root(folder) {
        onlyFavorites->setChecked(favoritesOnly);
        auto *layout = new QVBoxLayout(this);
        filter->setPlaceholderText("Search presets or folders");
        filter->setClearButtonEnabled(true);
        presets->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        presets->setMinimumContentsLength(26);
        presets->setMaxVisibleItems(16);
        auto *buttons = new QHBoxLayout;
        auto *browse = new QPushButton("Preset folder…");
        auto *refresh = new QPushButton("Refresh");
        buttons->addWidget(browse);
        buttons->addWidget(refresh);
        layout->addWidget(onlyFavorites);
        layout->addWidget(filter);
        layout->addWidget(presets);
        layout->addWidget(count);
        layout->addLayout(buttons);
        layout->addStretch();
#ifdef SKREENSAVER_PROJECTM
        reload(selected);
        connect(browse,&QPushButton::clicked,this,[this] {
            auto path = QFileDialog::getExistingDirectory(this,"MilkDrop preset folder",root);
            if (path.isEmpty()) return;
            root = path;
            filter->clear();
            reload({});
        });
        connect(refresh,&QPushButton::clicked,this,[this]{ reload(preset()); });
        connect(filter,&QLineEdit::textChanged,this,[this]{ populate(preset()); });
        connect(onlyFavorites, &QCheckBox::toggled, this, [this] { populate(preset()); });
#else
        presets->addItem("Unavailable",selected);
        count->setText("Rebuild with projectM 4 installed.");
        setEnabled(false);
#endif
    }
    QString folder() const { return root; }
    QString preset() const { return presets->currentData().toString(); }
    bool favoritesOnly() const { return onlyFavorites->isChecked(); }
    QString searchText() const { return filter->text(); }
    void refreshPresetOrder() { populate(preset()); }
    const QStringList &catalog() const { return files; }
};
}

#ifdef SKREENSAVER_PROJECTM
#include <QFile>
#include <QElapsedTimer>
#include "milk_compat.h"
#include <QOpenGLWindow>
#include <QOpenGLPaintDevice>
#include <QPainter>
#include <QScreen>
#include <QSurfaceFormat>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QDebug>
#include <cmath>
#include <QKeyEvent>
#include <QTimer>
#include <projectM-4/projectM.h>

namespace Milk {
#ifdef SKREENSAVER_MILK_GLEW
const char *initializeGlew();
#endif

// projectM 4.1 renders to framebuffer zero. Give it a native window and
// an independent GL context instead of a QOpenGLWidget's internal FBO.
class Window final : public QOpenGLWindow {
    Q_OBJECT
    projectm_handle engine = nullptr;
    QString folder, nextPreset, activePreset;
    QString loadError;
    int probeFrames=0;
    float peak=0;
    bool preview;
    bool showName=false;
    bool hold=false;
    QElapsedTimer holdNotice, shortcutNotice;
    QSize pixels;
    QVector<float> pcm;
    QTimer repaintTimer;
    static void failed(const char* file,const char *message,void *data) {
        auto *window = static_cast<Window*>(data);
        const QString path=file && *file ? QString::fromUtf8(file) : window->activePreset;
        window->loadError=message && *message ? QString::fromUtf8(message) : QStringLiteral("Preset failed");
        qWarning() << "MilkDrop load failed:" << path << window->loadError;
    }
public:
    Window(QString root, QString file, bool testing)
        : folder(std::move(root)), nextPreset(std::move(file)), preview(testing) {
        auto fmt=QSurfaceFormat::defaultFormat();
        fmt.setAlphaBufferSize(0);
        setFormat(fmt);
        setFlags(Qt::Window | Qt::FramelessWindowHint);
        setCursor(QCursor(Qt::BlankCursor));
        repaintTimer.setTimerType(Qt::PreciseTimer);
        connect(&repaintTimer,&QTimer::timeout,this,[this]{ update(); });
    }
    ~Window() override {
        repaintTimer.stop();
        if (engine) {
            makeCurrent();
            projectm_destroy(engine);
            doneCurrent();
        }
    }
    void setNameVisible(bool on) { showName=on; update(); }
    void showHoldNotice(bool on) {
        hold = on;
        holdNotice.start();
        update();
    }
    void load(const QString &path) { nextPreset=path; update(); }
    void audio(const QVector<float> &samples) { pcm=samples; }
signals:
    void dismiss();
    void browse(int delta);
    void randomPreset();
    void previousPreset();
    void toggleName();
    void setFavorite(bool favorite);
    void toggleHold();
    void problem(QString message);
protected:
    void initializeGL() override {
#ifdef SKREENSAVER_MILK_GLEW
        // Qt resolves its own functions. Initialize projectM's loader separately
        // with this window's WGL context current, before constructing the engine.
        auto *ctx = context();
        if (!ctx || ctx != QOpenGLContext::currentContext() || !ctx->isValid() ||
            ctx->isOpenGLES() || ctx->format().version() < qMakePair(3, 3)) {
            emit problem(QStringLiteral("MilkDrop requires desktop OpenGL 3.3 or newer."));
            return;
        }
        if (const char *error = initializeGlew()) {
            emit problem(QStringLiteral("MilkDrop GLEW initialization failed: %1")
                         .arg(QString::fromLatin1(error)));
            return;
        }
#endif
        auto *gl=context()->functions();
        qInfo() << "MilkDrop GL" << reinterpret_cast<const char*>(gl->glGetString(GL_VERSION))
                << reinterpret_cast<const char*>(gl->glGetString(GL_RENDERER));
        pixels=QSize();
        engine=projectm_create();
        if (!engine) { emit problem("Could not initialize projectM 4"); return; }
        projectm_set_preset_switch_failed_event_callback(engine,failed,this);
        projectm_set_preset_locked(engine,true);
        projectm_set_hard_cut_enabled(engine,false);
        const QByteArray root=folder.toUtf8();
        QByteArray textures;
        for (const QString &name : {QStringLiteral("textures"),QStringLiteral("Textures")}) {
            const QString path=QDir(folder).filePath(name);
            if (QDir(path).exists()) { textures=path.toUtf8(); break; }
        }
        if (textures.isEmpty())
            qWarning() << "MilkDrop: no textures/ folder in" << folder;
        else
            qInfo() << "MilkDrop textures:" << textures;
        const char *paths[]={root.constData(),textures.constData()};
        projectm_set_texture_search_paths(engine,paths,textures.isEmpty()?1:2);
        repaintTimer.start(16);
    }
    void paintGL() override {
        if (!engine || !isExposed() || size().isEmpty()) return;
        const qreal ratio=QWindow::devicePixelRatio();
        const QSize target=size()*ratio;
        auto *gl=context()->functions();
        const GLuint output=defaultFramebufferObject();
        gl->glBindFramebuffer(GL_FRAMEBUFFER,output);
        gl->glViewport(0,0,target.width(),target.height());
        if (pixels!=target) {
            pixels=target;
            projectm_set_window_size(engine,pixels.width(),pixels.height());
            qInfo() << "MilkDrop output" << pixels << "FBO" << output
                    << "alpha bits" << context()->format().alphaBufferSize();
        }
        if (!nextPreset.isEmpty()) {
            activePreset=nextPreset;
            qInfo() << "MilkDrop preset:" << activePreset << "surface" << size() << "DPR" << QWindow::devicePixelRatio();
            probeFrames=90;
            peak=0;
            const auto path=nextPreset.toUtf8();
            nextPreset.clear();
            loadError.clear();
            projectm_load_preset_file(engine,path.constData(),false);
            if (!loadError.isEmpty()) {
                QFile input(activePreset);
                if (input.open(QIODevice::ReadOnly) && input.size()<=4*1024*1024) {
                    auto data=input.readAll().toStdString();
                    if (repairLegacyCode(data)) {
                        loadError.clear();
                        projectm_load_preset_data(engine,data.c_str(),false);
                        if (loadError.isEmpty())
                            qInfo() << "MilkDrop compatibility retry succeeded:" << activePreset;
                    }
                }
            }
        }
        if (!pcm.isEmpty()) {
            if (probeFrames>0)
                for (float sample : std::as_const(pcm)) peak=std::max(peak,std::abs(sample));
            projectm_pcm_add_float(engine,pcm.constData(),static_cast<unsigned>(pcm.size()),PROJECTM_MONO);
            pcm.clear();
        }
        projectm_opengl_render_frame(engine);
        // Keep preset blending intact. Only the presented frame must be opaque.
        gl->glBindFramebuffer(GL_FRAMEBUFFER,output);
        gl->glViewport(0,0,pixels.width(),pixels.height());
        const auto noticeOpacity = [](const QElapsedTimer &timer, int duration, int fade) {
            if (!timer.isValid())
                return 0.0;
            return std::clamp(double(duration - timer.elapsed()) / fade, 0.0, 1.0);
        };
        const auto holdOpacity = noticeOpacity(holdNotice, 2200, 700);
        const auto shortcutOpacity = noticeOpacity(shortcutNotice, 6500, 1000);
        const bool showPresetLabel = showName || (preview && !loadError.isEmpty());
        if (showPresetLabel || holdOpacity > 0 || shortcutOpacity > 0) {
            QOpenGLPaintDevice device(pixels);
            device.setDevicePixelRatio(ratio);
            QPainter painter(&device);
            QFont font=painter.font();
            font.setPixelSize(18);
            font.setBold(true);
            painter.setFont(font);
            const int labelHeight = painter.fontMetrics().height() + 16;
            int y = 16;
            const auto drawLabels = [&](const QStringList &lines, double opacity) {
                const auto metrics = painter.fontMetrics();
                QStringList labels;
                int textWidth = 0;
                for (const auto &line : lines) {
                    labels.append(metrics.elidedText(line, Qt::ElideMiddle, qMax(1, width() - 64)));
                    textWidth = qMax(textWidth, metrics.horizontalAdvance(labels.back()));
                }
                const int w = textWidth + 32;
                const QRect box((width() - w) / 2, y, w,
                                labelHeight + int(labels.size() - 1) * metrics.lineSpacing());
                painter.setOpacity(opacity);
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(0, 0, 0, 185));
                painter.drawRoundedRect(box, 8, 8);
                painter.setPen(Qt::white);
                auto lineBox = QRect(box.x(), y + 8, box.width(), metrics.height());
                for (const auto &label : labels) {
                    painter.drawText(lineBox, Qt::AlignCenter, label);
                    lineBox.translate(0, metrics.lineSpacing());
                }
                y += box.height() + 8;
            };
            if (showPresetLabel) {
                drawLabels({(loadError.isEmpty() ? QString() : QStringLiteral("Load failed • ")) +
                            QDir(folder).relativeFilePath(activePreset).chopped(5)}, 1.0);
            }
            if (holdOpacity > 0)
                drawLabels({hold ? QStringLiteral("HOLD: On") : QStringLiteral("HOLD: Off")}, holdOpacity);
            if (shortcutOpacity > 0) {
                static const QStringList shortcuts{
                    QStringLiteral("← / →   Browse presets"),
                    QStringLiteral("↑   Random preset"),
                    QStringLiteral("↓   Previous preset"),
                    QStringLiteral("F   Add favorite"),
                    QStringLiteral("R   Remove favorite"),
                    QStringLiteral("H   Toggle Hold"),
                    QStringLiteral("N   Show or hide preset name"),
                    QStringLiteral("F1   Show shortcuts"),
                    QStringLiteral("F11   Toggle fullscreen"),
                    QStringLiteral("Esc   Close Preview")
                };
                drawLabels(shortcuts, shortcutOpacity);
            }
        }
        gl->glBindFramebuffer(GL_FRAMEBUFFER,output);
        gl->glDisable(GL_SCISSOR_TEST);
        gl->glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);
        gl->glClearColor(0,0,0,1);
        gl->glClear(GL_COLOR_BUFFER_BIT);
        gl->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        gl->glClearColor(0,0,0,0);
        gl->glDisable(GL_BLEND);
        if (probeFrames>0 && --probeFrames==0)
            qInfo() << "MilkDrop PCM peak (first 90 frames):" << peak;
    }
    void keyPressEvent(QKeyEvent *event) override {
        if (!preview || event->key()==Qt::Key_Escape) { emit dismiss(); return; }
        if (event->isAutoRepeat()) return;
        switch (event->key()) {
        case Qt::Key_Left: emit browse(-1); break;
        case Qt::Key_Right: emit browse(1); break;
        case Qt::Key_Up: emit randomPreset(); break;
        case Qt::Key_Down: emit previousPreset(); break;
        case Qt::Key_N: emit toggleName(); break;
        case Qt::Key_F: emit setFavorite(true); break;
        case Qt::Key_R: emit setFavorite(false); break;
        case Qt::Key_H: emit toggleHold(); break;
        case Qt::Key_F1:
            shortcutNotice.start();
            update();
            break;
        case Qt::Key_F11:
            if (windowState()==Qt::WindowFullScreen) {
                const QRect area=screen()->availableGeometry();
                showNormal();
                resize(area.size()*.8);
            } else showFullScreen();
            break;
        default: QOpenGLWindow::keyPressEvent(event);
        }
    }
    void mousePressEvent(QMouseEvent *) override { if (!preview) emit dismiss(); }
    void closeEvent(QCloseEvent *event) override {
        QOpenGLWindow::closeEvent(event);
        emit dismiss();
    }
};
}
#endif
