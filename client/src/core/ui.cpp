#include "ui.h"

#include "glinit.h"
#include "shader.h"
#include "window/window.h"

#include <windowsx.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include <nuklear.h>

#include <array>
#include <cstddef>
#include <stdexcept>

namespace {
const char* const vertexShaderSource = R"(
#version 330 core
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 textureCoordinates;
layout(location = 2) in vec4 color;

uniform mat4 u_projection;

out vec2 vertexTextureCoordinates;
out vec4 vertexColor;

void main() {
    gl_Position = u_projection * vec4(position, 0.0, 1.0);
    vertexTextureCoordinates = textureCoordinates;
    vertexColor = color;
}
)";

const char* const fragmentShaderSource = R"(
#version 330 core
in vec2 vertexTextureCoordinates;
in vec4 vertexColor;

out vec4 fragmentColor;
uniform sampler2D u_texture;

void main() {
    fragmentColor = vertexColor * texture(u_texture, vertexTextureCoordinates);
}
)";

struct UiVertex {
    float position[2];
    float textureCoordinates[2];
    unsigned char color[4];
};

std::array<float, 16> orthographicProjection(int width, int height) {
    return {
        2.0F / static_cast<float>(width), 0.0F, 0.0F, 0.0F,
        0.0F, -2.0F / static_cast<float>(height), 0.0F, 0.0F,
        0.0F, 0.0F, -1.0F, 0.0F,
        -1.0F, 1.0F, 0.0F, 1.0F
    };
}

nk_convert_config createConvertConfig(const nk_draw_null_texture& nullTexture) {
    static const nk_draw_vertex_layout_element layout[] = {
        {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, NK_OFFSETOF(UiVertex, position)},
        {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, NK_OFFSETOF(UiVertex, textureCoordinates)},
        {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, NK_OFFSETOF(UiVertex, color)},
        {NK_VERTEX_LAYOUT_END}
    };

    nk_convert_config config{};
    config.global_alpha = 1.0F;
    config.line_AA = NK_ANTI_ALIASING_ON;
    config.shape_AA = NK_ANTI_ALIASING_ON;
    config.circle_segment_count = 22;
    config.arc_segment_count = 22;
    config.curve_segment_count = 22;
    config.tex_null = nullTexture;
    config.vertex_layout = layout;
    config.vertex_size = sizeof(UiVertex);
    config.vertex_alignment = NK_ALIGNOF(UiVertex);
    return config;
}

nk_keys nuklearKey(WPARAM key) {
    switch (key) {
        case VK_SHIFT: return NK_KEY_SHIFT;
        case VK_CONTROL: return NK_KEY_CTRL;
        case VK_RETURN: return NK_KEY_ENTER;
        case VK_TAB: return NK_KEY_TAB;
        case VK_BACK: return NK_KEY_BACKSPACE;
        case VK_DELETE: return NK_KEY_DEL;
        case VK_LEFT: return NK_KEY_LEFT;
        case VK_RIGHT: return NK_KEY_RIGHT;
        case VK_UP: return NK_KEY_UP;
        case VK_DOWN: return NK_KEY_DOWN;
        case VK_HOME: return NK_KEY_TEXT_START;
        case VK_END: return NK_KEY_TEXT_END;
        case VK_PRIOR: return NK_KEY_SCROLL_UP;
        case VK_NEXT: return NK_KEY_SCROLL_DOWN;
        case 'Z': return NK_KEY_TEXT_UNDO;
        case 'Y': return NK_KEY_TEXT_REDO;
        case 'X': return NK_KEY_CUT;
        case 'C': return NK_KEY_COPY;
        case 'V': return NK_KEY_PASTE;
        case 'A': return NK_KEY_TEXT_SELECT_ALL;
        default: return NK_KEY_NONE;
    }
}
}

struct UI::Impl {
    explicit Impl(Window& window)
        : window(window), shader(vertexShaderSource, fragmentShaderSource) {
        nk_buffer_init_default(&commands);
        nk_buffer_init_default(&vertices);
        nk_buffer_init_default(&indices);

        nk_font* font = createFontAtlas();
        if (!nk_init_default(&context, &font->handle) || context.style.font->width == nullptr) {
            throw std::runtime_error("Could not initialize Nuklear context");
        }
        initializeGeometry();
    }

    nk_font* createFontAtlas() {
        nk_font_atlas_init_default(&atlas);
        nk_font_atlas_begin(&atlas);
        nk_font* font = nk_font_atlas_add_default(&atlas, 14.0F, nullptr);
        if (font == nullptr) {
            throw std::runtime_error("Could not add Nuklear font");
        }

        int width = 0;
        int height = 0;
        const void* image = nk_font_atlas_bake(&atlas, &width, &height, NK_FONT_ATLAS_RGBA32);
        if (image == nullptr) {
            throw std::runtime_error("Could not bake Nuklear font atlas");
        }

        glGenTextures(1, &fontTexture);
        glBindTexture(GL_TEXTURE_2D, fontTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
        nk_font_atlas_end(&atlas, nk_handle_id(static_cast<int>(fontTexture)), &nullTexture);
        return font;
    }

    void initializeGeometry() {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vertexBuffer);
        glGenBuffers(1, &indexBuffer);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, textureCoordinates)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, color)));

        glBufferData(GL_ARRAY_BUFFER, 256 * 1024, nullptr, GL_DYNAMIC_DRAW);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, 64 * 1024, nullptr, GL_DYNAMIC_DRAW);
        glBindVertexArray(0);
    }

    ~Impl() {
        nk_free(&context);
        nk_buffer_free(&commands);
        nk_buffer_free(&vertices);
        nk_buffer_free(&indices);
        nk_font_atlas_clear(&atlas);

        glDeleteBuffers(1, &indexBuffer);
        glDeleteBuffers(1, &vertexBuffer);
        glDeleteVertexArrays(1, &vao);
        glDeleteTextures(1, &fontTexture);
    }

    static void handleEvent(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, void* userData) {
        Impl& ui = *static_cast<Impl*>(userData);
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);

        switch (message) {
            case WM_MOUSEMOVE:
                nk_input_motion(&ui.context, x, y);
                break;
            case WM_LBUTTONDOWN:
            case WM_LBUTTONUP:
                nk_input_button(&ui.context, NK_BUTTON_LEFT, x, y, message == WM_LBUTTONDOWN);
                break;
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP:
                nk_input_button(&ui.context, NK_BUTTON_RIGHT, x, y, message == WM_RBUTTONDOWN);
                break;
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP:
                nk_input_button(&ui.context, NK_BUTTON_MIDDLE, x, y, message == WM_MBUTTONDOWN);
                break;
            case WM_LBUTTONDBLCLK:
                nk_input_button(&ui.context, NK_BUTTON_DOUBLE, x, y, 1);
                break;
            case WM_MOUSEWHEEL:
                nk_input_scroll(
                    &ui.context,
                    nk_vec2(0.0F, static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_DELTA));
                break;
            case WM_CHAR:
                if (wParam >= 32) {
                    nk_input_unicode(&ui.context, static_cast<nk_rune>(wParam));
                }
                break;
            case WM_KEYDOWN:
            case WM_KEYUP: {
                const nk_keys key = nuklearKey(wParam);
                if (key != NK_KEY_NONE) {
                    nk_input_key(&ui.context, key, message == WM_KEYDOWN);
                }
                break;
            }
            default:
                break;
        }
    }

    void uploadConvertedBuffers() {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(vertices.needed),
            nk_buffer_memory_const(&vertices),
            GL_DYNAMIC_DRAW);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(indices.needed),
            nk_buffer_memory_const(&indices),
            GL_DYNAMIC_DRAW);
    }

    void drawCommands(int height) {
        glDisable(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_SCISSOR_TEST);

        const nk_draw_command* command = nullptr;
        nk_size offset = 0;
        nk_draw_foreach(command, &context, &commands) {
            if (command->elem_count == 0) {
                continue;
            }

            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(command->texture.id));
            glScissor(
                static_cast<GLint>(command->clip_rect.x),
                height - static_cast<GLint>(command->clip_rect.y + command->clip_rect.h),
                static_cast<GLsizei>(command->clip_rect.w),
                static_cast<GLsizei>(command->clip_rect.h));
            glDrawElements(
                GL_TRIANGLES,
                static_cast<GLsizei>(command->elem_count),
                GL_UNSIGNED_SHORT,
                reinterpret_cast<void*>(offset));
            offset += command->elem_count * sizeof(nk_draw_index);
        }

        glDisable(GL_SCISSOR_TEST);
        glEnable(GL_DEPTH_TEST);
        glBindVertexArray(0);
        glUseProgram(0);
    }

    Window& window;
    nk_context context{};
    nk_font_atlas atlas{};
    nk_buffer commands{};
    nk_buffer vertices{};
    nk_buffer indices{};
    nk_draw_null_texture nullTexture{};

    Shader shader;
    unsigned int fontTexture = 0;
    unsigned int vao = 0;
    unsigned int vertexBuffer = 0;
    unsigned int indexBuffer = 0;
};

UI::UI(Window& window)
    : impl_(new Impl(window)) {
}

UI::~UI() = default;

void UI::registerEvents(Window& window) {
    window.setEventCallback(&Impl::handleEvent, impl_.get());
}

void UI::newFrame() {
    nk_input_begin(&impl_->context);
}

void UI::prepare() {
    nk_input_end(&impl_->context);
}

void UI::render() {
    const Window::Resolution resolution = impl_->window.resolution();
    if (resolution.width <= 0 || resolution.height <= 0) {
        return;
    }

    const auto projection = orthographicProjection(resolution.width, resolution.height);
    glActiveTexture(GL_TEXTURE0);
    impl_->shader.use();
    impl_->shader.setMat4("u_projection", projection.data());
    impl_->shader.setInt("u_texture", 0);

    const nk_convert_config config = createConvertConfig(impl_->nullTexture);
    nk_buffer_clear(&impl_->commands);
    nk_buffer_clear(&impl_->vertices);
    nk_buffer_clear(&impl_->indices);
    if (nk_convert(&impl_->context, &impl_->commands, &impl_->vertices, &impl_->indices, &config) != NK_CONVERT_SUCCESS) {
        throw std::runtime_error("Nuklear vertex conversion failed");
    }

    impl_->uploadConvertedBuffers();
    impl_->drawCommands(resolution.height);
    nk_clear(&impl_->context);
}

bool UI::beginWindow(
    const char* title,
    float x,
    float y,
    float width,
    float height) {
    const nk_bool result = nk_begin(
        &impl_->context,
        title,
        nk_rect(x, y, width, height),
        NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_TITLE);
    return result != 0;
}

void UI::endWindow() {
    nk_end(&impl_->context);
}

void UI::row(float height, int columns) {
    nk_layout_row_dynamic(&impl_->context, height, columns);
}

void UI::label(const char* text) {
    nk_label(&impl_->context, text, NK_TEXT_LEFT);
}

bool UI::button(const char* text) {
    return nk_button_label(&impl_->context, text) != 0;
}
