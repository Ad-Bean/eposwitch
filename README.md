# eposwitch

Open-source control panel for the **EPOS H3PRO** headset (and other audio endpoints on
the same machine), written to replace the discontinued EPOS Gaming Suite — single
executable, no installer, no driver, no runtime dependencies.

> Unofficial community project. Not affiliated with or endorsed by EPOS / Demant.
> "EPOS" is a trademark of its respective owner.

## Features

- **Device manager** — list *all* playback/recording endpoints (including virtual ones
  like NVIDIA Broadcast, grouped separately), switch the default device with one click,
  per-device volume slider and mute.
- **Volume mixer** — per-application volume and mute (`IAudioSessionManager2`).
- **Wheel over any slider** — overview (speaker + mic), devices and mixer sliders all
  respond to the mouse wheel, 5% per notch, delta-scaled for high-resolution wheels.
- **EQ & effects** — 9-band speaker/mic EQ, reverb, noise gate, sidetone, 3D surround,
  voice enhance; factory + custom presets, applied through the same APO channel the
  official app uses. Factory presets only touch the speaker side, so a hand-tuned mic
  curve is never flattened; custom presets (bundled: *Esport Custom*, boosts 2k/4k and
  cuts lows, with a matching mic curve for normal voice use) apply both sides.
- **Link-aware** — tells *2.4 GHz dongle*, *USB wired* and *Bluetooth* apart (via the
  device's `HSConnection`) in the sidebar, overview and device list, and picks the
  active headset from the Windows default output. Works in pure wired mode with the
  dongle unplugged: the pipe `DeviceType` follows the active link, 3D/sidetone are
  skipped on USB (the service rejects them), and local EQ/effects are re-pushed when
  the link changes (dongle ↔ cable).
- **Recording device auto-switch** — when enabled, follows Bluetooth mic → EPOS mic →
  motherboard mic on connect/disconnect. A manually selected virtual mic (NVIDIA
  Broadcast, ...) is left alone so the auto-switch never steals the default input back.
  NVIDIA Broadcast keeps the physical device it latched onto (it ignores the Windows
  default); its actual input is read from its own log and shown next to the virtual
  device, with a "disconnected" hint if it vanishes.
- **Honest format hints** — capture endpoints that only offer 16 kHz mono (EPOS H3PRO on
  both dongle and USB) are probed in exclusive mode: if the hardware has no wideband
  format the notice says Windows cannot change it and suggests EQ / a separate mic,
  instead of pointing to a setting that does not exist. Configurable 16 kHz devices still
  get the "switch to 48 kHz in Windows" hint.
- **Generic output EQ (Equalizer APO)** — for outputs that are not the EPOS headset
  (wired IEMs on the motherboard jack, speakers): each output's own 9-band speaker curve
  is bridged into Equalizer APO through a managed `Include: eposwitch_eq.txt`, with one
  `Device:` block per non-flat output. It lives on its own **Equalizer** page in
  the sidebar (no longer buried in Settings):
  - status hero — not installed / off / **active on the current output** / **EPOS output
    (handled by the headset DSP, APO bypassed)** / output not hooked, with the one
    contextual next-step button;
  - the 9-band curve and preset chips for the current default output, editable right
    there (drag a band, pick a preset, reset to flat) — changes rewrite that device's
    curve and the APO config live;
  - **Outputs** — every playback endpoint with its real per-endpoint hook state
    ("Hooked / Not hooked / Headset DSP"), read from each endpoint's `FxProperties`;
  - **Equalizer APO management** — download-and-install (built in, fetches the official
    APO installer and launches it elevated), enable/disable, **Open Device Selector**
    (launches the official `DeviceSelector.exe` elevated so you can tick outputs without
    leaving the app), open config folder, uninstall (confirmation card, then the
    official uninstaller elevated). Fully pluggable: uninstalling auto-disables the
    bridge, reinstalling brings the card back to "installed".
  A loopback self-test plays nine test tones through the default output and measures
  the captured curve to tell you whether the EQ is actually in effect (and reports max
  deviation in dB). Off by default; disabling clears the include file. It only loads a
  single 9-band GraphicEQ per stream — a few biquads, no convolution, negligible CPU.
  Each device's selected preset is saved and restored across restarts.
  **Important:** Equalizer APO only loads into endpoints ticked in its *Device Selector*
  (the APO is registered per endpoint). If the current default output (e.g. a Bluetooth
  A2DP headphone) was not ticked there, the EQ does not take effect — the sound-page
  banner detects this from the endpoint's FxProperties and shows "Not hooked / 未挂载"
  with a hint to tick it in Device Selector and reboot; clicking that banner jumps
  straight to the Equalizer page. Prefer the stereo A2DP endpoint; don't use the
  Hands-Free (HFP) telephony endpoint.
  **Per-device curves (not one shared curve):** every playback output has its own 9-band
  curve and selected preset, stored in `device_eq.txt` (one line per device:
  `key|preset_sel|eq9`; `@epos` for the headset, the endpoint name for APO outputs).
  The editor always targets the device you are controlling: the Sound page edits the
  EPOS headset while it is online (otherwise the current default output); the Equalizer
  page always edits the current default output. Switching default output, plugging the
  headset in/out or changing pages swaps the editor to that device's curve and preset
  highlight without touching the others. The APO include holds one `Device:` block per
  non-flat output, so wired (Realtek), Bluetooth and the EPOS headset keep independent
  curves at the same time. Upgrading from the old single-curve version migrates once:
  the EPOS headset and the non-EPOS outputs that were actually hooked inherit the old
  curve, other outputs start flat. Tray/hotkey/rule presets act on the current default
  output's device, and leaving a rule restores that device's curve, preset and EPOS
  effects. When the EPOS headset is the active default output, the Equalizer page hero
  explains that its EQ runs in the headset DSP with an **Open Sound page** button, and
  **Verify EQ** is disabled (loopback cannot measure the headset DSP) with an
  explanation line.
- **Autostart & silent start (two separate options)** — `Launch at sign-in` writes the
  Windows Run entry `"<path>\eposwitch.exe" --autostart`; the separate `Silent start`
  option (`silent_start`, on by default) decides whether a launch stays in the tray
  with no window popup / no foreground steal (`--silent` / `--minimized` on a shortcut
  still force it). Turning off `Launch at sign-in` keeps the silent behaviour for manual
  launches; turning off `Silent start` makes sign-in show the window. Clicking the tray
  icon always brings the window up. The app is single-instance: launching it again
  while it sits in the tray (e.g. double-clicking the exe) brings the existing window
  to the front instead of starting a second hidden process.
- **Per-app EQ presets** — rules like `cs2.exe = ESPORT` automatically switch presets
  when a game comes to the foreground (editable in-app, stored in `profiles.txt`).
- **Live ANC state** — reads the headset's ANC on/off through the dongle's vendor HID
  interface (read-only; toggle the slider once to sync, the state is then persisted).
  See *How it works*.
- **Optional volume overlay** — a card in the corner showing device name and level when
  the system volume changes. Off by default (Windows already has one).
- **Global hotkeys** — configurable/rebindable (cycle output, mute, cycle EQ preset),
  with a master on/off switch.
- **Battery in the tray** — the tray icon's ring shows the current headset's level,
  sourced from the EPOS pipe when the headset is on, otherwise from the default
  output endpoint. Bluetooth battery is read from the HFP device node (same source as
  the Windows Settings page; works for classic-BT headsets that don't expose GATT).
  Endpoints with no battery concept (motherboard DAC, wired headsets) draw a full
  ring rather than an empty one.
- **State persistence** — every toggle, hotkey, ANC state, current EQ and the highlighted
  preset are written atomically to `settings.ini` and restored on the next start.
- **Taskbar & Alt+Tab friendly** — the window has a normal taskbar button and Alt+Tab
  entry; clicking the tray icon brings it to the foreground from any app (and hides it
  only when it is already in front); Alt+F4 follows the close-to-tray setting.
- **Extras** — low-battery notifications, auto-switch on headset connect, restore on
  reconnect, autostart, tray mode, optional always-on-top (off by default), optional
  volume overlay, Chinese/English UI, crash logging.

## Build

MinGW-w64 (GCC 13+ tested with 15.2):

```bat
windres app.rc -O coff -o app_res.o
g++ -std=c++17 -O2 -municode -mwindows -s -static -o eposwitch.exe main.cpp app_res.o ^
    -lwinhttp -lgdiplus -lole32 -luuid -loleaut32 -lshlwapi -lwinmm -lversion -lcomdlg32 ^
    -lsetupapi -lhid -lcfgmgr32
```

The result is a single ~1.7 MB `eposwitch.exe` with no external dependencies.
Equalizer APO is an optional system component used only by the generic output EQ
feature; it is installed from the app's settings page and can be uninstalled on its own.

## Usage

1. Quit the official Gaming Suite if it is running (it holds the pipe this tool needs).
2. Start `eposwitch.exe`. Settings live next to the exe:
   `settings.ini`, `profiles.txt` (per-app rules), `presets.txt` (custom EQ).
3. Closing the window minimizes to the tray; right-click the tray icon to exit.

## How it works

- **Device/effect control** talks to the EPOS agent service over the same named pipes
  the official UI uses (`GSAgentPipe` / `GSUIPipe`), speaking its JSON protocol
  (22+ request types; EQ/effects go through the Windows APO channel via `rt=13`).
- **Audio endpoints, per-device volume and the mixer** use plain Core Audio
  (`IMMDeviceEnumerator`, `IAudioEndpointVolume`, `IAudioSessionManager2`,
  undocumented `IPolicyConfig` for default-device switching).
- **ANC state** is read passively from the dongle's vendor HID interface
  (`vid_1395&pid_0303&mi_03&col01`). The 107-byte input report (report ID 1) is not a
  byte array but a **uint16 little-endian field array** starting at byte 1:

  | field | idle heartbeat | on slider toggle | meaning |
  |---|---|---|---|
  | `w2` (byte 5) | `4` | `271` | report kind: heartbeat vs. real event |
  | `w5` (byte 11) | `95` | `140` = off, `153` = on | correlated level |
  | `w8` (byte 17) | `40` (`0x28`) | `0` = off, `1` = on | **ANC state** |

  Two things bit us here and are worth knowing if you write your own parser: the idle
  heartbeat reuses `0x28` in the ANC field (truthy, but not a state), and it arrives
  every ~2 s — so a naive `buf[17] ? 1 : 0` both misreads it *and* overwrites the real
  state two seconds after you toggle the slider. Only `w8 ∈ {0,1}` is a real event;
  everything else is a heartbeat to be discarded.

  The device cannot be *queried*: `HidD_GetFeature` / `GetInputReport` both fail with
  `ERROR_GEN_FAILURE`, and the report descriptor exposes no feature reports. So the
  state is event-driven and cached in `settings.ini` — the panel can only show the last
  known value, refreshed when you move the slider.

- **Volume overlay** listens to `IAudioEndpointVolume::RegisterControlChangeNotify`
  instead of reading HID. The volume wheel sends standard consumer-control reports, but
  `hidconsumer` drains that input queue first (HID reads are first-come-first-served),
  so a second handle sees nothing. Watching the endpoint covers every source — wheel,
  media keys, mixer, our own slider — regardless of device.


## Known limitations

- The EQ self-test measures the signal on the Windows output path (loopback), so it
  only works for outputs bridged through Equalizer APO. When the EPOS headset is the
  output, EQ runs inside the headset/DAC and cannot be measured from the PC.
- UI scaling is tested at 100% DPI only; other display scale factors are untested.
- ANC can be **read** but not set (the headset key is the only control; the value does
  not travel through the pipe protocol).
- Auto sleep / voice-prompt language / smart button are not supported on H3PRO
  (the device does not answer those requests).
- Firmware update is intentionally not implemented.

## License

[MIT](LICENSE)
