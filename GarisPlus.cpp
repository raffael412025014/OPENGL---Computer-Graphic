#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "}\0";

const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "void main()\n"
    "{\n"
    "   FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f);\n"
    "}\n\0";

struct Point {
    float x, y, z;
};


void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

std::vector<Point> generateDDALine(int x0, int y0, int x1, int y1, int screenWidth, int screenHeight)
    {
        std::vector<Point> linePixels;

        int dx = x1 - x0;
        int dy = y1 - y0;
        int steps = std::max(std::abs(dx), std::abs(dy));
        float xInc = dx / (float)steps;
        float yInc = dy / (float)steps;
        float x = (float)x0;
        float y = (float)y0;

for (int i = 0; i <= steps; i++) 
{
    int centerX = screenWidth / 2;
    int centerY = screenHeight / 2;
    int offset = i - steps / 2;

    int pixelXH = centerX + offset;
    int pixelYH = centerY;
    float ndcXH = (2.0f * pixelXH) / screenWidth - 1.0f;
    float ndcYH = (2.0f * pixelYH) / screenHeight - 1.0f;
    linePixels.push_back({ndcXH, ndcYH, 0.0f});

    int pixelXV = centerX;
    int pixelYV = centerY + offset;
    float ndcXV = (2.0f * pixelXV) / screenWidth - 1.0f;
    float ndcYV = (2.0f * pixelYV) / screenHeight - 1.0f;
    linePixels.push_back({ndcXV, ndcYV, 0.0f});

    x += xInc;
    y += yInc;
}
        return linePixels;
    }

std::vector<Point> generateBresenhamLine(int x0, int y0, int x1, int y1, int screenWidth, int screenHeight)
{
    std::vector<Point> linePixels;

    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1; 

    int x = x0;
    int y = y0;

    if (dx > dy)
    {
        int p = 2 * dy - dx;
        for (int i = 0; i <= dx; i++)
        {
            float ndcX = (2.0f * x) / screenWidth - 1.0f;
            float ndcY = (2.0f * y) / screenHeight - 1.0f;
            linePixels.push_back({ndcX, ndcY, 0.0f});

            x += sx;
            if (p >= 0)
            {
                y += sy;
                p += 2 * (dy - dx);
            }
            else
            {
                p += 2 * dy;
            }
        }
    }
    else
    {
        int p = 2 * dx - dy;
        for (int i = 0; i <= dy; i++)
        {
            float ndcX = (2.0f * x) / screenWidth - 1.0f;
            float ndcY = (2.0f * y) / screenHeight - 1.0f;
            linePixels.push_back({ndcX, ndcY, 0.0f});

            y += sy;
            if (p >= 0)
            {
                x += sx;
                p += 2 * (dx - dy);
            }
            else
            {
                p += 2 * dx;
            }
        }
    }

    return linePixels;
}

int main()
{
    if (!glfwInit())
    {
       std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    };
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);


GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "DDA Line Algorithm", NULL, NULL);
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
        return -1;
    }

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
    
    std::vector<Point> ddaPixels = generateDDALine(300, 300, 799, 599, SCR_WIDTH, SCR_HEIGHT);

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, ddaPixels.size() * sizeof(Point), ddaPixels.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0); 
    glBindVertexArray(0); 

    glEnable(GL_PROGRAM_POINT_SIZE);

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);


        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO); 
        glDrawArrays(GL_POINTS, 0, ddaPixels.size());
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}