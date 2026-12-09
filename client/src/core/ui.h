#pragma once

#include <memory>

class Window;

class UI {
public:
    explicit UI(Window& window);
    ~UI();

    UI(const UI&) = delete;
    UI& operator=(const UI&) = delete;

    void registerEvents(Window& window);
    void newFrame();
    void prepare();
    void render();

    bool beginWindow(
        const char* title,
        float x,
        float y,
        float width,
        float height);
    void endWindow();

    void row(float height, int columns = 1);
    void label(const char* text);
    bool button(const char* text);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
