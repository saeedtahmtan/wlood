# Labwc → Blood file-by-file port manifest

Faithful port of labwc (src/**/*.c) to Blood at the same relative
path under `labwc/`, mirroring the wlroots port (PORTING.md).
Deliberate differences (user-decided): config format is JSON
(our compositor/config.blood + compositor/json.blood) instead of
rc.xml, and decorations use our own SSD style with rounded
corners. Wayland protocols themselves reuse the wlroots port
(types/, backend/, render/, util/ in this repo).

Blooditor (examples/blooditor/) is the running compositor built
from the amalgam while files land here; each ported file gets
wired in as it replaces the corresponding amalgam code.

103 C files, 38301 lines. Status key: pending /
ported (faithful port + tests) / wired (blooditor uses it).

| labwc C file | Blood port | lines | status |
|---|---|---|---|
| src/action.c | labwc/src/action.blood | 1698 | pending |
| src/buffer.c | labwc/src/buffer.blood | 223 | pending |
| src/common/box.c | labwc/src/common/box.blood | 92 | pending |
| src/common/buf.c | labwc/src/common/buf.blood | 246 | pending |
| src/common/dir.c | labwc/src/common/dir.blood | 208 | pending |
| src/common/edge.c | labwc/src/common/edge.blood | 88 | pending |
| src/common/fd-util.c | labwc/src/common/fd-util.blood | 41 | pending |
| src/common/file-helpers.c | labwc/src/common/file-helpers.blood | 10 | pending |
| src/common/font.c | labwc/src/common/font.blood | 168 | pending |
| src/common/graphic-helpers.c | labwc/src/common/graphic-helpers.blood | 115 | pending |
| src/common/lab-scene-rect.c | labwc/src/common/lab-scene-rect.blood | 104 | pending |
| src/common/match.c | labwc/src/common/match.blood | 10 | pending |
| src/common/mem.c | labwc/src/common/mem.blood | 47 | pending |
| src/common/nag.c | labwc/src/common/nag.blood | 132 | pending |
| src/common/node-type.c | labwc/src/common/node-type.blood | 129 | pending |
| src/common/nodename.c | labwc/src/common/nodename.blood | 39 | pending |
| src/common/parse-bool.c | labwc/src/common/parse-bool.blood | 61 | pending |
| src/common/parse-double.c | labwc/src/common/parse-double.blood | 98 | pending |
| src/common/scene-helpers.c | labwc/src/common/scene-helpers.blood | 165 | pending |
| src/common/set.c | labwc/src/common/set.blood | 39 | pending |
| src/common/spawn.c | labwc/src/common/spawn.blood | 339 | pending |
| src/common/string-helpers.c | labwc/src/common/string-helpers.blood | 210 | pending |
| src/common/xml.c | labwc/src/common/xml.blood | 195 | pending |
| src/config/accel.c | labwc/src/config/accel.blood | 104 | pending |
| src/config/keybind.c | labwc/src/config/keybind.blood | 222 | pending |
| src/config/libinput.c | labwc/src/config/libinput.blood | 100 | pending |
| src/config/mousebind.c | labwc/src/config/mousebind.blood | 131 | pending |
| src/config/rcxml.c | labwc/src/config/rcxml.blood | 2204 | pending |
| src/config/session.c | labwc/src/config/session.blood | 348 | pending |
| src/config/tablet-tool.c | labwc/src/config/tablet-tool.blood | 17 | pending |
| src/config/tablet.c | labwc/src/config/tablet.blood | 152 | pending |
| src/config/touch.c | labwc/src/config/touch.blood | 33 | pending |
| src/cycle/cycle.c | labwc/src/cycle/cycle.blood | 509 | pending |
| src/cycle/osd-classic.c | labwc/src/cycle/osd-classic.blood | 257 | pending |
| src/cycle/osd-field.c | labwc/src/cycle/osd-field.blood | 370 | pending |
| src/cycle/osd-scroll.c | labwc/src/cycle/osd-scroll.blood | 94 | pending |
| src/cycle/osd-thumbnail.c | labwc/src/cycle/osd-thumbnail.blood | 326 | pending |
| src/debug.c | labwc/src/debug.blood | 270 | pending |
| src/decorations/kde-deco.c | labwc/src/decorations/kde-deco.blood | 142 | pending |
| src/decorations/xdg-deco.c | labwc/src/decorations/xdg-deco.blood | 136 | pending |
| src/desktop-entry.c | labwc/src/desktop-entry.blood | 439 | pending |
| src/desktop.c | labwc/src/desktop.blood | 460 | pending |
| src/dnd.c | labwc/src/dnd.blood | 120 | pending |
| src/edges.c | labwc/src/edges.blood | 635 | pending |
| src/foreign-toplevel/ext-foreign.c | labwc/src/foreign-toplevel/ext-foreign.blood | 100 | pending |
| src/foreign-toplevel/foreign.c | labwc/src/foreign-toplevel/foreign.blood | 44 | pending |
| src/foreign-toplevel/wlr-foreign.c | labwc/src/foreign-toplevel/wlr-foreign.blood | 250 | pending |
| src/idle.c | labwc/src/idle.blood | 100 | pending |
| src/img/img-png.c | labwc/src/img/img-png.blood | 78 | pending |
| src/img/img-svg.c | labwc/src/img/img-svg.blood | 66 | pending |
| src/img/img-xbm.c | labwc/src/img/img-xbm.blood | 291 | pending |
| src/img/img-xpm.c | labwc/src/img/img-xpm.blood | 400 | pending |
| src/img/img.c | labwc/src/img/img.blood | 191 | pending |
| src/input/cursor.c | labwc/src/input/cursor.blood | 1740 | pending |
| src/input/gestures.c | labwc/src/input/gestures.blood | 140 | pending |
| src/input/ime.c | labwc/src/input/ime.blood | 640 | pending |
| src/input/input.c | labwc/src/input/input.blood | 18 | pending |
| src/input/key-state.c | labwc/src/input/key-state.blood | 247 | pending |
| src/input/keyboard.c | labwc/src/input/keyboard.blood | 851 | pending |
| src/input/tablet-pad.c | labwc/src/input/tablet-pad.blood | 208 | pending |
| src/input/tablet.c | labwc/src/input/tablet.blood | 777 | pending |
| src/input/touch.c | labwc/src/input/touch.blood | 235 | pending |
| src/interactive.c | labwc/src/interactive.blood | 368 | pending |
| src/layers.c | labwc/src/layers.blood | 741 | pending |
| src/magnifier.c | labwc/src/magnifier.blood | 303 | pending |
| src/main.c | labwc/src/main.blood | 315 | pending |
| src/menu/menu.c | labwc/src/menu/menu.blood | 1718 | pending |
| src/node.c | labwc/src/node.blood | 82 | pending |
| src/output-state.c | labwc/src/output-state.blood | 43 | pending |
| src/output-virtual.c | labwc/src/output-virtual.blood | 138 | pending |
| src/output.c | labwc/src/output.blood | 1397 | pending |
| src/overlay.c | labwc/src/overlay.blood | 180 | pending |
| src/placement.c | labwc/src/placement.blood | 522 | pending |
| src/regions.c | labwc/src/regions.blood | 276 | pending |
| src/resistance.c | labwc/src/resistance.blood | 193 | pending |
| src/resize-outlines.c | labwc/src/resize-outlines.blood | 62 | pending |
| src/scaled-buffer/scaled-buffer.c | labwc/src/scaled-buffer/scaled-buffer.blood | 260 | pending |
| src/scaled-buffer/scaled-font-buffer.c | labwc/src/scaled-buffer/scaled-font-buffer.blood | 159 | pending |
| src/scaled-buffer/scaled-icon-buffer.c | labwc/src/scaled-buffer/scaled-icon-buffer.blood | 348 | pending |
| src/scaled-buffer/scaled-img-buffer.c | labwc/src/scaled-buffer/scaled-img-buffer.blood | 67 | pending |
| src/seat.c | labwc/src/seat.blood | 998 | pending |
| src/server.c | labwc/src/server.blood | 930 | pending |
| src/session-lock.c | labwc/src/session-lock.blood | 424 | pending |
| src/show-desktop.c | labwc/src/show-desktop.blood | 78 | pending |
| src/snap-constraints.c | labwc/src/snap-constraints.blood | 206 | pending |
| src/snap.c | labwc/src/snap.blood | 284 | pending |
| src/ssd/resize-indicator.c | labwc/src/ssd/resize-indicator.blood | 219 | pending |
| src/ssd/ssd-border.c | labwc/src/ssd/ssd-border.blood | 166 | pending |
| src/ssd/ssd-button.c | labwc/src/ssd/ssd-button.blood | 87 | pending |
| src/ssd/ssd-extents.c | labwc/src/ssd/ssd-extents.blood | 163 | pending |
| src/ssd/ssd-shadow.c | labwc/src/ssd/ssd-shadow.blood | 286 | pending |
| src/ssd/ssd-titlebar.c | labwc/src/ssd/ssd-titlebar.blood | 521 | pending |
| src/ssd/ssd.c | labwc/src/ssd/ssd.blood | 389 | pending |
| src/tearing.c | labwc/src/tearing.blood | 59 | pending |
| src/theme.c | labwc/src/theme.blood | 1914 | pending |
| src/view-impl-common.c | labwc/src/view-impl-common.blood | 118 | pending |
| src/view.c | labwc/src/view.blood | 2607 | pending |
| src/window-rules.c | labwc/src/window-rules.blood | 120 | pending |
| src/workspaces.c | labwc/src/workspaces.blood | 657 | pending |
| src/xdg-popup.c | labwc/src/xdg-popup.blood | 174 | pending |
| src/xdg.c | labwc/src/xdg.blood | 1232 | pending |
| src/xwayland-unmanaged.c | labwc/src/xwayland-unmanaged.blood | 264 | pending |
| src/xwayland.c | labwc/src/xwayland.blood | 1331 | pending |
