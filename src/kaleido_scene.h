#pragma once

#include <QVector>
#include <memory>

class QWidget;

class KaleidoScene {
public:
    KaleidoScene();
    ~KaleidoScene();

    KaleidoScene(KaleidoScene&&) noexcept;
    KaleidoScene& operator=(KaleidoScene&&) noexcept;
    KaleidoScene(const KaleidoScene&) = delete;
    KaleidoScene& operator=(const KaleidoScene&) = delete;

    void setSpectrum(const QVector<float>& bins);
    void paint(QWidget* widget, float dt, float energy, float mid,
               float treble, float pulse);
    bool key(int key);
    void reset();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
