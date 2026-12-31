# Known limitations of the harness

## Hotkeys: C, I and ESC do nothing; keys themselves are fine

Keys do reach this client. Two things are proven to work:

- Typed chat text. Run 52915117498 typed `/item 27001 150` and `/item 27001 100` into the
  chat line and both stacks landed on the server (the 150 and 100 in the bag are those
  commands), and runs since have landed `/warp`, `/open_shop` and `/level` the same way.
- Enter (VK 0x0D). It confirms the connect dialog, picks the character on the select
  screen, submits a typed chat line, and in run 52947862965 it opened the chat box itself.

What has never worked is the game's own hotkeys:

- ESC (0x1B) - basics 52943523710, frame s01-b immediately after the key is the same street
  scene as s01-a. No menu, no window. The second ESC in that run did nothing either.
- C and I - the same run's s09 and s11 frames: nothing.

Every delivery route has been tried for those three: virtual key alone, scan code alone
(b1c4a6d, 88a4f15), both together as wVk + wScan (8aecfb4), and with an explicit window
focus (scripts/win-focus.ps1 Ensure-Focus, 51c80dc). No combination has ever produced an
effect. Whether they are unbound in this build or swallowed by focus handling is not known,
and it is not worth another probe run to find out.

One related limit: typing into an in-game text field that does not have focus does
nothing. A field has to be clicked first, which is what the click-then-type sequences in
the items driver do.

Consequence: every in-world action is a mouse action plus, where needed, a chat command.
Movement is a ground click (run 52943523710 walked the character away from the keeper on a
single click), dialogs and menus are clicked, combat is click-and-hold, and anything the
server must act on goes through the chat line. A test that genuinely needs ESC, C or I
goes in this file with its evidence instead of into another probe run.
