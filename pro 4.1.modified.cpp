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

int demoMode = 1;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && demoMode != 1){
        demoMode = 1;
        std::cout << "MODE 1 ACTIVATED" << std::endl;
    }

    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && demoMode != 2){
        demoMode = 2;
        std::cout << "MODE 2 ACTIVATED" << std::endl;
    }

    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && demoMode != 3){
        demoMode = 3;
        std::cout << "MODE 3 ACTIVATED" << std::endl;
    }
}

void setupVAO(unsigned int& vao, unsigned int& vbo, const float* vertices, size_t sizeByte) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeByte, vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "3D CUBE - DEPTH TESTING & MVP PIPELINE", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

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

    float redQuadV[] = {
        -0.8f,  0.8f, 0.0f,  1.0f, .0f, 0.0f,
        -0.8f, -0.8f, 0.0f,  1.0f, 0.0f, 0.0f,
         0.8f, -0.8f, 0.0f,  1.0f, 0.0f, 0.0f,

        -0.8f,  0.8f, 0.0f,  1.0f, 0.0f, 0.0f,
         0.8f, -0.8f, 0.0f,  1.0f, 0.0f, 0.0f,
         0.8f,  0.8f, 0.0f,  1.0f, 0.0f, 0.0f
    };

    float greenQuadV[] = {
        -0.8f,  0.8f, 0.0f,  0.0f, 1.0f, 0.0f,
        -0.8f, -0.8f, 0.0f,  0.0f, 1.0f, 0.0f,
         0.8f, -0.8f, 0.0f,  0.0f, 1.0f, 0.0f,

        -0.8f,  0.8f, 0.0f,  0.0f, 1.0f, 0.0f,
         0.8f, -0.8f, 0.0f,  0.0f, 1.0f, 0.0f,
         0.8f,  0.8f, 0.0f,  0.0f, 1.0f, 0.0f
    };


    unsigned int sqVAO, sqVBO;
    setupVAO(sqVAO, sqVBO, redQuadV, sizeof(redQuadV));

    unsigned int spVAO, spVBO;
    setupVAO(spVAO, spVBO, greenQuadV, sizeof(greenQuadV));
    int mvploc = glGetUniformLocation(shaderProgram, "mvp");


    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        float zNear = 0.1f;
        float greenZOffset = -2.00001f;
        
        if (demoMode == 1) {
            zNear = 0.0001f;
            greenZOffset = -2.00001f;
        } else if (demoMode == 2) {
            zNear = 0.1f;
            greenZOffset = -2.00001f;
        } else if (demoMode == 3) {
            zNear = 0.1f;
            greenZOffset = -2.0f;
        }

        glm::mat4 view = glm::mat4(1.0f);
        float aspect = static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, zNear, 100.0f);

        float angle = (float)glfwGetTime() * 20.0f;

        glm::mat4 modelR = glm::mat4(1.0f);
        modelR = glm::translate(modelR, glm::vec3(0.0f, 0.0f, -2.00001f));
        modelR = glm::rotate(modelR, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 mvpR = projection * view * modelR;
        glUniformMatrix4fv(mvploc, 1, GL_FALSE, glm::value_ptr(mvpR));

        glBindVertexArray(sqVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glm::mat4 modelG = glm::mat4(1.0f);
        modelG = glm::translate(modelG, glm::vec3(0.0f, 0.0f, greenZOffset));
        modelG = glm::rotate(modelG, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 mvpG = projection * view * modelG;
        glUniformMatrix4fv(mvploc, 1, GL_FALSE, glm::value_ptr(mvpG));

        glBindVertexArray(spVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteVertexArrays(1, &spVAO);
    glDeleteBuffers(1, &spVBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}