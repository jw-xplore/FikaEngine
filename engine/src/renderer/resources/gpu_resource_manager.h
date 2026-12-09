#pragma once
#define GLFW_INCLUDE_NONE

#include <map>
#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

namespace FikaEngine
{
	class MeshResource;
	class TextureResource;
	class ShaderResource;

	//------------------------------------------------------------------------------
	// Mesh resource
	//------------------------------------------------------------------------------

	class MeshResource
	{
	public:
		std::string sourcePath;
		std::string tag;
		GLuint VOA; // Vertex object array
		GLuint VBO; // Vertex Buffer Object
		GLuint EBO; // Element Buffer Object
		int indicesCount;

		MeshResource();
		MeshResource(const MeshResource& meshRes);
		~MeshResource();

		void cleanup();
	};

	//------------------------------------------------------------------------------
	// Shader resource
	//------------------------------------------------------------------------------

	class ShaderResource
	{
	public:
		std::string tag;
		GLchar* vertexBuffer;
		GLchar* fragmentBuffer;

		const char* lastVpath;
		const char* lastFpath;

		GLuint program = 0;
		GLuint vertexShader = 0;
		GLuint pixelShader = 0;

		std::string compilerLog;

		ShaderResource();
		ShaderResource(const ShaderResource& shaderRes);
		ShaderResource(const char* vpath, const char* fpath);
		~ShaderResource();

		void loadShader(const char* path, GLchar*& buffer);
		void loadShaders(const char* vpath, const char* fpath);
		ShaderResource& compile();
		void reload();
		void use();

		void setUniform(const GLchar* name, glm::mat4 value)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniformMatrix4fv(location, 1, GL_FALSE, (GLfloat*)&value);
		}

		void setUniformMat3(const GLchar* name, glm::mat3 value)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniformMatrix3fv(location, 1, GL_FALSE, (GLfloat*)&value);
		}

		void setUniform(const GLchar* name, glm::vec4 value)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniform4fv(location, 1, (GLfloat*)&value);
		}

		void setUniform(const GLchar* name, glm::vec3 value)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniform3fv(location, 1, (GLfloat*)&value);
		}

		void setUniform(const GLchar* name, glm::vec2 value)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniform2fv(location, 1, (GLfloat*)&value);
		}

		void setUniform(const GLchar* name, float value)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniform1fv(location, 1, (GLfloat*)&value);
		}

		void setUniform(const GLchar* name, void* value, int size)
		{
			unsigned int location = glGetUniformLocation(program, name);
			glUniform3fv(location, size, (GLfloat*)&value);
		}
	};

	//------------------------------------------------------------------------------
	// Texture resource
	//------------------------------------------------------------------------------

	class TextureResource
	{
	public:
		std::string sourcePath = "";
		std::string tag = "";
		unsigned int texture = 0;

		TextureResource();
		~TextureResource();

		void loadTexture(const char* path);
		void activateTexture(unsigned int* texture);
	};

	//------------------------------------------------------------------------------
	// Resource manager
	//------------------------------------------------------------------------------

	class GPUResourceManager
	{
	private:
		// TODO: Change into pool allocators
		std::vector<MeshResource> meshes;
		std::vector<TextureResource> textures;
		std::vector<ShaderResource> shaders;

		std::map<std::string, int> meshHandles;
		std::map<std::string, int> textureHandles;
		std::map<std::string, int> shaderHandles;

		std::map<std::string, MeshResource*> loadedMeshes;
		std::map<std::string, TextureResource*> loadedTextures;
		std::map<std::string, ShaderResource*> loadedShaders;

	public:
		static const std::string MESH_QUAD;
		static const std::string MESH_RECTANGLE;
		static const std::string MESH_CUBE;
		static const std::string MESH_SPHERE;
		static const std::string MESH_CYLINDER;

		static const std::string SHADER_BASIC;
		static const std::string SHADER_BASIC_UI;

		GPUResourceManager() {}

		MeshResource* loadMesh(const char* path, const char* tag);
		TextureResource* loadTexture(const char* path, const char* tag);

		MeshResource* reserveMesh(std::string name);
		TextureResource& reseveTexture(std::string name);
		int storeShader(std::string name, ShaderResource& shader);

		int meshHandle(std::string name);
		int textureHandle(std::string name);
		int shaderHandle(std::string name);

		MeshResource* getMesh(int handle);
		MeshResource* getMesh(std::string handle);
		TextureResource* getTexture(int handle);
		TextureResource* getTexture(std::string handle);
		ShaderResource* getShader(int handle);
		ShaderResource* getShader(std::string handle);

		static std::string fileExtension(std::string path);

		void init();
		void reloadShaders();
		void debugPrint();
	};
} // namespace FikaEngine
