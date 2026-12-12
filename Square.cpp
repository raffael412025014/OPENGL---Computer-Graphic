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
    "uniform vec4 lineColor;\n"
    "void main()\n"
    "{\n"
    "   FragColor = lineColor;\n"
    "}\n\0";

struct Point {
    float x, y, z;
};

struct Point2D
{
    int x, y;
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

//fungsi generateDDALine 
std::vector<Point> generateDDALine (int x0, int y0, int x1, int y1, int screenWidth, int screenHeight) 
{
    std::vector<Point> linePixels; //ini di deklarasi array untuk menampung titik-titik pixel yang akan digambar
    
    int dx = x1 - x0; 
    int dy = y1 - y0; //menghitung selisih koordinat x dan y
    int steps = std::max(std::abs(dx), std::abs(dy));//menghitung jumlah langkah yang dibutuhkan untuk menggambar garis
    float xInc = dx / (float)(steps); //inisialisasi increment x
    float yInc = dy / (float)(steps); //inisialisasi increment y
    float x = (float)x0; 
    float y = (float)y0; 

    for(int i = 0; i <= steps; i++)
    {
        int pixelX = std::round(x); 
        int pixelY = std::round(y); 

        float ndcX = (2.0f * pixelX) / screenWidth - 1.0f; 
        float ndcY = 1.0f - (2.0f * pixelY) / screenHeight;
        
        linePixels.push_back({ndcX, ndcY, 0.0f}); //menambahkan titik pixel ke array linePixels
        x+= xInc; //menambahkan increment x ke x
        y+= yInc; //menambahkan increment y ke y
    }
    return linePixels;
}

std::vector<Point> generateBresenhamLine(
    int x0, int y0,
    int x1, int y1,
    int screenWidth, int screenHeight)
{
    std::vector<Point> linePixels;

    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;

    while (true)
    {
        float ndcX =
            (2.0f * x0) / screenWidth - 1.0f;

        float ndcY =
            1.0f - (2.0f * y0) / screenHeight;

        linePixels.push_back({ ndcX, ndcY, 0.0f });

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

    return linePixels;
}

std::vector<Point> generateSquare(Point2D v0, Point2D v1, Point2D v2, Point2D v3, int w, int h, bool useBreseham)
{
    std::vector<Point> pixels;
    auto linefunc = useBreseham ? generateBresenhamLine : generateDDALine;
    auto edge1 = linefunc(v0.x, v0.y, v1.x, v1.y, w, h);
    auto edge2 = linefunc(v1.x, v1.y, v2.x, v2.y, w, h);
    auto edge3 = linefunc(v2.x, v2.y, v3.x, v3.y, w, h);
    auto edge4 = linefunc(v3.x, v3.y, v0.x, v0.y, w, h);

    pixels.insert(pixels.end(), edge1.begin(), edge1.end());
    pixels.insert(pixels.end(), edge2.begin(), edge2.end());
    pixels.insert(pixels.end(), edge3.begin(), edge3.end());
    pixels.insert(pixels.end(), edge4.begin(), edge4.end());
    return pixels;
}

int main ()
{
    std::cout <<" Choose DDA OR BRESENHAM \n";
    std::cout <<" 1. DDA ALGORTHM\n";
    std::cout <<" 2. BRESENHAM ALGORTHM\n";
    std::cout <<" ENTER CHOICE (1 or 2): ";
    int algChoice;
    std::cin >> algChoice;
    bool useBresenham = (algChoice == 2);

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

    Point2D t0, t1, t2, t3;
int panjang, lebar;

std::cout << "Masukkan koordinat A (x y): ";
std::cin >> t0.x >> t0.y;

std::cout << "Masukkan panjang: ";
std::cin >> panjang;

std::cout << "Masukkan lebar: ";
std::cin >> lebar;

t1.x = t0.x + panjang;
t1.y = t0.y;

t2.x = t0.x + panjang;
t2.y = t0.y + lebar;

t3.x = t0.x;
t3.y = t0.y + lebar;

std::cout << "\nKoordinat persegi:\n";
std::cout << "A = (" << t0.x << ", " << t0.y << ")\n";
std::cout << "B = (" << t1.x << ", " << t1.y << ")\n";
std::cout << "C = (" << t2.x << ", " << t2.y << ")\n";
std::cout << "D = (" << t3.x << ", " << t3.y << ")\n";

std::vector<Point> squarePixels =
    generateSquare(
        t0, t1, t2, t3,
        SCR_WIDTH,
        SCR_HEIGHT,
        useBresenham
    );
    
    unsigned int squareVBO, squareVAO;
    glGenVertexArrays(1, &squareVAO);
    glGenBuffers(1, &squareVBO);
    glBindVertexArray(squareVAO);
    glBindBuffer(GL_ARRAY_BUFFER, squareVBO);

glBufferData(
    GL_ARRAY_BUFFER,
    squarePixels.size() * sizeof(Point),
    squarePixels.data(),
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

    glPointSize(5.0f);

    glBindVertexArray(squareVAO);
    glDrawArrays(
        GL_POINTS,
        0,
        squarePixels.size()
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