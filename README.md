# Andalus Metin2 - server tree snapshot (owsap 6.4.2)

Read-only snapshot taken from the live server box for **system inventory / comparison
against the official Metin2 systems**. Nothing here is a build; it is the source tree,
the locales and the database structure the running server uses.

## Layout

| path | what |
|---|---|
| `src/Srcs/Server/` | game server source tree (game, db, auth, common, libs). Working tree = owsap 6.4.2 **plus** our ports (zodiac temple, combat zone) |
| `src/Srcs/Client/` | client source tree (UserInterface, EterLib, GameLib, ...). The `Binary/` folder (build output + packed client, ~172 MB) is excluded |
| `locale/server/share/locale/uk/` | server-side locale data: `item_proto`/`mob_proto`/drop tables, skill tables, `item_names`, quest data, etc. |
| `locale/client/Pack/locale/locale/ae/` | client locale used by the Arabic build (ui strings, item names) |
| `locale/client/Pack/locale/locale/en/` | English client locale, for reference |
| `db/01_schema.sql` | full schema (CREATE TABLE only) for `andalus`, `andalus_common`, `andalus_player`, `andalus_log`, `account`, `log` |
| `db/item_proto.csv` | **item_proto** as CSV (8675 rows) - the SQL form is over 1 MB, so this is the readable version. Columns: vnum,name,type,subtype,gold,shop_buy_price,refined_vnum,refine_set,magic_pct,applytype0,applyvalue0,applytype1,applyvalue1,applytype2,applyvalue2,limittype0,limitvalue0,limittype1,limitvalue1 |
| `db/tables/mob_proto.sql` | mob_proto data (1764 rows) |
| `db/tables/refine_proto.sql`, `skill_proto.sql`, `land.sql`, `object_proto.sql`, `shop.sql`, `shop_item.sql`, `guild_grade.sql`, `banword.sql` | config data, one file per table |
| `db/tables/andalus_common_exp_table.sql` | `andalus_common.exp_table` + `locale` |

## What is deliberately NOT included

- Any per-player row: `player`, `player_index`, `item`, `quest`, `safebox`, `guild*`,
  `messenger_list`, `marriage`, `monarch*`, `affect`, `zodiac_point`, `zodiac_npc*`,
  `combat_zone_ranking_*`, etc. Their **schema** is in `01_schema.sql`; their data is not.
- Account / login / staff data: `account.account`, `andalus_common.gmlist`,
  `andalus_common.gmhost`, `log` tables. Schema only.
- Build artifacts (`*.o`, `*.a`, `*.so`), compiled binaries, the packed client.

## Notes for whoever reads this

- The live database names are `andalus`, `andalus_common`, `andalus_player`, `andalus_log`
  (not `player`). `item_proto` and `mob_proto` live in **`andalus_player`**.
- `player` / `z12_player` databases you may have heard about are the isolated test copies,
  not the live ones.
- The tree contains our own ports already (zodiac temple: `zodiac_temple.cpp`, `cz_check_box`;
  combat zone: `combat_zone.cpp/.h`, `ENABLE_COMBAT_ZONE`). Diff against upstream owsap 6.4.2
  if you need to separate "stock" from "ours".
- Snapshotted 2027-01-01.

## Reading this repo through the API

- `TREE.txt` (root): every path with its size in bytes, one per line, tab separated.
  Use it instead of listing directories - some folders hold 600+ entries.
- `split/`: every file larger than 1 MB, chunked into parts under 1 MB.
  `split/MANIFEST.txt` says which parts belong to which original path; concatenate
  them in order to rebuild the file.

## Added for the inventory pass

- `db/tables/item_attr.sql`, `db/tables/item_attr_rare.sql` - bonus/attribute tables (schema in `db/01_schema.sql`).
- `config/` - `my.ini`, `cmd.txt`, and `README-rates.md` explaining where every rate/drop/exp
  setting actually lives in this tree (there is no `CONF`/`CONFIG` file).
- Note: there is no `share/locale/*/item_attr*` **data** file; only quest scripts named
  `item_attr67add*` under `locale/server/.../uk/quest/`, and those are already in the tree.
