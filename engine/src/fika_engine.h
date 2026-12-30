#pragma once
#include <functional>

/** FikaEngine
* This header gives access to full functionality of the engine.
*/

/*
Includes
*/

// Core
#include "core/fika_servers.h"
#include "core/filemanagement/json.h"
#include "core/game_resource_manager.h"
#include "core/pool_allocator.h"
#include "core/filemanagement/file_manager.h"

#include "dev/fika_dev.h"
#include "dev/debug_console.h"

// ECS
#include "core/ecs/ecs_manager.h"
#include "core/ecs/component.h"
#include "core/ecs/entity.h"
#include "core/ecs/component_updater.h"

// Render
#include "renderer/renderer.h"
#include "renderer/resources/gpu_resource_manager.h"
#include "renderer/resources/mesh_instance.h"
#include "renderer/resources/mesh_builder.h"
#include "renderer/camera/camera_manager.h"
#include "renderer/camera/camera.h"
#include "renderer/ui/ui_widgets.h"
#include "renderer/skybox.h"

// Physics
#include "physics/physics.h"
#include "physics/collisions.h"

// Plaftorm
#include "platform/window.h"
#include "platform/inputs/input_devices.h"
#include "platform/inputs/input_manager.h"
//#include "platform/inputs/input_mapping.h"

// Audio
#include "audio/audio_manager.h"

// External
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include "../imgui/imgui.h"
#include "../imgui/imgui_impl_glfw.h"
#include "../imgui/imgui_impl_opengl3.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

// Components
#include "components/transform_component.h"
#include "components/mesh_component.h"
#include "components/rigidbody_component.h"
#include "components/spritesheet_component.h"

/*
Engine
*/

namespace FikaEngine
{
	class Game
	{
	public:
		/**
		 * @brief Create window, initialize engine and run game loop.
		 * @param startFnc Function for setting up custom project. Is called right before first game loop update.
		 * @param updateFnc Function for custom update. Is called every frame before render.
		 */
		void run();
		void setup(void (*initFnc)(), void (*preUpdateFnc)(float) = nullptr, void (*postUpdateFnc)(float) = nullptr);
		float getDeltaTime();

	private:
		Skybox skybox;
		float deltaTime = 1;

		// Functions
		void (*initFnc)() = nullptr;
		void (*preUpdateFnc)(float) = nullptr;
		void (*postUpdateFnc)(float) = nullptr;

		// Settings
		bool enableVSync = true;

		void setup();
		void debugUI(GLFWwindow* window);
	};
}