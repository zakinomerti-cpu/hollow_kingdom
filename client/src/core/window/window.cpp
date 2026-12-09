#include "window.h"

#include "glinit.h"
#include "renderer.h"

#include <chrono>
#include <cmath>
#include <stdexcept>
#include <thread>

namespace {
const wchar_t* const windowClassName = L"HollowKingdomWindow";

void enableDpiAwareness() {
    using SetContext = BOOL(WINAPI*)(HANDLE);
    using SetAware = BOOL(WINAPI*)();

    const HMODULE user32 = GetModuleHandleW(L"user32.dll");
    const auto setContext = reinterpret_cast<SetContext>(
        GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    if (setContext != nullptr) {
        if (!setContext(reinterpret_cast<HANDLE>(-4))) {
            throw std::runtime_error("Could not enable DPI awareness");
        }
        return;
    }

    const auto setAware = reinterpret_cast<SetAware>(
        GetProcAddress(user32, "SetProcessDPIAware"));
    if (setAware == nullptr || !setAware()) {
        throw std::runtime_error("Could not enable DPI awareness");
    }
}

void waitUntil(std::chrono::steady_clock::time_point deadline) noexcept {
    while (true) {
        const auto remaining = deadline - std::chrono::steady_clock::now();
        if (remaining <= std::chrono::steady_clock::duration::zero()) {
            break;
        }

        if (remaining > std::chrono::milliseconds(2)) {
            std::this_thread::sleep_for(remaining - std::chrono::milliseconds(1));
        } else {
            std::this_thread::yield();
        }
    }
}
}

Window::Window(Renderer& renderer, const wchar_t* title, int width, int height)
    : renderer_(renderer) {
    enableDpiAwareness();

    registerWindowClass();

    hwnd_ = CreateWindowExW(
        0,
        className(),
        title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        width,
        height,
        nullptr,
        nullptr,
        GetModuleHandleW(nullptr),
        this);

    if (hwnd_ == nullptr) {
        throw std::runtime_error("CreateWindowExW failed");
    }

    try {
        initializeOpenGL();
        renderer_.attach(*this);
    } catch (...) {
        close();
        throw;
    }

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    startTime_ = std::chrono::steady_clock::now();
}

Window::~Window() {
    close();
}

HWND Window::handle() const noexcept {
    return hwnd_;
}

HDC Window::deviceContext() const noexcept {
    return hdc_;
}

void Window::clientSize(int& width, int& height) const noexcept {
    width = 0;
    height = 0;

    if (hwnd_ == nullptr) {
        return;
    }

    RECT clientRect{};
    if (GetClientRect(hwnd_, &clientRect)) {
        width = clientRect.right - clientRect.left;
        height = clientRect.bottom - clientRect.top;
    }
}

Window::Resolution Window::resolution() const noexcept {
    Resolution result;
    clientSize(result.width, result.height);
    return result;
}

Window::MousePosition Window::mousePosition() const noexcept {
    POINT point{};
    if (hwnd_ != nullptr && GetCursorPos(&point)) {
        ScreenToClient(hwnd_, &point);
    }

    return MousePosition(point.x, point.y);
}

double Window::elapsedTime() const noexcept {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime_).count();
}

std::uint64_t Window::currentFrame() const noexcept {
    return currentFrame_;
}

double Window::averageFps() const noexcept {
    const double elapsed = elapsedTime();
    if (currentFrame_ == 0 || elapsed <= 0.0) {
        return 0.0;
    }

    return static_cast<double>(currentFrame_) / elapsed;
}

void Window::setTargetFps(double fps) {
    if (fps < 0.0 || !std::isfinite(fps)) {
        throw std::invalid_argument("Target FPS must be finite and non-negative");
    }

    targetFps_ = fps;
}

double Window::targetFps() const noexcept {
    return targetFps_;
}

void Window::beginFrame() noexcept {
    frameStartTime_ = std::chrono::steady_clock::now();
    ++currentFrame_;
}

void Window::endFrame() noexcept {
    if (targetFps_ <= 0.0) {
        return;
    }

    const std::chrono::duration<double> targetDuration(1.0 / targetFps_);
    const auto deadline = frameStartTime_
        + std::chrono::duration_cast<std::chrono::steady_clock::duration>(targetDuration);

    if (std::chrono::steady_clock::now() < deadline) {
        waitUntil(deadline);
    }
}

void Window::setEventCallback(EventCallback callback, void* userData) noexcept {
    eventCallback_ = callback;
    eventUserData_ = userData;
}

void Window::processMessages() {
    MSG message{};

    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            close();
            break;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);

        if (hwnd_ == nullptr) {
            break;
        }
    }
}

void Window::swapBuffers() const noexcept {
    if (hdc_ != nullptr) {
        SwapBuffers(hdc_);
    }
}

void Window::close() noexcept {
    if (hglrc_ != nullptr) {
        if (wglGetCurrentContext() == hglrc_) {
            wglMakeCurrent(nullptr, nullptr);
        }

        wglDeleteContext(hglrc_);
        hglrc_ = nullptr;
    }

    if (hdc_ != nullptr && hwnd_ != nullptr) {
        ReleaseDC(hwnd_, hdc_);
    }
    hdc_ = nullptr;

    if (hwnd_ != nullptr) {
        const HWND windowToDestroy = hwnd_;
        hwnd_ = nullptr;
        DestroyWindow(windowToDestroy);
    }
}

void Window::initializeOpenGL() {
    hdc_ = GetDC(hwnd_);
    if (hdc_ == nullptr) {
        throw std::runtime_error("GetDC failed");
    }

    PIXELFORMATDESCRIPTOR pixelFormat{};
    pixelFormat.nSize = sizeof(pixelFormat);
    pixelFormat.nVersion = 1;
    pixelFormat.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pixelFormat.iPixelType = PFD_TYPE_RGBA;
    pixelFormat.cColorBits = 32;
    pixelFormat.cDepthBits = 24;
    pixelFormat.cStencilBits = 8;
    pixelFormat.iLayerType = PFD_MAIN_PLANE;

    const int format = ChoosePixelFormat(hdc_, &pixelFormat);
    if (format == 0) {
        throw std::runtime_error("ChoosePixelFormat failed");
    }

    if (!SetPixelFormat(hdc_, format, &pixelFormat)) {
        throw std::runtime_error("SetPixelFormat failed");
    }

    hglrc_ = wglCreateContext(hdc_);
    if (hglrc_ == nullptr) {
        throw std::runtime_error("wglCreateContext failed");
    }

    if (!wglMakeCurrent(hdc_, hglrc_)) {
        throw std::runtime_error("wglMakeCurrent failed");
    }

    initializeOpenGLFunctions();

    const int contextAttributes[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        0
    };

    const HGLRC coreContext = wglCreateContextAttribsARB(hdc_, nullptr, contextAttributes);
    if (coreContext == nullptr) {
        throw std::runtime_error("Could not create OpenGL 3.3 core context");
    }

    if (!wglMakeCurrent(hdc_, coreContext)) {
        wglDeleteContext(coreContext);
        throw std::runtime_error("Could not activate OpenGL 3.3 core context");
    }

    wglDeleteContext(hglrc_);
    hglrc_ = coreContext;
}

LRESULT CALLBACK Window::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        auto* window = static_cast<Window*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    }

    auto* window = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (window != nullptr && message == WM_CLOSE) {
        window->close();
        return 0;
    }

    if (message == WM_NCDESTROY) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    }

    if (window != nullptr && window->eventCallback_ != nullptr) {
        window->eventCallback_(hwnd, message, wParam, lParam, window->eventUserData_);
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void Window::registerWindowClass() {
    static const bool registered = [] {
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_OWNDC;
        windowClass.lpfnWndProc = windowProc;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        windowClass.lpszClassName = className();

        return RegisterClassExW(&windowClass) != 0;
    }();

    if (!registered) {
        throw std::runtime_error("RegisterClassExW failed");
    }
}

const wchar_t* Window::className() noexcept {
    return windowClassName;
}
