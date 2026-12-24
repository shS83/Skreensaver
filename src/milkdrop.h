#pragma once
#include <QCoreApplication>
#include <QCursor>
#include <QDir>
#include <QCloseEvent>
#include <QVector>
#include <utility>
#include <QComboBox>
#include <QDirIterator>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace Milk {
inline QString defaultFolder() {
    const auto user=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/MilkDrop";
    const auto bin=QCoreApplication::applicationDirPath();
    for (const auto &path : {user,bin+"/MilkDrop",bin+"/../share/skreensaver/MilkDrop"}) {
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

class Panel final : public QGroupBox {
    QLabel *count = new QLabel;
    QLineEdit *filter = new QLineEdit;
    QComboBox *presets = new QComboBox;
    QStringList files;
    QString root;
    void populate(QString selected) {
        presets->clear();
        presets->addItem("Random", QString());
        const QDir base(root);
        for (const auto &path : files) {
            const QString label = base.relativeFilePath(path);
            if (label.contains(filter->text(), Qt::CaseInsensitive))
                presets->addItem(label.left(label.size()-5), path);
        }
        presets->setCurrentIndex(qMax(0, presets->findData(selected)));
        count->setText(QString("%1 / %2 presets").arg(presets->count()-1).arg(files.size()));
        count->setToolTip(root);
        presets->setEnabled(presets->count()>1);
    }
    void reload(const QString &selected) {
        files = scan(root);
        populate(selected);
    }
public:
    Panel(bool enabled, const QString &folder, const QString &selected)
        : QGroupBox("Enable MilkDrop visualizers"), root(folder) {
        setCheckable(true);
        setChecked(enabled);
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
#else
        presets->addItem("Unavailable",selected);
        count->setText("Rebuild with projectM 4 installed.");
        setChecked(false);
        setEnabled(false);
#endif
    }
    QString folder() const { return root; }
    QString preset() const { return presets->currentData().toString(); }
    QStringList visiblePresets() const {
        QStringList result;
        for (int i=1;i<presets->count();++i) result.append(presets->itemData(i).toString());
        return result;
    }
    const QStringList &catalog() const { return files; }
};
}

#ifdef SKREENSAVER_PROJECTM
#include <QFile>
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
#include <algorithm>
#include <QKeyEvent>
#include <QTimer>
#include <projectM-4/projectM.h>

namespace Milk {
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
    void load(const QString &path) { nextPreset=path; update(); }
    void audio(const QVector<float> &samples) { pcm=samples; }
signals:
    void dismiss();
    void browse(int delta);
    void toggleName();
    void problem(QString message);
protected:
    void initializeGL() override {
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
        if (showName || (preview && !loadError.isEmpty())) {
            QOpenGLPaintDevice device(pixels);
            device.setDevicePixelRatio(ratio);
            QPainter painter(&device);
            QFont font=painter.font();
            font.setPixelSize(18);
            font.setBold(true);
            painter.setFont(font);
            const auto label=painter.fontMetrics().elidedText(
                (loadError.isEmpty() ? QString() : QStringLiteral("Load failed • ")) +
                QDir(folder).relativeFilePath(activePreset).chopped(5),
                Qt::ElideMiddle,qMax(1,width()-64));
            const int w=painter.fontMetrics().horizontalAdvance(label)+32;
            const QRect box((width()-w)/2,16,w,painter.fontMetrics().height()+16);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0,0,0,185));
            painter.drawRoundedRect(box,8,8);
            painter.setPen(Qt::white);
            painter.drawText(box,Qt::AlignCenter,label);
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
        case Qt::Key_N: emit toggleName(); break;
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
