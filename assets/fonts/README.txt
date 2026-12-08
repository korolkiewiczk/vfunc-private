Phase TeX Atlas - bitmap font for VFUNC: Phase Runner

Derived by tools/generate_tex_font.py from the unmodified bundled
lmroman7-bold.otf, Latin Modern Roman 7 Bold, version 2.004.
Original designers: Boguslaw Jackowski and Janusz M. Nowacki.
Based on Donald E. Knuth's Computer Modern.
Copyright 2003-2009 by B. Jackowski and J.M. Nowacki
(on behalf of TeX Users Groups).

Source: https://mirrors.ctan.org/fonts/lm/fonts/opentype/public/lm/lmroman7-bold.otf
Package: https://ctan.org/pkg/lm
SHA-256: 063ea9e378b4fca4fd59771cf522faa21eb7c8516c89464745c79725b384fb9a

License: GUST Font License 1.0, with LPPL 1.3c or later.
See GUST-FONT-LICENSE.txt and LPPL-1.3c.txt in this directory;
binary packages use GUSTLIC.TXT and LPPL.TXT (DOS 8.3 names).

Manifest of the derived work:
  assets/fonts/phase-tex-atlas.png - 1600x552 grayscale alpha atlas,
    glyphs rasterized at 72 px (8x the logical 9 px size), with gutters.
  src/render/tex_font_atlas.h - baked 8x alpha atlas for Windows/web.
  src/render/tex_font.h - metrics and area-filtered DOS coverage
    at logical 0.8x, 1x and 2x; proportional letters and tabular digits.
The original font remains unmodified in assets/fonts/lmroman7-bold.otf.

The game needs only the baked font tables. The OTF and Pillow are
needed only to regenerate it. Run python tools/generate_tex_font.py
with Pillow 12.3.0 and FreeType 2.14.3 from a source checkout.
