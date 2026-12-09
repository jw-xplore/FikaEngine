#include "gpu_resource_manager.h"
#include <iostream>
#include <fstream>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "renderer/resources/mesh_builder.h"
#include <cstring>

#if defined(_WIN32)
	// Windows
	#include <windows.h>
#elif defined(__linux__)
	// Linux
#else 

#endif

namespace FikaEngine
{
	//------------------------------------------------------------------------------
	// Mesh resource
	//------------------------------------------------------------------------------

	MeshResource::MeshResource()
	{
	}

	MeshResource::MeshResource(const MeshResource& meshRes)
	{
		VOA = meshRes.VOA;
		VBO = meshRes.VBO;
		EBO = meshRes.EBO;
		indicesCount = meshRes.indicesCount;
	}

	MeshResource::~MeshResource()
	{
		cleanup();
	}

	void MeshResource::cleanup()
	{
		glDeleteBuffers(1, &VBO);
		glDeleteBuffers(1, &EBO);
		glDeleteVertexArrays(1, &VOA);
	}

	//------------------------------------------------------------------------------
	// Shader resource
	//------------------------------------------------------------------------------

	#define STRING_BUFFER_SIZE 8192

	ShaderResource::ShaderResource()
	{
	}

	ShaderResource::ShaderResource(const ShaderResource& shaderRes)
	{
		vertexBuffer = shaderRes.vertexBuffer;
		fragmentBuffer = shaderRes.fragmentBuffer;

		lastVpath = shaderRes.lastVpath;
		lastFpath = shaderRes.lastFpath;

		program = shaderRes.program;
		vertexShader = shaderRes.vertexShader;
		pixelShader = shaderRes.pixelShader;

		compilerLog = shaderRes.compilerLog;
	}

	ShaderResource::ShaderResource(const char* vpath, const char* fpath)
	{
		loadShaders(vpath, fpath);
		compile();
	}

	ShaderResource::~ShaderResource()
	{
	}

	void ShaderResource::loadShader(const char* path, GLchar*& buffer)
	{
		std::string fileData;

		// Read file
		try
		{
			std::fstream file(path);

			// Not found
			if (file.fail())
			{
				std::cout << "Shader file: '" << path << "' not found! \n";
				return;
			}

			// Read
			std::string line;
			while (std::getline(file, line))
			{
				fileData += line + "\n";
			}
		}
		catch (std::ifstream::failure e)
		{
			std::cout << "Failed to load shader: " << path << "\n";
		}

		// Setup buffer
		buffer = new GLchar[STRING_BUFFER_SIZE];
		std::strncpy(buffer, fileData.c_str(), STRING_BUFFER_SIZE);
	}

	void ShaderResource::loadShaders(const char* vpath, const char* fpath)
	{
		lastVpath = vpath;
		lastFpath = fpath;

		loadShader(vpath, vertexBuffer);
		loadShader(fpath, fragmentBuffer);
	}

	ShaderResource& ShaderResource::compile()
	{
		// check if shader already exists
		if (this->program)
		{
			glDeleteProgram(this->program);
			this->program = 0;
		}
		if (this->vertexShader)
		{
			glDeleteShader(this->vertexShader);
			this->vertexShader = 0;
		}
		if (this->pixelShader)
		{
			glDeleteShader(this->pixelShader);
			this->pixelShader = 0;
		}

		this->compilerLog.clear();

		// setup vertex shader
		this->vertexShader = glCreateShader(GL_VERTEX_SHADER);
		GLint length = static_cast<GLint>(std::strlen(this->vertexBuffer));
		glShaderSource(this->vertexShader, 1, &this->vertexBuffer, &length);
		glCompileShader(this->vertexShader);

		// get error log
		GLint shaderLogSize;
		glGetShaderiv(this->vertexShader, GL_INFO_LOG_LENGTH, &shaderLogSize);
		if (shaderLogSize > 0)
		{
			GLchar* buf = new GLchar[shaderLogSize];
			glGetShaderInfoLog(this->vertexShader, shaderLogSize, NULL, buf);
			this->compilerLog.append(buf);
			printf("[VERTEX SHADER COMPILE ERROR]: %s", buf);
			delete[] buf;
		}

		// setup pixel shader
		this->pixelShader = glCreateShader(GL_FRAGMENT_SHADER);
		length = static_cast<GLint>(std::strlen(this->fragmentBuffer));
		glShaderSource(this->pixelShader, 1, &this->fragmentBuffer, &length);
		glCompileShader(this->pixelShader);

		// get error log
		shaderLogSize;
		glGetShaderiv(this->pixelShader, GL_INFO_LOG_LENGTH, &shaderLogSize);
		if (shaderLogSize > 0)
		{
			GLchar* buf = new GLchar[shaderLogSize];
			glGetShaderInfoLog(this->pixelShader, shaderLogSize, NULL, buf);
			this->compilerLog.append(buf);
			printf("[PIXEL SHADER COMPILE ERROR]: %s", buf);
			delete[] buf;
		}

		// create a program object
		this->program = glCreateProgram();
		glAttachShader(this->program, this->vertexShader);
		glAttachShader(this->program, this->pixelShader);
		glLinkProgram(this->program);
		glGetProgramiv(this->program, GL_INFO_LOG_LENGTH, &shaderLogSize);
		if (shaderLogSize > 0)
		{
			GLchar* buf = new GLchar[shaderLogSize];
			glGetProgramInfoLog(this->program, shaderLogSize, NULL, buf);
			this->compilerLog.append(buf);
			printf("[PROGRAM LINK ERROR]: %s", buf);
			delete[] buf;
		}

		delete vertexBuffer;
		delete fragmentBuffer;

		return *this;
	}

	void ShaderResource::reload()
	{
		loadShaders(lastVpath, lastFpath);
		compile();
	}

	void ShaderResource::use()
	{
		glUseProgram(program);
	}

	//------------------------------------------------------------------------------
	// Texture resource
	//------------------------------------------------------------------------------

	TextureResource::TextureResource()
	{

	}

	TextureResource::~TextureResource()
	{
		glDeleteTextures(1, &texture);
	}

	void TextureResource::loadTexture(const char* path)
	{
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		// Bind
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);

		// set the texture wrapping/filtering options (on the currently bound texture object)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		// Load
		int width, height, channels;

		stbi_set_flip_vertically_on_load(true);
		unsigned char* image = stbi_load(path, &width, &height, &channels, 0);
		if (image)
		{
			if (channels == 4)
			{
				glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
			}
			else if (channels == 3)
			{
				glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
			}

			glGenerateMipmap(GL_TEXTURE_2D);
		}
		else
		{
			// Debug
#if defined(_WIN32)
			char pBuf[256];
			size_t len = sizeof(pBuf);
			GetCurrentDirectoryA(len, pBuf);

			std::cout << "Texture not loaded: " << pBuf << " + /" << path << "\n";
			std::cout << "Reason: " << stbi_failure_reason() << "\n";
#endif
		}

		// Cleanup
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void TextureResource::activateTexture(unsigned int* texture)
	{
		glBindTexture(GL_TEXTURE_2D, *texture);
	}

	//------------------------------------------------------------------------------
	// Resource manager
	//------------------------------------------------------------------------------

	const std::string GPUResourceManager::MESH_QUAD = "quad";
	const std::string GPUResourceManager::MESH_RECTANGLE = "rectangle";
	const std::string GPUResourceManager::MESH_CUBE = "cube";
	const std::string GPUResourceManager::MESH_SPHERE = "sphere";
	const std::string GPUResourceManager::MESH_CYLINDER = "cylinder";

	const std::string GPUResourceManager::SHADER_BASIC = "basic";
	const std::string GPUResourceManager::SHADER_BASIC_UI = "basicUI";

	MeshResource* GPUResourceManager::loadMesh(const char* path, const char* tag)
	{
		if (loadedMeshes.find(path) != loadedMeshes.end())
		{
			return loadedMeshes[path];
		}

		meshes.push_back(MeshResource());
		int id = meshes.size() - 1;
		MeshResource* mesh = &meshes[id];

		// Load
		MeshBuilder().loadMesh(path).build(*mesh);
		loadedMeshes[path] = mesh;
		meshHandles[tag] = id;
		mesh->sourcePath = path;
		mesh->tag = tag;

		return mesh;
	}

	TextureResource* GPUResourceManager::loadTexture(const char* path, const char* tag)
	{
		if (loadedTextures.find(path) != loadedTextures.end())
		{
			return loadedTextures[path];
		}

		textures.push_back(TextureResource());
		int id = textures.size() - 1;
		TextureResource& texture = textures[id];

		// Load
		texture.loadTexture(path);
		loadedTextures[path] = &texture;
		textureHandles[tag] = id;
		texture.sourcePath = path;
		texture.tag = tag;

		return &texture;
	}

	MeshResource* GPUResourceManager::reserveMesh(std::string name)
	{
		meshes.push_back(MeshResource());
		int id = meshes.size() - 1;
		meshHandles[name] = id;
		meshes[id].tag = name;

		return &meshes[id];
	}

	TextureResource& GPUResourceManager::reseveTexture(std::string name)
	{
		textures.push_back(TextureResource());
		int id = textures.size() - 1;
		textureHandles[name] = id;
		textures[id].tag = name;

		return textures[id];
	}

	int GPUResourceManager::storeShader(std::string name, ShaderResource& shader)
	{
		shaders.push_back(shader);
		int id = shaders.size() - 1;
		shaderHandles[name] = id;
		shaders[id].tag = name;

		return id;
	}

	int GPUResourceManager::meshHandle(std::string name)
	{
		if (!meshHandles.contains(name))
			return -1;

		return meshHandles[name];
	}

	int GPUResourceManager::textureHandle(std::string name)
	{
		if (!textureHandles.contains(name))
			return -1;

		return textureHandles[name];
	}

	int GPUResourceManager::shaderHandle(std::string name)
	{
		if (!shaderHandles.contains(name))
			return -1;

		return shaderHandles[name];
	}

	MeshResource* GPUResourceManager::getMesh(int handle)
	{
		return &meshes[handle];
	}

	MeshResource* GPUResourceManager::getMesh(std::string handle)
	{
		int id = meshHandle(handle);
		if (id == -1)
		{
			return nullptr;
		}

		return &meshes[id];
	}

	TextureResource* GPUResourceManager::getTexture(int handle)
	{
		return &textures[handle];
	}

	TextureResource* GPUResourceManager::getTexture(std::string handle)
	{
		int id = textureHandle(handle);
		if (id == -1)
		{
			return nullptr;
		}

		return &textures[id];
	}

	ShaderResource* GPUResourceManager::getShader(int handle)
	{
		return &shaders[handle];
	}

	ShaderResource* GPUResourceManager::getShader(std::string handle)
	{
		int id = shaderHandle(handle);
		if (id == -1)
		{
			return nullptr;
		}

		return &shaders[id];
	}

	void GPUResourceManager::init()
	{
		// TODO: Add safety for resources changing address due to pushing over reserved count
		meshes.reserve(128);
		textures.reserve(128);
		shaders.reserve(128);
	}

	void GPUResourceManager::reloadShaders()
	{
		for (auto shader : shaders)
		{
			shader.reload();
		}
	}

	void GPUResourceManager::debugPrint()
	{
		std::cout << "Meshes: " << &meshes[0] << "\n";
	}

	std::string GPUResourceManager::fileExtension(std::string path)
	{
		int dotPos = path.find_last_of('.', path.size());
		std::string extension = "";

		for (size_t i = dotPos + 1; i < path.size(); i++)
		{
			extension += path[i];
		}

		return extension;
	}

} // namespace FikaEngine
