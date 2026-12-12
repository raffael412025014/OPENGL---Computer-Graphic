
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aColor;

    out vec3 fragColor;
    uniform mat4 mvp;
    void main()
    {
        gl_Position = mvp * vec4(aPos, 1.0);
        fragColor = aColor;
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec3 fragColor;
    void main()
    {
        FragColor = vec4(fragColor, 1.0);
    }
)";

void framebuffer_size_callback(GLFWwindow *window, int width, int height){
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void setupVAO(unsigned int &vao, unsigned int &vbo, const float *vertices, size_t sizeByte)
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeByte, vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

int main()
{
    if (!glfwInit())return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "TWO 3D CUBES - OPPOSITE ROTATION", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))return -1;

    glEnable(GL_DEPTH_TEST);

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    float cubeVertices[] = {
        -0.5f, -0.5f, 0.5f, 1, 0, 0,
         0.5f, -0.5f, 0.5f, 1, 0, 0,
         0.5f,  0.5f, 0.5f, 1, 0, 0,
        -0.5f, -0.5f, 0.5f, 1, 0, 0,
         0.5f,  0.5f, 0.5f, 1, 0, 0,
        -0.5f,  0.5f, 0.5f, 1, 0, 0,

         0.5f, -0.5f, -0.5f, 0, 1, 0,
        -0.5f, -0.5f, -0.5f, 0, 1, 0,
        -0.5f,  0.5f, -0.5f, 0, 1, 0,
         0.5f, -0.5f, -0.5f, 0, 1, 0,
        -0.5f,  0.5f, -0.5f, 0, 1, 0,
         0.5f,  0.5f, -0.5f, 0, 1, 0,

        -0.5f, -0.5f, -0.5f, 0, 0, 1,
        -0.5f, -0.5f,  0.5f, 0, 0, 1,
        -0.5f,  0.5f,  0.5f, 0, 0, 1,
        -0.5f, -0.5f, -0.5f, 0, 0, 1,
        -0.5f,  0.5f,  0.5f, 0, 0, 1,
        -0.5f,  0.5f, -0.5f, 0, 0, 1,

        0.5f, -0.5f,  0.5f, 1, 1, 0,
        0.5f, -0.5f, -0.5f, 1, 1, 0,
        0.5f,  0.5f, -0.5f, 1, 1, 0,
        0.5f, -0.5f,  0.5f, 1, 1, 0,
        0.5f,  0.5f, -0.5f, 1, 1, 0,
        0.5f,  0.5f,  0.5f, 1, 1, 0,

        -0.5f, 0.5f, 0.5f, 1, 0, 1,
         0.5f, 0.5f, 0.5f, 1, 0, 1,
         0.5f, 0.5f, -0.5f, 1, 0, 1,
        -0.5f, 0.5f,  0.5f, 1, 0, 1,
         0.5f, 0.5f, -0.5f, 1, 0, 1,
        -0.5f, 0.5f, -0.5f, 1, 0, 1,

        -0.5f, -0.5f, -0.5f, 0, 1, 1,
         0.5f, -0.5f, -0.5f, 0, 1, 1,
         0.5f, -0.5f,  0.5f, 0, 1, 1,
        -0.5f, -0.5f, -0.5f, 0, 1, 1,
         0.5f, -0.5f,  0.5f, 0, 1, 1,
        -0.5f, -0.5f, 0.5f, 0, 1, 1};

    unsigned int sqVAO, sqVBO;
    setupVAO(sqVAO, sqVBO, cubeVertices, sizeof(cubeVertices));
    int mvploc = glGetUniformLocation(shaderProgram, "mvp");

    // Posisi Z kedua kubus
    float z1 = -3.0f;
    float z2 = -5.0f;

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        float angle = (float)glfwGetTime() * glm::radians(50.0f);

        glm::mat4 view = glm::mat4(1.0f);
        float aspect = static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

        // KUBUS PERTAMA
        glm::mat4 model1 = glm::mat4(1.0f);
        model1 = glm::translate(model1, glm::vec3(-0.8f, 0.0f, z1));
        model1 = glm::rotate(model1, angle, glm::vec3(0.5f, 1.0f, 0.0f));

        glm::mat4 mvp1 = projection * view * model1;
        glUniformMatrix4fv(mvploc, 1, GL_FALSE, glm::value_ptr(mvp1));

        glBindVertexArray(sqVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // KUBUS KEDUA
        glm::mat4 model2 = glm::mat4(1.0f);
        model2 = glm::translate(model2, glm::vec3(0.8f, 0.0f, z2));
        model2 = glm::rotate(model2, -angle, glm::vec3(0.5f, 1.0f, 0.0f));

        glm::mat4 mvp2 = projection * view * model2;
        glUniformMatrix4fv(mvploc, 1, GL_FALSE, glm::value_ptr(mvp2));

        glBindVertexArray(sqVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}