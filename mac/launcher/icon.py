"""Draw the app icon: a blade stroke in blood red on dark.  usage: python3 -I icon.py <icon.png>   (1024 x 1024)"""
import math
import struct
import sys
import zlib

SIZE = 1024
MARGIN, RADIUS = 100, 186  # the rounded square of macOS icons


def bezier(p, steps):
    for i in range(steps + 1):
        t = i / steps
        u = 1 - t
        w = (u * u * u, 3 * u * u * t, 3 * u * t * t, t * t * t)
        yield tuple(sum(a * q[k] for a, q in zip(w, p)) for k in (0, 1))


# Strokes: the points of a curve, the largest half width, and where along the curve it is widest (0 to 1).
STROKES = [
    (list(bezier([(236, 800), (470, 760), (730, 560), (800, 214)], 300)), 62, 0.42),
    (list(bezier([(300, 300), (420, 380), (560, 520), (726, 780)], 240)), 26, 0.55),
]


def distances(curve, widest, peak):
    """For every pixel near the curve: distance to its middle, the half width there, the side and the place along it."""
    near = {}
    last = len(curve) - 1
    for i in range(last):
        (ax, ay), (bx, by) = curve[i], curve[i + 1]
        dx, dy = bx - ax, by - ay
        length = dx * dx + dy * dy
        at = (i + 0.5) / last
        part = at / peak if at < peak else (1 - at) / (1 - peak)
        half = widest * math.sin(part * math.pi / 2) ** 0.9
        reach = half + 3
        for y in range(int(min(ay, by) - reach), int(max(ay, by) + reach) + 1):
            for x in range(int(min(ax, bx) - reach), int(max(ax, bx) + reach) + 1):
                t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / length))
                px, py = x - ax - t * dx, y - ay - t * dy
                d = math.hypot(px, py)
                key = y * SIZE + x
                old = near.get(key)
                if old is None or d - half < old[0] - old[1]:
                    near[key] = (d, half, 1 if dx * py - dy * px > 0 else -1, at)
    return near


def mix(a, b, t):
    return tuple(p + (q - p) * t for p, q in zip(a, b))


def main(path):
    strokes = [distances(*s) for s in reversed(STROKES)]  # the large one last, on top
    rows = bytearray()
    inner = SIZE / 2 - MARGIN - RADIUS
    for y in range(SIZE):
        rows.append(0)
        back = mix((42, 38, 42), (12, 11, 14), y / SIZE)
        qy = max(abs(y + 0.5 - SIZE / 2) - inner, 0)
        for x in range(SIZE):
            qx = max(abs(x + 0.5 - SIZE / 2) - inner, 0)
            alpha = max(0.0, min(1.0, RADIUS - math.hypot(qx, qy) + 0.5)) if qx and qy else float(max(qx, qy) <= RADIUS)
            color = back
            for number, near in enumerate(strokes):
                hit = near.get(y * SIZE + x)
                if not hit:
                    continue
                d, half, side, along = hit
                across = side * d / half if half > 0 else 0  # -1 to 1 from edge to edge
                red = mix((118, 8, 20), (214, 26, 34), along)
                if number == len(strokes) - 1 and across < -0.1:  # the ground edge of the blade
                    red = mix(red, (255, 214, 206), 0.75 * min(1.0, (-0.1 - across) * 6) * along)
                color = mix(color, red, max(0.0, min(1.0, half - d + 0.5)))
            rows += bytes((*(int(c + 0.5) for c in color), int(alpha * 255 + 0.5)))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


main(sys.argv[1])
