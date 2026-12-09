#pragma once

class Window;

class Renderer {
public:
    Renderer() = default;

    void attach(Window& window) noexcept;

    bool beginFrame();
    void endFrame();

    void setClearColor(float red, float green, float blue, float alpha) noexcept;
    void setViewport(int x, int y, int width, int height) noexcept;
    void setViewportToWindow() noexcept;

private:
    void applyViewport() const;

    Window* window_ = nullptr;

    float clearRed_ = 0.0F;
    float clearGreen_ = 0.0F;
    float clearBlue_ = 0.0F;
    float clearAlpha_ = 1.0F;

    bool viewportFollowsWindow_ = true;
    int viewportX_ = 0;
    int viewportY_ = 0;
    int viewportWidth_ = 800;
    int viewportHeight_ = 600;
};
