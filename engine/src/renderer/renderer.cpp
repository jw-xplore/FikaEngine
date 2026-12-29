#include "renderer.h"
#include "core/fika_servers.h"
#include "resources/gpu_resource_manager.h"
#include "resources/mesh_builder.h"
#include "resources/mesh_instance.h"
#include <iostream>

namespace FikaEngine
{
	Renderer::Renderer()
	{

	}

	Renderer::~Renderer()
	{

	}

	void Renderer::init()
	{
		// Lines shader
		FikaServers* systems = FikaServers::getInstance();
		GPUResourceManager& gResMngr = systems->getGPUResourceManager();

		const char* lineShaderVert = "assets/common/shaders/line.vert";
		const char* lineShaderFrag = "assets/common/shaders/line.frag";

#if defined(__linux__)
		lineShaderVert = "assets/common/shaders/v3es/line.vert";
		lineShaderFrag = "assets/common/shaders/v3es/line.frag";
#endif

		ShaderResource shader = ShaderResource(lineShaderVert, lineShaderFrag);
		int shaderID = gResMngr.storeShader("Line", shader);

		linesData.shader = gResMngr.getShader(shaderID);

		// Setup lines buffer
		linesData.vertices.reserve(linesData.lines.getSize() * 2);

		glGenVertexArrays(1, &linesData.vao);
		glGenBuffers(1, &linesData.vbo);

		glBindVertexArray(linesData.vao);
		glBindBuffer(GL_ARRAY_BUFFER, linesData.vbo);
		glBufferData(GL_ARRAY_BUFFER, linesData.lines.getSize() * sizeof(LineVertex), nullptr, GL_DYNAMIC_DRAW);

		// pos
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*)offsetof(LineVertex, position));
		// color
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*)offsetof(LineVertex, color));

		glBindVertexArray(0);
	}

	void Renderer::clear()
	{
		meshes.deallocate();

		for (size_t i = 0; i < canvases.getUsedAmount(); i++)
		{
			canvases[i].clear();
		}

		canvases.deallocate();
		linesData.lines.deallocate();
	}

	void Renderer::render(glm::mat4 mvp)
	{
		if (!enableRendering)
		{
			linesData.lines.deallocate();
			return;
		}

		// Meshes
		for (size_t i = 0; i < meshes.getUsedAmount(); i++)
		{
			MeshInstance mesh = meshes[i];
			mesh.draw(mvp);
		}

		renderLines(mvp);
		renderUI();
	}

	void Renderer::renderLines(glm::mat4 mvp)
	{
		linesData.vertices.clear();

		for (size_t i = 0; i < linesData.lines.getUsedAmount(); i++)
		{
			Line& line = linesData.lines[i];
			linesData.vertices.push_back({ line.a.position, line.a.color });
			linesData.vertices.push_back({ line.b.position, line.b.color });
		}

		// upload only used vertices
		glBindBuffer(GL_ARRAY_BUFFER, linesData.vbo);
		glBufferSubData(GL_ARRAY_BUFFER, 0, linesData.vertices.size() * sizeof(LineVertex), linesData.vertices.data());

		linesData.shader->use();
		linesData.shader->setUniform("MVP", mvp);

		glBindVertexArray(linesData.vao);
		glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(linesData.vertices.size()));
		glBindVertexArray(0);
		glLineWidth(2);

		linesData.lines.deallocate();
	}

	void Renderer::renderUI()
	{
		for (size_t i = 0; i < canvases.getUsedAmount(); i++)
		{
			canvases[i].render(i);
		}
	}

	MeshInstance* Renderer::addMeshInstance(glm::mat4* transform, MeshResource& meshRes, ShaderResource& shader, TextureResource* texture)
	{
		MeshInstance* mesh = meshes.allocate();

		//std::cout << "meshRes" << meshRes->VOA << "&meshRes" << &meshRes.VOA << "\n";
		mesh->setMesh(&meshRes);
		mesh->setTexture(texture);
		mesh->setShader(&shader);
		mesh->setTransform(transform);

		return mesh;
	}

	void Renderer::removeMeshIntance(MeshInstance& instance)
	{
		meshes.remove(&instance);
	}

	Canvas& Renderer::addCanvas()
	{
		return *canvases.allocate();
	}

	bool Renderer::removeCanvas(Canvas& canvas)
	{
		canvas.clear();
		canvases.remove(&canvas);
		return true;
	}

	Line* Renderer::addLine(Line line)
	{
		Line* l = linesData.lines.allocate();
		l->a = line.a;
		l->b = line.b;

		return l;
	}

} // namespace FikaEngine
