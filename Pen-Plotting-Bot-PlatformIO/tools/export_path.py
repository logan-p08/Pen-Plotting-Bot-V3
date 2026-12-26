"""Generate a flash-resident C++ path. Coordinates use hundredths of a mm."""
import argparse
from pathlib import Path

from path_opt import find_path

ROOT = Path(__file__).resolve().parents[1]


def fit_to_page(shapes, width, height, margin):
    points = [point for shape in shapes for point in shape]
    if not points:
        raise ValueError("No drawable shapes found.")
    xs, ys = zip(*points)
    left, top = min(xs), max(ys)
    dx, dy = max(xs) - left, top - min(ys)
    available_x, available_y = width - 2 * margin, height - 2 * margin
    if not (0 <= margin and 0 < available_x <= width <= 655.35
            and 0 < available_y <= height <= 655.35):
        raise ValueError("Use a page up to 655.35 mm per side and a smaller margin.")
    scales = [space / span for space, span in ((available_x, dx), (available_y, dy)) if span]
    scale = min(scales, default=1)
    x_offset = (width - scale * dx) / 2
    y_offset = (height - scale * dy) / 2
    return [[(round(100 * (x_offset + scale * (x - left))),
              round(100 * (y_offset + scale * (top - y))))
             for x, y in shape] for shape in shapes]


def write_header(shapes, output):
    lines = ["#pragma once", "#include <stdint.h>", "namespace drawing {",
             "struct Point { uint16_t x100, y100; bool start; };",
             "constexpr Point points[] = {"]
    for shape in shapes:
        for index, (x, y) in enumerate(shape):
            lines.append(f"    {{{x}, {y}, {'true' if index == 0 else 'false'}}},")
    lines.extend(["};", "}  // namespace drawing", ""])
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", nargs="?", type=Path, default=ROOT / "images/anthropic.webp")
    parser.add_argument("--sample", action="store_true", help="use the two-shape coordinate fixture")
    parser.add_argument("--width", type=float, default=165)
    parser.add_argument("--height", type=float, default=279.4)
    parser.add_argument("--margin", type=float, default=20)
    parser.add_argument("--output", type=Path, default=ROOT / "include/drawing.h")
    args = parser.parse_args()
    if args.sample:
        from data import two_separate_shapes_coords
        points = two_separate_shapes_coords
    else:
        from edge_detection import detect_edges
        points = detect_edges(str(args.image))
    shapes = fit_to_page(find_path(points), args.width, args.height, args.margin)
    write_header(shapes, args.output)
    print(f"Wrote {len(shapes)} strokes to {args.output}")


if __name__ == "__main__":
    main()
