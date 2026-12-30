#include "mesh_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"
#include "core/transform.h"
#include "renderer/renderer.h"
#include <cassert>
#include "renderer/resources/gpu_resource_manager.h"
#include <string>

namespace FikaEngine
{
	const unsigned int MeshComponent::componentId;

	//-------------------------------------------------------
	// Component
	//-------------------------------------------------------

	void MeshComponent::start()
	{
		transform = FikaServers::getECSManager().findEntityTransform(*owner);
		assert(transform);
	}

	void MeshComponent::update(float dt)
	{

	}

	void MeshComponent::onRemove()
	{
		if (instance != nullptr)
		{
			FikaServers::getMainRenderer().removeMeshIntance(*instance);
		}
	}

	nlohmann::json MeshComponent::serialize()
	{
		nlohmann::json js = nlohmann::json::object();
		js["id"] = componentId;

		std::string meshTag = "";
		std::string meshSourcePath = "";
		std::string textureTag = "";
		std::string textureSourcePath = "";
		std::string shaderTag = "";
		std::string shaderVPath = "";
		std::string shaderFPath = "";

		if (instance)
		{
			if (instance->getMesh())
			{
				meshTag = instance->getMesh()->tag;
				meshSourcePath = instance->getMesh()->sourcePath;
			}

			if (instance->getTexture())
			{
				textureTag = instance->getTexture()->tag;
				textureSourcePath = instance->getTexture()->sourcePath;
			}

			if (instance->gettShader())
			{
				shaderTag = instance->gettShader()->tag;
				shaderVPath = instance->gettShader()->lastVpath;
				shaderFPath = instance->gettShader()->lastFpath;
			}
		}

		js["meshTag"] = meshTag;
		js["meshPath"] = meshSourcePath;
		js["textureTag"] = textureTag;
		js["texturePath"] = textureSourcePath;
		js["shaderTag"] = shaderTag;
		js["shaderVPath"] = shaderVPath;
		js["shaderFPath"] = shaderFPath;

		return js;
	}

	void MeshComponent::deserialize(nlohmann::json js)
	{
		GPUResourceManager& gpuResMngr = FikaServers::getGPUResourceManager();

		// Mesh
		std::string meshTag = js["meshTag"];
		MeshResource* mesh = gpuResMngr.getMesh(meshTag);

		if (!mesh)
		{
			std::string meshPath = js["meshPath"];
			gpuResMngr.loadMesh(meshPath.c_str(), meshTag.c_str());
			mesh = gpuResMngr.getMesh(meshTag);
		}

		// Texture
		std::string texTag = js["textureTag"];
		TextureResource* texture = gpuResMngr.getTexture(texTag);

		if (!texture)
		{
			std::string textPath = js["texturePath"];
			gpuResMngr.loadTexture(textPath.c_str(), texTag.c_str());
			texture = gpuResMngr.getTexture(texTag);
		}

		// Shader
		std::string shaderTag = js["shaderTag"];
		ShaderResource* shader = gpuResMngr.getShader(shaderTag);

		/*
		if (!shader)
		{
			std::string shaderVPath = js["shaderVPath"];
			std::string shaderFPath = js["shaderFPath"];
			// TODO: Shader load
		}
		*/

		setup(*mesh, *shader, texture);
		//setTexture(texture);
	}

	void MeshComponent::setup(MeshResource& meshRes, ShaderResource& shader, TextureResource* texture)
	{
		instance = FikaServers::getMainRenderer().addMeshInstance(&transform->getGlobalTransform(), meshRes, shader, texture);
	}

	//-------------------------------------------------------
	// System
	//-------------------------------------------------------

	MeshComponentUpdater::MeshComponentUpdater()
	{
	}

	void MeshComponentUpdater::init(size_t poolSize)
	{
		MeshComponentUpdater* updater = new MeshComponentUpdater();
		updater->components.init("Mesh Components", poolSize);
		updater->targetComponentId = MeshComponent::componentId;

		FikaServers::getECSManager().registerUpdaters(updater);
	}

	void MeshComponentUpdater::update(float dt)
	{
		int size = components.getUsedAmount();

		for (size_t i = 0; i < size; i++)
		{
			components[i].update(dt);
		}
	}

	ECSComponent* MeshComponentUpdater::addComponent()
	{
		return components.allocate();
	}

	void MeshComponentUpdater::removeComponent(ECSComponent& component)
	{
		MeshComponent* casted = static_cast<MeshComponent*>(&component);
		assert(casted != nullptr);
		components.remove(casted);
	}

	void MeshComponentUpdater::clear()
	{
		entityOwnedComponents.clear();
		components.deallocate();
	}

	ECSComponent* MeshComponentUpdater::getComponentById(int id)
	{
		return &components[id];
	}

} // namespace FikaEngine
