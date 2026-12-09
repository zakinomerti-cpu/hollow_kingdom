#include "core/camera.h"
#include "core/python.h"
#include "core/q3map.h"
#include "core/renderer.h"
#include "core/ui.h"
#include "core/window/window.h"
#include "miniaudio/miniaudio.h"

#include <windows.h>
#include "glm/glm.hpp"
#include <exception>
#include <iostream>

namespace {
void buildDebugUi(UI& ui, Window& window) {
	if (!ui.beginWindow("Debug", 18.0F, 20.0F, 240.0F, 240.0F)) {
		ui.endWindow();
		return;
	}

	ui.row(24.0F);
	ui.label("Nuklear UI");
	ui.row(48.0F);
	if (ui.button("Play")) {
		MessageBoxA(NULL, "game begin", "", MB_OK);
	}
	if (ui.button("Quit")) {
		PostMessageW(window.handle(), WM_CLOSE, 0, 0);
	}
	ui.endWindow();
}
}

int main() {
	try {
		//
		ma_engine engine;
		ma_result result = ma_engine_init(nullptr, &engine);
		if (result != MA_SUCCESS) {
			throw std::runtime_error("Could not initialize miniaudio");
		}

		result = ma_engine_play_sound(&engine, "xtal.mp3", nullptr);
		if (result != MA_SUCCESS) {
			ma_engine_uninit(&engine);
			throw std::runtime_error("Could not play xtal.mp3");
		}

		//
		PyMachine python("../python311/python311.dll");
		Renderer renderer;
		Window window(renderer, L"Hollow Kingdom - wrackdm17", 1280, 720);

		Camera camera;
		Q3Map map("assets/wrackdm17");
		camera.position = map.spawnPoint();
		camera.yaw = map.spawnYaw();
		camera.moveSpeed = 5.0F;
		camera.boostSpeed = 14.0F;
		camera.farPlane = 400.0F;
		UI ui(window);

		ui.registerEvents(window);

		renderer.setClearColor(0.025F, 0.02F, 0.05F, 1.0F);
		renderer.setViewportToWindow();
		window.setTargetFps(120.0);

		double previousTime = window.elapsedTime();
		while (window.handle() != nullptr) {
			ui.newFrame();
			if (!renderer.beginFrame()) {
				break;
			}
			ui.prepare();
			buildDebugUi(ui, window);

			const double currentTime = window.elapsedTime();
			const float deltaTime = static_cast<float>(currentTime - previousTime);
			previousTime = currentTime;

			camera.update(deltaTime);
			map.draw(camera, window);

			ui.render();
			renderer.endFrame();
		}

		window.close();
		ma_engine_uninit(&engine);
	} catch (const std::exception& error) {
		std::cerr << error.what() << std::endl;
		MessageBoxA(nullptr, error.what(), "Startup error", MB_OK | MB_ICONERROR);
		return 1;
	}

	return 0;
}
