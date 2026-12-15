#include "main.h"
#include "Screen.h"
#include "Touch_method.h"

/* =====================================================================
 * 多頁畫面（src/Screen.c）
 * 用途：建立 PAGE_COUNT 個獨立的 LVGL 畫面，並讓每一頁都能接收觸控的按下與放開。
 * 注意：pages_create() 目前還沒有在 main.c 被呼叫，所以這些頁面尚未建立，
 *       也不會切換顯示。
 * ===================================================================== */

lv_obj_t *pages[PAGE_COUNT];   /* 存放每一頁畫面物件的陣列，索引 0 ～ PAGE_COUNT-1 */

/* ---------------------------------------------------------------------
 * 函式：pages_create
 * 功能：依序建立 PAGE_COUNT 個畫面。每一頁都設成可點擊、不可捲動，
 *       並把按下（LV_EVENT_PRESSED）與放開（LV_EVENT_RELEASED）交給
 *       on_screen_event 處理。
 * 參數：無
 * 回傳值：無
 * --------------------------------------------------------------------- */
void pages_create(void)
{
    for(int i = 0 ; i < PAGE_COUNT ; i++)
    {
        pages[i] = lv_obj_create(NULL);   /* 建立一個沒有父物件的畫面，之後可用 lv_screen_load 切換過去 */
        lv_obj_add_flag(pages[i] , LV_OBJ_FLAG_CLICKABLE);            /* 讓這一頁可以被點擊 */
	    lv_obj_remove_flag(pages[i] , LV_OBJ_FLAG_SCROLLABLE);        /* 關閉這一頁的捲動 */
	    lv_obj_add_event_cb(pages[i] , on_screen_event , LV_EVENT_PRESSED, NULL);    /* 按下時呼叫 on_screen_event */
	    lv_obj_add_event_cb(pages[i] , on_screen_event , LV_EVENT_RELEASED, NULL);   /* 放開時呼叫 on_screen_event */

    }


}

