#pragma once
#include <QString>
#include <memory>

class MindfieldsScene {
  public:
    MindfieldsScene();
    ~MindfieldsScene();
    void beat() { pendingBeat_ = true; }
    void reset();
    void release();
    bool key(int key);
    bool paint(float dt, int w, int h, unsigned target, float bass, float kick);
    QString error() const { return error_; }

  private:
    struct Renderer;
    std::unique_ptr<Renderer> renderer_;
    bool pendingBeat_ = false;
    bool rolls_ = true, flashes_ = true;
    int quality_ = 1;
    QString error_;
};
