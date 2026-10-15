# zmk-config-roBa

<img src="keymap-drawer/roBa.svg" >

## Number zero hold-tap

The NUMARROW layer's leftmost zero/Shift key uses `Number Zero Mod-Tap`:
tap for 0, hold for Left Shift, with a 250 ms tapping term. Its balanced
flavor and disabled quick-tap match the other Mod-Tap keys, whose tapping
terms are unchanged. With balanced flavor, tapping another key while zero
is held can resolve Shift before the timeout.

If Studio has saved this key as the original Mod-Tap, assign
`Number Zero Mod-Tap` to that key with hold `LEFT_SHIFT` and tap `N0`, then
save. Flashing does not replace a saved Studio keymap. A settings reset is
not required and would erase Bluetooth bonds and other saved bindings.

## Battery power saving

Both halves enter deep sleep after 30 minutes of inactivity on battery
power. The key matrix is configured as a wakeup source: press a key on
each sleeping half to wake it, allowing a few seconds for Bluetooth to
reconnect before typing. The trackball and encoder are not configured as
deep-sleep wakeup sources. Deep sleep is skipped while USB power is present.
Save Studio changes before leaving the keyboard idle.

The right trackball sensor uses its normal automatic power-saving mode
instead of `force-awake`. Its 800 CPI and smart mode remain unchanged.
Bluetooth's +8 dBm transmit power and disabled 2 Mbps PHY are retained.
Runtime sensitivity adjustments reset to their defaults after waking from
deep sleep, just as they do after rebooting.

## Bluetooth disconnect workaround

The right half no longer fetches or proxies the left half's battery level.
This avoids the host-disconnect out-of-bounds battery event path reported in
[ZMK issue #3522](https://github.com/zmkfirmware/zmk/issues/3522). The right
half still reports its own battery level. The PC will no longer receive the
left half's battery level. Key input, pointing, and power-saving settings
are unchanged by this workaround.

This is a confirmed code-path workaround, not a verified fix for the
company PC's pointer lag. Commit `8acab27` provides the 30-minute-sleep
baseline with peripheral battery reporting enabled for comparison.

## Trackball sensitivity

On the MOUSE layer, the left-hand W/S pair adjusts pointer speed and the E/D
pair adjusts ball scrolling speed. W and E increase sensitivity; S and D
decrease it. Each has five independent steps: 50%, 75%, 100%, 125%, and 150%.
The pointer starts at the 800-CPI sensor's 100% step. This is 80% of the
previous 1000-CPI pointer setting, not 80% of 800 CPI. The scroll starts at
100% of its current 1/16 setting. The encoder is unchanged. Adjustments reset
to these defaults when the keyboard reboots.

ZMK Studio stores key bindings on the keyboard. If the MOUSE layer was edited
there, flashing firmware alone may not replace its four saved bindings. Assign
the `Trackball Sensitivity` behavior to W/E/S/D in Studio with parameters
`Pointer, Faster` / `Scroll, Faster` / `Pointer, Slower` /
`Scroll, Slower`, respectively. This preserves the rest of the saved keymap.

## Flash both halves

The bootloader does not identify which half is connected. Put **only the named
half** into bootloader mode (connect by USB and double-tap reset), then run the
corresponding command. The script detects the single `XIAO-SENSE` drive and
rejects zero or multiple matching drives. No drive letters are needed:

```powershell
.\scripts\flash-roba.ps1 -Commit 5f1b3ec -Stage FlashLeft
.\scripts\flash-roba.ps1 -Commit 5f1b3ec -Stage FlashRight
```

To clear stored settings on both halves, first run these two stages, entering
bootloader mode on the named half before each command. Then re-enter the
bootloader on each half and run the two normal firmware commands above:

```powershell
.\scripts\flash-roba.ps1 -Commit 5f1b3ec -Stage ResetLeft -ResetSettings
.\scripts\flash-roba.ps1 -Commit 5f1b3ec -Stage ResetRight -ResetSettings
```

Settings reset erases Bluetooth bonds and the saved ZMK Studio keymap, so
export anything you need first. Re-pair Bluetooth after both normal images
are installed. Use `-ValidateOnly` to check UF2 files without touching the
keyboard. `-Yes` skips the `FLASH` prompt when you have already confirmed the
physical half. The old `-LeftDrive` and `-RightDrive` workflow remains
available when both bootloader drives are mounted at once.
