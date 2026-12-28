"""The Midnight Machine logo as shader numbers. Corners as (half cells across, rows up) of a triangular grid; one third
of the logo, the shader turns it twice. Taken from the vector shape in the splash screen of Deceptus."""

ARM = [
    (927.9, 556.3),
    (941.0, 556.3),
    (979.3, 489.9),
    (992.1, 489.9),
    (985.7, 478.7),
    (992.1, 467.6),
    (960.0, 412.2),
    (927.9, 467.6),
    (934.3, 478.7),
    (927.9, 489.9),
    (940.8, 489.9),
    (947.2, 501.0),
    (953.8, 489.8),
    (941.0, 467.7),
    (960.0, 434.7),
    (979.0, 467.7),
    (940.7, 534.0),
    (927.9, 534.0),
    (934.3, 545.1),
]
STAR = [
    (934.3, 611.6),
    (947.1, 611.6),
    (960.0, 633.8),
    (972.9, 611.6),
    (985.7, 611.6),
    (979.3, 600.4),
    (985.7, 589.3),
    (972.7, 589.3),
    (960.0, 611.3),
    (947.3, 589.3),
    (934.3, 589.3),
    (940.7, 600.4),
]
GEM = [(953.5, 467.7), (960.0, 478.9), (966.5, 467.7), (960.0, 456.5)]
MIDDLE = [(953.5, 556.3), (966.5, 556.3), (960.0, 545.0)]


def corners():
    r = []
    for shape in (ARM, STAR, GEM, MIDDLE):
        q = []
        for x, y in shape:
            a, b = (x - 960) / 6.4, (622.7 - y) / 11.08
            assert abs(a - round(a)) < 0.12 and abs(b - round(b)) < 0.12, (x, y, a, b)
            q.append((round(a) + 6) * 32 + round(b) + 2)
        r += q + q[:1] + [0]  # back to the start, then 0: lift the pen
    return r[:-1]


if __name__ == "__main__":
    print(corners())
