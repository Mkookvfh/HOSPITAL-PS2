/* HUD, menu and controller input. */
#ifndef UI_H
#define UI_H
#include <tamtypes.h>
#include <gsKit.h>

int ui_menu_open(void);
void ui_input(u32 buttons); /* currently held buttons */
void ui_draw(GSGLOBAL *g);

int ui_build_size(void);
#endif
