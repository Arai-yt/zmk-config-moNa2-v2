# moNa2 trackball reference

## Activation keys

Hold the indicated key(s) for about 200 ms, roll in the desired direction,
then release. For two-key combos, press both within 40 ms (after 150 ms typing idle) and hold both.
Use only one gesture/scroll trigger at a time.

```text
Right half
              Y   U   I   O   P    O+P = virtual desktops
          '   H   J   K   L   ;    J+K = scroll, K+L = Dia Spaces, J+K+L = new/close tab, L+; = window placement
          `   N   M   ,   .   /    ,+. = interactive app/tab switcher, .+/ = volume & brightness; ' = history, ; = tabs
```

The semicolon (right of `L`) is the physical former minus position (base position 20);
for minus, hold Space/Backspace and press `;`.
The key left of `H` taps `'` (`"` when shifted) and holds for History; the key left of `N` taps `` ` `` (`~` when shifted).

| Hold | Layer | Short tap |
| --- | --- | --- |
| `'` | 12 (History) | Apostrophe / Double quote |
| `;` | 7 (Tabs) | Semicolon / Colon |
| K+L | 13 (Dia Spaces & tabs) | Ctrl+Tab |
| J+K+L | 22 (Tab open/close) | — |
| O+P | 8 (Virtual desktops) | Cmd+Tab on Mac / Alt+Tab on Windows |
| L+; | 9 (Window placement) | Maximize / Fill display (Ctrl+Option+Cmd+, on Mac / Win+Up on Windows) |
| ,+. | 24 (Interactive switcher) | — |
| .+/ | 20 (Media) | Mute / Unmute |
| J+K | 6 (Scroll) | — |

All combos are available on the base and mouse layers (including Windows mode).

## Gesture cheat sheet

| Hold | Left | Right | Up | Down |
| --- | --- | --- | --- | --- |
| `'` | Back page | Forward page | — | — |
| `;` | Previous tab | Next tab | New tab | Close tab |
| K+L | Previous Dia Space | Next Dia Space | Previous tab | Next tab |
| J+K+L | Back page | Forward page | New tab | Close tab |
| O+P | Previous virtual desktop | Next virtual desktop | — | — |
| L+; | Left half | Right half | Mission Control | Show Desktop |
| ,+. | Prev app (Cmd/Alt+Shift+Tab, held) | Next app (Cmd/Alt+Tab, held) | Prev tab (Ctrl+Shift+Tab, held) | Next tab (Ctrl+Tab, held) |
| .+/ | Brightness down | Brightness up | Volume up | Volume down |

### Exact shortcuts sent to host

| Gesture | macOS / default | Windows mode |
| --- | --- | --- |
| History left | Cmd+[ | HID Consumer AC Back |
| History right | Cmd+] | HID Consumer AC Forward |
| Tabs left | Ctrl+Shift+Tab | Ctrl+Shift+Tab |
| Tabs right | Ctrl+Tab | Ctrl+Tab |
| Tabs up | Cmd+T | Ctrl+T |
| Tabs down | Cmd+W | Ctrl+W |
| Dia left | Option+Cmd+Left | Alt+Ctrl+Left |
| Dia right | Option+Cmd+Right | Alt+Ctrl+Right |
| Dia up | Shift+Cmd+[ | Ctrl+Page Up |
| Dia down | Shift+Cmd+] | Ctrl+Page Down |
| Dia tap (K+L) | Ctrl+Tab | Ctrl+Tab |
| J+K+L left | Cmd+[ | HID Consumer AC Back |
| J+K+L right | Cmd+] | HID Consumer AC Forward |
| J+K+L up | Cmd+T | Ctrl+T |
| J+K+L down | Cmd+W | Ctrl+W |
| ,+. left (hold) | Hold Cmd + Shift+Tab (step left) | Hold Alt + Shift+Tab (step left) |
| ,+. right (hold) | Hold Cmd + Tab (step right) | Hold Alt + Tab (step right) |
| ,+. up (hold) | Hold Ctrl + Shift+Tab (step back) | Hold Ctrl + Shift+Tab (step back) |
| ,+. down (hold) | Hold Ctrl + Tab (step forward) | Hold Ctrl + Tab (step forward) |
| Desktop left | Ctrl+Left | Win+Ctrl+Left |
| Desktop right | Ctrl+Right | Win+Ctrl+Right |
| Window left | Ctrl+Option+Cmd+. | Win+Left |
| Window right | Ctrl+Option+Cmd+/ | Win+Right |
| Window up | Mission Control (`C_AC_DESKTOP_SHOW_ALL_WINDOWS`) | Win+Tab (Task View) |
| Window down | Cmd+Mission Control (`LGUI` + `C_AC_DESKTOP_SHOW_ALL_WINDOWS`) | Win+D (Show Desktop) |
| Window tap (L+;) | Ctrl+Option+Cmd+, | Win+Up |
| Media up | Quarter-step Volume Up (`Option+Shift+C_VOL_UP`) | HID Consumer Volume Up (`C_VOL_UP`) |
| Media down | Quarter-step Volume Down (`Option+Shift+C_VOL_DN`) | HID Consumer Volume Down (`C_VOL_DN`) |
| Media left | Quarter-step Brightness Down (`Option+Shift+C_BRI_DN`) | HID Consumer Brightness Down (`C_BRI_DN`) |
| Media right | Quarter-step Brightness Up (`Option+Shift+C_BRI_UP`) | HID Consumer Brightness Up (`C_BRI_UP`) |
| Mouse layer D | Cmd+Ctrl+D | D |

Back/Forward use dedicated consumer keys in Windows mode; these are
standard HID usages but support depends on the host/app. On Mac use the
specified Cmd+bracket shortcuts because ZMK's keycode support table
does not confirm Mac support for the consumer Back/Forward usages.
The other requested actions have no universally supported dedicated
single HID key for the exact behavior, so they use shortcuts.

Mac window placement gestures (left/right/tap) send the custom shortcuts configured
in your window manager, while up/down use macOS native Mission Control and
Cmd+Mission Control (Show Desktop). Fill display means fill the available display
without entering macOS native full-screen (a separate Space).
Windows uses native Snap, maximize, Task View, and Show Desktop shortcuts;
the equivalent fill behavior is ordinary maximize.
Dia Spaces are application-specific: on Windows, assign the listed
Ctrl+Alt+Left/Right shortcuts in Dia Settings > Shortcuts if needed.
The Mac virtual desktop shortcuts must be enabled in System Settings >
Keyboard > Keyboard Shortcuts > Mission Control.

## Normal trackball and mouse layer

| Activation | Action |
| --- | --- |
| Move trackball | Normal pointer; automatically activates layer 5 after idle |
| Hold Tab | Manually activate mouse layer 5 |
| Hold J+K | Scroll (layer 6; `zip_scroll_snap` symmetric axis snapping for quick mid-hold V↔H switching, `scroll_inertia` `axis = 0` with decay 992, friction 25, stop 3, and 1/16 scaling) |
| Hold LANG1 | Alternate scrolling (layer 3) |
| Hold Space | Precision pointer (layer 2, 1/3 sensitivity) |

| Key with mouse layer active | Action |
| --- | --- |
| J | Left click |
| K | Middle click |
| L | Right click |
| M | Mouse Button 4 (often Back) |
| . | Mouse Button 5 (often Forward) |
| D | macOS Dictionary / Look Up; Windows: ordinary D |

Hover over or select a word before pressing D. In automatic mouse mode,
D is excluded from the position-based exit list, as are the existing
mouse buttons. Tap Z or another non-excluded key to exit before ordinary
typing; holding Tab is a way to deliberately enter mouse mode.
Automatic activation uses a 400 ms idle requirement and 10 s timeout, and exiting any gesture or scroll layer clears auto-mouse mode.

## Recognition

The five navigation/window gesture groups use eager mode, stroke size 15, movement threshold 6,
100 ms idle timeout and 500 ms cooldown. The Media gesture group (layer 20) uses eager mode with
stroke size 5, movement threshold 1, 100 ms idle timeout, 150 ms partial-gesture timeout,
and 50 ms cooldown (15 ms tap) on macOS (stroke size 7, 55 ms cooldown on Windows)
for responsive continuous stepping while rolling volume or brightness. Cursor movement is suppressed
during a gesture. Windows conditional layers are evaluated before Mac
gesture layers in the ZMK input listener, and gestures take priority over
scroll/precision overrides. Real hardware direction and timing still require
testing (COROPIT sensor has X inversion enabled).

## Source files

- [Keymap and mode toggle](../config/mona2.keymap)
- [Tab gestures](../config/gesture/gesture_L7.dtsi)
- [Virtual desktop gestures](../config/gesture/gesture_L8.dtsi)
- [Window placement gestures](../config/gesture/gesture_L9.dtsi)
- [Page history gestures](../config/gesture/gesture_L12.dtsi)
- [Dia Spaces gestures](../config/gesture/gesture_L13.dtsi)
- [Media gestures (volume & brightness)](../config/gesture/gesture_L20.dtsi)
- [J+K+L new/close tab gestures](../config/gesture/gesture_L22.dtsi)
- [Interactive Cmd+Tab / Ctrl+Tab switcher gestures](../config/gesture/gesture_switcher.dtsi)
- [Input listener and layer listeners](../boards/shields/mona2/mona2.dtsi)
- [Auto-mouse configuration](../boards/shields/mona2/mona2_r.overlay)
- [ZMK keycodes](https://v0-3-branch.zmk.dev/docs/keymaps/list-of-keycodes)
- [Windows keyboard shortcuts](https://support.microsoft.com/en-us/accessibility/windows/keyboard-shortcuts-in-windows)

## Firmware smoke-test checklist

- Boot in Mac mode; verify Ctrl/Option/Cmd order, colon and Space + the colon position for minus.
- Check every arrow in the gesture table; verify the unused directions do nothing.
- Verify ordinary cursor, mouse clicks, scrolling, precision, and D lookup.
- Toggle Windows mode with Ctrl+Option+Cmd (Connect layer) + A; repeat and verify Ctrl on the Command position.
- Test Windows history consumer keys and Dia's configured shortcut.
- Toggle back; ensure Mac gestures and dictionary return.
