# UI 字体

**x11 7x13 -> u8g2_font_7x13_ui**

字符集：

```text
 -:ACDEIKLMNORSTWYabdefgiklmnoprsty
```

映射文件位于 [ui-font.map](./ui-font.map)。

裁剪命令 (示例)：

```bash
bdfconv -v -f 1 -M docs/ui-font.map -o Core/Font/u8g2_font_7x13_ui.c -n u8g2_font_7x13_ui u8g2/tools/font/bdf/7x13.bdf
```

**u8g2_font_logisoso18_tn**

未裁剪。
