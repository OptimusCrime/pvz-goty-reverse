#include "game/tables/fill_tables.h"
#include "framework/tables/our_file_tables.h"
#include "framework/tables/our_graphics_tables.h"
#include "framework/tables/our_program_tables.h"
#include "framework/tables/our_sound_tables.h"
#include "framework/tables/our_widget_tables.h"
#include "game/tables/our_app_tables.h"
#include "game/tables/our_dialog_tables.h"
#include "game/tables/our_screen_tables.h"

void pvzre::FillTables() {
    FillWidgetTables();
    FillGraphicsTables();
    FillFileTables();
    FillSoundTables();
    FillProgramTables();
    FillDialogTables();
    FillScreenTables();
    FillAppTables();
}
