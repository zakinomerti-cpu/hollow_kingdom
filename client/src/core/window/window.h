#pragma once

#include <windows.h>

#include <chrono>
#include <cstdint>

class Renderer;

class Window {
public:
    using EventCallback = void (*)(HWND, UINT, WPARAM, LPARAM, void*);
    struct Resolution {
        Resolution() = default;
        Resolution(int widthValue, int heightValue)
            : width(widthValue), height(heightValue) {
        }

        int width = 0;
        int height = 0;
    };

    struct MousePosition {
        MousePosition() = default;
        MousePosition(int xValue, int yValue)
            : x(xValue), y(yValue) {
        }

        int x = 0;
        int y = 0;
    };

    Window(Renderer& renderer, const wchar_t* title, int width, int height);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    HWND handle() const noexcept;
    HDC deviceContext() const noexcept;
    void clientSize(int& width, int& height) const noexcept;
    Resolution resolution() const noexcept;
    MousePosition mousePosition() const noexcept;

    double elapsedTime() const noexcept;
    std::uint64_t currentFrame() const noexcept;
    double averageFps() const noexcept;

    void setTargetFps(double fps);
    double targetFps() const noexcept;

    void beginFrame() noexcept;
    void endFrame() noexcept;

    void setEventCallback(EventCallback callback, void* userData) noexcept;

    void processMessages();
    void swapBuffers() const noexcept;
    void close() noexcept;

private:
    void initializeOpenGL();

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    static void registerWindowClass();
    static const wchar_t* className() noexcept;

    Renderer& renderer_;
    HWND hwnd_ = nullptr;
    HDC hdc_ = nullptr;
    HGLRC hglrc_ = nullptr;
    EventCallback eventCallback_ = nullptr;
    void* eventUserData_ = nullptr;

    std::chrono::steady_clock::time_point startTime_ = std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point frameStartTime_{};
    std::uint64_t currentFrame_ = 0;
    double targetFps_ = 0.0;
};
