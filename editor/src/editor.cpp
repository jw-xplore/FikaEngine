#include "editor.h"
#include <fstream>
#include <iostream>
#include <windows.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "core/fika_servers.h"
#include "platform/inputs/input_devices.h"
#include "platform/inputs/input_manager.h"
#include "glm/ext/matrix_projection.hpp"
#include <limits>
#include "core/filemanagement/file_manager.h"

#include "fika_engine.h"

namespace FikaEditor
{
    Editor::Editor()
    {

    }

    void Editor::debugUI(GLFWwindow* window)
    {
        // TODO: Cleanup and make into general purpose
        ImGuiIO& io = ImGui::GetIO();
        int fb_w = 0, fb_h = 0;
        glfwGetFramebufferSize(window, &fb_w, &fb_h);
        if (fb_w > 0 && fb_h > 0) {
            io.DisplaySize = ImVec2(static_cast<float>(fb_w), static_cast<float>(fb_h));

            int win_w = 0, win_h = 0;
            glfwGetWindowSize(window, &win_w, &win_h);
            io.DisplayFramebufferScale = ImVec2(
                win_w > 0 ? static_cast<float>(fb_w) / static_cast<float>(win_w) : 1.0f,
                win_h > 0 ? static_cast<float>(fb_h) / static_cast<float>(win_h) : 1.0f
            );
        }

        cursorInsideGui = false;

        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(400, 300));

        ImGui::Begin("Fika Editor");
        ImGui::InputText("Binaries folder", workingDirectory, 256);

        // Load project
        if (ImGui::Button("Load project"))
        {
            loadProject();
        }

        if (projectLoaded)
        {
            ImGui::Text(("Project " + metaData.name).c_str());
            ImGui::InputText("Executable", executable, 256);

            // Save level
            ImGui::InputText("Level path", levelName, 256);

            if (ImGui::Button("Save"))
            {
                std::string levelPathBinary = std::string(workingDirectory) + "/assets/levels/" + levelName;
                saveLevel(levelPathBinary.c_str());
            }

            // Load level
            if (ImGui::Button("Load level"))
            {
                std::string levelPathBinary = workingDirectory;
                levelPathBinary += "/assets/levels/";
                levelPathBinary += levelName;

                loadLevel(levelPathBinary.c_str());
            }

            // Run game
            if (ImGui::Button("Run"))
            {
                runGame();
            }

            // Show loaded prefabs
            ImGui::Text("Prefabs: ");
            int i = 1;

            for (Prefab*& prefab : projectPrefabs)
            {
                std::string selectedStr = "";
                if (activePrefab == prefab)
                    selectedStr = " (SELECTED)";

                ImGui::Text(("  " + std::to_string(i) + ". " + prefab->name + selectedStr).c_str());
                i++;
            }
        }

        if (ImGui::IsWindowHovered())
        {
            cursorInsideGui = true;
        }

        ImGui::End();


        // Entity list
        ImGui::SetNextWindowPos(ImVec2(20, 300), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(400, 300));

        ImGui::Begin("Entities");

        // Display selected entity
        std::string selectedEntityText = "Selected: ";
        if (selectedEntity != nullptr)
        {
            selectedEntityText += EditorGUI::entityDisplayName(*selectedEntity);
        }

        ImGui::Text(selectedEntityText.c_str());
        
        // Display entities
        PoolAllocator<Entity>& entities = FikaServers::getECSManager().getEntities();

        for (size_t i = 0; i < entities.getUsedAmount(); i++)
        {
            std::string displayName = EditorGUI::entityDisplayName(entities[i]);
            bool removed = false;

            // Remove entity on click
            if (ImGui::Button(displayName.c_str(), ImVec2(200, 0)))
            {
                selectedEntity = &entities[i];
            }

            // Button hover
            if (ImGui::IsItemHovered() && !removed)
            {
                placingCube->setVisible(true);
                glm::vec3 entityPos = FikaServers::getECSManager().findEntityTransform(entities[i])->getLocalPosition();
                placingTransform[3] = glm::vec4(entityPos.x, entityPos.y, entityPos.z, 1);
            }
        }

        if (ImGui::IsWindowHovered())
        {
            cursorInsideGui = true;
        }

        ImGui::End();

        // Entity inspector
        editorGUI.entityInspector(selectedEntity);
        if (!cursorInsideGui)
        {
            cursorInsideGui = editorGUI.getCursorHover();
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Entity interactions
        if (selectedEntity != nullptr)
        {
            // Esc
            if (FikaServers::getInputManager().isKeyPressed(Key::Escape))
            {
                selectedEntity = nullptr;
            }

            // Click away
            if (FikaServers::getInputManager().isMousePressed(Mouse::LeftButton) && !cursorInsideGui)
            {
                selectedEntity = nullptr;
            }

            // Delete
            if (FikaServers::getInputManager().isKeyPressed(Key::Delete))
            {
                entitiesData.erase(selectedEntity);
                FikaServers::getECSManager().removeEntity(*selectedEntity);
                selectedEntity = nullptr;
            }
        }
    }

    void Editor::init()
    {
        Camera* camera = FikaServers::getCameraManager().getMainCamera();
        Window* window = FikaServers::getWindow();
        editorCamera = EditorCamera(camera, window);

        GPUResourceManager& gResMgnr = FikaServers::getGPUResourceManager();
        placingCube = FikaServers::getDebugRenderer().addMeshInstance(&placingTransform, *gResMgnr.getMesh("cube"), *gResMgnr.getShader("basic"));
        placingCube->setIgnoreDepth(true);

        //loadProject();
        editorGUI.init(this);
    }

    void Editor::update(float dt)
    {
        // Camera
        editorCamera.update(dt);

        // UI
        selectPrefab();
        //debugUI(glfwGetCurrentContext());

        if (!projectLoaded)
            return;

        // Display placing cube
        //placingCube->setVisible(!cursorInsideGui);

        if (cursorInsideGui)
        {
            return;
        }

        glm::vec3 pos = positionFromScreenSpace();
        placingTransform[3] = glm::vec4(pos.x, pos.y, pos.z, 1);
        glm::translate(placingTransform, pos);

        // Placing
        if (FikaServers::getInputManager().isMousePressed(Mouse::LeftButton))
        {
            if (pos == glm::vec3(-1) || selectedEntity)
            {
                return;
            }

            Transform* placedTransform = nullptr;
            placeObject(*activePrefab, placedTransform);
            placedTransform->setLocalPosition(pos);
        }
    }

    bool Editor::loadProject()
    {
        loadProjectPrefabs();
        projectLoaded = true;

        return true;
    }

    void Editor::loadProjectPrefabs()
    {
        // Load prefabs
        std::string path = workingDirectory;
        path += "/assets/prefabs";

        FikaServers::getGameResourceManager().loadFolderPrefabs(path.c_str());
        projectPrefabs = FikaServers::getGameResourceManager().getLoadedPrefabsList();

        // Check success
        if (projectPrefabs.empty())
            return;

        // Load meshes
        for (size_t i = 0; i < projectPrefabs.size(); i++)
        {
            loadPrefab(*projectPrefabs[i]);
        }

        // Set first prefab
        activePrefab = projectPrefabs[0];
    }

    void Editor::loadPrefab(Prefab& prefabToLoad)
    {
        // Prefab data
        nlohmann::json meshCmpJson = meshJsonFromPrefab(prefabToLoad);
        std::cout << meshCmpJson;

        // Meshless
        if (meshCmpJson == "")
        {
            return;
        }

        // Meshes
        std::string meshPath = meshCmpJson["meshPath"];

        if (meshPath != "")
        {
            meshPath = std::string(workingDirectory) + "/" + meshPath;
            MeshResource* meshRes = FikaServers::getGPUResourceManager().reserveMesh(meshPath.c_str());
            MeshBuilder().loadMesh(meshPath.c_str()).build(*meshRes);
        }

        // Textures
        std::string texturePath = meshCmpJson["texturePath"];

        if (texturePath != "")
        {
            texturePath = std::string(workingDirectory) + "/" + texturePath;
            TextureResource* textureRes = FikaServers::getGPUResourceManager().loadTexture(texturePath.c_str(), texturePath.c_str());
        }

        // TODO: Shaders
    }

    bool Editor::loadLevel(const char* path)
    {
        nlohmann::json jsonRes;
        bool loaded = FileManager::loadJson(jsonRes, path);

        if (!loaded)
        {
            return false;
        }

        // Cleanup
        FikaServers::getECSManager().clearEntities();

        // Create entities
        nlohmann::json jsonEntities = jsonRes["entities"];

        for (auto& jsEnt : jsonEntities.items())
        {
            nlohmann::json value = jsEnt.value();
            std::string prefabPath = value["entity"]["prefab"];
            Prefab* prefab = FikaServers::getGameResourceManager().getLoadedPrefab(prefabPath);

            if (!prefab)
            {
                std::cout << "loadLevel - failed to place prefab: " << prefabPath << "\n";
                continue;
            }

            Transform* placedTransform = nullptr;
            glm::mat4 targetTransform = FikaServers::getECSManager().transformFromJsonEntity(value).getGlobalTransform();

            Entity* placedEntity = placeObject(*prefab, placedTransform, value);
            //FikaServers::getECSManager().o
            placedTransform->setGlobalTransform(targetTransform);
        }

        return true;
    }

    void Editor::saveLevel(const char* path)
    {
        nlohmann::json level = serializeEditorEntities();

        std::ofstream file(path);

        if (!file.is_open())
        {
            std::cout << "Can't serialize game objects as levels folder/file is not found \n";
            return;
        }

        file << std::setw(4) << level;
        file.close();
    }

    nlohmann::json Editor::serializeEditorEntities()
    {
        ECSManager& ecsMngr = FikaServers::getECSManager();
        PoolAllocator<Entity>& entities = ecsMngr.getEntities();
        size_t size = entities.getUsedAmount();
        nlohmann::json js = nlohmann::json::object();

        nlohmann::json jsonEntities = nlohmann::json::array();

        for (size_t i = 0; i < size; i++)
        {
            Entity& entity = entities[i];
            EditorEntity& editorEntity = entitiesData[&entity];

            //nlohmann::json jsonEntity = Entity::emptyEntityJson();
            nlohmann::json jsonEntity = editorEntity.entityToJson();

            std::string prefabPath = "";

            if (entity.getSourcePrefab())
            {
                // Use prefab
                Prefab* pref = entity.getSourcePrefab();
                prefabPath = pref->path;

                jsonEntity["entity"]["prefab"] = prefabPath;
                jsonEntity["entity"]["name"] = entity.getName();
            }
            else
            {
                // Serialize whole object
                // ...
            }

            // Setup transform
            Transform* transform = ecsMngr.findEntityTransform(entity);
            unsigned int transformId = ecsMngr.transformComponentIdFromJsonEntity(entity.getSourcePrefab()->data);

            if (transformId != 0)
            {
                nlohmann::json transformJson = nlohmann::json::object();
                transformJson["id"] = transformId;
                transformJson["transform"] = transform->serialize();
                jsonEntity["entity"]["components"].push_back(transformJson);
            }

            ecsMngr.overrideJsonEntityTransform(jsonEntity, transform->getGlobalTransform());
            jsonEntities.push_back(jsonEntity);
        }

        js["entities"] = jsonEntities;

        return js;
    }

	void Editor::runGame()
	{
        STARTUPINFOA startupInfo{};
        PROCESS_INFORMATION processInfo{};

        startupInfo.cb = sizeof(startupInfo);

        // The command line buffer must be writable.
        char commandLine[128];
        std::string project = workingDirectory;
        project += "/";
        project += executable;

        strcpy(commandLine, project.c_str());

        BOOL success = CreateProcessA(
            nullptr,          // Application name
            commandLine,      // Command line
            nullptr,          // Process security attributes
            nullptr,          // Thread security attributes
            FALSE,            // Inherit handles
            0,                // Creation flags
            nullptr,          // Environment
            workingDirectory,      // Working directory
            &startupInfo,
            &processInfo
        );

        if (!success) {
            std::cerr << "Failed to start program. Error: " << GetLastError() << '\n';
            return;
        }

        std::cout << "Program started.\n";

        // Optional: wait until the program exits
        // WaitForSingleObject(processInfo.hProcess, INFINITE);

        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);
	}

    glm::vec3 Editor::positionFromScreenSpace()
    {
        glm::vec2 mouse = FikaServers::getInputManager().mousePosition();
        glm::vec2 screen = FikaServers::getWindow()->getSize();
        glm::mat4 view = FikaServers::getCameraManager().getMainCamera()->getView();
        glm::mat4 projection = FikaServers::getCameraManager().getMainCamera()->getProjection();

        glm::vec3 target = screenToWorldGround(mouse, screen, view, projection);

        // Snapping
        const float snap = 2;
        target.x = roundf(target.x * snap) / snap;
        target.z = roundf(target.z * snap) / snap;

        return target;
    }

    glm::vec3 Editor::screenToWorldGround(const glm::vec2 mouse, const glm::vec2 screenSize, const glm::mat4& view, const glm::mat4& projection)
    {
        float glMouseY = screenSize.y - mouse.y;

        glm::vec4 viewport(0, 0, screenSize.x, screenSize.y);

        glm::vec3 screenNear(mouse.x, glMouseY, 0);
        glm::vec3 screenFar(mouse.x, glMouseY, 1.0f);

        glm::vec3 rayOrigin = glm::unProject(screenNear, view, projection, viewport);
        glm::vec3 rayEnd = glm::unProject(screenFar, view, projection, viewport);
        glm::vec3 rayDirection = glm::normalize(rayEnd - rayOrigin);

        // Ground
        const float groundY = 0;

        // Ray is parallel to the ground plane
        if (glm::abs(rayDirection.y) < 0.000001f)
        {
            return glm::vec3(std::numeric_limits<float>::quiet_NaN());
        }

        // rayOrigin + rayDirection * t
        // Find t where the ray's y coordinate equals groundY
        float t = (groundY - rayOrigin.y) / rayDirection.y;

        // The intersection is behind the camera.
        if (t < 0.0f)
        {
            return glm::vec3(std::numeric_limits<float>::quiet_NaN());
        }

        glm::vec3 worldPosition = rayOrigin + rayDirection * t;

        // Ensure the result is exactly on the plane
        worldPosition.y = groundY;

        return worldPosition;
    }


    Entity* Editor::placeObject(Prefab& prefab, Transform*& outTransform, nlohmann::json prefabOverride)
    {
        GPUResourceManager& gpuResourceManager = FikaServers::getGPUResourceManager();
        ShaderResource* basicShader = gpuResourceManager.getShader("basic");
        //MeshResource& customMesh = gResourceManager->getMesh("cube");

        Entity* entity = FikaServers::getECSManager().addEntity();
        entity->setSourcePrefab(&prefab);

        TransformComponent* transform = dynamic_cast<TransformComponent*>(FikaServers::getECSManager().addComponent(entity, TransformComponent::componentId));
        outTransform = transform->getTransform();

        // Translate mesh instance 
        nlohmann::json meshCmpJson = meshJsonFromPrefab(prefab);

        if (meshCmpJson == "")
        {
            // Add debug cube
            GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
            MeshResource* meshRes = gResourceManager.getMesh(GPUResourceManager::MESH_CUBE);
            ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

            MeshInstance* mesh = FikaServers::getDebugRenderer().addMeshInstance(&transform->getTransform()->getGlobalTransform(), *meshRes, *basicShader);
        }
        else
        {
            // Mesh
            MeshResource* meshRes = nullptr;
            std::string meshPath = meshCmpJson["meshPath"];

            if (meshPath != "")
            {
                meshPath = std::string(workingDirectory) + "/" + meshPath;
                meshRes = gpuResourceManager.getMesh(meshPath);
            }
            else
            {
                // Engine mesh
                std::string meshTag = meshCmpJson["meshTag"];

                if (meshTag != "")
                {
                    meshRes = gpuResourceManager.getMesh(meshTag);
                }
            }

            // Texture
            TextureResource* textureRes = nullptr;
            std::string texturePath = meshCmpJson["texturePath"];

            if (texturePath != "")
            {
                texturePath = std::string(workingDirectory) + "/" + texturePath;
                textureRes = gpuResourceManager.getTexture(texturePath);
            }
            else
            {
                // Engine textures
                std::string textureTag = meshCmpJson["textureTag"];

                if (textureTag != "")
                {
                    textureRes = gpuResourceManager.getTexture(textureTag);
                }
            }

            // Create mesh component
            MeshComponent* meshCmp = dynamic_cast<MeshComponent*>(FikaServers::getECSManager().addComponent(entity, MeshComponent::componentId));
            meshCmp->setup(*meshRes, *basicShader, nullptr);
            meshCmp->setTexture(*textureRes);
        }

        // Test editor entity data
        EditorEntity editorEntityData;
        editorEntityData.init(*entity, prefabOverride);
        entitiesData.insert({ entity, editorEntityData });

        return entity;
    }

    nlohmann::json Editor::meshJsonFromPrefab(Prefab& prefab)
    {
        nlohmann::json entityJson = prefab.data["entity"];
        nlohmann::json componentJson = entityJson["components"];

        for (auto& jsComp : componentJson.items())
        {
            unsigned int id = jsComp.value()["id"];
            if (id == MeshComponent::componentId)
                return jsComp.value();
        }

        return "";
    }

    EditorEntity& Editor::getEditorEntity(Entity& entity)
    {
        return entitiesData[&entity];
    }

    void Editor::selectPrefab()
    {
        InputManager input = FikaServers::getInputManager();
        int selected = -1;

        for (int i = 0; i < 9; i++)
        {
            int btn = Key::Key1 + i;
            if (input.isKeyPressed(static_cast<Key::Code>(btn)))
            {
                activePrefab = projectPrefabs[selectValidPrefab(i)];
                return;
            }
        }
    }

    int Editor::selectValidPrefab(int index)
    {
        if (index < 0)
            return 0;

        int limit = projectPrefabs.size() - 1;
        if (index > limit)
            return limit;

        return index;
    }
}