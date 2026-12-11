#pragma once
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <array>
#include <memory>

class Kaleido2Scene : protected QOpenGLFunctions_3_3_Core {
public:
    bool paint(float dt,int width,int height,GLuint target,float energy,float mid,float treble,float pulse);
    bool key(int key);
    void reset();
    void release();
private:
    bool initialize();
    bool resize(int side);
    std::unique_ptr<QOpenGLShaderProgram> fade_,particle_,composite_;
    GLuint vao_=0,particleVao_=0,vbo_=0;
    std::array<GLuint,2> fbo_{},tex_{};
    int side_=0,front_=0,sectors_=8;
    float time_=0,rotation_=0,bass_=0,mid_=0,treble_=0,kick_=0,palette_=0;
    bool clear_=true,failed_=false;
};
