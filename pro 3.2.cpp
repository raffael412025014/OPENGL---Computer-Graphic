
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <vector>
#include <cmath>
#include <iostream>
#include <algorithm>

const int SCR_WIDTH = 800;
const int SCR_HEIGHT = 600;

struct Color {
    unsigned char r, g, b;
};

const Color BG = {25, 25, 25};
const Color WHITE = {255, 255, 255};
const Color RED = {255, 70, 70};
const Color BLUE = {50, 150, 255};
const Color GREEN = {50, 220, 120};
const Color YELLOW = {255, 220, 0};

std::vector<unsigned char> pixelBuff(
    SCR_WIDTH * SCR_HEIGHT * 3, 25
);

struct Object {
    int type; // 1=Garis, 2=Lingkaran, 3=Elips, 4=Persegi
    float x, y;
    float w, h;
    float angle = 0;
    float scale = 1;
    Color color = WHITE;
    Color fill = BG;
};

std::vector<Object> objects;

int tool = 4;
int selected = -1;
bool drawing = false;
double startX, startY;

const char* vertexShaderSource = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aTexCoord;
out vec2 TexCoord;

void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    TexCoord = aTexCoord;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
uniform sampler2D screenTexture;

void main() {
    FragColor = texture(screenTexture, TexCoord);
}
)";

void clearBuff(Color c) {
    for (int i = 0; i < SCR_WIDTH * SCR_HEIGHT; i++) {
        pixelBuff[i * 3] = c.r;
        pixelBuff[i * 3 + 1] = c.g;
        pixelBuff[i * 3 + 2] = c.b;
    }
}

void setPixel(int x, int y, Color c) {
    if (x < 0 || x >= SCR_WIDTH ||
        y < 0 || y >= SCR_HEIGHT) return;

    int i = (y * SCR_WIDTH + x) * 3;
    pixelBuff[i] = c.r;
    pixelBuff[i + 1] = c.g;
    pixelBuff[i + 2] = c.b;
}

Color getPixel(int x, int y) {
    if (x < 0 || x >= SCR_WIDTH ||
        y < 0 || y >= SCR_HEIGHT) return BG;

    int i = (y * SCR_WIDTH + x) * 3;
    return {
        pixelBuff[i],
        pixelBuff[i + 1],
        pixelBuff[i + 2]
    };
}

// Mengubah titik berdasarkan posisi, ukuran, dan rotasi objek
void plot(Object o, int x, int y, Color c) {
    float sx = x * o.scale;
    float sy = y * o.scale;

    float rad = o.angle * 3.14159265f / 180.0f;

    int nx = (int)(o.x + sx * cos(rad) - sy * sin(rad));
    int ny = (int)(o.y + sx * sin(rad) + sy * cos(rad));

    setPixel(nx, ny, c);
}

// Menggambar garis menggunakan algoritma Bresenham
void line(Object o, int x1, int y1, int x2, int y2, Color c) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);

    int sx = x1 < x2 ? 1 : -1;
    int sy = y1 < y2 ? 1 : -1;
    int err = dx - dy;

    while (true) {
        plot(o, x1, y1, c);

        if (x1 == x2 && y1 == y2) break;

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

// Menggambar lingkaran
void circle(Object o, int r, Color c) {
    for (int a = 0; a < 360; a++) {
        float rad = a * 3.14159265f / 180.0f;
        int x = (int)(r * cos(rad));
        int y = (int)(r * sin(rad));
        plot(o, x, y, c);
    }
}

// Menggambar elips
void ellipse(Object o, int rx, int ry, Color c) {
    for (int a = 0; a < 360; a++) {
        float rad = a * 3.14159265f / 180.0f;
        int x = (int)(rx * cos(rad));
        int y = (int)(ry * sin(rad));
        plot(o, x, y, c);
    }
}

// Menggambar persegi dan isi warnanya
void rectangle(Object o) {
    int w = (int)(o.w / 2);
    int h = (int)(o.h / 2);

    // Isi persegi
    if (o.fill.r != BG.r ||
        o.fill.g != BG.g ||
        o.fill.b != BG.b) {
        for (int y = -h; y <= h; y++) {
            for (int x = -w; x <= w; x++) {
                plot(o, x, y, o.fill);
            }
        }
    }

    // Garis tepi
    line(o, -w, -h, w, -h, o.color);
    line(o, w, -h, w, h, o.color);
    line(o, w, h, -w, h, o.color);
    line(o, -w, h, -w, -h, o.color);
}

// Menggambar isi dan garis tepi lingkaran
void drawCircle(Object o) {
    int r = (int)(o.w / 2);

    if (o.fill.r != BG.r ||
        o.fill.g != BG.g ||
        o.fill.b != BG.b) {
        for (int y = -r; y <= r; y++) {
            for (int x = -r; x <= r; x++) {
                if (x * x + y * y <= r * r)
                    plot(o, x, y, o.fill);
            }
        }
    }

    circle(o, r, o.color);
}

// Menggambar isi dan garis tepi elips
void drawEllipse(Object o) {
    int rx = (int)(o.w / 2);
    int ry = (int)(o.h / 2);

    if (rx <= 0 || ry <= 0) return;

    if (o.fill.r != BG.r ||
        o.fill.g != BG.g ||
        o.fill.b != BG.b) {
        for (int y = -ry; y <= ry; y++) {
            for (int x = -rx; x <= rx; x++) {
                float value =
                    (float)(x * x) / (rx * rx) +
                    (float)(y * y) / (ry * ry);

                if (value <= 1.0f)
                    plot(o, x, y, o.fill);
            }
        }
    }

    ellipse(o, rx, ry, o.color);
}

// Menggambar semua objek
void renderObjects() {
    clearBuff(BG);

    for (int i = 0; i < (int)objects.size(); i++) {
        Object o = objects[i];

        if (o.type == 1) {
            line(o, -(int)(o.w / 2), 0,
                 (int)(o.w / 2), 0, o.color);
        }
        else if (o.type == 2) {
            drawCircle(o);
        }
        else if (o.type == 3) {
            drawEllipse(o);
        }
        else if (o.type == 4) {
            rectangle(o);
        }

        // Penanda objek yang dipilih
        if (i == selected) {
            line(o, -5, 0, 5, 0, YELLOW);
            line(o, 0, -5, 0, 5, YELLOW);
        }
    }
}

// Memilih objek berdasarkan area klik
int selectObject(int x, int y) {
    for (int i = (int)objects.size() - 1; i >= 0; i--) {
        Object o = objects[i];

        float dx = x - o.x;
        float dy = y - o.y;

        float rad = -o.angle * 3.14159265f / 180.0f;

        float lx = (dx * cos(rad) - dy * sin(rad)) / o.scale;
        float ly = (dx * sin(rad) + dy * cos(rad)) / o.scale;

        if (o.type == 2) {
            float r = o.w / 2;
            if (lx * lx + ly * ly <= r * r)
                return i;
        }
        else if (o.type == 3) {
            float rx = o.w / 2;
            float ry = o.h / 2;

            if (rx > 0 && ry > 0 &&
                lx * lx / (rx * rx) +
                ly * ly / (ry * ry) <= 1.2f)
                return i;
        }
        else {
            if (abs(lx) <= o.w / 2 + 5 &&
                abs(ly) <= o.h / 2 + 5)
                return i;
        }
    }

    return -1;
}

// Mengisi warna objek yang dipilih
void bucketFill(int x, int y) {
    selected = selectObject(x, y);

    if (selected >= 0) {
        objects[selected].fill = GREEN;
    }
}

void mouseButtonCallback(GLFWwindow* window,
                         int button, int action, int mods) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;

    double mx, my;
    glfwGetCursorPos(window, &mx, &my);

    int x = (int)mx;
    int y = SCR_HEIGHT - 1 - (int)my;

    if (action == GLFW_PRESS) {
        if (tool == 5) {
            selected = selectObject(x, y);
            return;
        }

        if (tool == 6) {
            bucketFill(x, y);
            return;
        }

        drawing = true;
        startX = x;
        startY = y;
    }

    if (action == GLFW_RELEASE && drawing) {
        drawing = false;

        int endX = x;
        int endY = y;

        Object o;
        o.type = tool;
        o.x = (startX + endX) / 2.0f;
        o.y = (startY + endY) / 2.0f;
        o.w = (float)std::max(1.0, fabs(endX - startX));
        o.h = (float)std::max(1.0, fabs(endY - startY));
        o.angle = 0;
        o.scale = 1;
        o.color = WHITE;
        o.fill = BG;

        if (o.type == 1) {
            o.h = 1;
        }

        if (o.type == 2) {
            float r = std::max(o.w, o.h) / 2;
            o.w = r * 2;
            o.h = r * 2;
        }

        objects.push_back(o);
        selected = (int)objects.size() - 1;
    }
}

void keyCallback(GLFWwindow* window, int key,
                 int scancode, int action, int mods) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT)
        return;

    // Memilih alat menggambar
    if (key == GLFW_KEY_1) tool = 1;
    if (key == GLFW_KEY_2) tool = 2;
    if (key == GLFW_KEY_3) tool = 3;
    if (key == GLFW_KEY_4) tool = 4;
    if (key == GLFW_KEY_S) tool = 5;
    if (key == GLFW_KEY_B) tool = 6;

    // Membersihkan canvas
    if (key == GLFW_KEY_C) {
        objects.clear();
        selected = -1;
    }

    // Transformasi objek
    if (selected >= 0 &&
        selected < (int)objects.size()) {
        Object& o = objects[selected];

        if (key == GLFW_KEY_LEFT)  o.x -= 5;
        if (key == GLFW_KEY_RIGHT) o.x += 5;
        if (key == GLFW_KEY_UP)    o.y += 5;
        if (key == GLFW_KEY_DOWN)  o.y -= 5;

        if (key == GLFW_KEY_Q) o.angle -= 10;
        if (key == GLFW_KEY_E) o.angle += 10;

        if (key == GLFW_KEY_EQUAL ||
            key == GLFW_KEY_KP_ADD)
            o.scale += 0.1f;

        if (key == GLFW_KEY_MINUS ||
            key == GLFW_KEY_KP_SUBTRACT)
            o.scale = std::max(0.1f, o.scale - 0.1f);
    }

    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window,
                               int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    std::cout << "=== MINI 2D CAD & VECTOR PAINT EDITOR ===\n";
    std::cout << "1 = Garis\n";
    std::cout << "2 = Lingkaran\n";
    std::cout << "3 = Elips\n";
    std::cout << "4 = Persegi\n";
    std::cout << "S = Select Object\n";
    std::cout << "B = Paint Bucket\n";
    std::cout << "Panah = Pindah objek\n";
    std::cout << "Q / E = Rotasi\n";
    std::cout << "+ / - = Perbesar / Perkecil\n";
    std::cout << "C = Clear Canvas\n";

    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,
                   GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH, SCR_HEIGHT,
        "Mini 2D CAD Editor", NULL, NULL
    );

    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(
        window, framebuffer_size_callback
    );

    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetKeyCallback(window, keyCallback);

    if (!gladLoadGLLoader(
        (GLADloadproc)glfwGetProcAddress))
        return -1;

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertexShaderSource, NULL);
    glCompileShader(vs);

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragmentShaderSource, NULL);
    glCompileShader(fs);

    unsigned int shader = glCreateProgram();
    glAttachShader(shader, vs);
    glAttachShader(shader, fs);
    glLinkProgram(shader);

    glDeleteShader(vs);
    glDeleteShader(fs);

    float vertices[] = {
        -1,  1, 0, 1,
        -1, -1, 0, 0,
         1, -1, 1, 0,

        -1,  1, 0, 1,
         1, -1, 1, 0,
         1,  1, 1, 1
    };

    unsigned int VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices),
                 vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                          4 * sizeof(float),
                          (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                    GL_NEAREST);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    clearBuff(BG);

    while (!glfwWindowShouldClose(window)) {
        renderObjects();

        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
                     SCR_WIDTH, SCR_HEIGHT, 0,
                     GL_RGB, GL_UNSIGNED_BYTE,
                     pixelBuff.data());

        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shader);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shader);

    glfwTerminate();
    return 0;
}
