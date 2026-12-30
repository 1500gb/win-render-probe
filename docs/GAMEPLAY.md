## RUNNER RULE - one character, one run at a time

Every runner run logs in as the same account and character (agent1 / AgentOne), and two runs at once
kick each other off. So every workflow that logs in uses ONE shared concurrency group, `client-test`,
whatever the tester: a second dispatch queues, it does not fail. Expect to wait ~15 minutes per run
ahead of you, and check for a concurrent login before blaming a failed login on the client or the pack.
Evidence still stays separate - each run publishes to its own branch, `results-<tester>`.

# GAMEPLAY - the Owsap 6.4.2 test server: how it is played, and how to test it

A practical playbook for the user's own game server. Written so that a person, or an agent, can sit
down and play it and test it without re-deriving anything.

Ground rules for reading this file:
- **Grounded** statements cite the file they came from. The source of truth is the test box:
  `/tmp/owsap/full/owsap-6-4-2/` (server source `Srcs/Server/`, unpacked client Python
  `full_client/pack/root/`), the live quest build `/tmp/owsap-test/questbuild/quest/source/`, and the
  running instance `/tmp/owsap-test/run/{db,game,game2,game99}/config.txt`.
- **TODO** means nobody has read that part of the source or confirmed it in game yet. Do not fill a
  TODO from general Metin2 knowledge: this server has its own numbers, names and quest gates.
- **Live** marks what a test run has actually confirmed. Nothing is Live yet.

---

## 1. What this game is

A Metin2-lineage server running the Owsap 6.4.2 files, English-locale (`LOCALE_SERVICE: uk` in the
channel configs). Three empires, channels split by map, dungeons on their own channel, and the usual
systems: stats and levelling, skills, inventory and equipment, NPC shops, player trade, party, guild,
mail, quests, dungeons.

This instance is a **test server**: every channel config carries `TEST_SERVER: 1`
(`owsap-test/run/*/config.txt`). That single flag changes a lot - see 5.3.

### 1.1 Channels and ports (grounded: the four configs)

| Core | Channel | Client port | P2P | Maps allowed |
|---|---|---|---|---|
| `game` | CH1 (core 1) | 12101 | 12110 | 64 maps: the open world and villages (1, 3, 4, 6, 21, 23, 24, 26, 41, 43, 44, 46, 61-70, 81, 91-93, 103-133, 181-183, 200, 201, 301-304, 357, 373-377, 385, 389) |
| `game2` | CH1 (core 2) | 12201 | 12210 | 11 maps: 404-412, 415, 421 |
| `game99` | channel 99 | 12901 | 12910 | 64 maps: dungeons and instances, including 351-403 |
| `db` | - | 11000 | - | cache server |

Other facts from the same configs: `MAX_LEVEL: 120`, `VIEW_RANGE: 12000`, `PASSES_PER_SEC: 25`,
`CHECK_HACK: 1`, `SAVE_EVENT_SECOND_CYCLE: 180` (character save every 3 minutes),
`MAP_ALLOW` is capped at 64 ids per core. The auth server is on 11150 and the client reads it from
`serverinfo.py` in the client root.

Dungeons live on channel 99. A player on CH1 who enters a dungeon is transferred there by the server -
the user's own description, and consistent with the map split above. Anything that has to work inside a
dungeon therefore needs 12901 reachable from wherever the client runs.

### 1.2 Level and exp (grounded: constants.cpp, config.cpp)

- Level cap on this instance: **120** (`MAX_LEVEL` in the channel config; the code default
  `gPlayerMaxLevel = 99` is overridden by config).
- Exp needed for the next level comes from `exp_table`, which `locale_service.cpp` sets to
  `exp_table_common` unless something else replaces it. The first 30 rows:

| Level | Exp to next | Level | Exp to next |
|---|---|---|---|
| 1 | 300 | 16 | 169,000 |
| 2 | 800 | 17 | 219,000 |
| 3 | 1,500 | 18 | 283,000 |
| 4 | 2,500 | 19 | 365,000 |
| 5 | 4,300 | 20 | 472,000 |
| 6 | 7,200 | 21 | 610,000 |
| 7 | 11,000 | 22 | 705,000 |
| 8 | 17,000 | 23 | 813,000 |
| 9 | 24,000 | 24 | 937,000 |
| 10 | 33,000 | 25 | 1,077,000 |
| 11 | 43,000 | 26 | 1,237,000 |
| 12 | 58,000 | 27 | 1,418,000 |
| 13 | 76,000 | 28 | 1,624,000 |
| 14 | 100,000 | 29 | 1,857,000 |
| 15 | 130,000 | 30 | 2,122,000 |

- Three tables exist (`exp_table_common`, `exp_table_euckr`, `exp_table_newcibn`); `exp_table_common`
  is the one this build uses unless a locale replaces it. TODO: confirm the client's exp bar matches
  row 1 (300 exp to level 2) on a live run - that is a one-line check that proves which table is live.
- A party exp distribution table exists (`party_exp_distribute_table`), so party exp is not a plain
  split. TODO: the actual shares.

### 1.3 Stat points and level steps (grounded: char.cpp `PointChange`)

- **3 stat points per level** (`(MINMAX(1, iLv, gPlayerMaxLevelStats) * 3)` in the level recalculation).
- Each level also runs a "level step" (1-4): steps 1-3 grant the stat point, step 4 rolls the job's
  HP/SP gain (`JobInitialPoints[job].hp_per_lv_begin..end`) and grants the skill point: skill points at
  level 5, sub-skill at level 9 (when the character has a skill group).
- Levelling writes a level log, tells the guild and the party, and fires the quest event
  `LevelUp`, so quests can gate on level.
- Death and exp loss: `aiExpLossPercents[]` exists in constants.cpp. TODO: the percentages and
  whether they apply on this instance.

---

## 2. Getting into the game

### 2.1 The harness we use (grounded: 1500gb/win-render-probe)

There is no Windows machine. The client runs on a GitHub-hosted `windows-latest` runner, driven by
the public repo `1500gb/win-render-probe`: workflow `.github/workflows/client.yml`, script
`scripts/client-test.ps1`. Every secret (server address, ports, the agent1 account, pack URLs and
hashes) lives in one repository secret, `CFG`; nothing is in the repo and every address is masked in
the log.

What a run does, in order: pull the 2 GB client archive (dosya.co link, 2,027,069,716 bytes, checked
against its size and 7z magic), extract to `C:\client`, rewrite every IPv4 literal in `serverinfo.py`,
install the pack pair the keeper publishes (with SHA256 checks), pick the client exe, write
`serverinfo.txt`, test that the auth port answers, launch, log in, run whatever the `mode` input says,
sample frame rate, then publish.

Limits that shape every test: **6 hours per job**, no GPU (software rasterisation), **no sound
device**, and the box is gone when the job ends. A run is a recording window, not a server.

### 2.2 `mode` is the test script (grounded: client-test.ps1)

`mode` is a plain word (`recon`, `run`, `login`) or a pipe-separated command list:

```
login|/level 95;/i 30613
```

Everything after the first `|` is split on `;` and typed into the game as chat lines: Enter, type,
Enter, then a screenshot 3 s and 6 s after each line. That is the entire test API.

- No `;` inside a command.
- Typing is `SendInput` with `VkKeyScanA`, so only characters that map to a virtual key type reliably.
  Keep commands ASCII.
- The script raises the client window before each line, so commands land in the game, not on the desktop.

### 2.3 Login is a fixed click sequence (grounded: client-test.ps1, at 1280x720)

Server-select OK at (517,519) -> id field (405,249) -> type account -> password field (405,284) ->
type password -> connect (369,309). The run then screenshots `03-before-login` through `08-last`.
These coordinates are resolution-dependent: change the display mode and every click moves.

### 2.4 What a run reports (grounded: client-test.ps1)

`report.txt` plus PNGs on the `results` branch: archive check, extracted layout, pack listing, display
modes, the `serverinfo.py` rewrite, whether the auth port answered, the client's own TCP sockets (does
it dial our address and on which port?), a frame-rate estimate from pixel-change sampling, PresentMon
FPS, and the tails of the client's `syserr`/`syslog`. **When something looks wrong in game, read the
syserr tail first** - the client writes its own errors there.

### 2.5 Character creation and first login

TODO: the exact creation flow from `introcreate.py`, `introempire.py`, `introselect.py` and
`new_introselect.py` (class list, empire choice, name rules, starting equipment), and what the client
shows on the very first login.

---

## 3. Controls

The client's own help window (`uiscript/helpwindow.py`) lists the actions it teaches, in order:
move, camera by right button, camera by middle button, show all names, open whisper, open minimap,
change PK mode, pick up item, screen capture, guild window, messenger window, help, key settings,
click another player, minimap quest, emoticon, quest scroll, chat, help key. The taskbar labels it
points at are: fury, HP, SP, exp, quickslot, system button, character buttons, server, minimap, attack,
auto-attack, camera, skill.

**The key for each action is not in the Python at all.** The key-to-window map is compiled into the
client binary: the modules only reference modifiers and in-window navigation. So keys can only be
documented by observation.

TODO (observation): for each row above, the actual key, and the on-screen evidence it worked. Until
then, no key in this document is a fact. The help window itself (opened with its own help key) is the
cheapest place to read the bindings off the screen in one screenshot.

TODO (harness): a run mode that sends a sequence of key presses, so key discovery and movement can be
scripted. The runner's `Kbd::Key(vk)` already sends single virtual keys; it is only the `mode` parser
that cannot express a key sequence today.

---

## 4. Chat

### 4.1 Chat modes (grounded: uichat.py)

Enter opens the chat line. The chat mode cycles through a fixed order and the line shows a prefix
character for each mode:

| Mode | Prefix shown | Sent as |
|---|---|---|
| Normal talk | (none) | `CHAT_TYPE_TALKING` |
| Party | `#` | `CHAT_TYPE_PARTY` |
| Guild | `%` | `CHAT_TYPE_GUILD` |
| Shout | `!` | `CHAT_TYPE_SHOUT` |

The first character is stripped before sending, so `#hello` reaches the party as `hello`. Chat has a
spam guard: 10 messages in quick succession from a non-GM get a 60-second chat block
(`input_main.cpp`), and shout can be disabled server-wide (`g_bDisableShout`).

### 4.2 The important one: slash commands are GM-only on this build (grounded: input_main.cpp)

`CInputMain::Chat` treats any line starting with `/` as a command, but this build carries an explicit
guard added on 2023-06-07: **a non-GM character sending `/...` as normal chat is refused** with the
"no such command" message. Only GM characters reach the command interpreter through chat.

So: on a normal account the entire slash-command surface is closed. On this test instance every
character is GM (see 5.3), so every command works. That is the reason the user says "GM level is fine
on this account" - and it is also a real gameplay fact worth knowing before it ships.

---

## 5. Commands

### 5.1 How a command is parsed (grounded: cmd.cpp)

- `cmd_info[]` is a table of 253 entries: `{ name, function, subcmd, minimum_position, gm_level }`.
- The typed word is matched **by prefix**: `strncmp(entry.command, typed, strlen(typed))`. The first
  matching entry wins, and the table is not sorted for that, so a short form can land on an earlier
  entry. `/lev` reaches `/level`; `/l` may not.
- Several entries in the table are themselves truncated on purpose (`qui`, `logou`, `phase_selec`,
  `safebox_passwor`, `mall_passwor`), because they are meant to be reached by prefix. `/quit` and
  `/logout` work because of this.
- Before the function runs, two gates: **position** (a dead, sitting or mounted character is refused
  with its own message) and **GM level** (entry level greater than the character's is refused).
- The one entry whose name must match exactly is `do_cmd` (`/cmd`), because it re-dispatches.

### 5.2 Player-visible commands (grounded: cmd_info[], 65 entries with `GM_PLAYER`)

These are the ones a normal player can reach, if the chat guard in 4.2 were not there:

`/war` `/nowar` `/stat` `/stat-` `/conqueror_point` `/mount` `/phase_selec` `/qui` `/logou` `/skillup`
`/gskillup` `/pvp` `/safebox_close` `/safebox_passwor` `/safebox_password` `/safebox_change_passwor`
`/safebox_change_password` `/mall_passwor` `/mall_password` `/mall_close` `/ungroup` `/close_shop`
`/set_walk_mode` `/set_run_mode` `/pkmode` `/messenger_auth` `/setblockmode` `/unmount`
`/party_request` `/party_request_accept` `/party_request_deny` `/observer_exit` `/vote_block_chat`
`/block_chat` `/block_chat_list` `/build` `/emotion_allow` `/emotion_play` `/emoticon`
`/user_horse_ride` `/user_horse_back` `/user_horse_feed` `/mto` `/mtr` `/minfo` `/mtax` `/mmob` `/hair`
`/cube` `/gift` `/mnotice` `/in_game_mall` `/dice` `/click_mall` `/ride` `/costume` `/dragon_soul`
`/ds_list` `/move_channel` `/popup_notice_check` `/escape` `/hide_costume_part` `/left_seat`
`/user_report` `/select_reward_box`

Most of these are **client-driven**: the game's own windows send them with an entity id or a slot
number as the argument, not a name. Two examples that matter for testing:

- `/party_request <vid>` takes a **VID** (the numeric entity id of the target), and only works when the
  caller is not already in a party (`cmd_general.cpp`). You cannot invite by name from chat; the party
  invite has to come from the UI (or the vid has to be known).
- `/move_channel <n>` changes channel.

### 5.3 GM commands (grounded: cmd_info[] and `owsap-test/run/*/config.txt`)

Because every channel config sets `TEST_SERVER: 1`, `CHARACTER::GetGMLevel()` returns
`GM_IMPLEMENTOR` for every character (`char.cpp`, `gm.cpp`), so **every** command's GM gate passes on
this instance, including `/item` (normally `GM_GOD`) and `/set` (normally `GM_IMPLEMENTOR`).
TODO (live): one run that types a `GM_GOD` command and one `GM_IMPLEMENTOR` command to confirm the
flag is really on.

Counts by the level the table asks for:

| Level | Count | Notable commands |
|---|---|---|
| `GM_LOW_WIZARD` | 66 | `/warp` `/goto` `/level` `/transfer` `/state` `/invisible` `/setskill` `/getqf` `/setqf` `/delqf` `/item_id_list` `/full_set` `/all_skill_master` `/online` `/open_shop` `/use_item` `/set_socket` `/attr_full_set` `/item_full_set` |
| `GM_WIZARD` | 2 | `/purge` `/respawn` |
| `GM_HIGH_WIZARD` | 49 | `/mob` `/mob_ld` `/kill` `/ipurge` `/makeguild` `/deleteguild` `/safebox` `/clear_quest` `/drop_item` `/kill_all` `/reset` `/eventflag` `/view_equip` |
| `GM_GOD` | 4 | `/item` `/advance` `/weaken` `/whisper_notice` |
| `GM_IMPLEMENTOR` | 48 | `/set` `/who` `/reload` `/shutdown` `/party_create` `/socketitem` `/add_attr` `/dungeon_count_monster` `/dungeon_setflag` `/dungeon_regen` `/dungeon_reset_regen` `/portstatus` |

### 5.4 Syntax of the commands a test will actually use (grounded: cmd_gm.cpp)

| Command | Syntax | Behaviour |
|---|---|---|
| `/level` | `/level <n>` | Sets the character's level. Refused above the cap. |
| `/warp` | `/warp <x> <y>` or `/warp <character name>` | Coordinates are **metres**: the source multiplies by 100 before `WarpSet`. Warping to a player on another channel goes through `WarpToPID`, which is the cross-channel path. |
| `/goto` | `/goto <x> <y>` or `/goto <mapname> [empire]` | Point form is relative to the map's base position, in metres. Name form uses the goto table quests register with `add_goto_info`, and only the first matching entry wins. |
| `/item` | `/item <vnum> [count]` | Creates the item in the caller's inventory. |
| `/mob` | `/mob <vnum>` | Spawns a monster at the caller. |
| `/mob_ld` | `/mob_ld <vnum> <x> <y> <dir>` | Spawns at absolute coordinates. |

Testing rules that follow from this: use `/level` and `/item` to reach a situation rather than grinding,
and **say in the test log which GM commands you used**. Coordinates in commands are metres; coordinates
in the database are the same number times 100.

---

## 6. Character sheet, inventory, equipment

TODO: bag size and pages, stack sizes, drag/split/drop, equipment slots, quickslot assignment, item
tooltips, and what the character window shows. Sources: `uiinventory.py`, `uicharacter.py`,
`char_item.cpp`, and `item_proto.txt`.

Known and useful:
- Item ids on this instance sit in per-core ranges (`ITEM_ID_RANGE` in each channel config:
  100000001-200000000, 200000001-300000000, 300000001-400000000; the db core allocates
  2000000000-2100000000).
- The mobile mailbox item is vnum **72340** (`unique_item.h`), and using it opens the mailbox.
- The Dawnmist dungeon ticket is vnum **30613**, "Stone of the Dryads" (the dungeon quest).

---

## 7. Items, drops, pick-up

TODO: how a drop appears, the pick-up input (the help window calls it "pick up item"), what a full bag
does, and how drops are announced in chat.

Grounded: pick-up is a client packet carrying the target's vid (`CInputMain::ItemPickup` ->
`CHARACTER::PickupItem`), and the server fires a `PickupItem` quest event, so quests can hook drops.

---

## 8. Shops and NPCs

TODO (live + source): which NPCs sell what, the shop window, buy and sell flow, price display, and what
happens when gold is short.

Grounded: shops are loaded by NPC vnum (`shop_manager.cpp` builds a shop per table row with
`dwVnum`, `dwNPCVnum`, items) and are opened by the NPC's own trigger or by a quest calling
`npc.open_shop`. A shop price of 0 means "use the item's own buy price x count"
(`shop_manager.cpp`). There is also `/open_shop` for GMs and a private-shop path (`/build`,
`/close_shop`).

---

## 9. Trade between players

Grounded (`exchange.h`, `input_main.cpp`):
- The trade window holds **12 item slots**, and both sides must be within **1000 units (10 m)**.
- Gold ("yang") up to **99,999,999** and cheques up to **999** can be added.
- The flow is packet-driven: start (target vid) -> add item / add gold -> accept -> cancel. Both sides
  accept before anything moves.

TODO (live): what the two players see, and whether an item can be swapped after one side accepts.

---

## 10. Party

Grounded (`party.h`, `cmd_general.cpp`, `char.cpp`):
- Maximum **8** members.
- Invite is a request/accept pair keyed on the target's **vid** (`/party_request`, `_accept`, `_deny`),
  and it is refused if the caller is already in a party or in the arena.
- Party membership changes fire quest events (`party_kill` etc.) and the party is told when a member
  levels.
- Party exp is distributed by `party_exp_distribute_table`, not an even split. TODO: the shares.

Dungeons check `party.get_near_count()`, so a party can exist while its members are far apart and still
fail the "everyone is here" test.

---

## 11. Guild

Grounded (`quest/source/guild/`, `guild.cpp`):
- Guild creation is a **quest** (`guild_create.quest`), not a chat command: it is a letter-driven quest
  that hands the player item **70101** and rewards it again at the end, which is the guild-creation
  item path. TODO: the exact requirement text and cost from the quest and `guild.cpp`.
- The rest of the guild surface is quest-driven too: `guild_manage.quest`, `guild_bank.quest`,
  `guild_building.quest` (territory purchase with a guild-level requirement and a price),
  `guild_building_melt.quest`, `guild_war_join.quest`, `guild_war_bet.quest`,
  `change_guild_master.quest` (which enforces a level limit and time limits before a leader can change).
- GMs have `/makeguild` and `/deleteguild` (`GM_HIGH_WIZARD`).

---

## 12. Mail

Grounded (`MailBox.cpp`, `unique_item.h`, `questlua_game.cpp`):
- The mailbox is opened by using the **mobile mailbox item, vnum 72340**, or by a quest calling
  `game.open_mailbox`. It is a real mailbox: open, list, read, take items, delete, delete-all.
- Mail carries a title, a message, an item vnum and count, and optionally yang and won - that is the
  GM mail path (`SendGMMail`), which is the cheapest way to test receiving mail with an item attached.
- The db core backs the mailbox up every hour (`MAILBOX_BACKUP_SEC: 3600`).

TODO (live): sending mail player-to-player, and whether a letter can be sent without an NPC.

---

## 13. Quests

Grounded (`questbuild/quest/source/`, `quest.cpp`, `questlua_*.cpp`):
- Quests are Lua-like scripts grouped by area: `main_quest`, `game_quest`, `daily_quest`, `event_quest`,
  `dungeon`, `guild`, `item`, `npc`, `map`, `collect`, `horse`, `skill`, `systems`, `gm`, `user`.
- A quest talks to the player through `say`, `say_title`, `say_reward`, `say_item_vnum` and `select`
  (Yes/No), and it can also send a **letter** into the mailbox (`send_letter`), which is how quest
  chains start without an NPC in front of you.
- Quests hook game events by name: `when <npc>.chat`, `when <mob>.kill`, `when login`, `when logout`,
  `when button or info`, `when letter`, plus timer events.
- The player's quest window is `uiquest.py`; the dialog window is `questDialog.py`.

TODO (live): the first quest chain a new character gets, and how the quest window shows progress.

---

## 14. Dungeons

Two facts that matter more than anything else here:
1. A dungeon's **instance** is a private copy of the map, created when the party enters. Its map index
   is the base index times 10000 plus a slot (`d.new_jump_party(...)` and the quest's own
   `in_dungeon(idx)` test: `idx >= 3530000 and idx < 3540000`).
2. Putting a character on the **base** dungeon map (map_index 353) does not put them in an instance:
   that is the empty map - geometry and static props, no quest instance, no boss.

### 14.1 Dawnmist (Erebus) - fully read from `quest/source/dungeon/dawnmist_dungeon.quest`

| Thing | Value |
|---|---|
| Base map / instance map | 353 (`metin2_map_dawnmist_dungeon_01`) |
| Entrance NPC | vnum **20412**, "Forest Guardian Leader", on map 353 at (8158, 15050) |
| Entrance dialog | "Enter Erebus" (`c_locale(799)`) |
| Instance entry position | (7780, 15020) |
| Exit map / position | 302 at (12779, 17345) |
| Level requirement | **95** |
| Ticket | **1x vnum 30613** "Stone of the Dryads", per member |
| Party | must be in a party, must be the leader, `party.get_near_count() >= 2` |
| Mount | every member must be **dismounted** |
| Cooldown | **2 hours** per member (`ENTER_LIMIT_TIME 7200`, stored per player as `exit_time`) |
| First boss | 6408 Bagjanamu |
| Final boss | 6192 Jotun Thrym, spawns 60 s after the first boss dies |
| Timers | 15 / 5 / 1 / 0 minute warnings, then end and exit |
| Auto-exit | logging in inside the instance without a party, with the dungeon finished, or without a ticket, warps you out |

The dialog walks the party through: not in a party -> "you can only enter in a group"; not leader ->
"the group leader must enter first"; fewer than 2 near -> "the group must consist of more than 4
members" (the locale string is stale, the real number is 2); then Yes/No; then it names every member
who is too low level, has no ticket, or is mounted, before it creates the instance.

### 14.2 The other dungeons (files present, requirements not yet read)

`anglar_dungeon`, `blue_dragon_lair`, `dawnmist_dungeon_access`, `defense_wave`,
`devilscatacomb_zone`, `deviltower_zone`, `dragon_lair`, `eastplain_mystery_dungeon`, `flame_dungeon`,
`guild_dragon_lair`, `guild_pve_dungeon`, `labyrinth_dungeon`, `maze_dungeon`, `mt_th_dungeon`,
`snow_dungeon`, `spider_dungeon_3floor_boss`, plus `boss_awaken/` and `boss_crack/`.

TODO: for each, the entrance NPC, map, level, party size, ticket and cooldown, in the same table shape
as 14.1.

### 14.3 Getting a character into a dungeon for a test

Two honest routes:
- **The real route**: put the character on map 353 near the entrance NPC (8158, 15050 in metres),
  `/level 95`, `/i 30613`, party up (a second character), walk to the NPC, choose Yes. This exercises
  the quest and the channel transfer, which is what a player does.
- **The shortcut**: `/warp` onto map 353 loads the base map only. Useful for map screenshots, useless
  for anything that depends on the instance (bosses, timers, exit).

A GM can also use the `/dungeon_*` family (`dungeon_count_monster`, `dungeon_setflag`, `dungeon_regen`,
`dungeon_reset_regen`) to poke a live instance. TODO: what each one does in practice.

---

## 15. How to run a test

For each thing tested, record four lines and one screenshot:

1. **What I did** - exact keys, exact commands, character state (level, map, party).
2. **What should happen** - per this document, with the section number.
3. **What actually happened** - screenshot name, the chat line, the syserr line.
4. **Verdict** - works / works but wrong / broken / could not test (and why).

Rules that keep results honest:
- Use GM commands only to reach a situation, and name them.
- One change per run when something is broken, so the cause is unambiguous.
- If a frame looks wrong (black, inside geometry, no UI), send it anyway and say so.
- Test server only. Never the live server. No config or database change from a test; if a change is
  needed to test something, ask first.
- A test that only proves "the client started" is not a test of the feature.

### 15.1 Test catalogue (the checklist to fill in)

| Area | What to prove | Section | Status |
|---|---|---|---|
| Login | account -> character select -> world, on the default channel | 2.3 | not started |
| Character creation | class, empire, name, starting kit | 2.5 | not started |
| Movement / camera | walk, run, camera rotate and zoom, collision | 3 | not started |
| Chat | normal, party `#`, guild `%`, shout `!`, whisper | 4.1 | not started |
| Commands | slash command reaches the interpreter (GM only, 4.2) | 5 | not started |
| Level / exp | `/level 95`, exp bar matches the table | 1.2 | not started |
| Stats | 3 points per level, allocation, `/stat-` | 1.3 | not started |
| Inventory | open, move, stack, split, drop | 6 | not started |
| Equipment | equip/unequip, visible change, stats change | 6 | not started |
| Drops | kill a mob, drop appears, pick up, bag fills | 7 | not started |
| Shops | open, buy, sell, insufficient gold | 8 | not started |
| Trade | two characters, 12 slots, gold, both accept, cancel | 9 | not started |
| Party | invite via UI, accept, near count, exp share | 10 | not started |
| Guild | creation quest, window, chat | 11 | not started |
| Mail | open via item 72340, read, take item, send | 12 | not started |
| Quests | take from NPC, progress, reward, letter chain | 13 | not started |
| Dungeon | Dawnmist entry with party+ticket, instance, boss, exit | 14 | not started |

---

## 16. Known limits of this harness

- 6-hour job, then the machine is gone; there is no persistent Windows box.
- Software rasterisation only: a low, variable frame rate is expected and is not a game bug.
- No sound device: nothing audible can be tested here.
- The login clicks are fixed coordinates at 1280x720; another resolution moves them.
- `SendInput` typing is ASCII-only and needs the client window focused.
- The `mode` string cannot express key presses other than the ones it types, so movement and keybinds
  need the harness extension described in 3.
- One client per run today. Anything that needs two players at once (party, trade, mail to a second
  character) needs either two concurrent runs or a second session - establish which works before
  designing those tests.
