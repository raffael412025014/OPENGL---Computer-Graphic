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
    float x = (float)x0; //inisialisasi x dengan koordinat x0
    float y = (float)y0; //inisialisasi y dengan koordinat y0

    for(int i = 0; i <= steps; i++) //looping sebanyak jumlah langkah
    {
        int pixelX = std::round(x); //membulatkan nilai x ke integer terdekat
        int pixelY = std::round(y); //membulatkan nilai y ke integer terdekat

        float ndcX = (2.0f * pixelX) / screenWidth - 1.0f; //mengubah koordinat pixel ke koordinat NDC
        float ndcY = (2.0f * pixelY) / screenHeight - 1.0f; //mengubah koordinat pixel ke koordinat NDC
        
        linePixels.push_back({ndcX, ndcY, 0.0f}); //menambahkan titik pixel ke array linePixels
        x+= xInc; //menambahkan increment x ke x
        y+= yInc; //menambahkan increment y ke y
    }
    return linePixels;
}

std::vector<Point> generateBresenhamLine (int x0, int y0, int x1, int y1, int screenWidth, int screenHeight) 
{
    std::vector<Point> linePixels; 
    
    int dx = x1 - x0; 
    int dy = y1 - y0; //menghitung selisih koordinat x dan y
    int p = 2 * dy - dx; //inisialisasi parameter p

    //float x = (float)x0; 
    float y = (float)y0; 

    for(int x = x0; x <= x1; x++) 
    {
        float ndcX = (2.0f * x) / screenWidth - 1.0f; 
        float ndcY = (2.0f * y) / screenHeight - 1.0f;
        linePixels.push_back({ndcX, ndcY, 0.0f}); 

        if (p>=0){
            y++; 
            p += 2 * dy - 2 * dx; 
        } 
        else {
            p += 2 * dy; 
        }
    }
    return linePixels;
} 

std::vector<Point> generateTriangle(Point2D v0, Point2D v1, Point2D v2, int w, int h, bool useBreseham)
{
    std::vector<Point> pixels;
    auto linefunc = useBreseham ? generateBresenhamLine : generateDDALine;
    auto edge1 = linefunc(v0.x, v0.y, v1.x, v1.y, w, h);
    auto edge2 = linefunc(v1.x, v1.y, v2.x, v2.y, w, h);
    auto edge3 = linefunc(v2.x, v2.y, v0.x, v0.y, w, h);

    pixels.insert(pixels.end(), edge1.begin(), edge1.end());
    pixels.insert(pixels.end(), edge2.begin(), edge2.end());
    pixels.insert(pixels.end(), edge3.begin(), edge3.end());
    return pixels;
}

int main ()
{
    std::cout <<"==============================================================\n"; /*ini untuk print*/
    std::cout <<" DRAWING TRIANGLE USING DDA AND BRESENHAM ALGORITHM \n";
    std::cout <<"==============================================================\n\n";

    std::cout <<" Choose DDA OR BRESENHAM \n";
    std::cout <<" 1. DDA ALGORTHM\n";
    std::cout <<" 2. BRESENHAM ALGORTHM\n";
    std::cout <<" ENTER CHOICE (1 or 2): ";
    int algChoice;
    std::cin >> algChoice; /*ini untuk input */
    bool useBresenham = (algChoice == 2);

    // Initialize GLFW
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    };

    // Set GLFW window hints for OpenGL version and profile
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

    // fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // link shaders
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    Point2D t0, t1, t2;
    std::cout << "Enter first coordinates (x y):"; std::cin >> t0.x >> t0.y;
    std::cout << "Enter second coordinates (x y):"; std::cin >> t1.x >> t1.y;
    std::cout << "Enter third coordinates (x y):"; std::cin >> t2.x >> t2.y;
    std::vector<Point> trianglePixels = generateTriangle(t0, t1, t2, SCR_WIDTH, SCR_HEIGHT, useBresenham);
    
    //setup TRIANGLE BUFFER
    unsigned int triVBO, triVAO;
    glGenVertexArrays(1, &triVAO);
    glGenBuffers(1, &triVBO);
    glBindVertexArray(triVAO);
    glBindBuffer(GL_ARRAY_BUFFER, triVBO);
    glBufferData(GL_ARRAY_BUFFER, trianglePixels.size() * sizeof(Point), trianglePixels.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)0);
    glEnableVertexAttribArray(0);

    int colorloc = glGetUniformLocation(shaderProgram, "lineColor");

    while (!glfwWindowShouldClose(window))  {
        if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        glUseProgram(shaderProgram);
        glUniform4f(colorloc, 0.0f, 1.0f, 1.0f, 1.0f);
        glBindVertexArray(triVAO);
        glDrawArrays(GL_POINTS, 0, trianglePixels.size());


        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &triVAO);
    glDeleteBuffers(1, &triVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}