# Client pack - zodiac + combat zone

Python and art that go into the client pack (`Pack/`), taken from the isolated
tree where both systems are applied.

| path | system | what |
|---|---|---|
| `root/uizodiacwindow.py` | zodiac | 60-cell window (12x10), `/cz_check_box <cell>` |
| `root/game.py`, `root/interfaceModule.py` | both | `OpenUI12zi` hook + `BINARY_CombatZone_Manager` |
| `root/uicombatzone.py` | combat zone | official battlefield window (`UIScript/BattleFieldWindow.py`), tabs, ranking rows, minimap B button |
| `root/uiminimap.py` | combat zone | one hook: `AttachMiniMapButton` |
| `ui/ymir work/ui/public/battle/cz_rank_badge.sub` | combat zone | one crop over the official `public_battle_001.dds` (no new images) |

The pack must be rebuilt (ui + root) after copying these in.
