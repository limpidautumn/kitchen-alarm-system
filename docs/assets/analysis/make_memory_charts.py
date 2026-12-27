import json, re, os
from pathlib import Path
ROOT = Path('/home/avena/misc/agent/kas/flash-5')
(ROOT/'analysis'/'mplconfig').mkdir(parents=True, exist_ok=True)
os.environ.setdefault('MPLCONFIGDIR', str(ROOT/'analysis'/'mplconfig'))
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Patch
from matplotlib.transforms import Bbox

ROOT = Path('/home/avena/misc/agent/kas/flash-5')
data = json.loads((ROOT/'analysis/module_usage.json').read_text())

DISPLAY = {
    'HAL': 'HAL',
    'u8g2': 'u8g2',
    'UI': 'UI',
    'Devices & music': 'Devices/music',
    'Board & app init': 'Board/app init',
    'Startup & runtime': 'Startup/runtime',
    'Display & I2C': 'Display/I2C',
    'Heap & stack (reserved)': 'Heap/stack reserve',
    'Other': 'Other',
}
COLORS = {
    'HAL': '#3B6EA8',
    'u8g2': '#E07B39',
    'UI': '#4F9D69',
    'Devices & music': '#C94C4C',
    'Board & app init': '#8A6FBF',
    'Startup & runtime': '#3FA7A3',
    'Display & I2C': '#D1A72E',
    'Heap & stack (reserved)': '#6B7C93',
    'Other': '#A6ADB4',
}

plt.rcParams.update({
    'font.family': 'DejaVu Sans',
    'svg.fonttype': 'none',
    'axes.unicode_minus': False,
})

def make(kind, out_name, subtitle, capacity):
    entries = data[kind]
    total = data[f'{kind}_total']
    cap = int(capacity)
    labels = [DISPLAY[k] for k, _ in entries]
    sizes = [v for _, v in entries]
    colors = [COLORS[k] for k, _ in entries]
    assert sum(sizes) == total
    for k, _ in entries:
        assert k in COLORS, k

    fig = plt.figure(figsize=(16, 10), facecolor='white')
    # Pie occupies the left half; the legend is placed on the right half.
    ax = fig.add_axes([0.055, 0.12, 0.45, 0.72])
    wedges, _ = ax.pie(
        sizes,
        startangle=90,
        counterclock=False,
        colors=colors,
        radius=1.0,
        normalize=True,
        wedgeprops={'edgecolor': 'white', 'linewidth': 2.0, 'antialiased': True},
    )
    ax.set_aspect('equal')
    ax.set_xlim(-1.01, 1.01)
    ax.set_ylim(-1.01, 1.01)
    ax.axis('off')

    handles = [Patch(facecolor=c, edgecolor='white', linewidth=1.5) for c in colors]
    legend_labels = [
        f'{label} — {n / total * 100:.2f}%'
        for label, n in zip(labels, sizes)
    ]
    legend = fig.legend(
        handles,
        legend_labels,
        loc='center left',
        bbox_to_anchor=(0.53, 0.48),
        frameon=False,
        fontsize=30,
        handlelength=1.0,
        handleheight=1.0,
        handletextpad=0.6,
        borderpad=0.3,
        labelspacing=(1.181 if kind == 'flash' else 1.550),
        borderaxespad=0.0,
    )

    title = 'Flash usage by module' if kind == 'flash' else 'RAM usage by module'
    title_artist = fig.text(0.055, 0.955, title, fontsize=44, fontweight='bold',
                            ha='left', va='center', color='#1F2933')
    subtitle_artist = fig.text(0.055, 0.905, subtitle, fontsize=20,
                               ha='left', va='center', color='#52606D')

    # A thin rule visually separates the header from the chart.
    rule = fig.add_artist(plt.Line2D([0.055, 0.945], [0.865, 0.865],
                                     transform=fig.transFigure, color='#D9E0E7',
                                     linewidth=1.2))

    # Bounding-box vertical centering: frame the header + chart (title, subtitle,
    # separator, pie and legend), then shift the whole visible subject down/up so
    # that the top and bottom margins are equal.  X coordinates are untouched.
    fig.canvas.draw()
    renderer = fig.canvas.get_renderer()
    content_bbox = Bbox.union([
        title_artist.get_window_extent(renderer),
        subtitle_artist.get_window_extent(renderer),
        rule.get_window_extent(renderer),
        legend.get_window_extent(renderer),
        *[w.get_window_extent(renderer) for w in wedges],
    ])
    shift_px = (fig.bbox.height - content_bbox.height) / 2.0 - content_bbox.y0
    shift = shift_px / fig.bbox.height

    for artist in (title_artist, subtitle_artist):
        x, y = artist.get_position()
        artist.set_position((x, y + shift))
    rule.set_ydata([y + shift for y in rule.get_ydata()])
    pos = ax.get_position()
    ax.set_position([pos.x0, pos.y0 + shift, pos.width, pos.height])
    legend.set_bbox_to_anchor((0.53, 0.48 + shift))

    # Verify that the union of all visible content is now vertically centred.
    fig.canvas.draw()
    renderer = fig.canvas.get_renderer()
    final_bbox = Bbox.union([
        title_artist.get_window_extent(renderer),
        subtitle_artist.get_window_extent(renderer),
        rule.get_window_extent(renderer),
        legend.get_window_extent(renderer),
        *[w.get_window_extent(renderer) for w in wedges],
    ])
    assert abs(final_bbox.y0 - (fig.bbox.height - final_bbox.y1)) < 1.0, (
        final_bbox.y0, final_bbox.y1, fig.bbox.height)

    fig.savefig(ROOT/'deliverables'/out_name, format='svg',
                facecolor='white', metadata={'Date': None})
    fig.savefig(ROOT/'analysis/previews'/(out_name.replace('.svg', '.png')),
                format='png', dpi=100, facecolor='white')
    plt.close(fig)

    # Make the intrinsic SVG size explicit at 1600 x 1000 user units.
    # The viewBox is unchanged (matplotlib's 1152 x 720 pt canvas); both are
    # 16:10, so scaling is uniform.
    p = ROOT/'deliverables'/out_name
    text = p.read_text()
    m = re.search(r'<svg\b[^>]*>', text)
    assert m, 'svg root not found'
    root = m.group(0)
    new_root = re.sub(r'\bwidth="[^"]+"', 'width="1600"', root, count=1)
    new_root = re.sub(r'\bheight="[^"]+"', 'height="1000"', new_root, count=1)
    assert new_root != root
    text = text[:m.start()] + new_root + text[m.end():]
    p.write_text(text)

make(
    'flash',
    'flash-usage.svg',
    'Release (LTO)  ·  15,988 / 16,384 B used (97.58%)',
    16384,
)
make(
    'ram',
    'ram-usage.svg',
    'Release (LTO)  ·  2,896 / 4,096 B used (70.70%)',
    4096,
)
