SET(SOURCES screens/ui_Kemper_Player_Display.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c)

add_library(ui ${SOURCES})
