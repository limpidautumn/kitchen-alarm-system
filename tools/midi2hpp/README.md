# midi2hpp

单钢琴轨 MIDI 转 C++17 头文件。

- 输入：仅一个钢琴音轨（program 0）；复音只保留最高音。
- 输出：`kNotes[]` 每项为 `{duration_tick, pitch}`；`pitch` 是 MIDI 音高，`-1` 表示休止符。每首歌独立 namespace。
- 参数：`x` 个 tick = 1 秒（`x` 为正整数）；`duration_tick` 四舍五入且至少为 1；相邻同音合并，小于 5 ms 的间隙并入前音。类型可选 `uint8_t` / `uint16_t` / `uint32_t` / `uint64_t`。

用法：
```bash
UV_CACHE_DIR=.uv-cache uv run midi2hpp.py in.mid out.h -n TruE -x 480 -t uint16_t
UV_CACHE_DIR=.uv-cache uv run midi2hpp.py  # 交互输入
```
