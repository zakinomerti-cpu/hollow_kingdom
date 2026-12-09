#include "renderer.h"

#include "window/window.h"

#include <windows.h>
#include <GL/gl.h>

void Renderer::attach(Window& window) noexcept {
    window_ = &window;
}

bool Renderer::beginFrame() {
    if (window_ == nullptr) {
        return false;
    }

    window_->beginFrame();
    window_->processMessages();
    if (window_->handle() == nullptr) {
        return false;
    }

    applyViewport();
    glClearColor(clearRed_, clearGreen_, clearBlue_, clearAlpha_);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return true;
}

void Renderer::endFrame() {
    if (window_ != nullptr) {
        window_->swapBuffers();
        window_->endFrame();
    }
}

void Renderer::setClearColor(float red, float green, float blue, float alpha) noexcept {
    clearRed_ = red;
    clearGreen_ = green;
    clearBlue_ = blue;
    clearAlpha_ = alpha;
}

void Renderer::setViewport(int x, int y, int width, int height) noexcept {
    viewportFollowsWindow_ = false;
    viewportX_ = x;
    viewportY_ = y;
    viewportWidth_ = width;
    viewportHeight_ = height;
}

void Renderer::setViewportToWindow() noexcept {
    viewportFollowsWindow_ = true;
}

void Renderer::applyViewport() const {
    if (!viewportFollowsWindow_) {
        glViewport(viewportX_, viewportY_, viewportWidth_, viewportHeight_);
        return;
    }

    int width = 0;
    int height = 0;
    window_->clientSize(width, height);
    glViewport(0, 0, width, height);
}
