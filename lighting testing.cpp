#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cmath>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 4.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

// Mode gerak kamera: false = kombinasi (x, y), true = kombinasi (y, z)
bool useYZMode = false;
bool spacePressedLastFrame = false;

glm::vec3 lightPos(1.2f, 1.0f, 2.0f);

const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aNormal;
    out vec3 FragPos;
    out vec3 Normal;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    
    void main()
    {
       FragPos = vec3(model * vec4(aPos, 1.0));
       Normal = mat3(transpose(inverse(model))) * aNormal;
       gl_Position = projection * view * model * vec4(aPos, 1.0);
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec3 FragPos;
    in vec3 Normal;

    uniform vec3 lightPos;
    uniform vec3 viewPos;
    uniform vec3 lightColor;
    uniform vec3 objectColor;
    void main()
    {
        float ambientStrength = 0.1;
        vec3 ambient = ambientStrength * lightColor;

        vec3 norm = normalize(Normal);
        vec3 lightDir = normalize(lightPos - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = diff * lightColor;

        float specularStrength = 0.5;
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
        vec3 specular = specularStrength * spec * lightColor; 

        vec3 result = (ambient + diffuse + specular) * objectColor;
        FragColor = vec4(result, 1.0);
    }
)";

const char *LightVertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    
    void main()
    {
       gl_Position = projection * view * model * vec4(aPos, 1.0);
    }
)";

// Diubah menjadi kuning (1.0, 1.0, 0.0) agar selaras dengan warna cahaya
const char *LightFragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    
    void main()
    {
        FragColor = vec4(1.0, 1.0, 0.0, 1.0);
    }
)";

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Tekan SPACE untuk mengganti kombinasi gerak kamera antara (x, y) dan (y, z)
    bool spacePressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (spacePressed && !spacePressedLastFrame) {
        useYZMode = !useYZMode;
        std::cout << "Mode Gerak Kamera: " << (useYZMode ? "Kombinasi Y, Z" : "Kombinasi X, Y") << std::endl;
    }
    spacePressedLastFrame = spacePressed;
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

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Phong Lighting - Tekan SPACE ganti mode kamera", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST); 

    unsigned int objVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(objVertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(objVertexShader);
    unsigned int objFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(objFragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(objFragmentShader);
    unsigned int objShaderProgram = glCreateProgram();
    glAttachShader(objShaderProgram, objVertexShader);
    glAttachShader(objShaderProgram, objFragmentShader);
    glLinkProgram(objShaderProgram);

    unsigned int LightVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(LightVertexShader, 1, &LightVertexShaderSource, NULL);
    glCompileShader(LightVertexShader);
    unsigned int LightFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(LightFragmentShader, 1, &LightFragmentShaderSource, NULL);
    glCompileShader(LightFragmentShader);
    unsigned int LightShaderProgram = glCreateProgram();
    glAttachShader(LightShaderProgram, LightVertexShader);
    glAttachShader(LightShaderProgram, LightFragmentShader);
    glLinkProgram(LightShaderProgram);

    float cubeVertices[] = {
        // Belakang
        -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, -1.0f,
         0.5f, -0.5f, -0.5f, 0.0f, 0.0f, -1.0f,
         0.5f,  0.5f, -0.5f, 0.0f, 0.0f, -1.0f,
         0.5f,  0.5f, -0.5f, 0.0f, 0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f, 0.0f, 0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, -1.0f,
        // Depan
        -0.5f, -0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
         0.5f, -0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f, 0.0f, 0.0f, 1.0f,
        // Kiri
        -0.5f,  0.5f,  0.5f, -1.0F, 0.0F, 0.0F,
        -0.5f,  0.5f, -0.5f, -1.0F, 0.0F, 0.0F,
        -0.5f, -0.5f, -0.5f, -1.0F, 0.0F, 0.0F,
        -0.5f, -0.5f, -0.5f, -1.0F, 0.0F, 0.0F,
        -0.5f, -0.5f,  0.5f, -1.0F, 0.0F, 0.0F,
        -0.5f,  0.5f,  0.5f, -1.0F, 0.0F, 0.0F,
        // Kanan
         0.5f,  0.5f,  0.5f, 1.0F, 0.0F, 0.0F,
         0.5f,  0.5f, -0.5f, 1.0F, 0.0F, 0.0F,
         0.5f, -0.5f, -0.5f, 1.0F, 0.0F, 0.0F,
         0.5f, -0.5f, -0.5f, 1.0F, 0.0F, 0.0F,
         0.5f, -0.5f,  0.5f, 1.0F, 0.0F, 0.0F,
         0.5f,  0.5f,  0.5f, 1.0F, 0.0F, 0.0F,
        // Bawah
        -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f,
         0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f,
         0.5f, -0.5f,  0.5f, 0.0f, -1.0f, 0.0f,
         0.5f, -0.5f,  0.5f, 0.0f, -1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f, 0.0f, -1.0f, 0.0f,
        -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f,
        // Atas
        -0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f, 0.0f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f, 0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, 0.0f, 1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
    };

    unsigned int sqVAO, sqVBO;
    setupVAO(sqVAO, sqVBO, cubeVertices, sizeof(cubeVertices));
    unsigned int lgVAO, lgVBO;
    glGenVertexArrays(1, &lgVAO);
    glGenBuffers(1, &lgVBO);
    glBindVertexArray(lgVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lgVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float time = glfwGetTime();

        // 1. Kombinasi posisi kamera bergerak: (x, y) dan (y, z)
        float camRadius = 4.0f;
        if (!useYZMode) {
            // Kombinasi X dan Y bergerak
            cameraPos.x = camRadius * sin(time);
            cameraPos.y = camRadius * cos(time);
            cameraPos.z = 4.0f;
        } else {
            // Kombinasi Y dan Z bergerak
            cameraPos.x = 0.0f;
            cameraPos.y = camRadius * sin(time);
            cameraPos.z = camRadius * cos(time);
        }

        // Posisi sumber cahaya berputar
        lightPos.x = 2.0f * sin(time * 1.5f);
        lightPos.y = 2.0f * cos(time * 1.5f);
        lightPos.z = 2.0f;

        glUseProgram(objShaderProgram);

        // 3. Warna objek diubah menjadi lebih gelap (cokelat sangat gelap)
        glUniform3f(glGetUniformLocation(objShaderProgram, "objectColor"),
            0.15f, 0.08f, 0.04f);

        // 2. Warna cahaya kuning (R=1.0, G=1.0, B=0.0)
        glUniform3f(glGetUniformLocation(objShaderProgram, "lightColor"),
            1.0f, 1.0f, 0.0f);

        glUniform3f(glGetUniformLocation(objShaderProgram, "lightPos"),
            lightPos.x, lightPos.y, lightPos.z);
        glUniform3f(glGetUniformLocation(objShaderProgram, "viewPos"),
            cameraPos.x, cameraPos.y, cameraPos.z);

        float aspect = static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

        // Kamera selalu mengarah ke titik pusat objek (0.0f, 0.0f, 0.0f)
        // Penanganan khusus vector Up saat kamera tepat di atas/bawah pada mode Y,Z
        glm::vec3 currentUp = (useYZMode && cos(time) < 0.0f) ? glm::vec3(0.0f, -1.0f, 0.0f) : cameraUp;
        glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), currentUp);

        glm::mat4 model = glm::mat4(1.0f);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "projection"), 
            1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "view"), 
            1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"), 
            1, GL_FALSE, glm::value_ptr(model));
        glBindVertexArray(sqVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glUseProgram(LightShaderProgram);
        glUniformMatrix4fv(glGetUniformLocation(LightShaderProgram, "projection"), 
            1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(LightShaderProgram, "view"), 
            1, GL_FALSE, glm::value_ptr(view));
        model = glm::mat4(1.0f);
        model = glm::translate(model, lightPos);
        model = glm::scale(model, glm::vec3(0.2f));
        glUniformMatrix4fv(glGetUniformLocation(LightShaderProgram, "model"), 1, 
            GL_FALSE, glm::value_ptr(model));
        glBindVertexArray(lgVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteVertexArrays(1, &lgVAO);
    glDeleteBuffers(1, &lgVBO);
    glDeleteProgram(LightShaderProgram);
    glDeleteProgram(objShaderProgram);

    glfwTerminate();
    return 0;
}