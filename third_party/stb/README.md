# Vendored stb Libraries (host-only)

Pinned copies of stb single-header libraries used by the generator (spec FR-013; documentation in
`specs/002-image-to-app/research.md` Decision 1). Both are public domain (Unlicense/MIT dual,
see file headers).

| File | Version | Upstream revision |
|------|---------|-------------------|
| `stb_image.h` | v2.34 | `6b5799bae8a1fe3792691ef4b72ae26434c3e799` (nothings/stb master, 2026-12) |
| `stb_image_resize2.h` | v2.18 | `2b2e64bc4778df6a06fbea3a5dbe61f7a76ecf19` (nothings/stb) |

Note: upstream removed `stb_image_resize2.h` from master in commit `db69a229` (2026-10-19,
"deprecate stb_image_resize ... as they're moved"). This vendored copy is pinned to the last
revision that contained it and can be maintained in-tree if needed (see the maintenance
assessment in research.md).
