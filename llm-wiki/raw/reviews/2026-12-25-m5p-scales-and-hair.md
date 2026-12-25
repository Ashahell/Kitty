# M5p: Fred's scales and Kathy's strands of hair (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner: "can we give Fred scales, and Kathy hair strands (or a semblance of it)? Improve the renderer/engine if needed." Not committed when
written; the owner has not judged the result yet.

- **D322, coverings on figures** (`covering` in `FS_lit`, only for the detailed village, `at.w` 3): overlapping scales on Fred's head, legs and
  feet, rays on his fins, tail and crest; strands with locks and a soft shine on Kathy's hair.
- **How:** `uv[1]` says what a part is covered with (2 scales, 3 hair, 4 fin; 1 stays plaster), and the vertex's second position `q`, which a room
  never uses, carries the place on the part. So the pattern moves with the figure instead of sliding over it. No new vertex data.
- **Shape:** Kathy's hair ends in points, with two loose locks beside her face and two down her back, and her crown is closed on top.
- **Fred's talking picture:** scales in its Chapter 3 and 4 styles (`scales` in `tools/art/fred.py`); the Chapter 1 and 2 pictures are byte-identical.
  Kathy's large pictures already had drawn strands and are unchanged.
- Her hair is orange in the large pictures and blond on the small figure (palette 7, as before this round). Asked whether to make the small one
  orange, the owner chose "Keep it blond" (2026-12-25): the difference is intended.

## Checks

- `t-roomiso` checks that hair, scales and fins are marked in the detailed village, and that the plain one has no marks: 741 checks pass.
- Eight of nine gates pass on the patch; `hashes` names only the four old splash pictures of M5j. Live gates m4g to m4l, m4n to m4p, m5g and m5j pass.
- Fullest view: 29318 triangles, 58636 vertices (limit 62000).
- Speed on this computer, software renderer, 14 s standing still: one thread 34 frames a second at 640x512 (M5o: 34), four threads 43 at 1280x1024
  (M5o: 46). No tick lost standing still; the first start after a shader change dropped 15 or 16 ticks once.
- Compiles for AROS; not run there, neither in a guest nor on the Dell.
