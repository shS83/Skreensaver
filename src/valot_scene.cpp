#include "valot_scene.h"

#include <QFile>
#include <QKeyEvent>
#include <QVector2D>
#include <QVector4D>
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
float unit(float v) {
    return std::isfinite(v) ? std::clamp(v,0.f,1.f) : 0.f;
}
constexpr int gap=5; // physical framebuffer pixels
}

bool ValotScene::initialize() {
    if (program_ && vao_) return true;
    if (!initializeOpenGLFunctions()) {
        error_=QStringLiteral("Mystical Lights requires OpenGL 3.3 Core.");
        return false;
    }

    QFile vertex(QStringLiteral(":/shaders/crawler_fullscreen_vertex.vert"));
    QFile fragment(QStringLiteral(":/shaders/valot.frag"));
    if (!vertex.open(QIODevice::ReadOnly) || !fragment.open(QIODevice::ReadOnly)) {
        error_=QStringLiteral("Mystical Lights shader resources could not be opened.");
        return false;
    }

    auto program=std::make_unique<QOpenGLShaderProgram>();
    if (!program->addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.readAll()) ||
        !program->addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.readAll()) ||
        !program->link()) {
        error_=QStringLiteral("Mystical Lights shader: %1").arg(program->log());
        return false;
    }

    glGenVertexArrays(1,&vao_);
    if (!vao_) {
        error_=QStringLiteral("Mystical Lights could not allocate a vertex array.");
        return false;
    }

    originLocation_=program->uniformLocation("O");
    sizeLocation_=program->uniformLocation("S");
    timeLocation_=program->uniformLocation("T");
    modeLocation_=program->uniformLocation("M");
    variationLocation_=program->uniformLocation("V");
    audioLocation_=program->uniformLocation("A");
    program_=std::move(program);
    return true;
}

void ValotScene::reroll() {
    std::uniform_real_distribution<float> random(0.f,1.f);
    for (auto &panel:target_)
        for (auto &value:panel)
            value=random(rng_);
    if (!variationsReady_) {
        current_=target_;
        variationsReady_=true;
    }
}

void ValotScene::reset() {
    time_=0.f;
    nextRoll_=10.f;
    variationsReady_=false;
    reroll();
}

bool ValotScene::key(int key) {
    if (key==Qt::Key_Space || key==Qt::Key_R) {
        reroll();
        nextRoll_=time_+10.f;
        return true;
    }
    return false;
}

bool ValotScene::paint(float dt,int width,int height,GLuint target,
                       float bass,float mid,float treble,float pulse) {
    if (failed_) return false;
    if (!initialize()) {
        failed_=true;
        return false;
    }
    if (width<=0 || height<=0) return true;
    if (!variationsReady_) reset();

    dt=std::isfinite(dt) ? std::clamp(dt,0.f,.05f) : 0.f;
    const QVector4D audio(unit(bass),unit(mid),unit(treble),unit(pulse));

    // Reuse Skreensaver's normalized playback levels; no additional audio
    // device, capture thread, SDL window, or platform-specific dependencies.
    time_+=dt*(.5f+1.2f*audio.y()+.8f*audio.x());
    if (time_>=nextRoll_) {
        reroll();
        nextRoll_=time_+10.f;
    }
    for (std::size_t i=0;i<current_.size();++i)
        for (std::size_t j=0;j<current_[i].size();++j)
            current_[i][j]+=(target_[i][j]-current_[i][j])*std::min(dt*.6f,1.f);

    // Keep the original 1:2 artwork aspect ratio. 4x1 landscape, 2x2
    // portrait, centered in the framebuffer. All drawing is GPU-side.
    const int cols=width>height ? 4 : 2;
    const int rows=4/cols;
    const int panelWidth=std::min((width-gap*(cols+1))/cols,
                                  (height-gap*(rows+1))/(2*rows));
    const int panelHeight=2*panelWidth;
    const int x0=(width-cols*panelWidth-(cols-1)*gap)/2;
    const int y0=(height-rows*panelHeight-(rows-1)*gap)/2;

    glBindFramebuffer(GL_FRAMEBUFFER,target);
    glViewport(0,0,width,height);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glClearColor(.047f,.047f,.067f,1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (panelWidth<=0) return true;

    if (!program_->bind()) {
        error_=QStringLiteral("Mystical Lights could not bind its shader.");
        failed_=true;
        return false;
    }

    glBindVertexArray(vao_);
    glEnable(GL_SCISSOR_TEST);
    program_->setUniformValue(timeLocation_,time_);
    program_->setUniformValue(audioLocation_,audio);
    program_->setUniformValue(sizeLocation_,QVector2D(float(panelWidth),float(panelHeight)));
    for (int i=0;i<4;++i) {
        const int x=x0+(i%cols)*(panelWidth+gap);
        const int y=y0+(rows-1-i/cols)*(panelHeight+gap);
        glViewport(x,y,panelWidth,panelHeight);
        glScissor(x,y,panelWidth,panelHeight);
        program_->setUniformValue(originLocation_,QVector2D(float(x),float(y)));
        program_->setUniformValue(modeLocation_,float(i));
        const auto &v=current_[i];
        program_->setUniformValue(variationLocation_,QVector4D(v[0],v[1],v[2],v[3]));
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    glDisable(GL_SCISSOR_TEST);
    glBindVertexArray(0);
    program_->release();
    glViewport(0,0,width,height);
    return true;
}

void ValotScene::release() {
    if (vao_) glDeleteVertexArrays(1,&vao_);
    vao_=0;
    program_.reset();
    failed_=false;
    error_.clear();
}
