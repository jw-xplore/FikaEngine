#include "skybox.h"
#include "core/fika_servers.h"

namespace FikaEngine
{
	void Skybox::init()
	{
        // Define the 36 vertices for a cube centered at the origin
        float skyboxVertices[] = {
            // positions          
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

            -1.0f,  1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f
        };

        // Generate and bind the Vertex Array Object
        glGenVertexArrays(1, &skyboxVAO);
        glBindVertexArray(skyboxVAO);

        // Generate and bind the Vertex Buffer Object
        glGenBuffers(1, &skyboxVBO);
        glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);

        // Upload the vertex data to the GPU memory
        glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);

        // Define the memory layout for the position attribute (Location 0)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

        // Unbind the VAO to protect the state
        glBindVertexArray(0);

        // Load shader
        const char* vert = "assets/common/shaders/skybox.vert";
        const char* frag = "assets/common/shaders/skybox.frag";

        shader = ShaderResource(vert, frag);
        FikaServers::getGPUResourceManager().storeShader("skybox", shader);
	}

	void Skybox::render(glm::mat4 viewMatrix, glm::mat4 projectionMatrix)
	{
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);

        // Shader 
        shader.use();
        shader.setUniform("colorA", colorA);
        shader.setUniform("colorB", colorB);
        glm::mat4 view = glm::mat4(glm::mat3(viewMatrix));
        shader.setUniform("view", view);
        shader.setUniform("projection", projectionMatrix);

        // Render model
        glBindVertexArray(skyboxVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);

        glUseProgram(0);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
	}
}