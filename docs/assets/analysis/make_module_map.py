#!/usr/bin/env python3
"""Draw the firmware module map from source-level dependencies."""
from __future__ import annotations

import math
import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
(ROOT / "analysis" / "mplconfig").mkdir(parents=True, exist_ok=True)
os.environ.setdefault("MPLCONFIGDIR", str(ROOT / "analysis" / "mplconfig"))

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.colors import to_rgba
from matplotlib.patches import FancyBboxPatch

W, H = 1600, 1000
INK = "#1F2933"
TEXT = "#3D4854"
MUTED = "#52606D"
ARROW = "#52606D"
RULE = "#D9E0E7"
PLATFORM_EDGE = "#A9B6C5"
HARDWARE_EDGE = "#7F97AC"
GENERATED_EDGE = "#7C8896"
COLORS = {
    "Board & app init": "#8A6FBF",
    "Devices & music": "#C94C4C",
    "UI": "#4F9D69",
    "Display & I2C": "#D1A72E",
    "Tools": "#3B6EA8",
    "Driver patches": "#E07B39",
    "excluded": "#8A96A3",
}
METRICS = {
    "Board & app init": ["5 files · 140 lines · 2,401 B"],
    "Devices & music": ["13 files · 1,260 lines", "39,120 B"],
    "UI": ["17 files · 1,190 lines", "34,289 B"],
    "Display & I2C": ["4 files · 571 lines", "18,797 B"],
    "Tools": ["1 file · 287 lines", "9,354 B"],
    "Driver patches": ["2 files · 143 lines", "5,604 B"],
    "Generated headers": ["2 files · 616 lines", "12,367 B"],
}

# Main typography settings. All module boxes share the same font sizes; the
# platform and hardware blocks use one smaller tier.
TITLE_SIZE = 25
BODY_SIZE = 14.5
METRIC_SIZE = 14.5
ARROW_LABEL_SIZE = 11.0
BOX_PAD = 14
TITLE_TOP_PAD = 16
TITLE_LINE_GAP = 36
ROLE_LINE_GAP = 24
METRIC_BOTTOM_PAD = 15
METRIC_LINE_GAP = 27
ARROW_HEAD_LENGTH = 18
ARROW_HEAD_HALF_WIDTH = 7

plt.rcParams.update(
    {
        "font.family": "DejaVu Sans",
        "svg.fonttype": "none",
        "axes.unicode_minus": False,
    }
)


def add_open_arrowhead(ax, start, end, *, linewidth=1.7, zorder=4):
    """Draw an open two-line arrowhead; the shaft itself stays unchanged."""
    dx = end[0] - start[0]
    dy = end[1] - start[1]
    length = math.hypot(dx, dy)
    if length == 0:
        return
    ux, uy = dx / length, dy / length
    base_x = end[0] - ux * ARROW_HEAD_LENGTH
    base_y = end[1] - uy * ARROW_HEAD_LENGTH
    nx, ny = -uy, ux
    for sign in (-1, 1):
        ax.plot(
            [end[0], base_x + sign * nx * ARROW_HEAD_HALF_WIDTH],
            [end[1], base_y + sign * ny * ARROW_HEAD_HALF_WIDTH],
            color=ARROW,
            linewidth=linewidth,
            solid_capstyle="round",
            zorder=zorder,
        )


def make_box(
    ax,
    x,
    y,
    w,
    h,
    color,
    title,
    roles=(),
    metrics=None,
    *,
    face_alpha=0.11,
    dashed=False,
    title_color=None,
    edge_color=None,
    edge_width=2.2,
    line_width=None,
    separator=True,
):
    title_lines = [title] if isinstance(title, str) else list(title)
    metrics_lines = None if metrics is None else ([metrics] if isinstance(metrics, str) else list(metrics))
    face = to_rgba(color, face_alpha) if color != "#F4F6F8" else color
    edge = edge_color or (GENERATED_EDGE if dashed else color)
    patch = FancyBboxPatch(
        (x, y),
        w,
        h,
        boxstyle="round,pad=0,rounding_size=14",
        linewidth=line_width or (2.2 if not dashed else 1.6),
        edgecolor=edge,
        facecolor=face,
        linestyle=(0, (5, 3)) if dashed else "-",
        zorder=2,
    )
    ax.add_patch(patch)

    title_top = y + h - TITLE_TOP_PAD
    for i, line in enumerate(title_lines):
        ax.text(
            x + BOX_PAD,
            title_top - i * TITLE_LINE_GAP,
            line,
            fontsize=TITLE_SIZE,
            fontweight="bold",
            ha="left",
            va="top",
            color=title_color or color,
            zorder=3,
        )

    body_top = title_top - (len(title_lines) - 1) * TITLE_LINE_GAP - TITLE_SIZE * 1.75
    for i, role in enumerate(roles):
        ax.text(
            x + BOX_PAD,
            body_top - i * ROLE_LINE_GAP,
            role,
            fontsize=BODY_SIZE,
            ha="left",
            va="top",
            color=TEXT,
            zorder=3,
        )

    if metrics_lines is not None:
        for i, line in enumerate(metrics_lines):
            yy = y + METRIC_BOTTOM_PAD + (len(metrics_lines) - 1 - i) * METRIC_LINE_GAP
            ax.text(
                x + BOX_PAD,
                yy,
                line,
                fontsize=METRIC_SIZE,
                ha="left",
                va="bottom",
                color=INK,
                zorder=3,
            )
        if separator:
            separator_y = y + METRIC_BOTTOM_PAD + len(metrics_lines) * METRIC_LINE_GAP
            ax.plot(
                [x + BOX_PAD, x + w - BOX_PAD],
                [separator_y, separator_y],
                color=to_rgba(color, 0.35),
                linewidth=0.9,
                zorder=3,
            )
    return patch


def arrow(ax, points, *, style="-", label=None, label_xy=None, rotated=0, size=ARROW_LABEL_SIZE):
    linestyle = {"solid": "-", "dashed": (0, (5, 3)), "dotted": (0, (1.5, 3))}[style]
    ax.plot(
        [p[0] for p in points],
        [p[1] for p in points],
        color=ARROW,
        linewidth=1.7,
        linestyle=linestyle,
        solid_capstyle="round",
        solid_joinstyle="round",
        zorder=4,
    )
    add_open_arrowhead(ax, points[-2], points[-1])
    if label is not None:
        assert label_xy is not None
        ax.text(
            *label_xy,
            label,
            fontsize=size,
            ha="center",
            va="center",
            rotation=rotated,
            color=TEXT,
            zorder=6,
            bbox={"boxstyle": "round,pad=0.08", "facecolor": "white", "edgecolor": "none"},
        )


def add_arrow_legend(ax, x, y):
    rows = [
        ("solid", "call / dependency"),
        ("dashed", "callback / event"),
        ("dotted", "generate / patch"),
    ]
    for i, (style, label) in enumerate(rows):
        yy = y - i * 28
        linestyle = {"solid": "-", "dashed": (0, (5, 3)), "dotted": (0, (1.5, 3))}[style]
        ax.plot(
            [x, x + 62],
            [yy, yy],
            color=ARROW,
            linewidth=1.7,
            linestyle=linestyle,
            solid_capstyle="round",
            zorder=4,
        )
        add_open_arrowhead(ax, (x, yy), (x + 62, yy))
        ax.text(x + 74, yy, label, fontsize=15, ha="left", va="center", color=TEXT)


def add_platform_subbox(ax, x, y, w, h, title, lines):
    patch = FancyBboxPatch(
        (x, y),
        w,
        h,
        boxstyle="round,pad=0,rounding_size=10",
        linewidth=1.2,
        edgecolor="#C7D2DE",
        facecolor="white",
        zorder=3,
    )
    ax.add_patch(patch)
    ax.text(x + 13, y + h - 14, title, fontsize=17, fontweight="bold", ha="left", va="top", color=INK, zorder=4)
    for i, line in enumerate(lines):
        ax.text(
            x + 13,
            y + h - 44 - i * 24,
            line,
            fontsize=14.5,
            ha="left",
            va="top",
            color=TEXT,
            zorder=4,
        )


def draw():
    fig = plt.figure(figsize=(16, 10), facecolor="white")
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, W)
    ax.set_ylim(0, H)
    ax.set_facecolor("white")
    ax.axis("off")

    # Header ---------------------------------------------------------------
    ax.text(88, 955, "Module map", fontsize=44, fontweight="bold", ha="left", va="center", color=INK)
    ax.text(
        88,
        905,
        "Source-level dependencies · color = implemented, gray = generated / vendor",
        fontsize=20,
        ha="left",
        va="center",
        color=TEXT,
    )
    ax.plot([88, 1512], [865, 865], color=RULE, linewidth=1.2, zorder=1)
    add_arrow_legend(ax, 1240, 955)

    # Primary modules ------------------------------------------------------
    make_box(
        ax,
        394,
        670,
        1118,
        130,
        COLORS["Board & app init"],
        "Board & app init",
        ["AppSetup / AppLoop · fatal error path · watchdog · interrupt guard"],
        METRICS["Board & app init"],
    )
    make_box(
        ax,
        394,
        400,
        352,
        230,
        COLORS["Devices & music"],
        "Devices & music",
        [
            "sensor input · keys · encoder",
            "PWM alarm · music player",
            "time base · timeout · ticks",
        ],
        METRICS["Devices & music"],
    )
    make_box(
        ax,
        806,
        400,
        294,
        230,
        COLORS["UI"],
        "UI",
        [
            "menu · timer · info",
            "settings · cursor",
            "screensaver · 13 icons",
            "font wrapper · generated",
        ],
        METRICS["UI"],
    )
    make_box(
        ax,
        1160,
        400,
        292,
        230,
        COLORS["Display & I2C"],
        "Display & I2C",
        [
            "SSD1306/SSD1315 OLED",
            "I2C1 DMA · bus recovery",
            "50 ms timeout · async",
        ],
        METRICS["Display & I2C"],
    )

    # Support modules on the left -----------------------------------------
    make_box(
        ax,
        88,
        640,
        246,
        160,
        COLORS["Tools"],
        "Tools",
        ["MIDI to C++17 table"],
        METRICS["Tools"],
    )
    make_box(
        ax,
        88,
        145,
        246,
        195,
        COLORS["Driver patches"],
        ["Driver", "patches"],
        ["LTO · HAL I2C/TIM"],
        METRICS["Driver patches"],
    )
    make_box(
        ax,
        88,
        395,
        246,
        195,
        COLORS["excluded"],
        ["Generated", "headers"],
        ["midi2hpp output"],
        METRICS["Generated headers"],
        face_alpha=0.0,
        dashed=True,
        title_color="#56616D",
        line_width=1.6,
    )

    # Platform and hardware ------------------------------------------------
    platform = FancyBboxPatch(
        (394, 150),
        1118,
        200,
        boxstyle="round,pad=0,rounding_size=14",
        linewidth=1.5,
        edgecolor=PLATFORM_EDGE,
        facecolor="#F7F9FC",
        zorder=2,
    )
    ax.add_patch(platform)
    ax.text(
        409,
        338,
        "Platform & boot",
        fontsize=20,
        fontweight="bold",
        ha="left",
        va="top",
        color=TEXT,
    )
    ax.text(
        1472,
        330,
        "CubeMX · HAL/LL · CMSIS · ETL · u8g2",
        fontsize=14.5,
        ha="right",
        va="top",
        color=TEXT,
    )
    platform_boxes = [
        (409, 278, "CubeMX board init", ["clock · GPIO · DMA · I2C1", "TIM3/14/16 · IWDG"]),
        (702, 260, "HAL / LL + CMSIS", ["patched HAL I2C + TIM", "GPIO · RCC · DMA"]),
        (977, 250, "ETL 20.49.0", ["containers · delegates"]),
        (1241, 256, "u8g2 2.37.1", ["drawing · font protocol"]),
    ]
    for x, width, title, lines in platform_boxes:
        add_platform_subbox(ax, x, 205, width, 100, title, lines)
    ax.text(
        409,
        192,
        "Startup & runtime · startup file, linker, libc/libgcc",
        fontsize=14.5,
        ha="left",
        va="top",
        color=TEXT,
    )
    hw = FancyBboxPatch(
        (713, 40),
        480,
        80,
        boxstyle="round,pad=0,rounding_size=12",
        linewidth=1.4,
        edgecolor=HARDWARE_EDGE,
        facecolor="#F0F4F8",
        zorder=2,
    )
    ax.add_patch(hw)
    ax.text(953, 96, "STM32F030F4P6", fontsize=22, fontweight="bold", ha="center", va="center", color=INK, zorder=3)
    ax.text(953, 58, "48 MHz · 16 KB Flash · 4 KB RAM", fontsize=14.5, ha="center", va="center", color=TEXT, zorder=3)

    # Arrows ---------------------------------------------------------------
    # Board to application modules.
    for x in (570, 953, 1306):
        arrow(ax, [(x, 670), (x, 630)], style="solid")

    # UI and devices: callbacks one way, commands the other.
    arrow(ax, [(746, 560), (806, 560)], style="dashed", label="events", label_xy=(776, 573))
    arrow(ax, [(806, 495), (746, 495)], style="solid", label="config", label_xy=(776, 508))
    # UI and display: draw callback and power/state control.
    arrow(ax, [(1100, 560), (1160, 560)], style="solid", label="power", label_xy=(1130, 573))
    arrow(ax, [(1160, 495), (1100, 495)], style="dashed", label="DrawUi", label_xy=(1130, 508))
    # Tools -> generated headers -> devices.
    arrow(ax, [(188, 640), (188, 590)], style="dotted", label="generates", label_xy=(236, 620))
    arrow(ax, [(334, 520), (394, 520)], style="solid")
    # Driver patches -> HAL.
    arrow(ax, [(334, 285), (394, 285)], style="dotted")
    # Module dependencies on the platform.
    arrow(ax, [(570, 400), (570, 350)], style="solid", label="HAL / ETL", label_xy=(570, 379))
    arrow(ax, [(953, 400), (953, 350)], style="solid", label="u8g2 / ETL", label_xy=(953, 379))
    arrow(ax, [(1220, 400), (1220, 350)], style="solid", label="I2C / u8g2", label_xy=(1220, 379))
    # u8g2 invokes the display's ByteCb callback; kept as a separate lane.
    arrow(ax, [(1420, 350), (1420, 400)], style="dashed", label="u8g2 ByteCb", label_xy=(1354, 379))
    # Platform -> hardware.
    arrow(ax, [(953, 150), (953, 120)], style="solid", label="peripherals", label_xy=(1015, 135))
    # CubeMX main() boots the app entry point.
    arrow(ax, [(1478, 350), (1478, 670)], style="solid", label="CubeMX main()", label_xy=(1492, 510), rotated=90)

    # Vertically centre the full visible sheet (header + map) by shifting the
    # data window.  A positive ymin moves the drawing down; the range stays 1000.
    def margins():
        fig.canvas.draw()
        buf = np.asarray(fig.canvas.buffer_rgba())[..., :3]
        visible = np.any(buf < 252, axis=2)
        rows = np.where(visible.any(axis=1))[0]
        return rows[0], H - 1 - rows[-1]

    top, bottom = margins()
    delta = (bottom - top) / 2.0
    if abs(delta) > 0.25:
        ax.set_ylim(delta, H + delta)
        top, bottom = margins()
    assert abs(top - bottom) <= 1.0, (top, bottom)

    svg_path = ROOT / "deliverables" / "module-map.svg"
    fig.savefig(svg_path, format="svg", facecolor="white", metadata={"Date": None})
    fig.savefig(ROOT / "analysis" / "previews" / "module-map.png", format="png", dpi=100, facecolor="white")
    plt.close(fig)

    text = svg_path.read_text()
    match = re.search(r"<svg\b[^>]*>", text)
    assert match, "svg root not found"
    root = match.group(0)
    new_root = re.sub(r'\bwidth="[^"]+"', 'width="1600"', root, count=1)
    new_root = re.sub(r'\bheight="[^"]+"', 'height="1000"', new_root, count=1)
    assert new_root != root
    svg_path.write_text(text[: match.start()] + new_root + text[match.end() :])
    print(f"vertical margins top={top} bottom={bottom} (shift={delta:.2f} px)")
    print(f"wrote {svg_path}")


if __name__ == "__main__":
    draw()
