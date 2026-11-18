# midi2hpp

单钢琴轨 MIDI → C++17 头文件。

- 输入：仅一个钢琴音轨（program 0）；复音只保留最高音。
- 输出：`midi2hpp::kNotes[]`，每项为 `{duration_tick, pitch}`；`pitch` 是 MIDI 音高，`-1` 表示休止符。
- `x` 个 tick = 1 秒（`x` 为正整数）；`duration_tick` 四舍五入且至少为 1；相邻同音合并，小于 5 ms 的间隙并入前音。类型可选 `uint8_t` / `uint16_t` / `uint32_t` / `uint64_t`。

```bash
UV_CACHE_DIR=.uv-cache uv run midi2hpp.py                  # 交互输入
UV_CACHE_DIR=.uv-cache uv run midi2hpp.py in.mid out.hpp -x 480 -t uint16_t
```

输出文件可覆盖已有文件；若不存在，其父目录必须已存在。
