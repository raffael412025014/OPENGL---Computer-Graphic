
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <vector>
#include <cmath>
#include <queue>
#include <string>
#include <algorithm>
#include <iostream>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

struct Color {
    unsigned char r, g, b;

    bool operator==(const Color& o) const {
        return r == o.r && g == o.g && b == o.b;
    }

    bool operator!=(const Color& o) const {
        return !(*this == o);
    }
};

const Color COLOR_BG = {25, 25, 25};
const Color COLOR_BORDER = {255, 255, 255};
const Color COLOR_SELECT = {255, 220, 0};
const Color COLOR_PREVIEW = {0, 255, 200};

const Color palette[5] = {
    {255, 80, 80},
    {80, 220, 80},
    {80, 140, 255},
    {255, 160, 40},
    {190, 90, 255}
};

std::vector<unsigned char> pixelBuff(
    SCR_WIDTH * SCR_HEIGHT * 3, 25
);

void clearBuff(Color color) {
    for (std::size_t i = 0; i < SCR_WIDTH * SCR_HEIGHT; i++) {
        pixelBuff[i * 3] = color.r;
        pixelBuff[i * 3 + 1] = color.g;
        pixelBuff[i * 3 + 2] = color.b;
    }
}

void setPixel(int x, int y, Color color) {
    if (x >= 0 && x < (int)SCR_WIDTH &&
        y >= 0 && y < (int)SCR_HEIGHT) {
        int idx = (y * SCR_WIDTH + x) * 3;

        pixelBuff[idx] = color.r;
        pixelBuff[idx + 1] = color.g;
        pixelBuff[idx + 2] = color.b;
    }
}

Color getPixel(int x, int y) {
    if (x >= 0 && x < (int)SCR_WIDTH &&
        y >= 0 && y < (int)SCR_HEIGHT) {
        int idx = (y * SCR_WIDTH + x) * 3;

        return {
            pixelBuff[idx],
            pixelBuff[idx + 1],
            pixelBuff[idx + 2]
        };
    }

    return COLOR_BG;
}

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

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

typedef std::vector<glm::vec2> Part;

enum Tool {
    LINE = 1,
    CIRCLE = 2,
    ELLIPSE = 3,
    SELECT = 4,
    BOUNDARY = 5,
    FLOOD = 6
};

struct Fill {
    glm::vec2 seed;
    Color color;
    int method;
};

struct Shape {
    std::vector<Part> parts;
    glm::vec2 pos = {0, 0};
    float angle = 0;
    float sx = 1, sy = 1;
    std::vector<Fill> fills;
};

std::vector<Shape> shapes;
int selected = -1;
int tool = LINE;
int colorIdx = 0;
bool dragging = false;
glm::vec2 dragStart;

void drawLine(int x0, int y0, int x1, int y1, Color color) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;

    while (true) {
        setPixel(x0, y0, color);

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

std::vector<glm::vec2> circleQuarter(int r) {
    std::vector<glm::vec2> first, second;

    int x = 0;
    int y = r;
    int p = 1 - r;

    while (x <= y) {
        first.push_back({(float)x, (float)y});

        if (x != y) {
            second.push_back({(float)y, (float)x});
        }

        x++;

        if (p < 0) {
            p += 2 * x + 1;
        } else {
            y--;
            p += 2 * (x - y) + 1;
        }
    }

    first.insert(
        first.end(),
        second.rbegin(),
        second.rend()
    );

    return first;
}

std::vector<glm::vec2> ellipseQuarter(int rx, int ry) {
    std::vector<glm::vec2> q;

    float rx2 = (float)rx * rx;
    float ry2 = (float)ry * ry;

    int x = 0;
    int y = ry;

    float dx = 0;
    float dy = 2 * rx2 * y;

    float p1 = ry2 - rx2 * ry + 0.25f * rx2;

    q.push_back({(float)x, (float)y});

    while (dx < dy) {
        x++;
        dx += 2 * ry2;

        if (p1 < 0) {
            p1 += dx + ry2;
        } else {
            y--;
            dy -= 2 * rx2;
            p1 += dx - dy + ry2;
        }

        q.push_back({(float)x, (float)y});
    }

    float p2 =
        ry2 * (x + 0.5f) * (x + 0.5f) +
        rx2 * (y - 1.0f) * (y - 1.0f) -
        rx2 * ry2;

    while (y > 0) {
        y--;
        dy -= 2 * rx2;

        if (p2 > 0) {
            p2 += rx2 - dy;
        } else {
            x++;
            dx += 2 * ry2;
            p2 += dx - dy + rx2;
        }

        q.push_back({(float)x, (float)y});
    }

    return q;
}

Part fullContour(
    const std::vector<glm::vec2>& q,
    float cx,
    float cy
) {
    Part c;

    for (auto it = q.begin(); it != q.end(); ++it) {
        c.push_back({cx + it->x, cy + it->y});
    }

    for (auto it = q.rbegin(); it != q.rend(); ++it) {
        c.push_back({cx + it->x, cy - it->y});
    }

    for (auto it = q.begin(); it != q.end(); ++it) {
        c.push_back({cx - it->x, cy - it->y});
    }

    for (auto it = q.rbegin(); it != q.rend(); ++it) {
        c.push_back({cx - it->x, cy + it->y});
    }

    return c;
}

void addLine(
    Shape& s,
    float x0, float y0,
    float x1, float y1
) {
    s.parts.push_back({{x0, y0}, {x1, y1}});
}

void addCircle(Shape& s, float cx, float cy, int r) {
    s.parts.push_back(
        fullContour(circleQuarter(r), cx, cy)
    );
}

void addEllipse(
    Shape& s,
    float cx, float cy,
    int rx, int ry
) {
    s.parts.push_back(
        fullContour(ellipseQuarter(rx, ry), cx, cy)
    );
}

glm::mat3 getMatrix(const Shape& s) {
    float a = glm::radians(s.angle);

    float c = std::cos(a);
    float n = std::sin(a);

    glm::mat3 T(
        1, 0, 0,
        0, 1, 0,
        s.pos.x, s.pos.y, 1
    );

    glm::mat3 R(
        c, n, 0,
        -n, c, 0,
        0, 0, 1
    );

    glm::mat3 S(
        s.sx, 0, 0,
        0, s.sy, 0,
        0, 0, 1
    );

    return T * R * S;
}

glm::vec2 transformPoint(
    const glm::mat3& M,
    glm::vec2 p
) {
    return glm::vec2(M * glm::vec3(p, 1.0f));
}

void drawShape(const Shape& s, Color color) {
    glm::mat3 M = getMatrix(s);

    for (const auto& part : s.parts) {
        int n = (int)part.size();

        if (n < 2) {
            continue;
        }

        int segments = (n == 2) ? 1 : n;

        for (int i = 0; i < segments; i++) {
            glm::vec2 a = transformPoint(M, part[i]);

            glm::vec2 b = transformPoint(
                M, part[(i + 1) % n]
            );

            drawLine(
                (int)std::round(a.x),
                (int)std::round(a.y),
                (int)std::round(b.x),
                (int)std::round(b.y),
                color
            );
        }
    }
}

std::vector<unsigned char> visited(
    SCR_WIDTH * SCR_HEIGHT, 0
);

bool boundaryFill(
    int seedX, int seedY,
    Color fillColor,
    Color boundaryColor
) {
    if (seedX < 0 || seedX >= (int)SCR_WIDTH ||
        seedY < 0 || seedY >= (int)SCR_HEIGHT) {
        return false;
    }

    if (getPixel(seedX, seedY) == boundaryColor) {
        return false;
    }

    std::fill(visited.begin(), visited.end(), 0);

    std::vector<glm::ivec2> region;
    std::queue<glm::ivec2> q;

    int dx[] = {1, -1, 0, 0};
    int dy[] = {0, 0, 1, -1};

    visited[seedY * SCR_WIDTH + seedX] = 1;
    q.push({seedX, seedY});

    while (!q.empty()) {
        glm::ivec2 p = q.front();
        q.pop();

        // Boundary-Fill dibatalkan jika area bocor ke tepi layar.
        if (p.x == 0 || p.y == 0 ||
            p.x == (int)SCR_WIDTH - 1 ||
            p.y == (int)SCR_HEIGHT - 1) {
            return false;
        }

        region.push_back(p);

        for (int i = 0; i < 4; i++) {
            int nx = p.x + dx[i];
            int ny = p.y + dy[i];

            if (nx < 0 || nx >= (int)SCR_WIDTH ||
                ny < 0 || ny >= (int)SCR_HEIGHT) {
                continue;
            }

            int index = ny * SCR_WIDTH + nx;

            if (visited[index]) {
                continue;
            }

            if (getPixel(nx, ny) == boundaryColor) {
                continue;
            }

            visited[index] = 1;
            q.push({nx, ny});
        }
    }

    for (const auto& p : region) {
        setPixel(p.x, p.y, fillColor);
    }

    return true;
}

// PERBAIKAN FLOOD-FILL
// Mengisi area berdasarkan warna awal dan tidak membatalkan
// pewarnaan hanya karena area mencapai tepi layar.
bool floodFill(
    int seedX, int seedY,
    Color fillColor,
    Color oldColor
) {
    if (seedX < 0 || seedX >= (int)SCR_WIDTH ||
        seedY < 0 || seedY >= (int)SCR_HEIGHT) {
        return false;
    }

    if (getPixel(seedX, seedY) != oldColor) {
        return false;
    }

    if (fillColor == oldColor) {
        return true;
    }

    std::fill(visited.begin(), visited.end(), 0);

    std::queue<glm::ivec2> q;
    std::vector<glm::ivec2> region;

    int dx[] = {1, -1, 0, 0};
    int dy[] = {0, 0, 1, -1};

    visited[seedY * SCR_WIDTH + seedX] = 1;
    q.push({seedX, seedY});

    while (!q.empty()) {
        glm::ivec2 p = q.front();
        q.pop();

        region.push_back(p);

        for (int i = 0; i < 4; i++) {
            int nx = p.x + dx[i];
            int ny = p.y + dy[i];

            if (nx < 0 || nx >= (int)SCR_WIDTH ||
                ny < 0 || ny >= (int)SCR_HEIGHT) {
                continue;
            }

            int index = ny * SCR_WIDTH + nx;

            if (visited[index]) {
                continue;
            }

            if (getPixel(nx, ny) != oldColor) {
                continue;
            }

            visited[index] = 1;
            q.push({nx, ny});
        }
    }

    for (const auto& p : region) {
        setPixel(p.x, p.y, fillColor);
    }

    return true;
}

void applyFills(const Shape& s) {
    glm::mat3 M = getMatrix(s);

    for (const auto& f : s.fills) {
        glm::vec2 p = transformPoint(M, f.seed);

        int x = (int)std::round(p.x);
        int y = (int)std::round(p.y);

        if (x < 0 || x >= (int)SCR_WIDTH ||
            y < 0 || y >= (int)SCR_HEIGHT) {
            continue;
        }

        if (f.method == BOUNDARY) {
            boundaryFill(x, y, f.color, COLOR_BORDER);
        } else if (f.method == FLOOD) {
            Color oldColor = getPixel(x, y);

            if (oldColor != COLOR_BORDER) {
                floodFill(x, y, f.color, oldColor);
            }
        }
    }
}

Shape makeShape(
    int type,
    glm::vec2 a,
    glm::vec2 b
) {
    Shape s;
    s.pos = a;

    if (type == LINE) {
        s.pos = (a + b) / 2.0f;
        s.parts.push_back({a - s.pos, b - s.pos});
    } else if (type == CIRCLE) {
        int r = std::max(
            1, (int)glm::distance(a, b)
        );

        addCircle(s, 0, 0, r);
    } else {
        int rx = std::max(
            1, (int)std::abs(b.x - a.x)
        );

        int ry = std::max(
            1, (int)std::abs(b.y - a.y)
        );

        addEllipse(s, 0, 0, rx, ry);
    }

    return s;
}

Shape makeHouse(glm::vec2 c) {
    Shape s;
    s.pos = c;

    addLine(s, -50, -40, 50, -40);
    addLine(s, 50, -40, 50, 20);
    addLine(s, 50, 20, -50, 20);
    addLine(s, -50, 20, -50, -40);

    addLine(s, -60, 20, 60, 20);
    addLine(s, 60, 20, 0, 70);
    addLine(s, 0, 70, -60, 20);

    addLine(s, -12, -40, 12, -40);
    addLine(s, 12, -40, 12, -5);
    addLine(s, 12, -5, -12, -5);
    addLine(s, -12, -5, -12, -40);

    addCircle(s, -30, -10, 10);
    addCircle(s, 30, -10, 10);
    addEllipse(s, 0, 42, 14, 9);

    return s;
}

Shape makeCar(glm::vec2 c) {
    Shape s;
    s.pos = c;

    addLine(s, -60, -15, 60, -15);
    addLine(s, 60, -15, 60, 10);
    addLine(s, 60, 10, -60, 10);
    addLine(s, -60, 10, -60, -15);

    addLine(s, -35, 10, -20, 35);
    addLine(s, -20, 35, 25, 35);
    addLine(s, 25, 35, 40, 10);

    addCircle(s, -35, -25, 10);
    addCircle(s, 35, -25, 10);
    addEllipse(s, 50, -2, 6, 4);

    return s;
}

bool hitShape(const Shape& s, glm::vec2 m) {
    glm::mat3 M = getMatrix(s);

    if (s.parts.size() == 1 &&
        s.parts[0].size() == 2) {
        glm::vec2 a = transformPoint(M, s.parts[0][0]);
        glm::vec2 b = transformPoint(M, s.parts[0][1]);

        glm::vec2 ab = b - a;
        float denom = glm::dot(ab, ab);

        if (denom < 0.0001f) {
            return glm::distance(m, a) < 6.0f;
        }

        float t = glm::clamp(
            glm::dot(m - a, ab) / denom,
            0.0f, 1.0f
        );

        return glm::distance(m, a + t * ab) < 6.0f;
    }

    glm::vec2 local = transformPoint(glm::inverse(M), m);

    glm::vec2 lo(1e9f);
    glm::vec2 hi(-1e9f);

    for (const auto& part : s.parts) {
        for (const auto& p : part) {
            lo = glm::min(lo, p);
            hi = glm::max(hi, p);
        }
    }

    return local.x >= lo.x && local.x <= hi.x &&
           local.y >= lo.y && local.y <= hi.y;
}

int findShape(glm::vec2 m) {
    for (int i = (int)shapes.size() - 1; i >= 0; i--) {
        if (hitShape(shapes[i], m)) {
            return i;
        }
    }

    return -1;
}

void drawScene() {
    clearBuff(COLOR_BG);

    for (const auto& s : shapes) {
        drawShape(s, COLOR_BORDER);
        applyFills(s);
    }
}

void redraw(glm::vec2 mouse) {
    drawScene();

    if (selected >= 0 &&
        selected < (int)shapes.size()) {
        drawShape(shapes[selected], COLOR_SELECT);
    }

    if (dragging) {
        drawShape(
            makeShape(tool, dragStart, mouse),
            COLOR_PREVIEW
        );
    }

    for (int y = 0; y < 20; y++) {
        for (int x = 0; x < 20; x++) {
            setPixel(
                10 + x,
                SCR_HEIGHT - 30 + y,
                palette[colorIdx]
            );
        }
    }
}

void addFill(Shape& s, glm::vec2 click) {
    drawScene();

    int x = (int)std::round(click.x);
    int y = (int)std::round(click.y);

    if (x < 0 || x >= (int)SCR_WIDTH ||
        y < 0 || y >= (int)SCR_HEIGHT) {
        return;
    }

    Color c = palette[colorIdx];
    bool ok = false;

    if (tool == BOUNDARY) {
        ok = boundaryFill(
            x, y, c, COLOR_BORDER
        );
    } else if (tool == FLOOD) {
        Color oldColor = getPixel(x, y);

        if (oldColor != COLOR_BORDER) {
            ok = floodFill(x, y, c, oldColor);
        }
    }

    if (!ok) {
        std::cout
            << "Pewarnaan gagal. Klik area di dalam objek tertutup.\n";
        return;
    }

    glm::vec2 seed = transformPoint(
        glm::inverse(getMatrix(s)),
        click
    );

    s.fills.push_back({seed, c, tool});
}

glm::vec2 getMouse(GLFWwindow* window) {
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);

    return glm::vec2(
        (float)mx,
        (float)(SCR_HEIGHT - 1) - (float)my
    );
}

void framebuffer_size_callback(
    GLFWwindow* window,
    int width,
    int height
) {
    glViewport(0, 0, width, height);
}

void key_callback(
    GLFWwindow* window,
    int key,
    int scancode,
    int action,
    int mods
) {
    if (action != GLFW_PRESS) {
        return;
    }

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, true);
    }

    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_6) {
        tool = key - GLFW_KEY_0;
        dragging = false;

        const char* names[] = {
            "", "Garis", "Lingkaran", "Elips",
            "Pilih Objek", "Bucket (Boundary-Fill)",
            "Bucket (Flood-Fill)"
        };

        glfwSetWindowTitle(
            window,
            (std::string("Mini 2D CAD - Alat: ") +
             names[tool]).c_str()
        );
    }

    if (key == GLFW_KEY_7 || key == GLFW_KEY_8) {
        glm::vec2 m = getMouse(window);

        shapes.push_back(
            key == GLFW_KEY_7 ? makeHouse(m) : makeCar(m)
        );

        selected = (int)shapes.size() - 1;
    }

    if (key == GLFW_KEY_C) {
        colorIdx = (colorIdx + 1) % 5;
    }

    if ((key == GLFW_KEY_DELETE ||
         key == GLFW_KEY_BACKSPACE) &&
        selected >= 0 &&
        selected < (int)shapes.size()) {
        shapes.erase(shapes.begin() + selected);
        selected = -1;
    }
}

void mouse_button_callback(
    GLFWwindow* window,
    int button,
    int action,
    int mods
) {
    glm::vec2 m = getMouse(window);

    if (button == GLFW_MOUSE_BUTTON_LEFT &&
        action == GLFW_PRESS) {
        if (tool <= ELLIPSE) {
            dragging = true;
            dragStart = m;
        } else {
            int hit = findShape(m);

            if (tool == SELECT) {
                selected = hit;
            } else if (hit >= 0) {
                addFill(shapes[hit], m);
            }
        }
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT &&
        action == GLFW_RELEASE && dragging) {
        dragging = false;

        if (glm::distance(dragStart, m) > 2.0f) {
            shapes.push_back(
                makeShape(tool, dragStart, m)
            );

            selected = (int)shapes.size() - 1;
        }
    }
}

void processInput(GLFWwindow* window) {
    if (selected < 0 ||
        selected >= (int)shapes.size()) {
        return;
    }

    Shape& s = shapes[selected];

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        s.pos.x += 2.0f;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        s.pos.x -= 2.0f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        s.pos.y += 2.0f;

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        s.pos.y -= 2.0f;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        s.angle += 1.5f;

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        s.angle -= 1.5f;

    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        s.sx += 0.01f;
        s.sy += 0.01f;
    }

    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        s.sx = std::max(0.3f, s.sx - 0.01f);
        s.sy = std::max(0.3f, s.sy - 0.01f);
    }
}

void setupVAO(
    unsigned int& vao,
    unsigned int& vbo,
    const float* vertices,
    size_t sizeByte
) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeByte,
        vertices,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)0
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

int main() {
    std::cout
        << "=============================================\n"
        << "       MINI 2D CAD & VECTOR PAINT EDITOR     \n"
        << "=============================================\n"
        << " [1] Garis       [2] Lingkaran   [3] Elips\n"
        << " [4] Pilih objek\n"
        << " [5] Boundary-Fill   [6] Flood-Fill\n"
        << " [7] Rumah       [8] Mobil\n"
        << " [C] Ganti warna isi\n"
        << " [W/A/S/D] Pindah objek\n"
        << " [Q/E] Putar objek\n"
        << " [Z/X] Besar/Kecil\n"
        << " [DEL] Hapus objek   [ESC] Keluar\n"
        << "=============================================\n";

    if (!glfwInit()) {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "Mini 2D CAD - Alat: Garis",
        NULL,
        NULL
    );

    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(
        window, framebuffer_size_callback
    );

    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(
        window, mouse_button_callback
    );

    if (!gladLoadGLLoader(
        (GLADloadproc)glfwGetProcAddress
    )) {
        glfwTerminate();
        return -1;
    }

    unsigned int vertexShader =
        glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(
        vertexShader, 1, &vertexShaderSource, NULL
    );
    glCompileShader(vertexShader);

    unsigned int fragmentShader =
        glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(
        fragmentShader, 1, &fragmentShaderSource, NULL
    );
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    float quadVertices[] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,

        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f
    };

    unsigned int sqVAO, sqVBO;

    setupVAO(
        sqVAO, sqVBO,
        quadVertices, sizeof(quadVertices)
    );

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    while (!glfwWindowShouldClose(window)) {
        processInput(window);
        redraw(getMouse(window));

        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGB,
            SCR_WIDTH,
            SCR_HEIGHT,
            0,
            GL_RGB,
            GL_UNSIGNED_BYTE,
            pixelBuff.data()
        );

        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(sqVAO);

        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}
