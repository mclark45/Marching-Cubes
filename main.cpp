#include <SDL.h>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "shader.hpp"
#include "marching_cubes.hpp"
#define STB_PERLIN_IMPLEMENTATION
#include "stb_perlin.h"



const int SCREEN_WIDTH = 1920;
const int SCREEN_HEIGHT = 1080;
const int GRID_SIZE = 32;

bool running = true;
float scalarField[GRID_SIZE][GRID_SIZE][GRID_SIZE];

// Animate scalar field over time using sine waves
void updateScalarField(float timeOffset) {
    for (int x = 0; x < GRID_SIZE; ++x) {
        for (int y = 0; y < GRID_SIZE; ++y) {
            for (int z = 0; z < GRID_SIZE; ++z) {
                float fx = (float)x / (GRID_SIZE - 1);
                float fy = (float)y / (GRID_SIZE - 1);
                float fz = (float)z / (GRID_SIZE - 1);

                float freq = 5.0f;
                float rawNoise = stb_perlin_noise3(
                    freq * fx + timeOffset,
                    freq * fy + timeOffset,
                    freq * fz + timeOffset,
                    0, 0, 0
                );

                // Normalize from [-1, 1] to [0, 1]
                float value = 0.5f * rawNoise + 0.5f;
                scalarField[x][y][z] = value;
            }
        }
    }
}

int main(int argc, char* args[]) {
    // SDL + OpenGL setup
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Marching Cubes", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);
    SDL_GLContext context = SDL_GL_CreateContext(window);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetSwapInterval(1);

    gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress);
    glEnable(GL_DEPTH_TEST);

    // Initialize scalar field
    float timeOffset = SDL_GetTicks() * 0.0002f;
    updateScalarField(timeOffset);

    // Generate initial mesh
    std::vector<Triangle> mesh = generateMesh(scalarField, 0.5f);
    std::vector<float> vertices;

    for (const Triangle& tri : mesh) {
        vertices.insert(vertices.end(), {
            tri.p0.x, tri.p0.y, tri.p0.z, tri.normal.x, tri.normal.y, tri.normal.z,
            tri.p1.x, tri.p1.y, tri.p1.z, tri.normal.x, tri.normal.y, tri.normal.z,
            tri.p2.x, tri.p2.y, tri.p2.z, tri.normal.x, tri.normal.y, tri.normal.z
        });
    }

    // VAO + VBO setup
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Shaders
    Shader* shader = new Shader("shader.vs", "shader.fs");

    // Camera setup
    glm::vec3 cameraPos = glm::vec3(50.0f, 50.0f, 100.0f);
    glm::vec3 cameraTarget = glm::vec3(16.0f, 16.0f, 16.0f);
    glm::vec3 cameraFront = glm::normalize(cameraTarget - cameraPos);
    glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
    float cameraSpeed = 30.0f;

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f),
        (float)SCREEN_WIDTH / SCREEN_HEIGHT, 0.1f, 500.0f);

    // Main loop
    Uint32 lastTime = SDL_GetTicks();
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) * 0.001f;
        lastTime = currentTime;

        // Input
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
        }

        const Uint8* state = SDL_GetKeyboardState(NULL);
        if (state[SDL_SCANCODE_W]) cameraPos += cameraSpeed * deltaTime * cameraFront;
        if (state[SDL_SCANCODE_S]) cameraPos -= cameraSpeed * deltaTime * cameraFront;
        if (state[SDL_SCANCODE_A]) cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed * deltaTime;
        if (state[SDL_SCANCODE_D]) cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed * deltaTime;

        cameraFront = glm::normalize(cameraTarget - cameraPos);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);


        // comment out to have stop animated marching cube
        // Update scalar field
        timeOffset = currentTime * 0.001f;
        updateScalarField(timeOffset);

        // Regenerate mesh
        mesh = generateMesh(scalarField, 0.5f);
        vertices.clear();
        for (const Triangle& tri : mesh) {
            vertices.insert(vertices.end(), {
                tri.p0.x, tri.p0.y, tri.p0.z, tri.normal.x, tri.normal.y, tri.normal.z,
                tri.p1.x, tri.p1.y, tri.p1.z, tri.normal.x, tri.normal.y, tri.normal.z,
                tri.p2.x, tri.p2.y, tri.p2.z, tri.normal.x, tri.normal.y, tri.normal.z
                });
        }

        // Update GPU buffer
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

        // Rendering
        glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader->use();
        shader->setMat4("model", model);
        shader->setMat4("view", view);
        shader->setMat4("projection", projection);
        shader->setVec3("viewPos", cameraPos);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / 3));
        glBindVertexArray(0);

        SDL_GL_SwapWindow(window);
    }

    // Cleanup
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    delete shader;
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
