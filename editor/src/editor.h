#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include "core/filemanagement/json.h"
#include "core/game_resource_manager.h"
#include "editor_camera.h"
#include "renderer/resources/mesh_instance.h"
#include "gui/editor_gui.h"
#include "data/editor_entity.h"

using namespace FikaEngine;

namespace FikaEditor
{
	struct ProjectMetaData
	{
		std::string name;
		std::string sourcePath;
	};

	class Editor
	{
	private:
		char workingDirectory[256] = "C:/Projects/Prog/FikaEngine/bin/projects/beaten";
		char executable[256] = "beaten.exe";
		char levelName[256] = "testLevel.json";
		//char activePrefabPath[256] = "C:/Projects/Prog/FikaEngine/build/projects/testgame/Debug/assets/prefabs/wall.json";

		Prefab* activePrefab = nullptr;
		std::vector<Prefab*> projectPrefabs;
		bool projectLoaded = false;
		ProjectMetaData metaData;

		MeshInstance* placingCube = nullptr;
		std::map<Entity*, EditorEntity> entitiesData;
		glm::mat4 placingTransform = glm::mat4(1.95);
		EditorCamera editorCamera;

		EditorGUI editorGUI;
		Entity* selectedEntity = nullptr;
		bool cursorInsideGui = false;

	public:
		Editor();

		void init();
		void update(float dt);

		bool loadProject();
		void loadProjectPrefabs();
		void loadPrefab(Prefab& prefabToLoad);
		bool loadLevel(const char* path);
		void saveLevel(const char* path);
		nlohmann::json serializeEditorEntities();
		void runGame();
		void debugUI(GLFWwindow* window);

		glm::vec3 positionFromScreenSpace();
		glm::vec3 screenToWorldGround(const glm::vec2 mouse, const glm::vec2 screenSize, const glm::mat4& view, const glm::mat4& projection);
		Entity* placeObject(Prefab& prefab, Transform*& outTransform, nlohmann::json prefabOverride = nullptr);
		nlohmann::json meshJsonFromPrefab(Prefab& prefab);
		EditorEntity& getEditorEntity(Entity& entity);

		void selectPrefab();
		int selectValidPrefab(int index);
	};
}