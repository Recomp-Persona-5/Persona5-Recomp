#pragma once
struct rsx_overlay_frame;
extern int g_p5_hud;                             /* the FPS and pipeline counter is shown (F3, or the menu) */
void p5_menu_draw(const rsx_overlay_frame* f);   /* menu.cpp */
bool p5_menu_french(void);
bool p5_focused(void);                           /* the window in front is ours */
