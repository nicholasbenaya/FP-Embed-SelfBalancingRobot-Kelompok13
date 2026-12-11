"""Generator file STL biner watertight untuk sasis Self-Balancing Robot Kelompok 13.

Menggunakan triangulasi poligon analitik (Bridge-Cut + Ear-Clipping) untuk pelat deck
agar lingkaran lubang M3 halus & ukuran file ringan, serta ekstrusi manifold terverifikasi
untuk bracket motor 25mm.
"""

from __future__ import annotations
import math
import os
import struct
from typing import Callable, List, Tuple

Vec2 = Tuple[float, float]
Vec3 = Tuple[float, float, float]
Tri = Tuple[Vec3, Vec3, Vec3]


def sub3(a: Vec3, b: Vec3) -> Vec3:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross3(a: Vec3, b: Vec3) -> Vec3:
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def normal3(t: Tri) -> Vec3:
    n = cross3(sub3(t[1], t[0]), sub3(t[2], t[0]))
    length = math.sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])
    if length < 1e-12:
        return (0.0, 0.0, 0.0)
    return (n[0] / length, n[1] / length, n[2] / length)


def write_binary_stl(path: str, name: str, tris: List[Tri]) -> None:
    header = name.encode("ascii", errors="ignore")[:80].ljust(80, b" ")
    with open(path, "wb") as f:
        f.write(header)
        f.write(struct.pack("<I", len(tris)))
        for t in tris:
            n = normal3(t)
            f.write(struct.pack("<12fH", *n, *t[0], *t[1], *t[2], 0))


def verify_manifold(tris: List[Tri]) -> Tuple[int, float, Tuple[float, float, float]]:
    def q(v: Vec3) -> Tuple[int, int, int]:
        return (round(v[0] * 10000), round(v[1] * 10000), round(v[2] * 10000))

    directed_edges = {}
    vol6 = 0.0
    xs, ys, zs = [], [], []
    for a, b, c in tris:
        for p in (a, b, c):
            xs.append(p[0])
            ys.append(p[1])
            zs.append(p[2])
        qa, qb, qc = q(a), q(b), q(c)
        for u, v in ((qa, qb), (qb, qc), (qc, qa)):
            directed_edges[(u, v)] = directed_edges.get((u, v), 0) + 1
        vol6 += (
            a[0] * (b[1] * c[2] - b[2] * c[1])
            - a[1] * (b[0] * c[2] - b[2] * c[0])
            + a[2] * (b[0] * c[1] - b[1] * c[0])
        )

    unmatched = 0
    for (u, v), count in directed_edges.items():
        if directed_edges.get((v, u), 0) != count:
            unmatched += 1
    dims = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
    return unmatched, vol6 / 6.0, dims


def signed_area2(poly: List[Vec2]) -> float:
    area = 0.0
    n = len(poly)
    for i in range(n):
        x1, y1 = poly[i]
        x2, y2 = poly[(i + 1) % n]
        area += x1 * y2 - x2 * y1
    return 0.5 * area


def ensure_winding(poly: List[Vec2], ccw: bool) -> List[Vec2]:
    is_ccw = signed_area2(poly) > 0.0
    return list(poly) if is_ccw == ccw else list(reversed(poly))


def cross2(o: Vec2, a: Vec2, b: Vec2) -> float:
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def pt_in_tri2(p: Vec2, a: Vec2, b: Vec2, c: Vec2) -> bool:
    # Mengembalikan True jika p berada di dalam atau tepat di tepi segitiga CCW (a, b, c), bukan di titik sudutnya.
    if p == a or p == b or p == c:
        return False
    c1 = cross2(a, b, p)
    c2 = cross2(b, c, p)
    c3 = cross2(c, a, p)
    return c1 >= -1e-9 and c2 >= -1e-9 and c3 >= -1e-9


def merge_hole_into_outer(outer: List[Vec2], hole: List[Vec2]) -> List[Vec2]:
    m_idx = max(range(len(hole)), key=lambda i: (hole[i][0], hole[i][1]))
    mx, my = hole[m_idx]

    best_x = float("inf")
    edge_idx = -1
    intersect_pt: Vec2 = (mx, my)
    n = len(outer)

    for i in range(n):
        p1 = outer[i]
        p2 = outer[(i + 1) % n]
        if (p1[1] > my) == (p2[1] > my):
            continue
        t = (my - p1[1]) / (p2[1] - p1[1])
        ix = p1[0] + t * (p2[0] - p1[0])
        if ix >= mx - 1e-9 and ix < best_x:
            best_x = ix
            edge_idx = i
            intersect_pt = (ix, my)

    if edge_idx < 0:
        raise RuntimeError("Gagal menemukan jembatan sinar untuk lubang poligon.")

    p1 = outer[edge_idx]
    p2 = outer[(edge_idx + 1) % n]
    cand_idx = edge_idx if p1[0] >= p2[0] else (edge_idx + 1) % n
    vp = outer[cand_idx]

    # Cek apakah ada titik refleks di dalam segitiga sinar (M, I, P) agar jembatan tidak memotong tepi lain.
    tri_a, tri_b, tri_c = (mx, my), intersect_pt, vp
    if cross2(tri_a, tri_b, tri_c) < 0:
        tri_b, tri_c = tri_c, tri_b

    best_angle = float("inf")
    best_idx = cand_idx
    for i in range(n):
        pt = outer[i]
        prev_pt = outer[(i - 1) % n]
        next_pt = outer[(i + 1) % n]
        if cross2(prev_pt, pt, next_pt) < 0 and pt_in_tri2(pt, tri_a, tri_b, tri_c):
            ang = abs(math.atan2(pt[1] - my, pt[0] - mx))
            if ang < best_angle:
                best_angle = ang
                best_idx = i

    reordered_hole = hole[m_idx:] + hole[:m_idx]
    merged = (
        outer[: best_idx + 1]
        + reordered_hole
        + [reordered_hole[0], outer[best_idx]]
        + outer[best_idx + 1 :]
    )
    return merged


def ear_clip_triangulate(poly: List[Vec2]) -> List[Tuple[Vec2, Vec2, Vec2]]:
    pts = list(poly)
    tris: List[Tuple[Vec2, Vec2, Vec2]] = []
    guard = 0
    max_guard = len(pts) * len(pts) * 4

    while len(pts) > 3:
        guard += 1
        if guard > max_guard:
            raise RuntimeError("Ear clipping gagal konvergen.")

        n = len(pts)
        ear_found = False
        for i in range(n):
            a = pts[(i - 1) % n]
            b = pts[i]
            c = pts[(i + 1) % n]
            if cross2(a, b, c) <= 1e-9:
                continue
            if any(pt_in_tri2(pts[j], a, b, c) for j in range(n) if j not in ((i - 1) % n, i, (i + 1) % n)):
                continue
            tris.append((a, b, c))
            del pts[i]
            ear_found = True
            break

        if not ear_found:
            # Lepas titik kolinear jika ada jembatan rapat.
            removed = False
            for i in range(n):
                a = pts[(i - 1) % n]
                b = pts[i]
                c = pts[(i + 1) % n]
                if abs(cross2(a, b, c)) <= 1e-9:
                    del pts[i]
                    removed = True
                    break
            if not removed:
                # Fallback longgar untuk sudut sangat lancip pada jembatan.
                for i in range(n):
                    a = pts[(i - 1) % n]
                    b = pts[i]
                    c = pts[(i + 1) % n]
                    if cross2(a, b, c) > 0:
                        tris.append((a, b, c))
                        del pts[i]
                        ear_found = True
                        break
                if not ear_found:
                    raise RuntimeError("Tidak ada telinga konveks yang ditemukan.")

    if len(pts) == 3 and abs(cross2(pts[0], pts[1], pts[2])) > 1e-9:
        tris.append((pts[0], pts[1], pts[2]))
    return tris


def extrude_polygon_with_holes(outer: List[Vec2], holes: List[List[Vec2]], thickness: float) -> List[Tri]:
    outer_ccw = ensure_winding(outer, ccw=True)
    holes_cw = [ensure_winding(h, ccw=False) for h in holes]
    holes_sorted = sorted(holes_cw, key=lambda h: max(p[0] for p in h), reverse=True)

    merged = list(outer_ccw)
    for h in holes_sorted:
        merged = merge_hole_into_outer(merged, h)

    tris_2d = ear_clip_triangulate(merged)
    out: List[Tri] = []
    z0, z1 = 0.0, thickness

    for a, b, c in tris_2d:
        out.append(((a[0], a[1], z1), (b[0], b[1], z1), (c[0], c[1], z1)))
        out.append(((a[0], a[1], z0), (c[0], c[1], z0), (b[0], b[1], z0)))

    for loop in [outer_ccw] + holes_cw:
        m = len(loop)
        for i in range(m):
            x0, y0 = loop[i]
            x1, y1 = loop[(i + 1) % m]
            out.append(((x0, y0, z0), (x1, y1, z0), (x1, y1, z1)))
            out.append(((x0, y0, z0), (x1, y1, z1), (x0, y0, z1)))

    return out


def poly_circle(cx: float, cy: float, r: float, segs: int = 28) -> List[Vec2]:
    return [
        (cx + r * math.cos(2.0 * math.pi * i / segs), cy + r * math.sin(2.0 * math.pi * i / segs))
        for i in range(segs)
    ]


def poly_rounded_rect(cx: float, cy: float, w: float, h: float, r: float, corner_segs: int = 7) -> List[Vec2]:
    hw, hh = w * 0.5, h * 0.5
    r = min(r, hw - 0.05, hh - 0.05)
    corners = [
        (cx + hw - r, cy + hh - r, 0.0),
        (cx - hw + r, cy + hh - r, math.pi * 0.5),
        (cx - hw + r, cy - hh + r, math.pi),
        (cx + hw - r, cy - hh + r, math.pi * 1.5),
    ]
    pts: List[Vec2] = []
    for ox, oy, start_ang in corners:
        for i in range(corner_segs + 1):
            ang = start_ang + (math.pi * 0.5) * (i / corner_segs)
            pts.append((ox + r * math.cos(ang), oy + r * math.sin(ang)))
    return pts


def poly_slot_x(x0: float, x1: float, cy: float, r: float, half_segs: int = 12) -> List[Vec2]:
    xa, xb = min(x0, x1), max(x0, x1)
    pts: List[Vec2] = []
    for i in range(half_segs + 1):
        ang = -math.pi * 0.5 + math.pi * (i / half_segs)
        pts.append((xb + r * math.cos(ang), cy + r * math.sin(ang)))
    for i in range(half_segs + 1):
        ang = math.pi * 0.5 + math.pi * (i / half_segs)
        pts.append((xa + r * math.cos(ang), cy + r * math.sin(ang)))
    return pts


def poly_slot_y(cx: float, y0: float, y1: float, r: float, half_segs: int = 12) -> List[Vec2]:
    ya, yb = min(y0, y1), max(y0, y1)
    pts: List[Vec2] = []
    for i in range(half_segs + 1):
        ang = math.pi * (i / half_segs)
        pts.append((cx + r * math.cos(ang), yb + r * math.sin(ang)))
    for i in range(half_segs + 1):
        ang = math.pi + math.pi * (i / half_segs)
        pts.append((cx + r * math.cos(ang), ya + r * math.sin(ang)))
    return pts


def common_pillar_holes() -> List[List[Vec2]]:
    holes = []
    for px in (-57.0, 57.0):
        for py in (-33.0, 33.0):
            holes.append(poly_circle(px, py, 1.7, 24))
    for py in (-34.0, 34.0):
        holes.append(poly_circle(0.0, py, 1.7, 24))
    return holes


def build_base_deck() -> List[Tri]:
    outer = poly_rounded_rect(0.0, 0.0, 126.0, 80.0, 6.0)
    holes = common_pillar_holes()
    for side in (-1.0, 1.0):
        for cy in (-8.0, 8.0):
            holes.append(poly_slot_x(side * 35.0, side * 53.0, cy, 1.7))
        for sy in (-20.0, 20.0):
            holes.append(poly_rounded_rect(side * 20.0, sy, 14.0, 8.0, 3.0))

    # Dudukan GY-521 MPU6050 tepat sejajar poros roda (jarak lubang standar 15.5mm).
    holes.append(poly_slot_x(-8.2, -7.3, 0.0, 1.65))
    holes.append(poly_slot_x(7.3, 8.2, 0.0, 1.65))
    holes.append(poly_slot_y(0.0, -8.2, -7.3, 1.65))
    holes.append(poly_slot_y(0.0, 7.3, 8.2, 1.65))
    return extrude_polygon_with_holes(outer, holes, 4.0)


def build_middle_pcb_deck() -> List[Tri]:
    outer = poly_rounded_rect(0.0, 0.0, 126.0, 80.0, 6.0)
    holes = common_pillar_holes()
    for px, py in ((42.0, 32.0), (32.0, 22.0)):
        for sx in (-1.0, 1.0):
            for sy in (-1.0, 1.0):
                holes.append(poly_slot_x(sx * px - 1.0, sx * px + 1.0, sy * py, 1.65))
    for sx in (-1.0, 1.0):
        holes.append(poly_rounded_rect(sx * 50.0, 0.0, 8.0, 26.0, 3.0))
    return extrude_polygon_with_holes(outer, holes, 3.6)


def build_top_battery_deck() -> List[Tri]:
    outer = poly_rounded_rect(0.0, 0.0, 126.0, 80.0, 6.0)
    holes = common_pillar_holes()
    for sx in (-22.0, 22.0):
        for sy in (-24.0, 24.0):
            holes.append(poly_rounded_rect(sx, sy, 22.0, 4.5, 1.5))
    holes.append(poly_rounded_rect(46.0, 0.0, 13.2, 19.4, 0.6, corner_segs=3))
    return extrude_polygon_with_holes(outer, holes, 3.6)


def greedy_merge_2d(grid: List[List[bool]]) -> List[Tuple[int, int, int, int]]:
    rows = len(grid)
    cols = len(grid[0]) if rows else 0
    used = [[False] * cols for _ in range(rows)]
    rects: List[Tuple[int, int, int, int]] = []
    for r in range(rows):
        for c in range(cols):
            if not grid[r][c] or used[r][c]:
                continue
            w = 1
            while c + w < cols and grid[r][c + w] and not used[r][c + w]:
                w += 1
            h = 1
            while r + h < rows and all(grid[r + h][cc] and not used[r + h][cc] for cc in range(c, c + w)):
                h += 1
            for rr in range(r, r + h):
                for cc in range(c, c + w):
                    used[rr][cc] = True
            rects.append((r, c, r + h, c + w))
    return rects


def extrude_3d_voxels_clean(
    x_range: Tuple[float, float],
    y_range: Tuple[float, float],
    z_range: Tuple[float, float],
    step: float,
    inside_fn: Callable[[float, float, float], bool],
) -> List[Tri]:
    """Mengekstrusi komponen 3D pada grid presisi dengan arah normal keluar (CCW) yang konsisten."""
    nx = round((x_range[1] - x_range[0]) / step)
    ny = round((y_range[1] - y_range[0]) / step)
    nz = round((z_range[1] - z_range[0]) / step)
    dx = (x_range[1] - x_range[0]) / nx
    dy = (y_range[1] - y_range[0]) / ny
    dz = (z_range[1] - z_range[0]) / nz

    occ = [
        [
            [
                inside_fn(
                    x_range[0] + (ix + 0.5) * dx,
                    y_range[0] + (iy + 0.5) * dy,
                    z_range[0] + (iz + 0.5) * dz,
                )
                for iz in range(nz)
            ]
            for iy in range(ny)
        ]
        for ix in range(nx)
    ]

    tris: List[Tri] = []
    for ix in range(nx):
        x0 = x_range[0] + ix * dx
        x1 = x0 + dx
        for iy in range(ny):
            y0 = y_range[0] + iy * dy
            y1 = y0 + dy
            for iz in range(nz):
                if not occ[ix][iy][iz]:
                    continue
                z0 = z_range[0] + iz * dz
                z1 = z0 + dz

                # +Z (normal 0, 0, +1)
                if iz == nz - 1 or not occ[ix][iy][iz + 1]:
                    tris.append(((x0, y0, z1), (x1, y0, z1), (x1, y1, z1)))
                    tris.append(((x0, y0, z1), (x1, y1, z1), (x0, y1, z1)))
                # -Z (normal 0, 0, -1)
                if iz == 0 or not occ[ix][iy][iz - 1]:
                    tris.append(((x0, y0, z0), (x1, y1, z0), (x1, y0, z0)))
                    tris.append(((x0, y0, z0), (x0, y1, z0), (x1, y1, z0)))
                # -X (normal -1, 0, 0)
                if ix == 0 or not occ[ix - 1][iy][iz]:
                    tris.append(((x0, y0, z0), (x0, y0, z1), (x0, y1, z1)))
                    tris.append(((x0, y0, z0), (x0, y1, z1), (x0, y1, z0)))
                # +X (normal +1, 0, 0)
                if ix == nx - 1 or not occ[ix + 1][iy][iz]:
                    tris.append(((x1, y0, z0), (x1, y1, z0), (x1, y1, z1)))
                    tris.append(((x1, y0, z0), (x1, y1, z1), (x1, y0, z1)))
                # -Y (normal 0, -1, 0)
                if iy == 0 or not occ[ix][iy - 1][iz]:
                    tris.append(((x0, y0, z0), (x1, y0, z0), (x1, y0, z1)))
                    tris.append(((x0, y0, z0), (x1, y0, z1), (x0, y0, z1)))
                # +Y (normal 0, +1, 0)
                if iy == ny - 1 or not occ[ix][iy + 1][iz]:
                    tris.append(((x0, y1, z0), (x0, y1, z1), (x1, y1, z1)))
                    tris.append(((x0, y1, z0), (x1, y1, z1), (x1, y1, z0)))

    return tris


def build_motor_bracket() -> List[Tri]:
    z_shaft = 18.5

    def inside(x: float, y: float, z: float) -> bool:
        if x < 0.0 or x > 28.0 or abs(y) > 15.0 or z < 0.0 or z > 32.0:
            return False

        in_base = z <= 4.5
        in_face = x <= 4.5
        in_gusset = (abs(y) >= 11.5) and (z <= 4.5 + max(0.0, (26.0 - x) * (24.5 / 21.5)))
        if not (in_base or in_face or in_gusset):
            return False

        if in_face and z > z_shaft:
            if y * y + (z - z_shaft) ** 2 > 15.0 * 15.0:
                return False

        if x <= 5.0 and (y * y + (z - z_shaft) ** 2 <= 3.8 * 3.8):
            return False

        if x <= 5.0:
            cy = max(8.4, min(9.0, abs(y)))
            if (abs(y) - cy) ** 2 + (z - z_shaft) ** 2 <= 1.65 * 1.65:
                return False

        if z <= 5.0:
            cx = max(12.5, min(20.5, x))
            if (x - cx) ** 2 + (abs(y) - 8.0) ** 2 <= 1.7 * 1.7:
                return False

        return True

    return extrude_3d_voxels_clean((0.0, 28.0), (-15.0, 15.0), (0.0, 32.0), 0.5, inside)


def main() -> None:
    out_dir = os.path.dirname(os.path.abspath(__file__))
    jobs = [
        ("base_deck.stl", "Kelompok13_SBR_Base_Deck", build_base_deck),
        ("middle_pcb_deck.stl", "Kelompok13_SBR_Middle_Deck", build_middle_pcb_deck),
        ("top_battery_deck.stl", "Kelompok13_SBR_Top_Deck", build_top_battery_deck),
        ("jga25_motor_bracket.stl", "Kelompok13_JGA25_Bracket", build_motor_bracket),
    ]
    for filename, header, fn in jobs:
        tris = fn()
        path = os.path.join(out_dir, filename)
        write_binary_stl(path, header, tris)
        unmatched, vol_mm3, dims = verify_manifold(tris)
        size_kb = os.path.getsize(path) / 1024.0
        print(
            f"{filename}: {len(tris)} tris ({size_kb:.0f} KB) | open_edges={unmatched} | "
            f"vol={vol_mm3/1000.0:.2f} cm^3 | size={dims[0]:.1f}x{dims[1]:.1f}x{dims[2]:.1f} mm"
        )
        if unmatched != 0 or vol_mm3 <= 0:
            raise RuntimeError(f"Non-manifold mesh detected in {filename}")


if __name__ == "__main__":
    main()
