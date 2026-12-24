#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <glm/glm.hpp>
#include <memory>
#include "core/pool_allocator.h"
#include "ui/canvas.h"

namespace FikaEngine
{
	class MeshResource;
	class ShaderResource;
	class MeshInstance;
	class TextureResource;

	struct LineVertex
	{
		glm::vec3 position = glm::vec3(0.0f);
		glm::vec3 color = glm::vec3(1.0f);
	};

	struct Line
	{
		LineVertex a;
		LineVertex b;

		Line() {}

		Line(glm::vec3 posA, glm::vec3 posB, glm::vec3 color)
		{
			a.position = posA;
			b.position = posB;
			a.color = color;
			b.color = color;
		}

		Line(glm::vec3 posA, glm::vec3 posB, glm::vec3 colorA, glm::vec3 colorB)
		{
			a.position = posA;
			b.position = posB;
			a.color = colorA;
			b.color = colorB;
		}
	};

	struct LinesRenderData
	{
		PoolAllocator<Line> lines = PoolAllocator<Line>("Lines");
		std::vector<LineVertex> vertices;

		ShaderResource* shader;
		GLuint vao = 0;
		GLuint vbo = 0;
	};

	class Renderer
	{
	private:
		bool enableRendering = true;
		PoolAllocator<MeshInstance> meshes = PoolAllocator<MeshInstance>("Meshes");
		PoolAllocator<Canvas> canvases = PoolAllocator<Canvas>("Canvases", 16);
		LinesRenderData linesData;

	public:
		Renderer();
		~Renderer();

		void init();
		void clear();

		/**
		 * @brief Render all mesh instances in list withing given projection.
		 * @param mvp Model view projection. Camera view matrix.
		 */
		void render(glm::mat4 mvp);
		void renderLines(glm::mat4 mvp);
		void renderUI();

		/**
		 * @brief Create new mesh instance into render pool. Mesh instance will be automatically rendered each frame.
		 * @param meshRes Model mesh used for the instance.
		 * @param shader Shader used for the instance
		 * @return New created mesh instanced
		 */
		MeshInstance* addMeshInstance(glm::mat4* transform, MeshResource& meshRes, ShaderResource& shader, TextureResource* texture = nullptr);
		void removeMeshIntance(MeshInstance& instance);

		Canvas& addCanvas();
		bool removeCanvas(Canvas& canvas);

		Line* addLine(Line line);

		void setEnableRendering(bool enable) { enableRendering = enable; }
		bool getEnableRendering() { return enableRendering; }
	};
} // namespace FikaEngine
