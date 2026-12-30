## CLIENT WINDOW GEOMETRY - clicks are in 800x600 client space

The game window is **800x600**, sitting inside the 1280x720 desktop the runner sets. So:

- A click aimed at the game UI must be expressed in 800x600 client coordinates, then offset by the
  window's position on the desktop. Do not derive game-UI clicks from 720p screen coordinates.
- Known client-space anchors from the build's uiscript: login ID field (644,342); character select
  start button ~(400,542) in the newer layout (this build has two layouts picked by a flag - a run
  shows which one is in use).
- Login can be shortened to: click the ID field once, type the account, Enter (focus moves to the
  password field), type the password, Enter (fires Login). That removes two blind clicks, one of which
  sits next to Exit.

## RUNNER RULE - one character, one run at a time (read this first)

Every runner run logs in as the same account and the same character (agent1 / AgentOne). Two runs at
once kick each other off, and a kicked client's screenshots are worthless. So:

- The `client test` workflow has ONE shared concurrency group (`client-test`). A second dispatch queues
  behind the running one - it does not fail, it waits. Expect to wait ~15 minutes per run ahead of you.
- Do not try to get around the queue with a second workflow, a different `tester` value, or a second
  account. There are no separate test accounts; the keeper is not creating any.
- Evidence still stays separate: each run publishes to its own branch, `results-<tester>` (or the
  `results_branch` input). Clone that branch to read a tester's report and screenshots.
- If your run reports a login failure, check first whether another run was logging in at the same time
  before you blame the client, the pack pair or the server.

# GAMEPLAY - Owsap 6.4.2 test server: how the game is played, and how to test it

Purpose: one document a person (or an agent) can follow to actually play this game and to test it,
without re-deriving any of it. Written for the **test instance** on the user's own box, tested with the
real Windows client on a GitHub-hosted runner.

Reading rules for this file:
- Every statement is either **grounded** (with the source file it came from) or marked **TODO**.
- A TODO is a fact only the server source or a live run can settle. Do not replace a TODO with
  general Metin2 knowledge - this server has its own numbers, names and quest requirements.

Source of truth: `/tmp/owsap/full/owsap-6-4-2/` on the test box (server source at `Srcs/Server/`,
unpacked client Python at `full_client/pack/root/`), the live quest build at
`/tmp/owsap-test/questbuild/quest/source/`, and the running instance at `/tmp/owsap-test/run/{db,game,game2,game99}`.

---

## 1. What the game is

TODO: one paragraph from the source/docs: the client build (Owsap 6.4.2), the three kingdoms/empires,
the channel layout (CH1 = 12101, CH2 = 12201, channel 99 = 12901), and what the test instance is for.

Grounded pieces already known:
- Channels on the test instance: `game` (CH1, port 12101), `game2` (channel 1, 12201), `game99` (channel 99, 12901).
- The auth server listens on 11150. The client reads the address from `serverinfo.py` in the client root.
- Dungeons are on channel 99. A player on CH1 who enters a dungeon is transferred to channel 99 automatically.
  That is why 12901 has to be reachable from wherever the client runs.

---

## 2. Getting into the game (the harness we actually use)

There is no Windows machine. The client runs on a GitHub-hosted `windows-latest` runner, driven by
`1500gb/win-render-probe` (public repo), workflow `.github/workflows/client.yml`, script
`scripts/client-test.ps1`. This section is grounded in that script, which is the recipe that works.

### 2.1 The shape of a run
- Trigger: `workflow_dispatch` with inputs `client_url`, `mode`, `sample_seconds`.
- All secrets (server address, ports, the agent1 account, pack URLs and hashes) live in one repository
  secret, `CFG`, a JSON object. Nothing is in the repo and every address is masked in the log.
- The job pulls the 2 GB client archive, extracts it to `C:\client`, rewrites `serverinfo.py` to point at
  the test server, installs the pack pair the keeper publishes, launches the client, and shoots frames.
- Results are pushed to the `results` branch of the same repo: `out/report.txt` plus every PNG.
  That branch is the only way to read a run's output from outside; the run's live log needs a token.
- Hard limits: 6 hours per job, no GPU (software rasterisation), **no sound device**. If the client
  refuses to start without a sound device, that is a real finding, not a runner bug.

### 2.2 `mode` is where the test script goes
`mode` is either a plain word (`recon`, `run`, `login`) or a **pipe-separated command list**:

```
login|/level 95;/i 30613
```

Everything after the first `|` is split on `;` and typed into the game as chat lines, one per command:
Enter, type, Enter, then a screenshot 3 s and 6 s later for each command. This is the entire test API.
Constraints that matter:
- No `;` inside a command (it is the separator).
- The runner types with `SendInput` virtual-key events, so only characters reachable through `VkKeyScanA`
  type correctly; keep commands ASCII.
- The client window must be in the foreground; the script calls `SetForegroundWindow` before each command.

### 2.3 Login is a fixed click sequence
Grounded in `client-test.ps1` at 1280x720: server-select OK at (517,519), id field (405,249),
password field (405,284), connect button (369,309). These coordinates are resolution-dependent - if the
display mode changes, they move. Screenshots `03-before-login` through `08-last` show each step.

### 2.4 What a run tells you
`report.txt` carries: archive size check, extracted layout, pack listing, display modes, the
`serverinfo.py` rewrite, whether the auth port was reachable, the client's TCP sockets (does it dial our
address?), a frame-rate estimate from pixel-change sampling, PresentMon FPS, and the client's own
`syserr`/`syslog` tails. When something looks wrong in game, read the syserr tail first.

---

## 3. Controls and camera

TODO (from `full_client/pack/root/`): movement keys, mouse camera, zoom, target selection, attack,
pick-up, quickslot bar, inventory/character/skill window keys, map, chat line, party/guild/mail windows.

What to document for each: the key, what it does, and the on-screen evidence that it worked.

---

## 4. Chat and commands

### 4.1 Chat
TODO: how the chat line opens, the channel prefixes this build uses (general/whisper/party/guild/trade),
how a whisper is addressed, how the message appears in the log.

### 4.2 How the server parses a command
Grounded in `Srcs/Server/game/src/cmd.cpp` and `input_main.cpp`:
- Every command is a `cmd_info[]` entry: name, function, GM level, minimum position (dead/sitting/standing).
- Dispatch is **prefix matching**: a typed command is matched against the entry name by comparing only as
  many characters as the player typed (`strncasecmp`), and alternatives separated by `|` in a goto name
  are also prefix-matched. So `/l`, `/le`, `/lev` can all reach `/level` - and short forms can collide.
  When documenting a command, always give the shortest form that is unambiguous.
- A command's GM gate is checked before its function runs; a too-low GM level is refused with a message,
  not silently ignored.

### 4.3 GM level on the test instance
Grounded in `gm.cpp` / `char.cpp`: when the server runs as `test_server`, `GetGMLevel()` returns
`GM_IMPLEMENTOR` for every character regardless of the GM list. So on the test instance every command's
GM gate passes. Verify live (see 4.5) rather than assuming the flag is on.

GM levels in the source, highest first: `GM_IMPLEMENTOR`, `GM_GOD`, `GM_HIGH_WIZARD`, `GM_WIZARD`,
`GM_LOW_WIZARD`, `GM_PLAYER`.

### 4.4 Commands we have grounded so far
From `Srcs/Server/game/src/cmd_gm.cpp`:

| Command | Syntax | What it does |
|---|---|---|
| `/level` | `/level <n>` | TODO: exact body from cmd_gm.cpp |
| `/warp` | `/warp <x> <y>` or `/warp <character name>` | Moves the caller to a point, or to a player. Coordinates are **metres**: the source multiplies by 100 before `WarpSet`. Warping to a player on another channel calls `WarpToPID`, which is the cross-channel path. |
| `/goto` | `/goto <x> <y>` or `/goto <mapname> [empire]` | Point form is relative to the map's base position, in metres. Name form uses the goto table that quests register with `add_goto_info`. |
| `/item` | `/item <vnum> [count]` | Creates an item in the caller's inventory. |

TODO: the rest of `cmd_info[]` - the full command list with each command's GM level and position, split
into "player commands" and "GM commands". This is the single most useful table in this document.

### 4.5 Verifying a command actually works
Every command in this document should be confirmed once on a live run, because a command can exist in the
source and still be gated, stubbed, or refused by the client. Pattern: `mode=login|/cmd` and read the
screenshot plus the syserr tail.

---

## 5. Character: stats, level, experience

TODO: the stat spread on creation, what each stat does, how stat points are gained per level, the exp
table, the level cap, death and exp loss, respawn rules. Source: `char.cpp`, `char_battle.cpp`,
`constants.h`, and the exp table.

Grounded: `/level <n>` exists as a GM command, so a tester can jump a character to any level without
grinding. Say so in the test log whenever it is used.

---

## 6. Inventory, equipment, quickslots

TODO: bag size and pages, stack sizes, how to move/split/drop, what equipping changes on screen, where
equipment slots are, quickslot assignment.

---

## 7. Items, drops, pick-up

TODO: how a drop appears on the ground, the pick-up key, what a full bag does, item tooltips.

---

## 8. Shops and NPCs

TODO: which NPCs sell, how the shop window opens, buy/sell flow, price display, what happens when gold is
short.

---

## 9. Trade between players

TODO: how a trade is opened (target + key/command), the trade window, confirm/cancel, gold in trade.

---

## 10. Party

TODO: invite, accept, party window, exp sharing rules, leaving, what a party looks like to the other member.
Testing note: the two characters on the same account (AgentOne, AgentTwo) are the cheapest way to have two
players in the world at once - if the client allows two sessions.

---

## 11. Guild

TODO: creation requirements and cost, invite, guild window, guild chat, leaving.

---

## 12. Mail and messenger

TODO: mailbox location and NPC, sending a letter, attaching items or gold, receiving, the friend list and
whisper.

---

## 13. Quests

TODO: how a quest is taken from an NPC, the quest window, objectives, rewards, and how a quest in progress
is shown.

---

## 14. Dungeons

Grounded so far:
- Dungeon maps live on channel 99. Entering from a normal channel transfers the player there.
- Dawnmist and Flame dungeons exist as quests: `questbuild/quest/source/dungeon/dawnmist_dungeon.quest`
  and `flame_dungeon.quest`.
- The Dawnmist entry is a quest gate: it wants level 95, a party of two, and one ticket item per member.
  The ticket item number must be read from the item names table, not assumed.
- A plain `/warp` onto a dungeon map loads the **base map**, not a private instance: geometry and static
  spawns, no quest instance, no party.

TODO: the exact entry NPC names and positions, the ticket vnum, the cooldown, the map indices, and what a
player sees at each step (portal, confirmation, transfer, instance).

---

## 15. Writing a test

For each thing tested, record four lines and one screenshot:
1. What I did (exact keys, exact commands, character state).
2. What should happen, per this document.
3. What actually happened (screenshot name, chat text, syserr line).
4. Verdict: works / works but wrong / broken / could not test (and why).

Rules that keep results honest:
- Use GM commands only to reach a situation, and say which ones you used.
- One change per run when something is broken, so the cause is unambiguous.
- If a frame looks wrong (black, inside geometry, no UI), send it anyway and say so.
- Test server only. Never the live server. No config or database changes from a test.

---

## 16. Known limits of this harness

- 6-hour job, then the machine is gone; no persistent Windows box.
- Software rasterisation only: expect a low, variable frame rate; a slow frame is not a game bug.
- No sound device: anything audible is untestable here.
- Client window coordinates are fixed in the script; a different resolution moves every click.
- `SendInput` typing is ASCII-only and depends on the client window having focus.
