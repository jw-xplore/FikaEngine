#include "mesh_instance.h"
#include "gpu_resource_manager.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

namespace FikaEngine
{
	MeshInstance::MeshInstance()
	{

	}

	MeshInstance::MeshInstance(MeshResource& meshRes, ShaderResource& shader, TextureResource* texture, glm::mat4* transform)
	{
		this->mesh = &meshRes;
		this->shader = &shader;
		this->texture = texture;
		this->transform = transform;
	}

	// Draw - Render
	void MeshInstance::draw(glm::mat4 mvp)
	{
		if (!visible)
			return;

		glm::mat4 tr = glm::mat4(*transform);
		tr = glm::scale(tr, customScale);

		if (ignoreDepth)
		{
			glDisable(GL_DEPTH_TEST);
		}

		shader->use();
		shader->setUniform("transform", tr);
		shader->setUniform("MVP", mvp);
		shader->setUniform("textureScale", textureScale);
		shader->setUniform("textureUVOffset", textureOffset);

		// VOA
		glBindVertexArray(mesh->VOA);

		// Texture
		float useTexture = 0;
		if (texture)
		{
			useTexture = 1;

			if (texture->texture)
			{
				glBindTexture(GL_TEXTURE_2D, texture->texture);
			}

			//shader->setUniform("textureSampler", GL_TEXTURE_2D);
		}

		shader->setUniform("useTexture", useTexture);

		// This cause segfault if mesh is provided
		//std::cout << "-----searching for segfault: " << mesh->indicesCount << "\n";
		glDrawElements(GL_TRIANGLES, mesh->indicesCount, GL_UNSIGNED_INT, 0);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindVertexArray(0);

		if (ignoreDepth)
		{
			glEnable(GL_DEPTH_TEST);
		}
	}
} // namespace FikaEngine
