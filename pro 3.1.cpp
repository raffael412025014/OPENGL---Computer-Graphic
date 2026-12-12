#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

float posX = 0.0f, posY = 0.0f;
float rotationAngle = 0.0f;
float scaleX = 1.0f, scaleY = 1.0f;

int activeShape = 1; // 1: Square, 2: Triangle, 3: Circle

const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;

    uniform mat4 transform;

    void main()
    {
        gl_Position = transform * vec4(aPos, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;

    uniform vec4 shapeColor;

    void main()
    {
        FragColor = shapeColor;
    }
)";

struct Point {
    float x, y, z;
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Pemilihan objek
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
        activeShape = 1;

    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
        activeShape = 2;

    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
        activeShape = 3;

    // Translasi
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        posX += 0.01f;

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        posX -= 0.01f;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        posY += 0.01f;

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        posY -= 0.01f;

    // Rotasi
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        rotationAngle += 0.3f;

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        rotationAngle -= 0.3f;

    // Skala
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
    {
        scaleX += 0.002f;
        scaleY += 0.002f;
    }

    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
    {
        scaleX = std::max(0.1f, scaleX - 0.002f);
        scaleY = std::max(0.1f, scaleY - 0.002f);
    }

    // Reset
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
    {
        posX = 0.0f;
        posY = 0.0f;
        rotationAngle = 0.0f;
        scaleX = 1.0f;
        scaleY = 1.0f;
    }
}

// Bresenham Line
void generateBresenhamLine(
    int x0, int y0,
    int x1, int y1,
    std::vector<Point>& pixels)
{
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;

    while (true)
    {
        // Konversi pixel ke NDC.
        // Titik (0,0) berada di tengah layar.
        float ndcX = static_cast<float>(x0) / 400.0f;
        float ndcY = static_cast<float>(y0) / 300.0f;

        pixels.push_back({ ndcX, ndcY, 0.0f });

        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

// Circle Midpoint / Bresenham Circle
void addEightWay(
    std::vector<Point>& pixels,
    int xc, int yc,
    int x, int y)
{
    int points[8][2] = {
        {xc + x, yc + y},
        {xc - x, yc + y},
        {xc + x, yc - y},
        {xc - x, yc - y},
        {xc - y, yc + x},
        {xc + y, yc + x},
        {xc - y, yc - x},
        {xc + y, yc - x}
    };

    for (int i = 0; i < 8; i++)
    {
        float ndcX = static_cast<float>(points[i][0]) / 400.0f;
        float ndcY = static_cast<float>(points[i][1]) / 300.0f;

        pixels.push_back({ ndcX, ndcY, 0.0f });
    }
}

void generateCircle(
    int xc, int yc,
    int r,
    std::vector<Point>& pixels)
{
    int x = 0;
    int y = r;
    int p = 3 - 2 * r;

    while (x <= y)
    {
        addEightWay(pixels, xc, yc, x, y);

        if (p < 0)
        {
            p += 4 * x + 6;
        }
        else
        {
            p += 4 * (x - y) + 10;
            y--;
        }

        x++;
    }
}

// Square
std::vector<Point> drawSquare(int size)
{
    std::vector<Point> pixels;

    int h = size / 2;

    generateBresenhamLine(-h, -h, h, -h, pixels);
    generateBresenhamLine(h, -h, h, h, pixels);
    generateBresenhamLine(h, h, -h, h, pixels);
    generateBresenhamLine(-h, h, -h, -h, pixels);

    return pixels;
}

// Triangle
std::vector<Point> drawTriangle(int size)
{
    std::vector<Point> pixels;

    int h = size / 2;

    generateBresenhamLine(0, h, -h, -h, pixels);
    generateBresenhamLine(-h, -h, h, -h, pixels);
    generateBresenhamLine(h, -h, 0, h, pixels);

    return pixels;
}

// Circle
std::vector<Point> drawCircle(int radius)
{
    std::vector<Point> pixels;

    generateCircle(0, 0, radius, pixels);

    return pixels;
}

void setupVAO(
    unsigned int& VAO,
    unsigned int& VBO,
    const std::vector<Point>& points)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        points.size() * sizeof(Point),
        points.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Point),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

int main()
{
    std::cout << "=====================================================\n";
    std::cout << "                 DRAW & TRANSFORM DEMO              \n";
    std::cout << "=====================================================\n";
    std::cout << "[1]                         : Switch to Square      \n";
    std::cout << "[2]                         : Switch to Triangle    \n";
    std::cout << "[3]                         : Switch to Circle      \n";
    std::cout << "[W/A/S/D] or [Arrows]      : Move Shape            \n";
    std::cout << "[Q / E]                    : Rotate Shape          \n";
    std::cout << "[Z / X]                    : Scale Shape           \n";
    std::cout << "[R]                        : Reset                 \n";
    std::cout << "[ESC]                      : Exit Program          \n";
    std::cout << "=====================================================\n\n";

    if (!glfwInit())
    {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "LearnOpenGL",
        NULL,
        NULL
    );

    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Vertex Shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // Fragment Shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Shader Program
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Membuat data objek
    std::vector<Point> squarePx = drawSquare(150);
    std::vector<Point> trianglePx = drawTriangle(150);
    std::vector<Point> circlePx = drawCircle(150);

    // VAO & VBO
    unsigned int sqVAO, sqVBO;
    unsigned int trVAO, trVBO;
    unsigned int crVAO, crVBO;

    setupVAO(sqVAO, sqVBO, squarePx);
    setupVAO(trVAO, trVBO, trianglePx);
    setupVAO(crVAO, crVBO, circlePx);

    // Uniform location
    int transformLoc =
        glGetUniformLocation(shaderProgram, "transform");

    int colorLoc =
        glGetUniformLocation(shaderProgram, "shapeColor");

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glPointSize(3.0f);

        // Transformasi
        glm::mat4 transform = glm::mat4(1.0f);

        // Translasi
        transform = glm::translate(
            transform,
            glm::vec3(posX, posY, 0.0f)
        );

        // Rotasi
        transform = glm::rotate(
            transform,
            glm::radians(rotationAngle),
            glm::vec3(0.0f, 0.0f, 1.0f)
        );

        // Scaling
        transform = glm::scale(
            transform,
            glm::vec3(scaleX, scaleY, 1.0f)
        );

        glUniformMatrix4fv(
            transformLoc,
            1,
            GL_FALSE,
            glm::value_ptr(transform)
        );

        // Warna objek
        if (activeShape == 1)
        {
            glUniform4f(colorLoc, 1.0f, 0.2f, 0.2f, 1.0f);
            glBindVertexArray(sqVAO);
            glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(squarePx.size()));
        }
        else if (activeShape == 2)
        {
            glUniform4f(colorLoc, 0.2f, 1.0f, 0.2f, 1.0f);
            glBindVertexArray(trVAO);
            glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(trianglePx.size()));
        }
        else if (activeShape == 3)
        {
            glUniform4f(colorLoc, 0.2f, 0.5f, 1.0f, 1.0f);
            glBindVertexArray(crVAO);
            glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(circlePx.size()));
        }

        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);

    glDeleteVertexArrays(1, &trVAO);
    glDeleteBuffers(1, &trVBO);

    glDeleteVertexArrays(1, &crVAO);
    glDeleteBuffers(1, &crVBO);

    glDeleteProgram(shaderProgram);

    glfwTerminate();

    return 0;
}