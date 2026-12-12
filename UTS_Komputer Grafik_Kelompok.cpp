// =====================================================================
//  MINI 2D CAD & VECTOR PAINT EDITOR  (UTS Komputer Grafik - Ide 1)
//
//  3 PILAR YANG WAJIB (sesuai ketentuan):
//  1. Rasterisasi manual : Bresenham Line, Midpoint Circle, Midpoint Ellipse
//     -> hanya 3 objek dasar: GARIS, LINGKARAN, ELIPS
//     -> 2 objek kompleks dari gabungan 3 objek dasar: RUMAH dan MOBIL
//  2. Transformasi 2D    : Translasi, Rotasi, Skala  ->  M = T x R x S (glm::mat3)
//  3. Pewarnaan          : Boundary-Fill dan Flood-Fill (paint bucket)
//
//  Semua gambar dibuat manual per-piksel di pixelBuff, lalu dikirim ke
//  layar sebagai texture (sama seperti kode referensi).
// =====================================================================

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

// ---------------------------------------------------------------------
//  Warna & buffer piksel
// ---------------------------------------------------------------------

struct Color {
    unsigned char r, g, b;
    bool operator==(const Color& o) const { return r == o.r && g == o.g && b == o.b; }
    bool operator!=(const Color& o) const { return !(*this == o); }
};

const Color COLOR_BG      = {25, 25, 25};     // warna latar
const Color COLOR_BORDER  = {255, 255, 255};  // warna garis tepi objek (boundary color)
const Color COLOR_SELECT  = {255, 220, 0};    // sorotan objek yang sedang dipilih
const Color COLOR_PREVIEW = {0, 255, 200};    // pratinjau saat drag mouse
const Color palette[5] = {{255, 80, 80}, {80, 220, 80}, {80, 140, 255}, {255, 160, 40}, {190, 90, 255}};

std::vector<unsigned char> pixelBuff(SCR_WIDTH * SCR_HEIGHT * 3, 25);

// Mengisi seluruh buffer dengan satu warna (membersihkan layar)
void clearBuff(Color color) {
    for (std::size_t i = 0; i < SCR_WIDTH * SCR_HEIGHT; i++) {
        pixelBuff[i * 3 + 0] = color.r;
        pixelBuff[i * 3 + 1] = color.g;
        pixelBuff[i * 3 + 2] = color.b;
    }
}

// Menyalakan 1 piksel (diabaikan kalau di luar layar)
void setPixel(int x, int y, Color color) {
    if (x >= 0 && x < (int)SCR_WIDTH && y >= 0 && y < (int)SCR_HEIGHT) {
        int idx = (y * SCR_WIDTH + x) * 3;
        pixelBuff[idx + 0] = color.r;
        pixelBuff[idx + 1] = color.g;
        pixelBuff[idx + 2] = color.b;
    }
}

// Membaca warna 1 piksel (di luar layar dianggap warna latar)
Color getPixel(int x, int y) {
    if (x >= 0 && x < (int)SCR_WIDTH && y >= 0 && y < (int)SCR_HEIGHT) {
        int idx = (y * SCR_WIDTH + x) * 3;
        return {pixelBuff[idx + 0], pixelBuff[idx + 1], pixelBuff[idx + 2]};
    }
    return COLOR_BG;
}

// ---------------------------------------------------------------------
//  Shader (menampilkan texture satu layar penuh, sama seperti referensi)
// ---------------------------------------------------------------------
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    layout (location = 1) in vec2 aTexCoord;
    out vec2 TexCoord;
    void main()
    {
       gl_Position = vec4(aPos, 0.0, 1.0);
       TexCoord = aTexCoord;
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec2 TexCoord;
    uniform sampler2D screenTexture;
    void main()
    {
       FragColor = texture(screenTexture, TexCoord);
    }
)";

// ---------------------------------------------------------------------
//  Data objek
//
//  Part  = satu bagian gambar, berupa daftar titik dalam koordinat LOKAL
//          (pusat objek = (0,0)).
//          - Part berisi 2 titik  -> sebuah GARIS
//          - Part berisi >2 titik -> kontur TERTUTUP (lingkaran / elips)
//  Shape = kumpulan Part + parameter transformasi (pos, angle, sx, sy)
//          + daftar warna isi (Fill).
//          Objek dasar punya 1 part, objek kompleks (rumah/mobil) punya banyak part.
// ---------------------------------------------------------------------
typedef std::vector<glm::vec2> Part;

enum Tool { LINE = 1, CIRCLE = 2, ELLIPSE = 3, SELECT = 4, BOUNDARY = 5, FLOOD = 6 };

struct Fill {
    glm::vec2 seed;     // titik seed dalam koordinat LOKAL (ikut bertransformasi)
    Color color;
    int method;         // BOUNDARY atau FLOOD
};

struct Shape {
    std::vector<Part> parts;
    glm::vec2 pos = {0, 0};       // T : translasi (posisi pusat objek)
    float angle = 0;              // R : sudut rotasi (derajat)
    float sx = 1, sy = 1;         // S : skala sumbu x dan y
    std::vector<Fill> fills;
};

std::vector<Shape> shapes;
int selected = -1;                // index objek terpilih (-1 = tidak ada)
int tool = LINE;                  // alat yang sedang aktif
int colorIdx = 0;                 // warna isi yang sedang dipakai
bool dragging = false;            // sedang drag mouse untuk garis/lingkaran/elips
glm::vec2 dragStart;

// ---------------------------------------------------------------------
//  1. ALGORITMA PENGGAMBARAN
// ---------------------------------------------------------------------

// Bresenham Line: menggambar garis (x0,y0)-(x1,y1) memakai bilangan bulat saja.
// 'err' menyimpan selisih jarak garis asli ke piksel; tiap langkah kita
// putuskan maju ke arah x, y, atau keduanya.
void drawLine(int x0, int y0, int x1, int y1, Color color) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        setPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

// Midpoint Circle: hitung 1/8 lingkaran (dari (0,r) sampai x = y),
// lalu cerminkan terhadap garis y = x sehingga jadi 1/4 lingkaran
// (urut dari titik (0,r) sampai (r,0)).
std::vector<glm::vec2> circleQuarter(int r) {
    std::vector<glm::vec2> first, second;
    int x = 0, y = r;
    int p = 1 - r;                                   // parameter keputusan awal
    while (x <= y) {
        first.push_back({(float)x, (float)y});
        if (x != y) second.push_back({(float)y, (float)x});   // cermin terhadap y = x
        x++;
        if (p < 0) p += 2 * x + 1;                   // titik tengah di dalam -> y tetap
        else { y--; p += 2 * (x - y) + 1; }          // titik tengah di luar  -> y turun
    }
    first.insert(first.end(), second.rbegin(), second.rend());
    return first;
}

// Midpoint Ellipse: Region 1 (kemiringan < 1, x berjalan) lalu
// Region 2 (kemiringan > 1, y berjalan). Hasilnya 1/4 elips dari (0,ry) ke (rx,0).
std::vector<glm::vec2> ellipseQuarter(int rx, int ry) {
    std::vector<glm::vec2> q;
    float rx2 = (float)rx * rx, ry2 = (float)ry * ry;
    int x = 0, y = ry;
    float dx = 0, dy = 2 * rx2 * y;
    float p1 = ry2 - rx2 * ry + 0.25f * rx2;         // parameter keputusan Region 1
    q.push_back({(float)x, (float)y});

    while (dx < dy) {                                // Region 1
        x++;
        dx += 2 * ry2;
        if (p1 < 0) p1 += dx + ry2;
        else { y--; dy -= 2 * rx2; p1 += dx - dy + ry2; }
        q.push_back({(float)x, (float)y});
    }

    // parameter keputusan Region 2
    float p2 = ry2 * (x + 0.5f) * (x + 0.5f) + rx2 * (y - 1.0f) * (y - 1.0f) - rx2 * ry2;
    while (y > 0) {                                  // Region 2
        y--;
        dy -= 2 * rx2;
        if (p2 > 0) p2 += rx2 - dy;
        else { x++; dx += 2 * ry2; p2 += dx - dy + rx2; }
        q.push_back({(float)x, (float)y});
    }
    return q;
}

// Menyusun 1/4 kontur menjadi kontur penuh (4 kuadran, tersambung berurutan).
// cx, cy = geser pusat (dipakai untuk jendela rumah, roda & lampu mobil)
Part fullContour(const std::vector<glm::vec2>& q, float cx, float cy) {
    Part c;
    for (auto it = q.begin();  it != q.end();  ++it) c.push_back({cx + it->x, cy + it->y});
    for (auto it = q.rbegin(); it != q.rend(); ++it) c.push_back({cx + it->x, cy - it->y});
    for (auto it = q.begin();  it != q.end();  ++it) c.push_back({cx - it->x, cy - it->y});
    for (auto it = q.rbegin(); it != q.rend(); ++it) c.push_back({cx - it->x, cy + it->y});
    return c;
}

// Pembantu: tambahkan GARIS / LINGKARAN / ELIPS (posisi lokal) ke sebuah objek.
// Dipakai untuk menyusun objek kompleks dari 3 bentuk dasar.
void addLine(Shape& s, float x0, float y0, float x1, float y1) {
    s.parts.push_back({{x0, y0}, {x1, y1}});
}
void addCircle(Shape& s, float cx, float cy, int r) {
    s.parts.push_back(fullContour(circleQuarter(r), cx, cy));
}
void addEllipse(Shape& s, float cx, float cy, int rx, int ry) {
    s.parts.push_back(fullContour(ellipseQuarter(rx, ry), cx, cy));
}

// ---------------------------------------------------------------------
//  2. TRANSFORMASI 2D KOMPOSIT:  M = T x R x S
//     (titik diskalakan dulu, lalu diputar terhadap pusat lokal, lalu digeser)
// ---------------------------------------------------------------------
glm::mat3 getMatrix(const Shape& s) {
    float a = glm::radians(s.angle);
    float c = std::cos(a), n = std::sin(a);

    // glm::mat3(kolom1, kolom2, kolom3) -> ditulis per KOLOM
    glm::mat3 T(1, 0, 0,   0, 1, 0,   s.pos.x, s.pos.y, 1);    // translasi
    glm::mat3 R(c, n, 0,  -n, c, 0,   0, 0, 1);                 // rotasi (pivot = pusat lokal)
    glm::mat3 S(s.sx, 0, 0,   0, s.sy, 0,   0, 0, 1);           // skala (sx dan sy terpisah)
    return T * R * S;
}

// Mengalikan matriks 3x3 dengan titik (x, y, 1)
glm::vec2 transformPoint(const glm::mat3& M, glm::vec2 p) {
    return glm::vec2(M * glm::vec3(p, 1.0f));
}

// Gambar semua part objek: titik lokal -> kali matriks M -> sambung dengan Bresenham
void drawShape(const Shape& s, Color color) {
    glm::mat3 M = getMatrix(s);
    for (const auto& part : s.parts) {
        int n = part.size();
        int segments = (n == 2) ? 1 : n;             // 2 titik = 1 garis, selain itu kontur tertutup
        for (int i = 0; i < segments; i++) {
            glm::vec2 a = transformPoint(M, part[i]);
            glm::vec2 b = transformPoint(M, part[(i + 1) % n]);
            drawLine((int)std::round(a.x), (int)std::round(a.y),
                     (int)std::round(b.x), (int)std::round(b.y), color);
        }
    }
}

// ---------------------------------------------------------------------
//  3. ALGORITMA PEWARNAAN
//  Keduanya menyebar ke 4 arah (BFS). Ada pengaman: kalau area ternyata
//  tidak tertutup (menyebar sampai tepi layar) warna TIDAK jadi dipakai.
//  Hasil: true = berhasil diwarnai, false = area bocor / seed tidak valid.
// ---------------------------------------------------------------------
std::vector<unsigned char> visited(SCR_WIDTH * SCR_HEIGHT, 0);   // penanda piksel yang sudah dikunjungi

bool onScreenEdge(glm::ivec2 p) {
    return p.x == 0 || p.y == 0 || p.x == (int)SCR_WIDTH - 1 || p.y == (int)SCR_HEIGHT - 1;
}

// Boundary-Fill: menyebar ke segala arah, berhenti kalau ketemu warna tepi (boundaryColor)
bool boundaryFill(int seedX, int seedY, Color fillColor, Color boundaryColor) {
    if (seedX < 0 || seedX >= (int)SCR_WIDTH || seedY < 0 || seedY >= (int)SCR_HEIGHT) return false;
    if (getPixel(seedX, seedY) == boundaryColor) return false;

    std::fill(visited.begin(), visited.end(), 0);
    std::vector<glm::ivec2> region;                  // semua piksel yang akan diwarnai
    std::queue<glm::ivec2> q;
    int dx[] = {1, -1, 0, 0};
    int dy[] = {0, 0, 1, -1};

    visited[seedY * SCR_WIDTH + seedX] = 1;
    q.push({seedX, seedY});
    while (!q.empty()) {
        glm::ivec2 p = q.front();
        q.pop();
        if (onScreenEdge(p)) return false;           // bocor -> batal
        region.push_back(p);
        for (int i = 0; i < 4; i++) {
            int nx = p.x + dx[i], ny = p.y + dy[i];
            if (nx < 0 || nx >= (int)SCR_WIDTH || ny < 0 || ny >= (int)SCR_HEIGHT) continue;
            if (visited[ny * SCR_WIDTH + nx]) continue;
            if (getPixel(nx, ny) == boundaryColor) continue;      // ketemu tepi -> berhenti
            visited[ny * SCR_WIDTH + nx] = 1;
            q.push({nx, ny});
        }
    }
    for (const auto& p : region) setPixel(p.x, p.y, fillColor);
    return true;
}

// Flood-Fill: menyebar ke segala arah, hanya mengganti piksel yang warnanya sama dengan oldColor
bool floodFill(int seedX, int seedY, Color fillColor, Color oldColor) {
    if (seedX < 0 || seedX >= (int)SCR_WIDTH || seedY < 0 || seedY >= (int)SCR_HEIGHT) return false;
    if (getPixel(seedX, seedY) != oldColor) return false;
    if (fillColor == oldColor) return true;          // sudah berwarna itu, tidak ada yang perlu diubah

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
        if (onScreenEdge(p)) return false;           // bocor -> batal
        region.push_back(p);
        for (int i = 0; i < 4; i++) {
            int nx = p.x + dx[i], ny = p.y + dy[i];
            if (nx < 0 || nx >= (int)SCR_WIDTH || ny < 0 || ny >= (int)SCR_HEIGHT) continue;
            if (visited[ny * SCR_WIDTH + nx]) continue;
            if (getPixel(nx, ny) != oldColor) continue;           // hanya warna lama
            visited[ny * SCR_WIDTH + nx] = 1;
            q.push({nx, ny});
        }
    }
    for (const auto& p : region) setPixel(p.x, p.y, fillColor);
    return true;
}

// Jalankan isian milik satu objek. Seed disimpan di koordinat lokal,
// jadi saat objek digeser/diputar/diskala isiannya ikut berpindah.
// (dipanggil setiap frame setelah garis tepi objek digambar)
void applyFills(const Shape& s) {
    glm::mat3 M = getMatrix(s);
    for (const auto& f : s.fills) {
        glm::vec2 p = transformPoint(M, f.seed);
        int x = (int)std::round(p.x), y = (int)std::round(p.y);
        if (f.method == BOUNDARY) boundaryFill(x, y, f.color, COLOR_BORDER);
        else if (getPixel(x, y) != COLOR_BORDER) floodFill(x, y, f.color, getPixel(x, y));
    }
}

// ---------------------------------------------------------------------
//  Membuat objek
// ---------------------------------------------------------------------

// OBJEK DASAR: garis / lingkaran / elips dari titik awal a dan titik akhir b (hasil drag mouse)
Shape makeShape(int type, glm::vec2 a, glm::vec2 b) {
    Shape s;
    s.pos = a;
    if (type == LINE) {                                       // garis: pusat = titik tengah
        s.pos = (a + b) / 2.0f;
        s.parts.push_back({a - s.pos, b - s.pos});
    } else if (type == CIRCLE) {                              // lingkaran: a = pusat, jarak a-b = radius
        int r = std::max(1, (int)glm::distance(a, b));
        addCircle(s, 0, 0, r);
    } else {                                                  // elips: |dx| = rx, |dy| = ry
        int rx = std::max(1, (int)std::abs(b.x - a.x));
        int ry = std::max(1, (int)std::abs(b.y - a.y));
        addEllipse(s, 0, 0, rx, ry);
    }
    return s;
}

// OBJEK KOMPLEKS 1: RUMAH
//   garis     : dinding (4), atap (3), pintu (4)
//   lingkaran : 2 jendela
//   elips     : jendela loteng di atap
Shape makeHouse(glm::vec2 c) {
    Shape s;
    s.pos = c;
    // dinding (persegi dari 4 garis)
    addLine(s, -50, -40,  50, -40);
    addLine(s,  50, -40,  50,  20);
    addLine(s,  50,  20, -50,  20);
    addLine(s, -50,  20, -50, -40);
    // atap (segitiga dari 3 garis)
    addLine(s, -60,  20,  60,  20);
    addLine(s,  60,  20,   0,  70);
    addLine(s,   0,  70, -60,  20);
    // pintu (persegi dari 4 garis)
    addLine(s, -12, -40,  12, -40);
    addLine(s,  12, -40,  12,  -5);
    addLine(s,  12,  -5, -12,  -5);
    addLine(s, -12,  -5, -12, -40);
    // jendela (lingkaran) dan jendela loteng (elips)
    addCircle(s, -30, -10, 10);
    addCircle(s,  30, -10, 10);
    addEllipse(s, 0, 42, 14, 9);
    return s;
}

// OBJEK KOMPLEKS 2: MOBIL
//   garis     : badan (4), kabin (3 garis, alasnya = atap badan)
//   lingkaran : 2 roda
//   elips     : lampu depan
Shape makeCar(glm::vec2 c) {
    Shape s;
    s.pos = c;
    // badan (persegi dari 4 garis)
    addLine(s, -60, -15,  60, -15);
    addLine(s,  60, -15,  60,  10);
    addLine(s,  60,  10, -60,  10);
    addLine(s, -60,  10, -60, -15);
    // kabin (trapesium; sisi bawahnya memakai garis atap badan)
    addLine(s, -35,  10, -20,  35);
    addLine(s, -20,  35,  25,  35);
    addLine(s,  25,  35,  40,  10);
    // roda (lingkaran) dan lampu depan (elips)
    addCircle(s, -35, -25, 10);
    addCircle(s,  35, -25, 10);
    addEllipse(s, 50, -2, 6, 4);
    return s;
}

// ---------------------------------------------------------------------
//  Memilih objek dengan klik mouse
// ---------------------------------------------------------------------

// Cek apakah titik klik m mengenai objek.
// - objek garis tunggal : jarak ke garis < 6 piksel
// - objek lain          : m (diubah ke koordinat lokal) ada di dalam kotak pembatas objek
bool hitShape(const Shape& s, glm::vec2 m) {
    glm::mat3 M = getMatrix(s);
    if (s.parts.size() == 1 && s.parts[0].size() == 2) {
        glm::vec2 a = transformPoint(M, s.parts[0][0]);
        glm::vec2 b = transformPoint(M, s.parts[0][1]);
        glm::vec2 ab = b - a;
        float t = glm::clamp(glm::dot(m - a, ab) / glm::dot(ab, ab), 0.0f, 1.0f);
        return glm::distance(m, a + t * ab) < 6.0f;
    }
    glm::vec2 l = transformPoint(glm::inverse(M), m);         // titik klik di koordinat lokal
    glm::vec2 lo(1e9f), hi(-1e9f);
    for (const auto& part : s.parts)
        for (const auto& p : part) { lo = glm::min(lo, p); hi = glm::max(hi, p); }
    return l.x >= lo.x && l.x <= hi.x && l.y >= lo.y && l.y <= hi.y;
}

// Cari dari objek paling atas (yang digambar paling akhir)
int findShape(glm::vec2 m) {
    for (int i = (int)shapes.size() - 1; i >= 0; i--)
        if (hitShape(shapes[i], m)) return i;
    return -1;
}

// ---------------------------------------------------------------------
//  Menggambar ulang seluruh canvas ke pixelBuff
// ---------------------------------------------------------------------

// Hanya isi canvas: garis tepi + warna isi semua objek (tanpa sorotan/pratinjau)
void drawScene() {
    clearBuff(COLOR_BG);
    for (const auto& s : shapes) {
        drawShape(s, COLOR_BORDER);      // 1) garis tepi
        applyFills(s);                   // 2) warna isi
    }
}

// Canvas + sorotan objek terpilih + pratinjau (dipanggil tiap frame)
void redraw(glm::vec2 mouse) {
    drawScene();
    if (selected >= 0) drawShape(shapes[selected], COLOR_SELECT);   // sorot objek terpilih
    if (dragging) drawShape(makeShape(tool, dragStart, mouse), COLOR_PREVIEW);

    // kotak kecil di pojok kiri atas = warna isi yang sedang aktif
    for (int y = 0; y < 20; y++)
        for (int x = 0; x < 20; x++)
            setPixel(10 + x, SCR_HEIGHT - 30 + y, palette[colorIdx]);
}

// Paint bucket: tes dulu apakah area tertutup, kalau ya simpan isiannya di objek
void addFill(Shape& s, glm::vec2 click) {
    drawScene();                                              // canvas bersih tanpa sorotan kuning
    int x = (int)std::round(click.x), y = (int)std::round(click.y);
    Color c = palette[colorIdx];
    bool ok;
    if (tool == BOUNDARY) ok = boundaryFill(x, y, c, COLOR_BORDER);
    else ok = getPixel(x, y) != COLOR_BORDER && floodFill(x, y, c, getPixel(x, y));

    if (!ok) {
        std::cout << "Area tidak tertutup / klik kena garis tepi. Klik di DALAM bentuk tertutup.\n";
        return;
    }
    glm::vec2 seed = transformPoint(glm::inverse(getMatrix(s)), click);   // simpan di koordinat lokal
    s.fills.push_back({seed, c, tool});
}

// ---------------------------------------------------------------------
//  Input
// ---------------------------------------------------------------------
glm::vec2 getMouse(GLFWwindow* window) {
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);
    return glm::vec2((float)mx, (float)(SCR_HEIGHT - 1) - (float)my);   // y dibalik: 0 di bawah
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, true);

    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_6) {             // ganti alat
        tool = key - GLFW_KEY_0;
        dragging = false;
        const char* names[] = {"", "Garis", "Lingkaran", "Elips", "Pilih Objek",
                               "Bucket (Boundary-Fill)", "Bucket (Flood-Fill)"};
        glfwSetWindowTitle(window, (std::string("Mini 2D CAD - Alat: ") + names[tool]).c_str());
    }

    if (key == GLFW_KEY_7 || key == GLFW_KEY_8) {             // sisipkan objek kompleks di posisi mouse
        glm::vec2 m = getMouse(window);
        shapes.push_back(key == GLFW_KEY_7 ? makeHouse(m) : makeCar(m));
        selected = (int)shapes.size() - 1;
    }

    if (key == GLFW_KEY_C) colorIdx = (colorIdx + 1) % 5;     // ganti warna isi

    if ((key == GLFW_KEY_DELETE || key == GLFW_KEY_BACKSPACE) && selected >= 0) {
        shapes.erase(shapes.begin() + selected);              // hapus objek terpilih
        selected = -1;
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    glm::vec2 m = getMouse(window);

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (tool <= ELLIPSE) { dragging = true; dragStart = m; }   // mulai drag
        else {
            int hit = findShape(m);
            if (tool == SELECT) selected = hit;                    // pilih objek
            else if (hit >= 0) addFill(shapes[hit], m);            // paint bucket
        }
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && dragging) {
        dragging = false;                                     // selesai drag -> objek jadi
        if (glm::distance(dragStart, m) > 2.0f) {
            shapes.push_back(makeShape(tool, dragStart, m));
            selected = (int)shapes.size() - 1;
        }
    }
}

// Tombol yang ditahan terus (translasi, rotasi, skala) untuk objek terpilih
void processInput(GLFWwindow* window) {
    if (selected < 0) return;
    Shape& s = shapes[selected];

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) s.pos.x += 2.0f;     // translasi
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) s.pos.x -= 2.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) s.pos.y += 2.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) s.pos.y -= 2.0f;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) s.angle += 1.5f;     // rotasi
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) s.angle -= 1.5f;

    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) { s.sx += 0.01f; s.sy += 0.01f; }   // skala
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        s.sx = std::max(0.3f, s.sx - 0.01f);
        s.sy = std::max(0.3f, s.sy - 0.01f);
    }
}

void setupVAO(unsigned int& vao, unsigned int& vbo, const float* vertices, size_t sizeByte) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeByte, vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

int main() {
    std::cout << "=======================================================\n";
    std::cout << "           MINI 2D CAD & VECTOR PAINT EDITOR           \n";
    std::cout << "=======================================================\n";
    std::cout << " [1] Garis   [2] Lingkaran   [3] Elips                 \n";
    std::cout << "     (tekan-tahan-lepas mouse untuk menggambar)        \n";
    std::cout << " [4] Pilih objek (klik objek)                          \n";
    std::cout << " [5] Bucket Boundary-Fill   [6] Bucket Flood-Fill      \n";
    std::cout << "     (klik di DALAM objek tertutup)                    \n";
    std::cout << " [7] Sisipkan Rumah   [8] Sisipkan Mobil               \n";
    std::cout << " [C] Ganti warna isi (lihat kotak di pojok kiri atas)  \n";
    std::cout << " [W/A/S/D] Pindah   [Q/E] Putar   [Z/X] Besar/Kecil    \n";
    std::cout << " [DEL] Hapus objek terpilih   [ESC] Keluar             \n";
    std::cout << "=======================================================\n\n";

    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);               // ukuran tetap supaya posisi mouse = piksel

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mini 2D CAD - Alat: Garis", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    // Compile & link shader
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

    // Persegi layar penuh (2 segitiga) untuk menampilkan texture
    float quadVertices[] = {
        -1.0f,  1.0f,  0.0f,  1.0f,
        -1.0f, -1.0f,  0.0f,  0.0f,
         1.0f, -1.0f,  1.0f,  0.0f,

        -1.0f,  1.0f,  0.0f,  1.0f,
         1.0f, -1.0f,  1.0f,  0.0f,
         1.0f,  1.0f,  1.0f,  1.0f,
    };
    unsigned int sqVAO, sqVBO;
    setupVAO(sqVAO, sqVBO, quadVertices, sizeof(quadVertices));

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    while (!glfwWindowShouldClose(window)) {
        processInput(window);
        redraw(getMouse(window));

        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT,
                     0, GL_RGB, GL_UNSIGNED_BYTE, pixelBuff.data());

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shaderProgram);
        glBindVertexArray(sqVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}