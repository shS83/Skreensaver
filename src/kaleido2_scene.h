#pragma once

#include <memory>

class QWidget;

class Kaleido2Scene {
public:
    Kaleido2Scene();
    ~Kaleido2Scene();

    Kaleido2Scene(Kaleido2Scene&&) noexcept;
    Kaleido2Scene& operator=(Kaleido2Scene&&) noexcept;
    Kaleido2Scene(const Kaleido2Scene&) = delete;
    Kaleido2Scene& operator=(const Kaleido2Scene&) = delete;

    void paint(QWidget* widget, float dt, float energy, float mid,
               float treble, float pulse);
    bool key(int key);
    void reset();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
