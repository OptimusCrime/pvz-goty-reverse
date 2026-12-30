# Map of the notes

How Plants vs. Zombies (the 2010 Steam build) works, in our own words. Types, modes and states are numbers; the names of functions are ours. `*` in a note: run in the emulator with the original's code. Nothing is confirmed in the running game yet.

| To understand | Read |
|---|---|
| **The program:** start, loop, screens, saving | [startup](startup.md), [app_life](app_life.md), [screens](screens.md), [screens_detail](screens_detail.md), [dialogs](dialogs.md) |
| **A level from its start to its end** | [levels](levels.md), [intro](intro.md), [seed_choice](seed_choice.md), [tutorial](tutorial.md), [waves](waves.md), [playing](playing.md), [level_end](level_end.md) |
| **The board** and the order of an update | [board](board.md), [board_life](board_life.md), [records](records.md), [containers](containers.md), [small_functions](small_functions.md) |
| **Zombies** | [zombies](zombies.md) (types, states, numbers), [zombie_life](zombie_life.md) (course), [boss](boss.md) |
| **Plants** | [plants](plants.md) (types), [plant_life](plant_life.md) (course), [rules](rules.md) (where they may stand) |
| **Shots, coins, mowers, items** | [projectiles](projectiles.md), [pickups](pickups.md), [objects_life](objects_life.md) |
| **Other modes** | [minigames](minigames.md), [puzzles](puzzles.md), [puzzle_rules](puzzle_rules.md), [garden](garden.md), [garden_life](garden_life.md), [shop](shop.md), [almanac](almanac.md) |
| **Pictures and sound** | [effects](effects.md) (overview), [animation](animation.md), [particles](particles.md), [drawing](drawing.md), [music](music.md), [text](text.md), [resources](resources.md) |
| **Files** | [file_formats](file_formats.md), [user_file](user_file.md), [saved_level](saved_level.md) |
| **Details:** packets, shop, texts, players, cloud, credits, storm, small parts of modes | [drawing_details](drawing_details.md), [data_details](data_details.md), [credits_and_board_details](credits_and_board_details.md), [board_small_parts](board_small_parts.md) |
| **How the original's source was laid out**, our folders | [source_structure](source_structure.md) |
| **Tables and the framework** | [tables](tables.md), [framework](framework.md), [framework_app](framework_app.md), [framework_input](framework_input.md), [framework_widgets](framework_widgets.md), [framework_drawing](framework_drawing.md), [framework_sound](framework_sound.md), [framework_pixels](framework_pixels.md), [framework_fonts](framework_fonts.md), [framework_containers](framework_containers.md), [framework_small](framework_small.md), [framework_textures](framework_textures.md), [framework_blits](framework_blits.md), [framework_base](framework_base.md), [libraries](libraries.md) |

**Tables:** `functions.csv` every function with name, status and note; `levels.csv` start of every level and mode; `zombie_*.csv`, `plant_*.csv`, `projectiles.csv`, `pickups.csv`, `drops.csv`, `planting.csv` measured numbers; `intro.csv`, `unlocks.csv`, `daves_picks.csv`, `belts.csv`, `slots.csv`, `vases.csv`, `izombie.csv`, `shop.csv` modes and shop; `runs/` what the rule tools printed last.
