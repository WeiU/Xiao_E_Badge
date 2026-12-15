#ifndef __TOUCH_METHOD_H__
#define __TOUCH_METHOD_H__

/* =====================================================================
 * 觸控事件標頭檔（src/Touch_method.h）
 * 用途：宣告 on_screen_event()，讓 main.c 與 Screen.c 可以註冊這個回呼。
 * ===================================================================== */

void on_screen_event(lv_event_t *e);   /* 畫面按下或放開時的事件回呼 */

#endif