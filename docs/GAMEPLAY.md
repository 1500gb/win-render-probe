## RUNNER RULE - one character, one run at a time

Every runner run logs in as the same account and character, and two runs at once kick each other off.
GitHub also evicts a queued run when another run starts in the same concurrency group, so queueing is
actively harmful: every workflow that logs in uses ONE shared group, `client-test`, and exactly one run
is dispatched at a time, when the group is idle. Evidence stays separate - each run publishes to
`results-<tester>` (or `results-<run id>`).

# GAMEPLAY - the Owsap 6.4.2 test server: how it is played, and how to test it

A practical playbook for the user's own game server. Revision 3, 30 December 2026. Written so that a person, or an agent, can sit
down and play it and test it without re-deriving anything.

Ground rules for reading this file:
- **Which source tree is live.** The live tree is `/tmp/owsap/full/owsap-6-4-2/Srcs` (the same tree as
  `/tmp/owsap-build`): the running game binary is md5-identical to that build tree's. There is a second
  tree on the box, `/home/marty-5.9/src-ikarus-20261227`, which never produced this binary - it carries
  strings the binary does not have and enables features (IkaShop renewal) the binary does not contain.
  **Treat that second tree as a decoy and never cite it.** Every source claim in this document was read
  from the live tree or from the live quest build, never from the decoy.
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
rebuild the client's own root pack (unpack with PackMakerLite, point its serverinfo at the test server,
repack, install - **this runs for `mode=login` as well as `mode=pack`**, so a login run cannot install a
stale pair), pick the client exe, write `serverinfo.txt`, test that the auth port answers, launch, log
in, run whatever the `mode` input says, sample frame rate, then publish.

A run whose driver was copied before commit 48f2c3b will still install the old pair and die at startup
even though the shared script is fixed. When a tester says "the client resets at login", check the
driver's base commit before believing it.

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

### 2.3 Login: one click, then the keyboard (grounded: client-test.ps1 at 48f2c3b)

1. Click the server-select OK button at **(517,519)**, wait 6 s.
2. Click the **ID field at (405,249)** and type the account.
3. Press **Enter** - in `loginwindow.py` the ID field's Return moves focus to the password field.
4. Type the password, screenshot `04-typed-credentials`.
5. Press **Enter** again - the password field's Return fires Login.

There is **no click on the connect button**. The earlier four-click version (id, password, connect)
failed with the client's own "ID not entered" dialog, because a blind click could press connect with an
empty field. Keyboard-only after the first click removes that class of failure. If a run reports
"ID not entered", it is a stale driver, not a server problem.

**The game is a window, not the screen** (the client's own `metin2.cfg` has `WIDTH 800`, `HEIGHT 600`,
`WINDOWED 1`). A screenshot is therefore a 1280x720 desktop with an 800x600 game window in the top-left,
and a click derived from a screenshot needs about **+27 px in y** for the title bar. The coordinates above
are screen coordinates and already include that offset - do not add it twice.

### 2.4 What a run reports (grounded: client-test.ps1)

`report.txt` plus PNGs on a **per-tester branch** (`results-<tester>`, or `results-<run id>` when no
tester is given): archive check, extracted layout, pack listing, display
modes, the `serverinfo.py` rewrite, whether the auth port answered, the client's own TCP sockets (does
it dial our address and on which port?), a frame-rate estimate from pixel-change sampling, PresentMon
FPS, and the tails of the client's `syserr`/`syslog`. **When something looks wrong in game, read the
syserr tail first** - the client writes its own errors there.

Failure signatures worth recognising (observed on runs, not guessed):

| What you see | What it means |
|---|---|
| Process starts, exits with code 0 within seconds, no window; syserr says `LZObject: key incorrect` then `RunMain Error` | The **pack pair does not match the client build**. Not a login failure and not a game bug - install the pair built with this client. |
| Client stays up, no window title, no TCP connection after clicking connect | Login input did not land (focus, coordinates, or a dialog in the way) - read the screenshots before blaming the server. |
| TCP connection to our address and port, then nothing | Server side: auth accepted but the game channel refused (map not allowed, character state, port closed). |

### 2.4b Errors the client ships with (read from the recon run's own log dump)

The archive carries the developer's own `syserr` history, so several errors are **already in the client
before we touch it**. Reporting them as new findings wastes everyone's time; they belong in a
"pre-existing, still worth a line to the owner" list instead:

| Count in the shipped logs | Line |
|---|---|
| 46 | `Cannot find item by 201140` |
| 20 | `invalid mark idx 0` |
| 12 | `CArea::LoadObject Property(1175413186) Load ERROR` |
| 10 | `CArea::LoadObject Property(206416346) Load ERROR` |
| 1 | `CEffectManager::RegisterEffect - LoadScript(D:\Ymir Work\effect\pet\pet_fenfire_02.mse) Error` |

The rule for a test: if a syserr line appears in that table, it is not your bug - mention it once, as
pre-existing. Anything **not** in the table is worth chasing.

The client's own `metin2.cfg` as shipped: `WIDTH 800`, `HEIGHT 600`, `BPP 32`, `FREQUENCY 60`,
`WINDOWED 1`, `FOV 36.89`, `SOFTWARE_CURSOR 0`, `GAMMA 3`, `PRE_LOADING_DELAY_TIME 20`,
`MUSIC_VOLUME 0.16`, `VOICE_VOLUME 0.55`, `VIEW_DISTANCE_SET 1`, `FOG_ON 0`, `NIGHT_MODE_ON 0`,
`SNOW_MODE_ON 1`, `SNOW_TEXTURE_MODE 1`, `SHADOW_TARGET_LEVEL 3`, `SHADOW_QUALITY_LEVEL 2`,
`EFFECT_LEVEL 0`, `PRIVATE_SHOP_LEVEL 0`, `DROP_ITEM_LEVEL 0`. Note the windowed 800x600 and the FOV of
36.89 - that is the view a screenshot shows, so "the camera is too close" is a setting, not a bug.

### 2.5 Character creation and first login

Grounded (`start_position.cpp`): three empires, each with its own start map and town position.

| Empire | Name | Start map | Start position (db units) |
|---|---|---|---|
| 1 | Shinsoo | `MAP_A1` | (475000, 966100) |
| 2 | Chunjo | `MAP_B1` | (60000, 156000) |
| 3 | Jinno | `MAP_C1` | (963400, 278200) |

Arena return positions are also per empire: (347600, 882700), (138600, 236600), (857200, 251800).
Cross-check worth knowing: AgentOne's saved home position (476006, 957218) sits in Shinsoo's A1 town, so
that character is empire 1.

TODO: the creation flow itself from `introcreate.py`, `introempire.py`, `introselect.py` and
`new_introselect.py` (name rules, starting kit), and what the client shows on the very first login.

### 2.5b What a brand-new character is given (grounded: game_quest/give_basic_weapon*.quest)

Two quests both hook `when login` and both are in the live quest source, so what a new character receives
depends on which one is active:

- `give_basic_weapon.quest` (the old one): a per-job starter weapon - **10 warrior, 1000 assassin,
  6000 wolfman, 7000 shaman** - plus **5x 27001** (red potions), and it equips the weapon automatically
  (`pc.equip_slot(0)`). It also honours a server config, `start_with_full_set`: if that is greater than 0
  the character gets a full set instead, plus Wind Shoes+ (72702), Sun Elixir L (39039) and Moon Elixir L
  (39042). The value of that config is not in the source archive, so the run is what tells us which
  branch is live.
- `give_basic_weapon_new.quest` (the new one): gives **50187** to every job.

**Possible source bug worth confirming on the run:** the new quest's condition is
`if pc.count_item(item) == 0 and pc.get_weapon() ~= item then` - and `item` is never assigned anywhere in
that file, so it is a nil global. In Lua that either errors in the binding or counts as zero. If the
first-hour run shows a quest error in `syserr` at login, or no weapon at all, this is the line to look at
first. Do not "fix" it before the run reproduces it.

Grounded so far (`new_introcreate.py`): five jobs - **0 warrior, 1 assassin, 2 sura, 3 shaman,
4 wolfman** - and the create window's class list is built from those locale names. One cross-reference
worth knowing: `main_quest_lv1` only fires when `pc.get_job() ~= 4`, so a **wolfman does not get the
level-1 letter** and its first hour starts differently. That is a deliberate branch, not a bug - do not
report it as one.

### 2.6 The first hour, grounded in the quests

A new character's opening is scripted, and it is the cheapest end-to-end test in the game because it
exercises letters, the quest window, NPC targeting, combat and rewards in one go.

1. **Level 1** - `main_quest_lv1`: on login, a **letter** arrives. Opening it points at NPC **20354**
   (the teacher). Clicking him completes lv1 and starts `main_quest_lv2`.
2. **Level 2** - `main_quest_lv2`: another letter, same teacher. He asks for **9 kills of mob 101**
   (the Wild Dog: level 1, 126 HP, 15 exp, 20-24 damage, from `mob_proto.txt`). The counter updates in
   the quest window on each kill; at 9 he sends the player back to the teacher for the reward,
   **item 27001 x 15**.
   - The quest itself carries a **GM shortcut**: talk to the teacher while under 9 kills and, if the
     character is a GM, he offers a choice that jumps straight to the next state. Use it when the
     point of the test is the chain, not the grind - and say that you used it.
3. **Levels 3, 6, 7, 9, 10, 12, 14, 15, 16, 27, 30** - the chain continues by level, one quest file each
   (`main_quest_lv3` .. `main_quest_lv30`).

So the first run worth doing on a fresh character is: log in, open the letter, click NPC 20354, kill 9
wild dogs, come back, take the reward. Anything that fails there - a letter that never arrives, an NPC
that does not respond, a counter that does not move - is a first-hour bug and the most expensive kind.

---

## 3. Controls

The binding table is in the client, in `uigameoption_keychange.py`. It has two parallel lists of 69
actions: `__BuildLocaleKeyInfo()` (the action names) and `__BuildKeySettingInfo()` (the default key for
each, as DirectInput codes). The player's own overrides are saved per character to
`UserData/keysave/<character name>` as `index<TAB>keycode` lines, with a client-wide fallback in
`keyinfo.cfg`. The in-game **key change window** (`uiscript/gameoptionwindow_keychange.py`) is the same
table with a UI, and the **help window** (`uiscript/helpwindow.py`, opened with its own key) teaches a
subset of it. Both windows are the cheapest way to photograph the live bindings on a run.

Default bindings, in table order (grounded: `uigameoption_keychange.py`):

| # | Action | Default key |
|---|---|---|
| 1-4 | move up / down / left / right | `W` `S` `A` `D` |
| 5-8 | move up / down / left / right (second set) | arrows |
| 9 | screenshot | `SysRq` |
| 10 | auto-run (toggle) | `NumLock` |
| 11 | attack | `Space` |
| 12 | next target | `Tab` |
| 13-14 | rooting | `~` / `Z` |
| 15-18 | ride / ride own horse / dismiss / feed | `Ctrl+G` `Ctrl+H` `Ctrl+B` `Ctrl+F` |
| 19 | character window | `C` |
| 20 | skill window | `V` |
| 21 | quest window | `N` |
| 22 | inventory | `I` |
| 23 | dragon-soul window | `O` |
| 24 | minimap | `M` |
| 25 | chat log window | `L` |
| 26 | quest scroll on/off | `Ctrl+Q` |
| 27 | guild window | `Alt+G` |
| 28 | messenger (friends/whisper) | `Alt+M` |
| 29 | help | `H` |
| 30 | action / emote menu | `B` |
| 31-32 | minimap bigger / smaller | `+` / `-` |
| 33 | name bars | `X` |
| 34 | in-game event | `Ctrl+E` |
| 35-40 | camera rotate + / -, zoom + / -, pitch + / - | `E` `Q` `F` `R` `G` `T` |
| 41-46 | the same six on the numpad | `6` `4` `PgDn` `PgUp` `2` `8` |
| 47-54 | quickslots 1-8 | `1` `2` `3` `4` `F1` `F2` `F3` `F4` |
| 55-58 | quickslot page 2-5 | `Shift+1` .. `Shift+4` |
| 59-67 | emotes 1-9 | `Ctrl+1` .. `Ctrl+9` |
| 68-69 | dragon-soul select | `Ctrl+C` / `Ctrl+V` |

Notes that follow from the table:
- **There is no pick-up key.** The help window advertises "pick up item", but the binding table has no
  entry for it, so pick-up is a mouse action on the drop. TODO (live): confirm that clicking the drop
  picks it up, and whether a modifier changes it.
- The mouse is part of the controls: right button rotates the camera, middle button controls it
  (help window), and the left button is the primary action (move, attack, talk, use).
- Chat is separate from this table: Enter opens the chat line (`uichat.py`), and the chat mode cycles
  through normal / party / guild / shout with the `#`, `%`, `!` prefixes (see 4.1).
- These are **defaults**. A character that has used the key-change window has its own set in
  `UserData/keysave/<name>`, so a run should photograph the key-change window rather than assume.

TODO (live): photograph the key-change window and the help window, and confirm the four that matter
most for testing - move, attack, next target, pick up.

TODO (harness): a run mode that sends a sequence of key presses, so movement and keybinds can be
scripted. `Kbd::Key(vk)` already sends single virtual keys in the runner script; only the `mode`
parser cannot express a sequence today.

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

### 4.1b There is no whisper prefix (grounded: interfacemodule.py, game.py, uichat.py)

A whisper is not typed into the chat line with a prefix. It opens its own **whisper dialog**
(`OpenWhisperDialog`), reached three ways:
- the **whisper button** in the messenger window (`interfacemodule.py`, `wndMessenger`),
- the **target board** - the window for the player you have selected (`game.py` -> `targetBoard`),
- the **whisper button on the chat line** itself, which opens the dialog with no target
  (`SetSendWhisperEvent` -> `OpenWhisperDialogWithoutTarget`).

So a line that starts with a name, `Name hello`, is **public normal talk**, not a whisper. Any test that
types a name into the chat line and calls it a whisper is testing nothing. The whisper path to test is:
open the messenger window (`Alt+M`), pick the other character, press its whisper button, type, send.
The chat line also has a whisper button for the same thing without a target.

### 4.2 Slash commands are closed to players, by design (grounded: input_main.cpp:766-777)

`CInputMain::Chat` treats any line starting with `/` as a command, but this build carries an explicit
guard added on 2023-06-07: **a non-GM character sending `/...` as normal chat is refused** with the
"no such command" message. Only GM characters reach the command interpreter through chat.

**This is deliberate.** The owner's decision is that players do not get the command interpreter through
normal chat, and that it is the safer design. Do not report it as a defect, and do not "fix" it.

Two consequences that matter for testing:
- On this test instance every character is GM (5.3), so every command works for us. That is a property of
  the test server, not of the shipping game - never write a test result as if a player could type it.
- Anything a player genuinely needs from those commands has to exist in the **UI**. Those paths are what
  deserve testing: dying and respawning (the death dialog), getting unstuck (the system menu's escape
  button, 5.5), quitting (the Esc menu), spending stat and skill points (character and skill windows),
  inviting to a party (the party window), opening storage and the mailbox (their NPCs). Test the button,
  not the command.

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

> **Read this before trusting a command list.** `cmd_info[]` has 253 entries in source, but many are
> inside `#if defined(__FEATURE__)` blocks (for example `open_shop` sits behind `__SHOPEX_RENEWAL__`,
> `left_seat` behind `__LEFT_SEAT__`). The build may not have compiled every one of them. The only
> proof a command exists is typing it: a wrong name answers "no such command", a compiled one answers
> with its usage or its effect. Treat every list in this document as "entries the source contains",
> not "commands this server has".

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

### 5.5 `/escape`, the unstuck command (grounded: cmd_general.cpp)

`/escape` is the unstuck command. If the character is standing inside a blocked tile, it relocates them
within **300 units** of the current spot; the distance and the **10-second cooldown** can be changed by
the event flags `escape_distance` and `escape_cooltime`. If the map has no sectree at all, it warps the
character to their empire's start position instead. Dead or polymorphed characters cannot use it, and GM
characters skip the cooldown.

Because slash commands are closed to players (4.2), the player-facing version is the **escape button in
the system menu**: `uisystem.py` builds it under `ENABLE_GAME_OPTION_ESCAPE`, with its own tooltip, wired
to `__ClickEscapeButton`. That button is what to test - walk into a wall or a corner until the character
sticks, press it, and check the position actually changes. Then do the same with `/escape` as a GM to
prove the server side works, so a failure points at the right layer.

---

## 6. Character sheet, inventory, equipment

Grounded (`uiinventory.py`, `uicharacter.py`): the bag is paged - the client loops over
`player.INVENTORY_PAGE_COUNT` pages (the comment names pages 0-3), with an extended-inventory stage that
adds further pages behind a start index. Separate inventories exist for the belt and for dragon souls
(`item.BELT_INVENTORY_SLOT_COUNT`, `DRAGON_SOUL_INVENTORY_MAX_NUM`), and costume slots are their own
slots on the character window. Quickslots take items, skills and emotions from their own windows
(`player.SLOT_TYPE_SKILL`, `SLOT_TYPE_EMOTION`).

Bag geometry, grounded: `uiexchange.py:315` gives the page range as "0 ~ 44, 45 ~ 89", so a page is
**45 slots**, and the inventory window loops over **4 pages** (`uiinventory.py`, comment "0, 1, 2, 3") -
180 slots before the extended stage adds more. Items come in sizes 1x1, 2x2 and 3x3: from `item_proto.txt`,
8,904 items are 1x1, 2,860 are 2x2, 336 are 3x3, and 10 have size 0. A 3x3 item is why a bag with 20 free
slots can still refuse it.

TODO: stack limits per item, drag/split/drop behaviour, and what the character window shows for each stat.

Equipment slots, grounded from the wear cells the source actually uses (`char_item.cpp` and friends):
**weapon, body, head, foots, wrist, neck, ear, shield, arrow, glove, belt, pendant, unique1, unique2**,
plus the costume set: **costume weapon, costume body, costume hair, costume acce, costume aura, costume
mount**. `WEAR_MAX_NUM` is the total. Equipping is by cell, not by name - an item finds its cell through
`FindEquipCell`, which is why a weapon goes to `WEAR_WEAPON` and an arrow to `WEAR_ARROW`.

Behaviour worth testing around equipment, all of it visible in the code: a costume mount cell exists, so
riding and costumes interact; a polymorphed character refuses most wear cells except the arrow; and
riding blocks a specific range of body items (vnums 11901-11904).

Known and useful:
- Item ids on this instance sit in per-core ranges (`ITEM_ID_RANGE` in each channel config:
  100000001-200000000, 200000001-300000000, 300000001-400000000; the db core allocates
  2000000000-2100000000).
- The mobile mailbox item is vnum **72340** (`unique_item.h`), and using it opens the mailbox.
- The Dawnmist dungeon ticket is vnum **30613**, "Stone of the Dryads" (the dungeon quest).
- The warehouse is NPC **9005**; unlocking storage level 1 costs **500 gold** (see 8).

---

### 6.1 Skills and stat allocation

Grounded (`char.cpp`, `cmd_general.cpp`, `cmd_info[]`):
- Skill points arrive on level steps: one at level 5 and a sub-skill point at level 9, once the
  character has a skill group; the wolfman gets its skill group at level 5.
- `/skillup` spends a skill point on a skill the character has a book for; `/gskillup` does the same for
  a guild skill. `/stat <name>` and `/stat- <name>` move stat points, and there is a stat-reset path
  (`/stat_reset` is a low-wizard command; the NPC `skill_reset2.quest` is the player-facing reset).
- TODO: the four stat names and what each does, the skill book list, and the per-skill cooldown and
  damage numbers (they live in `skill_proto`/`skill_power.cpp`).

## 7. Items, drops, pick-up

TODO: how a drop appears, the pick-up input (the help window calls it "pick up item"), what a full bag
does, and how drops are announced in chat.

Grounded: pick-up is a client packet carrying the target's vid (`CInputMain::ItemPickup` ->
`CHARACTER::PickupItem`), and the server fires a `PickupItem` quest event, so quests can hook drops.

---

## 8. Shops and NPCs

Grounded (`quest/source/npc/npc_shop.quest`, `shop_manager.cpp`): a shop opens when the player clicks the
NPC or picks its chat line; the quest then calls `npc.open_shop(<shop id>)` and the client window appears.

| NPC vnum | Shop id | What it sells |
|---|---|---|
| 9001 | 1 | weapons |
| 9002 | 4 | armour |
| 9003 | 3 | general goods |
| 9004 | 8 | fireworks |
| 9007 | 5 | weapons (second shop) |
| 9008 | 6 | armour (second shop) |
| 20042 | 9 | peddler |

The shop ids the quest defines are: 1 weapon, 2 fish (commented out), 3 general, 4 armour, 5 weapon2,
6 armour2, 7 gold bar (commented out), 8 firework, 9 peddler, 10 pick (commented out), 11 stable
(commented out), 12 dragon-soul (commented out). A shop row with price 0 means "use the item's own buy
price x count" (`shop_manager.cpp`). There is also `/open_shop <shop vnum>` for GMs - in source it is
`GM_LOW_WIZARD` and guarded by `__SHOPEX_RENEWAL__` (`cmd.cpp:727`, `cmd_gm.cpp:6249`), so whether this
build has it is a one-line live check - and a private-shop path (`/build`, `/close_shop`).

**Storage (warehouse)**: NPC **9005** (`quest/source/npc/warehouse.quest`). First use costs **500 gold**
to unlock storage level 1 (`game.set_safebox_level(1)`); after that the chat line calls
`game.open_safebox()`. The same NPC has a second chat line that opens the item mall (`game.open_mall()`),
free for the first three uses.

TODO (live): the buy and sell flow inside the window, price display, and what happens when gold is short.

Price rules, grounded (`shop.cpp`, `item.cpp`):
- A shop slot's price is the item proto's `ShopBuyPrice` **times the count**; when the proto's price is 0
  the code divides the count by it instead, which is the stacking-item case. Sell price works the same
  way from `ShopSellPrice`.
- Buying checks gold first, then cheque, then inventory space - a full bag is refused after the price
  check, and the log line names the item's size. Buying fires a quest event (`BuyItem`) with the NPC's
  vnum and the item, so quests can react to purchases.
- Player-run shops exist too (`pcshop`): buying from another character's shop is the same `CShop::Buy`
  path with the seller's pid on the row.

**Selling, exactly as the code does it** (`shop_manager.cpp:319-360`):

1. An item with the `ITEM_ANTIFLAG_SELL` anti-flag cannot be sold at all; neither can an equipped item,
   a locked item, or (with the soul-bind system on) a sealed one.
2. `price = GetShopSellPrice()`. For items flagged `ITEM_FLAG_COUNT_PER_1GOLD` the proto price is a
   "how many per 1 gold" value, so the code inverts it (`count / price`); otherwise price is multiplied
   by the count.
3. `price /= 5`, then a **3% tax** is taken (`iVal = 3`), and the player is told about the tax in chat.
   The tax applies on the test server too.
4. If the payout would push gold past the cap the sale is refused with its own message.
5. The sale is logged with the item vnum and the paid price.

That formula makes one live test worth doing early: **sell a known item and check the gold delta against
its proto sell price / 5 - 3%**. A vendor that pays nothing is an economy bug worth catching before
players find it, and the only way to know is to watch the gold number.

The data behind that test, from `item_proto.txt` (12,110 rows): **125 rows have a buy price and no sell
price, 72 rows have a sell price and no buy price, and 5,016 rows have neither.** Four sell-only rows to
try: 50002 Gold Ring (sell 50,000), 50006 Gold Treasure Chest (5,000), 50008 Gold Key (1,000),
30202 Tanaka's Ear (2,500). None of the four carries a sell anti-flag, so the code path above says they
should pay; if they do not, the bug is real and the screenshot is the evidence.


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

Grounded (`MailBox.cpp`, `unique_item.h`, `questlua_game.cpp`, `quest/source/systems/mailbox.quest`):
- The mailbox NPC is vnum **30308**: talking to it opens the box (`game.open_mailbox()`), and using the
  **mobile mailbox item, vnum 72340**, opens it from anywhere (`char_item.cpp`).
- As a GM, the same NPC offers a **"<GM> Send Mail"** dialog that asks for recipient, title, message,
  and optionally an item vnum and count, gold and cheque, and then sends it. That is the cheapest way
  to test receiving mail with an attachment: send it from the GM dialog, log in as the other character,
  open 30308, and take the item.
- The box supports open, list, read, take one item, take all, delete, delete all, and an unread count
  (`MailBox.cpp`).
- The db core backs the mailbox up every hour (`MAILBOX_BACKUP_SEC: 3600`).

TODO (live): sending mail player-to-player from the mailbox window itself.

---

## 13. Quests

Grounded (`questbuild/quest/source/`, `quest.cpp`, `questlua_*.cpp`):
- Quests are Lua-like scripts grouped by area: `main_quest`, `game_quest`, `daily_quest`, `event_quest`,
  `dungeon`, `guild`, `item`, `npc`, `map`, `collect`, `horse`, `skill`, `systems`, `gm`, `user`.
- **Where a letter shows up** (grounded: `interfacemodule.py`): `send_letter` puts a **button on the main
interface**, not in the mailbox - the interface builds letter buttons with their own open/closed images
and a click handler (`__OnClickQuestLetterButton`), and with the letter-category option on they are
grouped. So a tester looking for the first quest letter should look at the interface, not the mailbox,
and the quest window (`N`) shows the quest's own progress once it is running.

A quest talks to the player through `say`, `say_title`, `say_reward`, `say_item_vnum` and `select`
  (Yes/No), and it can also send a **letter** into the mailbox (`send_letter`), which is how quest
  chains start without an NPC in front of you.
- Quests hook game events by name: `when <npc>.chat`, `when <mob>.kill`, `when login`, `when logout`,
  `when button or info`, `when letter`, plus timer events.
- The player's quest window is `uiquest.py`; the dialog window is `questDialog.py`.

TODO (live): how the quest window shows progress, and the reward flow.

### 13.1 The first chain, grounded

`main_quest/main_quest_lv1.quest` is the new-player hook: it fires on **login or levelup while the
character is level 1** (and is not job 4), sends a **letter** to the mailbox, and when the player opens
the letter it points them at NPC **20354** (the teacher). Clicking that NPC clears the letter, completes
lv1, sets `find_squareguard` to `find`, and starts `main_quest_lv2`.

The chain continues by level, one file per link. What each link gates on and touches, read from the files:

| Quest | Gate | What it involves |
|---|---|---|
| lv1 | level 1, job not 4 | letter, then NPC 20354 |
| lv2 | level 2 | NPC 20354, kill 9x mob 101, reward item 27001 x 15 |
| lv3 | level 3 | NPC 20354, reward item 27004 x 20 |
| lv6 | level 6 | reward lines reference item 30070 and the amounts 1300 / 1500 / 5000 |
| lv7 | level 7 | NPCs 20016 and 9009 (the fisher) |
| lv9, lv10 | level 9, level 10 | NPC conversations, no kills stated in the gate |
| lv12, lv14, lv15, lv16, lv27, lv30 | one level gate each | not read yet |

So a brand-new character's first ten minutes are: log in, open the letter, walk to NPC 20354, click it,
follow the next letter.

That is the exact sequence to test first - it exercises letters, the quest window, NPC targeting and
the level gate in one run.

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

### 14.2 The other dungeons (entry requirements read from the quests)

Every row comes from the `define` block and the entry checks of the named quest file. A dash means the
quest works that requirement out another way and it has not been read yet.

| Dungeon | Entry map | Instance map | Entrance NPC | Level | Party / item | Limit |
|---|---|---|---|---|---|---|
| Blue Dragon Lair | 73 | 208 | 30121 | - | party required; charge item consumed | - |
| Flame | 62 | 351 | 20394 | 100 (one branch tests 104) | ticket group, one per member | re-entry 30 min |
| Snow | 61 | 352 | 20395 | 100 | party, and it must contain **one assassin and one shaman**; nobody mounted | 4 h, rejoin 5 min |
| Mt Thunder | - | 354 | 20408 | 95 | - | portal 20415 |
| Labyrinth | - | 363 | - | 110 | party; pocket-watch item | enter at (3197,18045) |
| Guild PvE | - | 372 | 20650 | 70 | royal key 56013, one per member | 1 h, rejoin 3 min |
| Devil's Catacomb | - | - | - | 75 | party | - |
| Devil Tower | - | - | - | 40 | - | - |
| Defense Wave | 301 | 358 | - | - | - | 20 min; exit 359 |
| Maze | - | - | 20836 | - | ticket group 10034 | three stages |
| Anglar | - | - | 10204 (portal) | - | ticket group 10036 | altar 20850 |
| Eastplain mystery | - | - | 6547 (portal) | - | ticket group 10036 | echo 20858 |
| Spider 3F | - | - | - | - | 30025 + 30056-30059 + 30326 | 20 min lair, 60 min access |
| Dragon Lair / Guild Dragon Lair | 62 | - | - | - | - | guild variant is the guild run |

The Snow dungeon is worth a note because it is the one with a composition requirement rather than a
level: it wants **an assassin and a shaman in the party**, checks that nobody is mounted, and then runs
nine levels with keys that drop at 3% (30331, 30332, 30333), stones (8058, 20399) and bosses (6151 twice,
then 6191). That is a designed multi-hour run, not a five-minute test.

TODO: the entry dialogs for these have not been walked the way 14.1 was. What is written here is what
the file states, not what the player sees.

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

### 15.1 The first-hour run (scripted, ready to dispatch)

The point of this run is the seam between systems, not any single feature: a fresh character's first ten
minutes. It needs a **fresh level-1 character in its start town** (Shinsoo A1 is the default for empire
1), not a character that has been staged elsewhere.

Run it in two dispatches, because the first one tells you whether the second is worth doing.

**Run A - does the opening arrive** (`mode=login`)

| Step | What to capture | Pass looks like |
|---|---|---|
| 1 | screenshot right after login | character stands in a town, HUD and chat line drawn, no syserr tail |
| 2 | open the mailbox or check the letter icon | a letter from `main_quest_lv1` is waiting |
| 3 | open the letter, follow the target marker | the target points at NPC 20354 |
| 4 | walk to 20354 and click | a dialog with the teacher opens |

**Run B - the loop closes** (`mode=login|<nothing>` plus keys)

Steps 5-8 need movement and clicks, so they need the key-sequence mode described in 3. Until that
exists, do them by hand on a recording run: kill 9 wild dogs (mob 101), return to the teacher, take the
reward, and check that **item 27001 x 15** is in the bag and the quest window advanced.

What counts as a failure worth reporting: a letter that never arrives, an NPC that does not respond to a
click, a kill counter that does not move, a reward that does not enter the bag, or a character that
starts somewhere other than its empire's town. Each of those is a first-hour bug and the most expensive
kind to ship.

Note the GM shortcut the quest itself offers (13.1 / 2.6): the teacher will skip the grind for a GM
character. Use it only for the later chain links, never for this run - the kill counter is one of the
things being tested.

### 15.2 Test catalogue (the checklist to fill in)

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

---

## 17. Appendix: reading this source yourself

Paths on the test box:

| What | Where |
|---|---|
| Server source | `/tmp/owsap/full/owsap-6-4-2/Srcs/Server/game/src/` (340 files) and `.../db/src/` |
| Unpacked client Python | `/tmp/owsap/full/owsap-6-4-2/full_client/pack/root/` (367 .py, plus `uiscript/` with 251 window scripts) |
| Live quest source | `/tmp/owsap-test/questbuild/quest/source/` (grouped: main_quest, game_quest, daily_quest, event_quest, dungeon, guild, item, npc, map, collect, horse, skill, systems, gm, user) |
| Running instance configs | `/tmp/owsap-test/run/{db,game,game2,game99}/config.txt` |
| Item names / protos | `/tmp/owsap-test/run/db/`: `item_names.txt` (12,111 rows), `item_proto.txt`, `mob_names.txt` (2,989 rows), `mob_proto.txt` |

The proto files are **tab-separated with a header row**, and their `Name` column is the
locale-independent name; the English name is the `LOCALE_NAME` column of `item_names.txt` /
`mob_names.txt` joined on `VNUM`. Read them that way, not by the Name column.

Which file answers which question:

| Question | File |
|---|---|
| Is this command allowed, at what GM level, in what position | `cmd.cpp` (`cmd_info[]`), `cmd.h` |
| How a typed line becomes a command | `cmd.cpp` (`interpret_command`, `first_cmd`), `input_main.cpp` (`CInputMain::Chat`) |
| A specific command's arguments | `cmd_gm.cpp` (GM), `cmd_general.cpp` (player/client-driven) |
| Chat channels, party/guild/shout prefixes | `full_client/pack/root/uichat.py` |
| Stats, level up, stat points, death | `char.cpp`, `char_battle.cpp`, `constants.cpp` (exp tables, exp loss) |
| Items: use, equip, drop, pick up, stack | `char_item.cpp`, `item.cpp`, `item_manager*.cpp` |
| Skills and their power | `char_skill.cpp`, `skill.cpp`, `skill_power.cpp` |
| Shops | `shop.cpp`, `shop_manager.cpp`, `quest/source/npc/npc_shop.quest` |
| Player trade | `exchange.cpp`, `input_main.cpp` (EXCHANGE_* subheaders) |
| Party | `party.cpp`, `party.h`, `cmd_general.cpp` (party_request*) |
| Guild | `guild.cpp`, `guild_manager.cpp`, `quest/source/guild/*.quest` |
| Mail | `MailBox.cpp`, `quest/source/systems/mailbox.quest` |
| Quests and their Lua API | `quest.cpp`, `questlua_*.cpp`, and the quest source itself |
| Dungeons | `quest/source/dungeon/*.quest` (the `define` block at the top of each file is the whole spec) |
| Map index to name | the quest files' comments (`-- metin2_map_...`); the server itself only carries indices |
| Client keys | nowhere in the source - the binding table is compiled into the client binary |

Two conventions that save time:
- A quest's `define` block at the top is the spec: map indices, entrance NPC, level, ticket, party limit,
  cooldown. Read it before reading the states.
- `c_locale(N)` is a client string id, not text. The text lives in the client's locale pack, which is
  not in the source tree, so a dialog reads as numbers until you see it in game. Say so instead of
  inventing the wording.
