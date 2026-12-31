# Known limitations of the harness

## Key delivery: no in-world hotkey has ever worked

In the world, the harness is mouse-only. Every combination has been tried across the
runs of 2026-12-30/31: a plain virtual key, a scan-code key (b1c4a6d, 88a4f15), and both
together as wVk + wScan (8aecfb4), with and without an explicit window focus
(scripts/win-focus.ps1 Ensure-Focus, 51c80dc). Not one in-world hotkey has produced an
effect on screen:

- Esc (VK 0x1B): basics 52943523710, frame s01-b taken immediately after the key is the
  same street scene as s01-a. No menu, no window. The second Esc and the C and I probes in
  that run did nothing either.
- The vnum/tooltip probe (635ea70) and the Enter/Esc probe (b1c4a6d) both put the key in
  the client's input queue and still changed nothing.

What does work: Enter (0x0D) on the login and character-select screens, where it confirms
the connect dialog and enters the world. That is the one place a key has had an effect,
and it is a path the client draws as a button.

Consequence: every in-world action is a mouse action. Movement is a ground click (run
52943523710 walked the character away from the keeper on a single click), dialogs and
menus are clicked, combat is click-and-hold. A test that genuinely needs a hotkey goes in
this file with its evidence instead of into another probe run. Revisit only if a test
cannot be done by mouse alone.
