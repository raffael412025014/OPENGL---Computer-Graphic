"""
gen_assets.py - pembuat aset Menara Jam Klasik (Kelompok 8)

Menghasilkan:
  assets/gear_12.obj, gear_16.obj, gear_24.obj  -> 3 roda gigi (jumlah gigi berbeda)
  assets/pendulum.obj                           -> bandul (batang + pivot + beban)
  assets/wall_stone.png, floor_slab.png, brass.png, plaque.png -> tekstur

Semua aset dibuat sendiri lewat skrip ini (tanpa aset pihak ketiga),
sehingga bebas lisensi.
"""
import math
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

OUT = os.path.dirname(os.path.abspath(__file__))
os.makedirs(OUT, exist_ok=True)


# ------------------------------------------------------------------ OBJ builder
class ObjBuilder:
    def __init__(self, name):
        self.name = name
        self.v, self.vt, self.vn, self.f = [], [], [], []
        self._cache = {"v": {}, "vt": {}, "vn": {}}

    def _idx(self, kind, val):
        pool = getattr(self, kind)
        key = tuple(round(x, 5) for x in val)
        c = self._cache[kind]
        if key not in c:
            pool.append(key)
            c[key] = len(pool)  # OBJ indeks mulai dari 1
        return c[key]

    def tri(self, p, uv, n):
        """Tambah segitiga; urutan vertex dikoreksi agar CCW searah normal n[0]."""
        a, b, c = [np.array(x, float) for x in p]
        geo = np.cross(b - a, c - a)
        avg = np.mean([np.array(x, float) for x in n], axis=0)
        if np.dot(geo, avg) < 0:
            p = [p[0], p[2], p[1]]
            uv = [uv[0], uv[2], uv[1]]
            n = [n[0], n[2], n[1]]
        self.f.append([(self._idx("v", p[i]), self._idx("vt", uv[i]),
                        self._idx("vn", n[i])) for i in range(3)])

    def save(self, path):
        with open(path, "w") as fh:
            fh.write(f"# {self.name} - dibuat oleh tools/gen_assets.py\n")
            fh.write(f"o {self.name}\n")
            for x in self.v:
                fh.write("v %.5f %.5f %.5f\n" % x)
            for x in self.vt:
                fh.write("vt %.5f %.5f\n" % x)
            for x in self.vn:
                fh.write("vn %.5f %.5f %.5f\n" % x)
            for face in self.f:
                fh.write("f " + " ".join(f"{a}/{b}/{c}" for a, b, c in face) + "\n")
        return len(self.v), len(self.f)


def cylinder_z(ob, r, z0, z1, seg=32, cx=0.0, cy=0.0):
    """Silinder sejajar sumbu Z dengan normal halus pada dinding."""
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        p00 = (cx + r * math.cos(a0), cy + r * math.sin(a0), z0)
        p10 = (cx + r * math.cos(a1), cy + r * math.sin(a1), z0)
        p01 = (cx + r * math.cos(a0), cy + r * math.sin(a0), z1)
        p11 = (cx + r * math.cos(a1), cy + r * math.sin(a1), z1)
        n0 = (math.cos(a0), math.sin(a0), 0)
        n1 = (math.cos(a1), math.sin(a1), 0)
        u0, u1 = i / seg, (i + 1) / seg
        ob.tri([p00, p10, p11], [(u0, 0), (u1, 0), (u1, 1)], [n0, n1, n1])
        ob.tri([p00, p11, p01], [(u0, 0), (u1, 1), (u0, 1)], [n0, n1, n0])
        for z, nz in ((z1, 1), (z0, -1)):  # tutup depan & belakang
            c = (cx, cy, z)
            pa = (cx + r * math.cos(a0), cy + r * math.sin(a0), z)
            pb = (cx + r * math.cos(a1), cy + r * math.sin(a1), z)
            uvs = [(0.5, 0.5), (0.5 + 0.5 * math.cos(a0), 0.5 + 0.5 * math.sin(a0)),
                   (0.5 + 0.5 * math.cos(a1), 0.5 + 0.5 * math.sin(a1))]
            ob.tri([c, pa, pb], uvs, [(0, 0, nz)] * 3)


def build_gear(teeth, module=0.1, thick=0.2):
    r_pitch = module * teeth / 2
    r_tip = r_pitch + 1.0 * module
    r_root = r_pitch - 1.25 * module
    r_hole = max(0.3 * r_pitch, 0.12)
    pitch = 2 * math.pi / teeth
    w_root, w_tip = 0.55 * pitch, 0.30 * pitch

    # Garis tepi 2D roda gigi: 4 titik per gigi
    outline = []
    for k in range(teeth):
        c = pitch * k
        outline += [(r_root, c - w_root / 2), (r_tip, c - w_tip / 2),
                    (r_tip, c + w_tip / 2), (r_root, c + w_root / 2)]
    n = len(outline)
    pts = [(r * math.cos(a), r * math.sin(a)) for r, a in outline]
    hole = [(r_hole * math.cos(a), r_hole * math.sin(a)) for _, a in outline]
    R = r_tip
    zf, zb = thick / 2, -thick / 2

    ob = ObjBuilder(f"gear_{teeth}")
    uvp = lambda p: (0.5 + p[0] / (2 * R), 0.5 + p[1] / (2 * R))
    for i in range(n):
        j = (i + 1) % n
        # tutup depan & belakang (cincin antara tepi gigi dan lubang)
        for z, nz in ((zf, 1), (zb, -1)):
            P0, P1, H0, H1 = pts[i], pts[j], hole[i], hole[j]
            v3 = lambda p: (p[0], p[1], z)
            nn = [(0, 0, nz)] * 3
            ob.tri([v3(P0), v3(P1), v3(H1)], [uvp(P0), uvp(P1), uvp(H1)], nn)
            ob.tri([v3(P0), v3(H1), v3(H0)], [uvp(P0), uvp(H1), uvp(H0)], nn)
        # dinding sisi gigi (normal rata, mengarah keluar)
        ex, ey = pts[j][0] - pts[i][0], pts[j][1] - pts[i][1]
        ln = math.hypot(ex, ey)
        nrm = (ey / ln, -ex / ln, 0)
        u0, u1 = i / n, (i + 1) / n
        a, b = (*pts[i], zb), (*pts[j], zb)
        c, d = (*pts[j], zf), (*pts[i], zf)
        ob.tri([a, b, c], [(u0, 0), (u1, 0), (u1, 1)], [nrm] * 3)
        ob.tri([a, c, d], [(u0, 0), (u1, 1), (u0, 1)], [nrm] * 3)
    # As (axle) menembus lubang & sedikit menonjol
    cylinder_z(ob, r_hole, zb - 0.08, zf + 0.08, seg=24)
    return ob, r_pitch


def build_pendulum():
    ob = ObjBuilder("pendulum")
    # Pivot di titik (0,0) menghadap sumbu Z
    cylinder_z(ob, 0.07, -0.07, 0.07, seg=20)
    # Batang: balok tipis dari y=0 sampai y=-2.0
    L, w, t = 2.0, 0.03, 0.03
    x0, x1, y0, y1, z0, z1 = -w, w, -L, 0.0, -t, t
    faces = [
        ((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), (0, 0, 1)),
        ((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (0, 0, -1)),
        ((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), (-1, 0, 0)),
        ((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (1, 0, 0)),
        ((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0), (0, 1, 0)),
        ((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), (0, -1, 0)),
    ]
    uv4 = [(0, 0), (1, 0), (1, 1), (0, 1)]
    for a, b, c, d, nn in faces:
        ob.tri([a, b, c], [uv4[0], uv4[1], uv4[2]], [nn] * 3)
        ob.tri([a, c, d], [uv4[0], uv4[2], uv4[3]], [nn] * 3)
    # Beban bandul: cakram besar + boss kecil
    cylinder_z(ob, 0.38, -0.06, 0.06, seg=40, cy=-L - 0.2)
    cylinder_z(ob, 0.13, -0.10, 0.10, seg=24, cy=-L - 0.2)
    return ob


# ------------------------------------------------------------------ Tekstur
rng = np.random.default_rng(8)


def to_img(arr):
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB")


def make_wall(size=512):
    """Dinding batu: 4 baris blok, tiap baris digeser setengah blok (bisa di-tile)."""
    bh, bw = size // 4, size // 2
    y, x = np.mgrid[0:size, 0:size]
    row = y // bh
    xs = (x + (row % 2) * (bw // 2)) % size
    col = xs // bw
    lx, ly = xs % bw, y % bh
    img = np.zeros((size, size, 3), float)
    base = np.array([138, 128, 116], float)
    for r in range(4):
        for c in range(2):
            m = (row == r) & (col == c)
            tint = rng.normal(0, 14)
            img[m] = base + tint + rng.normal(0, 3, 3)
    noise = rng.normal(0, 9, (size, size, 1))
    img += noise
    edge = np.minimum.reduce([lx, bw - 1 - lx, ly, bh - 1 - ly]).astype(float)
    bevel = np.clip(edge / 14, 0, 1)[..., None]
    img *= 0.72 + 0.28 * bevel
    mortar = (np.minimum.reduce([lx, bw - 1 - lx, ly, bh - 1 - ly]) < 4)
    img[mortar] = np.array([62, 58, 54]) + rng.normal(0, 5, (mortar.sum(), 3))
    return to_img(img).filter(ImageFilter.GaussianBlur(0.6))


def make_floor(size=512):
    """Lantai batu: lempeng 4x4 gelap dengan urat halus."""
    s = size // 4
    y, x = np.mgrid[0:size, 0:size]
    lx, ly = x % s, y % s
    sl = (y // s) * 4 + (x // s)
    tints = rng.normal(0, 9, 16)
    img = np.zeros((size, size, 3), float)
    img[:] = np.array([84, 80, 78])
    img += tints[sl][..., None]
    img += rng.normal(0, 6, (size, size, 1))
    streak = np.sin((x * 0.05 + y * 0.02) + sl) * 5
    img += streak[..., None]
    edge = np.minimum.reduce([lx, s - 1 - lx, ly, s - 1 - ly])
    img[edge < 3] = np.array([36, 34, 33])
    return to_img(img).filter(ImageFilter.GaussianBlur(0.5))


def make_brass(size=256):
    y, x = np.mgrid[0:size, 0:size]
    base = np.array([196, 150, 62], float)
    grad = 0.82 + 0.18 * np.sin(x * 2 * math.pi / size * 2)[..., None] * np.ones((1, 1, 1))
    streak = rng.normal(0, 6, (1, size, 1)) * np.ones((size, 1, 1))
    img = base * grad + streak + rng.normal(0, 4, (size, size, 1))
    return to_img(img).filter(ImageFilter.GaussianBlur(0.4))


def make_plaque(members):
    W, H = 1024, 512
    img = Image.new("RGB", (W, H), (46, 30, 18))
    d = ImageDraw.Draw(img)
    for i in range(0, W, 3):  # serat kayu
        shade = 46 + int(10 * math.sin(i * 0.05))
        d.line([(i, 0), (i, H)], fill=(shade, shade - 14, shade - 26))
    d.rectangle([14, 14, W - 15, H - 15], outline=(214, 170, 78), width=8)
    d.rectangle([34, 34, W - 35, H - 35], outline=(150, 112, 48), width=3)
    fb = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    fr = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    if not os.path.exists(fb):
        fb = fr = None
    big = ImageFont.truetype(fb, 84) if fb else ImageFont.load_default()
    mid = ImageFont.truetype(fb, 40) if fb else ImageFont.load_default()
    sm = ImageFont.truetype(fr, 34) if fr else ImageFont.load_default()
    gold = (238, 196, 96)
    d.text((W / 2, 100), "KELOMPOK 8", font=big, fill=gold, anchor="mm")
    d.text((W / 2, 176), "MENARA JAM KLASIK", font=mid, fill=(220, 205, 170), anchor="mm")
    y = 262
    for nim, nama in members:
        d.text((W / 2, y), f"{nim}  -  {nama}", font=sm, fill=(240, 232, 210), anchor="mm")
        y += 62
    return img


if __name__ == "__main__":
    info = {}
    gears = {}
    for n in (12, 16, 24):
        ob, rp = build_gear(n)
        info[f"gear_{n}.obj"] = ob.save(os.path.join(OUT, f"gear_{n}.obj"))
        gears[n] = rp
    info["pendulum.obj"] = build_pendulum().save(os.path.join(OUT, "pendulum.obj"))
    make_wall().save(os.path.join(OUT, "wall_stone.png"))
    make_floor().save(os.path.join(OUT, "floor_slab.png"))
    make_brass().save(os.path.join(OUT, "brass.png"))
    make_plaque([("412025014", "Raffael B. Lolaroh"),
                 ("412025030", "Ivander Channathan"),
                 ("412025017", "Praymazao R. Sadanga")]).save(os.path.join(OUT, "plaque.png"))
    for k, (nv, nf) in info.items():
        print(f"{k}: v={nv} faces(tri)={nf}")
    print("pitch radius:", gears)
