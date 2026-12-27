#!/usr/bin/env python3
"""Draw the handwritten-content pie chart in the same style as the Flash/RAM charts."""
from __future__ import annotations

import json
import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
(ROOT / "analysis" / "mplconfig").mkdir(parents=True, exist_ok=True)
os.environ.setdefault("MPLCONFIGDIR", str(ROOT / "analysis" / "mplconfig"))

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Patch
from matplotlib.transforms import Bbox

DATA = json.loads((ROOT / "analysis" / "source_volume.json").read_text())
DISPLAY = {
    "Devices & music": "Devices/music",
    "UI": "UI",
    "Display & I2C": "Display/I2C",
    "Tools": "Tools",
    "Driver patches": "Driver patches",
    "Board & app init": "Board/app init",
}
COLORS = {
    "Devices & music": "#C94C4C",
    "UI": "#4F9D69",
    "Display & I2C": "#D1A72E",
    "Tools": "#3B6EA8",
    "Driver patches": "#E07B39",
    "Board & app init": "#8A6FBF",
}

plt.rcParams.update(
    {
        "font.family": "DejaVu Sans",
        "svg.fonttype": "none",
        "axes.unicode_minus": False,
    }
)


def main() -> None:
    entries = DATA["summary"]
    total = DATA["scope"]["bytes"]
    labels = [DISPLAY[row["module"]] for row in entries]
    sizes = [row["bytes"] for row in entries]
    colors = [COLORS[row["module"]] for row in entries]
    assert sum(sizes) == total

    fig = plt.figure(figsize=(16, 10), facecolor="white")
    # Pie occupies the left half; the legend is placed on the right half.
    ax = fig.add_axes([0.055, 0.12, 0.45, 0.72])
    wedges, _ = ax.pie(
        sizes,
        startangle=90,
        counterclock=False,
        colors=colors,
        radius=1.0,
        normalize=True,
        wedgeprops={"edgecolor": "white", "linewidth": 2.0, "antialiased": True},
    )
    ax.set_aspect("equal")
    ax.set_xlim(-1.01, 1.01)
    ax.set_ylim(-1.01, 1.01)
    ax.axis("off")

    handles = [Patch(facecolor=c, edgecolor="white", linewidth=1.5) for c in colors]
    legend_labels = [
        f"{label} — {n / total * 100:.2f}%" for label, n in zip(labels, sizes)
    ]

    def make_legend(spacing: float):
        return fig.legend(
            handles,
            legend_labels,
            loc="center left",
            bbox_to_anchor=(0.53, 0.48),
            frameon=False,
            fontsize=30,
            handlelength=1.0,
            handleheight=1.0,
            handletextpad=0.6,
            borderpad=0.3,
            labelspacing=spacing,
            borderaxespad=0.0,
        )

    # Match the legend height to the pie diameter, as on the existing charts.
    fig.canvas.draw()
    target_height = Bbox.union(
        [w.get_window_extent(fig.canvas.get_renderer()) for w in wedges]
    ).height
    low, high = 0.5, 4.0
    legend = None
    for _ in range(24):
        if legend is not None:
            legend.remove()
        mid = (low + high) / 2.0
        legend = make_legend(mid)
        fig.canvas.draw()
        height = legend.get_window_extent(fig.canvas.get_renderer()).height
        if height < target_height:
            low = mid
        else:
            high = mid
    spacing = (low + high) / 2.0
    if legend is not None:
        legend.remove()
    legend = make_legend(spacing)
    fig.canvas.draw()
    legend_height = legend.get_window_extent(fig.canvas.get_renderer()).height
    assert abs(legend_height - target_height) < 2.0, (legend_height, target_height)

    title_artist = fig.text(
        0.055,
        0.955,
        "Handwritten content by module",
        fontsize=44,
        fontweight="bold",
        ha="left",
        va="center",
        color="#1F2933",
    )
    subtitle = (
        f'Byte shares · {DATA["scope"]["files"]} files · '
        f'{DATA["scope"]["lines"]:,} lines · {total:,} B'
    )
    subtitle_artist = fig.text(
        0.055,
        0.905,
        subtitle,
        fontsize=20,
        ha="left",
        va="center",
        color="#52606D",
    )

    # A thin rule visually separates the header from the chart.
    rule = fig.add_artist(
        plt.Line2D(
            [0.055, 0.945],
            [0.865, 0.865],
            transform=fig.transFigure,
            color="#D9E0E7",
            linewidth=1.2,
        )
    )

    # Centre the header + chart group vertically using its rendered union bbox.
    fig.canvas.draw()
    renderer = fig.canvas.get_renderer()
    content_bbox = Bbox.union(
        [
            title_artist.get_window_extent(renderer),
            subtitle_artist.get_window_extent(renderer),
            rule.get_window_extent(renderer),
            legend.get_window_extent(renderer),
            *[w.get_window_extent(renderer) for w in wedges],
        ]
    )
    shift_px = (fig.bbox.height - content_bbox.height) / 2.0 - content_bbox.y0
    shift = shift_px / fig.bbox.height
    for artist in (title_artist, subtitle_artist):
        x, y = artist.get_position()
        artist.set_position((x, y + shift))
    rule.set_ydata([y + shift for y in rule.get_ydata()])
    pos = ax.get_position()
    ax.set_position([pos.x0, pos.y0 + shift, pos.width, pos.height])
    legend.set_bbox_to_anchor((0.53, 0.48 + shift))

    fig.canvas.draw()
    renderer = fig.canvas.get_renderer()
    final_bbox = Bbox.union(
        [
            title_artist.get_window_extent(renderer),
            subtitle_artist.get_window_extent(renderer),
            rule.get_window_extent(renderer),
            legend.get_window_extent(renderer),
            *[w.get_window_extent(renderer) for w in wedges],
        ]
    )
    assert abs(final_bbox.y0 - (fig.bbox.height - final_bbox.y1)) < 1.0, (
        final_bbox.y0,
        final_bbox.y1,
        fig.bbox.height,
    )
    legend_bbox = legend.get_window_extent(renderer)
    assert legend_bbox.x1 < fig.bbox.width - 1.0, legend_bbox

    svg_path = ROOT / "deliverables" / "handwritten-content.svg"
    fig.savefig(
        svg_path,
        format="svg",
        facecolor="white",
        metadata={"Date": None},
    )
    fig.savefig(
        ROOT / "analysis" / "previews" / "handwritten-content.png",
        format="png",
        dpi=100,
        facecolor="white",
    )
    plt.close(fig)

    # The intrinsic SVG size is 1600 x 1000 user units (16:10).
    text = svg_path.read_text()
    match = re.search(r"<svg\b[^>]*>", text)
    assert match, "svg root not found"
    root = match.group(0)
    new_root = re.sub(r'\bwidth="[^"]+"', 'width="1600"', root, count=1)
    new_root = re.sub(r'\bheight="[^"]+"', 'height="1000"', new_root, count=1)
    assert new_root != root
    svg_path.write_text(text[: match.start()] + new_root + text[match.end() :])
    print(f"legend labelspacing={spacing:.4f}, height={legend_height:.2f} px")
    print(f"pie diameter={target_height:.2f} px")
    print(f"content bbox y={final_bbox.y0:.2f}..{final_bbox.y1:.2f}")
    print(f"legend bbox x={legend_bbox.x0:.2f}..{legend_bbox.x1:.2f}")
    print(f"wrote {svg_path}")


if __name__ == "__main__":
    main()
