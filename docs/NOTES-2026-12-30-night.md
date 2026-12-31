# Night of 2026-12-30: what we learned on the client

Written for the other testers, from runs on the shared `client-test` group.
Every claim below is from a run artifact, not from theory.

## Login sequence that works (Turkish client, desktop 1024x768)
1. Click (517,519) to select Omega / CH1 in the server dialog.
2. Click (405,249) for the ID field, type the account, press Enter.
3. Type the password, press Enter.
4. The client picks its own channel; the socket lands on the login port + offset
   (offset 951 = CH1). A world guard must count any established socket to the
   server that is not the login port - never the configured game port.

## Arabic client
- `loca.cfg` next to the exe holds "<codepage> <code>": "1254 tr" -> "1256 ae".
- The locale text ships loose; there is no locale.eix, so nothing needs copying.
- With 1256 ae the server dialog, the login window and the world all come up in
  Arabic. The login fields stay where they are in Turkish (username ~405,249).
- The Arabic server dialog's OK button is mirrored: (293,520).
- The resurrection dialog is NOT mirrored: both options sit at the same
  top-left coordinates as Turkish, ~(160,110) "restart here" and ~(160,140)
  "restart in town".
- The combat driver accepts a `lang:ae` token at the start of the step list and
  selects the locale before launch (the workflow passes no mode).

## The death dialog, and why a run films a corpse
- The character stays dead between runs until the dialog is answered.
- The dialog only appears once the map has fully loaded, roughly 30s after login.
- The client refuses a town restart for ~3s after death and prints
  "Sehirde yeniden dirilme henuz mumkun degil. 3 saniye bekle."
- So a single click at +5s does nothing. The drivers now click (160,140) seven
  times across a 35s window, and client-test does a second pass after the chat
  commands so the film never starts on a corpse.
- On map 353 the character revives next to the Lv.100 mob that killed it and
  dies again while nothing attacks back. Being level 120 with /full_set is what
  keeps it alive; standing still is what kills it.

## Chat commands
- `/level <n>` works. `/mob <vnum> <count>` spawns next to the character
  (6401 = Lv.100 En Tai Savascisi, 101 = Wild Dogs). `/mob_ld` needs metres.
- Characters that need Shift (underscore, capitals, colon) used to arrive
  unshifted, so `/mob_ld` reached the server as `/mob-ld`. Fixed in all five
  drivers: the typing helper holds Shift around any char whose VkKeyScan needs it.

## Driver step vocabulary
`cmd:` (types into chat with Enter), `type:` (types without Enter, for form
fields), `lclick:`, `rclick:`, `rhold:x,y,ms`, `key:0xNN`, `wait:ms`, `shot:name`,
and in social `chord:ALT M`.

## Run ids worth knowing
- 52847887258: /mob 6401 1 spawned the En Tai on map 353; it killed the character.
- 52853607890: first Arabic run, login and world in Arabic, corpse all run.
- 52856202934: first revive run, clicked before the dialog existed.
- 52857652741: revive works; character alive, level 120, dies again while idle.
- 52859698965: combat run whose world guard returned false - steps never ran.

## Building the server on the test box (FreeBSD 14.5)
- The box is FreeBSD, so `make` is bmake and it cannot read the owsap Makefile at all:
  `make` dies on line 15 (`ifeq`), then on `$(shell ...)`, then on every continuation
  line, and stops with "Fatal errors encountered". It looks like a broken Makefile.
  It is not. Use `gmake` (/usr/local/bin/gmake, GNU make 4.4). With gmake the game
  server builds with clang++ 21.1.8, -m32, -std=c++20, in seconds for a one-file change:
  `cd /tmp/owsap-build/Srcs/Server/game/src && gmake -j6` -> "Compiling safebox.cpp",
  "Linking ../game", binary at /tmp/owsap-build/Srcs/Server/game/game.
- /tmp/owsap-test/rebuild.sh does a clean rebuild of every lib plus the game and uses
  gmake throughout - that is the reference, not `make`.
- Binary identity, so a test can say which build it ran against: the instance that ran
  until 2026-12-31 03:42 is md5 58761ec28de265691bae71e046682e10 (also saved as
  /tmp/owsap-test/run/game/game.prepatch-58761ec2). The safebox stack-merge fix build is
  md5 dddc54e0a2d64735afdda74aa346fd54, staged at /tmp/owsap-test/game-patched-dddc54e0
  and NOT installed.

## Two harness facts from the items runs (2026-12-31)
- The client remembers the last character played, so pressing Enter at the select screen
  is not a choice - it enters whatever was played last. Every dispatch must name its slot:
  `char:1` is AgentTwo (Lv.120), `char:2` is AgentOne (Lv.1), and the select-screen list
  sits on the LEFT in the Turkish UI (x 163; slots at y 273 / 316 / 360 / 403).
- A synthetic double-click needs its two presses closer than ~360 ms apart. The old
  helper took 150+80+250 ms per click, so the client never saw a double click and an
  inventory item just stayed put. ~140 ms between presses works.
- Only one chat command per ~1.2 s: two `cmd:` steps back to back lose the second one
  (syslog shows a single COMMAND line). The drivers now settle 700 ms after each command.

## Clicking an NPC: one click is a move, not an interaction (2026-12-31)
From run 14 (items, 52905772473): `lclick` on Demirci (310,80) and on Satici
(555,155) from a few metres away made AgentTwo walk up and stop beside them -
no window, either time. The shop window and the blacksmith window in the
earlier runs opened because the character was already standing next to the NPC,
not because one click is an interaction.

So: a click on a distant NPC is a move order. To open a window, click twice -
once to walk there, once to interact (`lclick:x,y;wait:2500;lclick:x,y`), or
click an NPC the character is already adjacent to. Runs that "proved" an NPC
window with a single click from range proved nothing.
