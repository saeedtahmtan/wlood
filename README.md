# wlood — wlroots rewritten in the Blood programming language

A complete, file-by-file recreation of [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots)
in [Blood](https://blood-lang.org), as a Blood library package named `wlood`.

Every one of the **223 wlroots `.c` files** is converted to a `.blood` file at the
same relative path — backends (DRM, libinput, Wayland, X11, headless, multi),
renderers (pixman software, GLES2/EGL, Vulkan), allocators (shm, udmabuf, GBM,
drm-dumb), the scene graph, seat, and the full protocol surface (xdg-shell,
layer-shell, data-device, dmabuf/syncobj, text-input, tablet, ext-*, and more) —
plus XWayland, the wlroots examples and tests, and tinywl. `PORTING.md` is the
per-file conversion manifest/audit.

Where wlroots links C libraries, wlood either reimplements them in Blood
(e.g. pixman region algebra in `util/region.blood`, the Wayland wire codec in
`util/wire.blood`) or calls them through small dlopen shims in `native/`
(libxkbcommon, libdrm/GBM, libinput, EGL/GLES2, Vulkan, X11).

## Build & test

Requires the Blood toolchain (`blood` on `PATH`):

```sh
blood check      # type/borrow check
blood test       # full test suite (292 tests)
blood build --dev
./wlood
```

## Status

- Library conversion: **223/223 files**, `blood check` clean, 302/302 tests passing.
- **blooditor** (`examples/blooditor/`, wired as the `wlood` entry point) is a
  labwc-style compositor on top of wlood, behavior mirroring labwc with our
  own config format (JSON) and rendering engine (Blood UI + GLES2): real
  unix-socket server core (wl_display sync/registry/bind), stacking WM with
  desktops, MRU Alt-Tab, maximize/fullscreen/minimize/shade, snap-to-edge
  halves/quarters, directional move/grow/shrink, cascade placement, window
  rules, always-on-top/omnipresent, mousebind contexts (TitleBar/Frame/
  Client/Root), SSD with icon + title text (real font metrics via pkg/ui,
  labwc font places Active/InactiveWindow) + minimize/maximize/close buttons,
  and plain **rounded corners** everywhere (CPU pixels, GPU quads, hit-test).
  Config: JSON at `$XDG_CONFIG_HOME/blooditor/config.json` (sample in
  `examples/blooditor/config.json`) with labwc-mapped theme/font/keybind/
  mousebind/rule contents. Rendering is **GPU-first** — GLES2/EGL (GBM dmabuf
  target, plain-texture FBO fallback) with pixman CPU rendering as fallback,
  no Cairo anywhere.
  Run it: `./wlood [-s startup-command]` — no env setup needed: it picks
  `$XDG_RUNTIME_DIR` (creating it if missing) or falls back to `/tmp`, binds
  the first free `wayland-N` socket there, and exports matching
  `WAYLAND_DISPLAY`/`XDG_RUNTIME_DIR` to the startup command's children.
- Next: per-protocol client dispatch beyond wl_display (compositor/surface,
  xdg-shell, seat, layer-shell) and real output scanout.
