# UI Fonts

**x11 7x13 -> u8g2_font_7x13_ui**

Character set:

```text
 ACDEIKLMNORSTWYabdefgiklmnoprsty
```

The mapping file is at [ui-font.map](./ui-font.map).

Font subsetting command (example):

```bash
bdfconv -v -f 1 -M docs/ui-font.map -o Core/Font/u8g2_font_7x13_ui.c -n u8g2_font_7x13_ui u8g2/tools/font/bdf/7x13.bdf
```

**u8g2_font_logisoso18_tn**

Not subsetted.
