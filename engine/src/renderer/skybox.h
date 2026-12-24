#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include "glm/glm.hpp"
#include "renderer/resources/gpu_resource_manager.h"

namespace FikaEngine
{
	class Skybox
	{
	private:
		GLuint skyboxVAO;
		GLuint skyboxVBO;
		ShaderResource shader;

		glm::vec4 colorA = glm::vec4(0.0, 0.2, 0.9, 1.0);
		glm::vec4 colorB = glm::vec4(1.0, 1.0, 1.0, 1.0);

	public:
		void init();
		void render(glm::mat4 viewMatrix, glm::mat4 projectionMatrix);
		void setColors(glm::vec4 colorA, glm::vec4 colorB) { this->colorA = colorA; this->colorB = colorB; }
	};
}