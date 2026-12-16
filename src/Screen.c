#include "main.h"
#include "Screen.h"
#include "Touch_method.h"

/* =====================================================================
 * 多頁畫面（src/Screen.c）
 * 用途：建立 PAGE_COUNT 個獨立的 LVGL 畫面，每一頁中央顯示「Page N」，
 *       並讓每一頁都能接收觸控的按下與放開。建立完成後載入第 0 頁。
 *       show_next_page() 依滑動方向切換下一頁或上一頁，超出範圍時繞回另一端。
 * ===================================================================== */

LOG_MODULE_REGISTER(Screen , LOG_LEVEL_DBG);   /* 註冊本模組的 Log，名稱為 Screen，等級為 DBG */

static lv_obj_t *pages[PAGE_COUNT];   /* 存放每一頁畫面物件的陣列，索引 0 ～ PAGE_COUNT-1 */
int page_index = 0;   /* 目前顯示的頁面索引，從 0 開始 */


/* ---------------------------------------------------------------------
 * 函式：pages_create
 * 功能：依序建立 PAGE_COUNT 個畫面。每一頁都設成可點擊、不可捲動，
 *       並把按下（LV_EVENT_PRESSED）與放開（LV_EVENT_RELEASED）交給
 *       on_screen_event 處理。每一頁中央放上「Page N」文字，N 從 1 開始。
 *       全部建立後，從第 0 頁開始顯示。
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
        
        lv_obj_t *label = lv_label_create(pages[i]);   /* 在這一頁建立文字標籤 */
        lv_label_set_text_fmt(label, "Page %d" , i +1);   /* 顯示頁碼，從 1 開始，所以用 i + 1 */
        lv_obj_set_style_text_font(label, &lv_font_montserrat_20 , 0);   /* 字型用 Montserrat 20，最後的 0 表示套用在預設狀態 */
        lv_obj_center(label);   /* 把標籤放到這一頁的中央 */
    }

    page_index = 0;   /* 從第 0 頁開始 */
    lv_screen_load(pages[page_index]);   /* 載入並顯示第 0 頁 */

}

/* ---------------------------------------------------------------------
 * 函式：show_next_page
 * 功能：依滑動方向切換畫面。
 *       direction 等於 RtoL 時切到下一頁，最後一頁之後回到第 0 頁。
 *       其他值（目前呼叫端會傳入 LtoR）時切到上一頁，第 0 頁之前回到最後一頁。
 * 參數：direction - 滑動方向。RtoL 表示由右往左，LtoR 表示由左往右
 * 回傳值：無
 * --------------------------------------------------------------------- */
void show_next_page(int direction)
{
    if(direction == RtoL)   /* 由右往左滑：切到下一頁 */
    {
        LOG_INF("page_index = %d" , page_index );   /* 印出切換前的頁面索引 */
        page_index = (page_index + 1) % PAGE_COUNT;   /* 最後一頁之後回到第 0 頁 */
	    lv_screen_load(pages[page_index]);   /* 載入切換後的頁面 */
    }
    else   /* 由左往右滑：切到上一頁。第 0 頁再往前會回到最後一頁 */
    {
        LOG_INF("page_index = %d" , page_index );   /* 印出切換前的頁面索引 */
        page_index = (page_index + PAGE_COUNT - 1) % PAGE_COUNT;;   /* 最後一頁之後回到第 0 頁 */
	    lv_screen_load(pages[page_index]);   /* 載入切換後的頁面 */

    }

}

