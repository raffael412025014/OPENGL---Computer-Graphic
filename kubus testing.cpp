#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

enum ProjectionMode { PERSPECTIVE, ORTHOGRAPHIC };
ProjectionMode currMode = PERSPECTIVE;
float fov = 45.0f;
bool useDynamicAspect = true; // State Aspect Ratio Mode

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

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && currMode != PERSPECTIVE) 
        currMode = PERSPECTIVE;
    
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS && currMode != ORTHOGRAPHIC) 
        currMode = ORTHOGRAPHIC;

    // Toggle Aspect Ratio dengan tombol 'A' (dengan debouncing)
    static bool aKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        if (!aKeyPressed) {
            useDynamicAspect = !useDynamicAspect;
            aKeyPressed = true;
            std::cout << "[Aspect Ratio Changed] Mode: " << (useDynamicAspect ? "Dynamic" : "Fixed 16:9") << std::endl;
        }
    } else {
        aKeyPressed = false;
    }
    
    if (currMode == PERSPECTIVE)
    {
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
            fov -= 0.5f;
            if(fov < 1.0f) fov = 1.0f;
        }

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
            fov += 0.5f;
            if(fov > 170.0f) fov = 170.0f;
        }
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
    std::cout << "=====================================================\n";
    std::cout << "                VIEWING & PROJECTION                 \n";
    std::cout << "=====================================================\n";
    std::cout << "[P]                      : Perspective Projection    \n";
    std::cout << "[O]                      : Orthographic Projection   \n";
    std::cout << "[A]                      : Toggle Aspect Ratio (Dynamic / 16:9)\n";
    std::cout << "[UP]                     : Zoom In (Perspective)     \n";
    std::cout << "[DOWN]                   : Zoom Out (Perspective)    \n";
    std::cout << "=====================================================\n\n";

    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Viewing & Projection", NULL, NULL);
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

    float cubeVertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,

        -0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,

        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 0.0f,

         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,

        -0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 1.0f
    };

    unsigned int sqVAO, sqVBO;
    setupVAO(sqVAO, sqVBO, cubeVertices, sizeof(cubeVertices));
    int mvploc = glGetUniformLocation(shaderProgram, "mvp");

    glm::vec3 cubePositions[] = {
        glm::vec3(-1.5f, 0.0f, -2.0f),
        glm::vec3( 0.0f, 0.0f, -5.0f),
        glm::vec3( 1.5f, 0.0f, -8.0f)
    };

    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        // Perhitungan Aspect Ratio sesuai mode yang aktif
        float aspect;
        if (useDynamicAspect) {
            int currentWidth, currentHeight;
            glfwGetFramebufferSize(window, &currentWidth, &currentHeight);
            aspect = (currentHeight > 0) ? (float)currentWidth / (float)currentHeight : 1.0f;
        } else {
            aspect = 16.0f / 9.0f;
        }

        glm::mat4 projection = glm::mat4(1.0f);

        if (currMode == PERSPECTIVE) 
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        else 
        {
            float orthoSize = 3.5f;
            projection = glm::ortho(-orthoSize * aspect, orthoSize * aspect, -orthoSize, orthoSize, 0.1f, 100.0f);
        }

        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -4.0f));

        glBindVertexArray(sqVAO);

        for (unsigned int i = 0; i < 3; i++) {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]);
            model = glm::rotate(model, (float)glfwGetTime() * glm::radians(50.0f), glm::vec3(0.5f, 1.0f, 0.0f));

            glm::mat4 mvp = projection * view * model;
            glUniformMatrix4fv(mvploc, 1, GL_FALSE, glm::value_ptr(mvp));

            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}