#pragma once

#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QString>
#include <array>
#include <memory>
#include <random>

// Mystical Lights (Valot): four independent music-reactive GPU paintings.
class ValotScene : protected QOpenGLFunctions_3_3_Core {
public:
    bool paint(float dt, int width, int height, GLuint target,
               float bass, float mid, float treble, float pulse);
    bool key(int key);
    void reset();
    // Call only with the owning OpenGL context current.
    void release();
    QString error() const { return error_; }

private:
    bool initialize();
    void reroll();

    std::unique_ptr<QOpenGLShaderProgram> program_;
    GLuint vao_=0;
    GLint originLocation_=-1, sizeLocation_=-1, timeLocation_=-1,
          modeLocation_=-1, variationLocation_=-1, audioLocation_=-1;

    std::mt19937 rng_{std::random_device{}()};
    std::array<std::array<float,4>,4> current_{}, target_{};
    bool variationsReady_=false, failed_=false;
    float time_=0.f, nextRoll_=10.f;
    QString error_;
};
