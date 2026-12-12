#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 900;

const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "}\0";

const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "uniform vec4 lineColor;\n"
    "void main()\n"
    "{\n"
    "   FragColor = lineColor;\n"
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

std::vector<Point> generateDDALine (int x0, int y0, int x1, int y1, int screenWidth, int screenHeight) 
{
    std::vector<Point> linePixels;
    
    int dx = x1 - x0; 
    int dy = y1 - y0;
    int steps = std::max(std::abs(dx), std::abs(dy));
    float xInc = dx / (float)(steps);
    float yInc = dy / (float)(steps);
    float x = (float)x0; 
    float y = (float)y0; 

    for(int i = 0; i <= steps; i++)
    {
        int pixelX = std::round(x); 
        int pixelY = std::round(y); 

        float ndcX = (2.0f * pixelX) / screenWidth - 1.0f; 
        float ndcY = 1.0f - (2.0f * pixelY) / screenHeight;
        
        linePixels.push_back({ndcX, ndcY, 0.0f});
        x+= xInc;
        y+= yInc;
    }
    return linePixels;
}


std::vector<Point> generateCircle1(int xc, int yc, int r, int screenWidth, int screenHeight)
{
    std::vector<Point> circlePixels;

    float step = 1.0f / static_cast<float>(r);

    for (float angle = 0.0f; angle < 2.0f * M_PI; angle += step)
    {
        int pixelX = static_cast<int>(xc + r * std::cos(angle));
        int pixelY = static_cast<int>(yc + r * std::sin(angle));
        float ndcX = (2.0f * pixelX) / screenWidth - 1.0f;
        float ndcY = 1.0f - (2.0f * pixelY) / screenHeight;
        circlePixels.push_back({ndcX, ndcY, 0.0f});
    }
    return circlePixels;
}

void addFourWay(std::vector<Point> &pixels, int xc, int yc, int x, int y, int screenWidth, int screenHeight)
{
    int point[4][2] = {
        {xc + x,yc + y}, {xc - x,yc + y},
        {xc + x,yc - y}, {xc - x,yc - y},
    };
    for (int i = 0 ; i < 4 ; i++)
    {
        float ndcX = (2.0f * point[i][0]) / screenWidth - 1.0f;
        float ndcY = 1.0f - (2.0f * point[i][1]) / screenHeight;
        pixels.push_back({ndcX, ndcY, 0.0f});
    }
}

std::vector<Point> generateElipse(int xc, int yc, int ry, int rx, int screenWidth, int screenHeight)
{
    std::vector<Point> elipsePixels;

    //Region 1
    int x = 0; int y = ry;
    float p1 = (ry * ry) - (rx * rx * ry) + (0.25f * rx * rx);
    int dx = 2 * ry * ry * x;
    int dy = 2 * rx * rx * y;

    addFourWay(elipsePixels, xc, yc, x, y, SCR_WIDTH, SCR_HEIGHT);

    while(dx <= dy)
    {
        x++;
        dx += 2 * ry * ry;
        if(p1 < 0)
            p1 +=dx + (ry * ry);
        else
        {
            y--;
            dy -= 2 * rx * rx;
            p1 += dx - dy + (ry * ry);
        }
        addFourWay(elipsePixels, xc, yc, x, y, SCR_WIDTH, SCR_HEIGHT);
    }
    
    //Region 2
    float p2 = (ry * ry) * ((x + 0.5f) * (x + 0.5f)) + 
               (rx * rx) * ((y - 1) * (y - 1)) - 
               (rx * rx * ry * ry);

    while(y >= 0)
    {
        y--;
        dy -= 2 * rx * rx;
        if(p2 > 0)
            p2 += (rx * rx) - dy;
        else
        {
            x++;
            dx += 2 * ry * ry;
            p2 += dx - dy + (rx * rx);
        }
        addFourWay(elipsePixels, xc, yc, x, y, SCR_WIDTH, SCR_HEIGHT);
    }
    return elipsePixels;
}


void addEightWay(std::vector<Point> &pixels, int xc, int yc, int x, int y, int screenWidth, int screenHeight)
{
    int point[8][2] = {
        {xc + x,yc + y}, {xc - x,yc + y},
        {xc + x,yc - y}, {xc - x,yc - y},
        {xc - y,yc + x}, {xc + y,yc + x},
        {xc - y,yc - x}, {xc + y,yc - x}
    };
    for (int i = 0 ; i < 8 ; i++)
    {
        float ndcX = (2.0f * point[i][0]) / screenWidth - 1.0f;
        float ndcY = 1.0f - (2.0f * point[i][1]) / screenHeight;
        pixels.push_back({ndcX, ndcY, 0.0f});
    }
}

std::vector<Point> generateCircle2(int xc, int yc, int r, int screenWidth, int screenHeight)
{
    std::vector<Point> circlePixels;
    int x = 0;
    int y = r;
    int p = 1 - r;
    addEightWay(circlePixels, xc, yc, x, y, SCR_WIDTH, SCR_HEIGHT);

    while(x < y)
    {
        x++;
        if(p < 0) p += 2 * x + 1;
        else
        {
            y--;
            p += 2 * (x - y) + 1;
        }
        addEightWay(circlePixels, xc, yc, x, y, SCR_WIDTH, SCR_HEIGHT);
    }
    return circlePixels;
}

std::vector<Point> generateCircle3(int xc, int yc, int r, int screenWidth, int screenHeight)
{
    std::vector<Point> circlePixels;
    int x = 0; int y = r;
    int p = 3 - 2 * r;

    while(x <= y)
    {
        addEightWay(circlePixels, xc, yc, x, y, SCR_WIDTH, SCR_HEIGHT);
        if(p < 0) p += 4 * x + 6;
        else
        {
            p += 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
    return circlePixels;
}

int main ()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    };

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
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

    //LINGKARAN
    //int xc, yc, r;
    //std::cout << "Masukkan koordinat pusat lingkaran (x y): "; std::cin >> xc >> yc;
    //std::cout << "Masukkan jari-jari lingkaran: "; std::cin >> r;
    //std::vector<Point> circlePixels = generateCircle1(xc, yc, r,SCR_WIDTH,SCR_HEIGHT);
    //std::vector<Point> circlePixels = generateCircle2(xc, yc, r,SCR_WIDTH,SCR_HEIGHT);
    //std::vector<Point> circlePixels = generateCircle3(xc, yc, r,SCR_WIDTH,SCR_HEIGHT);

    //ELIPSE
    int xc, yc, r;
    std::cout << "Masukkan koordinat pusat elipse (x y): "; std::cin >> xc >> yc;
    std::cout << "Masukkan radius elipse: "; std::cin >> r;
    std::vector<Point> circlePixels = generateElipse(xc, yc, r, r/2, SCR_WIDTH, SCR_HEIGHT);

    unsigned int squareVBO, squareVAO;
    glGenVertexArrays(1, &squareVAO);
    glGenBuffers(1, &squareVBO);
    glBindVertexArray(squareVAO);
    glBindBuffer(GL_ARRAY_BUFFER, squareVBO);

glBufferData(
    GL_ARRAY_BUFFER,
    circlePixels.size() * sizeof(Point),
    circlePixels.data(),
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

    int colorloc = glGetUniformLocation(shaderProgram, "lineColor");

    while (!glfwWindowShouldClose(window))
{
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderProgram);

    glUniform4f(colorloc, 0.0f, 1.0f, 1.0f, 1.0f);

    glPointSize(3.0f);

    glBindVertexArray(squareVAO);
    glDrawArrays(
        GL_POINTS,
        0,
        circlePixels.size()
    );

    glfwSwapBuffers(window);
    glfwPollEvents();
}

    glDeleteVertexArrays(1, &squareVAO);
    glDeleteBuffers(1, &squareVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}