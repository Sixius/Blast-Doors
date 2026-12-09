# C++ classes (1.1b)

The game is mostly C with a few small C++ classes: no RTTI, `operator new/delete` = CRT `0x41d0f0/0x41d0e0`.
60 `__thiscall` methods in three clusters: `0x4055d0–0x4060c0`, `0x411180–0x411a50`, `0x413e20–0x415c60`.

## Surface (methods ~0x413e20–0x414090) — wraps IDirectDrawSurface (DX3)

Global `IDirectDraw*` at `0x434f64`.

| Offset | Type | Meaning |
|---|---|---|
| +0x04 | DDSURFACEDESC (0x6c) | create desc (copied in by 0x413e20) |
| +0x70 | DDSURFACEDESC (0x6c) | lock desc: lPitch @+0x80, lpSurface @+0x94, ddpf.dwRGBBitCount @+0xc4 |
| +0xdc | IDirectDrawSurface* | |
| +0xe0 | int | created |
| +0xe4 | int | locked |
| +0xe8 | void** | optional out-pointer that receives lpSurface on lock |

- `0x413e20` Create(const DDSURFACEDESC*) → `lpDD->CreateSurface(&desc, &surf, NULL)` (vtbl +0x18)
- `0x413fd0` SetBitsPtr(void**)
- `0x414000` Lock() → `surf->Lock(NULL, &lockDesc, DDLOCK_WAIT(1), NULL)` (vtbl +0x64)

## View / sub-rectangle (methods ~0x4140c0–0x414970) — 7 dwords (0x1c bytes)

| Offset | Meaning |
|---|---|
| +0x00 | Surface* |
| +0x04, +0x08 | x, y |
| +0x14, +0x18 | width, height |

- `0x4140c0` ctor(a, b) → zero 7 dwords, `0x414250` Init(a, b)
- `0x414360` dtor/Release → releases Surface via `0x413f90`, zeroes
- `0x414580` Fill(BYTE color) — only for 8bpp; locks if needed; row-by-row memset

## Text / font (methods ~0x414d00–0x415c60) — `#pragma pack(1)` (odd field offsets)

- `0x414d50` ctor(p1, w, h): +0x13 w, +0x17 h, +0x1b p1, +0x1f RECT {0,0,w,h}
- `0x4150c0` MoveTo(x, y) relative to origin at +0x0b/+0x0f → `0x4150e0`
- `0x4159c0` DrawString(const char*) → `0x415b60` DrawChar per char
