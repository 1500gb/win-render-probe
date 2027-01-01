# Where the server configuration and the rates live

There is **no** `share/conf` folder and no `CONFIG` file in this tree (owsap 6.4.2).
The running configuration is split like this:

| what | where |
|---|---|
| experience table | `db/tables/andalus_common_exp_table.sql` (table `andalus_common.exp_table`, 120 rows) |
| drop tables | `locale/server/Server/share/locale/uk/`: `common_drop_item.txt`, `mob_drop_item.txt`, `etc_drop_item.txt`, `drop_item_group.txt`, `group.txt`, `group_group.txt`, `special_item_group.txt` |
| fishing / cube / refining / set items | same folder: `fishing.txt`, `cube.txt`, `blend.txt`, `set_item_table.txt`, `lucky_box.txt`, `roulette_table.txt`, `select_box_reward.txt`, `gem_shop_table.txt`, `shop_table_ex.txt` |
| lua side settings (goto points, dragon lair, ox quiz) | same folder: `settings.lua`, `BlueDragon.lua`, `GuildDragonLair.lua`, `oxquiz.lua`, `translate.lua` |
| item / mob base data | `db/item_proto.csv`, `db/tables/mob_proto.sql`, and the same tables under `locale/server/.../uk/` |
| exp / drop / yang multipliers | **compile-time constants and point bonuses**, not a config file. See `src/Srcs/Server/common/length.h` (`POINT_*`, `APPLY_*`), and the rate handling in `src/Srcs/Server/game/src/char.cpp`, `char_battle.cpp`, `questlua_*` (`POINT_PC_BANG_EXP_BONUS`, `POINT_PC_BANG_DROP_BONUS`, `POINT_ITEM_DROP_BONUS`, ...) |
| mysql settings | `config/my.ini` |
| server command list | `config/cmd.txt` |

So if a rate looks different from the official server, it is in the source (or in a quest
script under `locale/server/.../uk/quest/`), not in a config file.
