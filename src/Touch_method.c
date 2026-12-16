#include "main.h"
#include "Screen.h"   /* 使用 show_next_page()、RtoL、LtoR */
/* =====================================================================
 * 觸控事件（src/Touch_method.c）
 * 用途：處理畫面的按下與放開事件。Screen.c 會把每一頁的
 *       LV_EVENT_PRESSED、LV_EVENT_RELEASED 註冊到 on_screen_event。
 *       按下時記下座標，放開時比較水平位移；達到 SWIPE_MIN 就依方向切換頁面。
 * ===================================================================== */

#define SWIPE_MIN  40     /* 往左滑至少要移動的像素。由左往右滑時也用同一個距離判斷 */


static lv_point_t press_pt;   /* 按下當下的觸控座標，放開時用來計算滑動距離 */
LOG_MODULE_REGISTER(Touch_method , LOG_LEVEL_DBG);   /* 註冊本模組的 Log，名稱為 Touch_method，等級為 DBG */

/* ---------------------------------------------------------------------
 * 函式：on_screen_event
 * 功能：畫面被按下或放開時由 LVGL 呼叫。
 *       按下時記錄座標。放開時比較按下與放開的 x 座標：
 *       由右往左、且水平位移達到 SWIPE_MIN 時，呼叫 show_next_page(RtoL)；
 *       由左往右、且水平位移達到 SWIPE_MIN 時，呼叫 show_next_page(LtoR)。
 *       垂直位移 dy 有計算，但目前沒有用來判斷滑動。
 * 參數：e - LVGL 事件資料，可用 lv_event_get_code(e) 分辨是按下還是放開
 * 回傳值：無
 * --------------------------------------------------------------------- */
void on_screen_event(lv_event_t *e)
{
     lv_indev_t *indev = lv_indev_active();   /* 取得目前觸發這個事件的輸入裝置 */

    if(indev == NULL)   /* 沒有輸入裝置就不處理 */
    {
        return;
    }

    lv_point_t pt;   /* 目前的觸控座標 */
    lv_indev_get_point(indev , &pt);   /* 讀取目前觸控點 */

    if(lv_event_get_code(e) == LV_EVENT_PRESSED){   /* 按下：先記下起點 */
        LOG_INF("press Start");
        press_pt = pt;   /* 保存按下時的座標 */
        return;
    }

    if(lv_event_get_code(e) == LV_EVENT_RELEASED)   /* 放開：比較起點與終點，判斷滑動方向 */
    {

        LOG_INF("press_pt.x = %d , press_pt.y = %d" , press_pt.x , press_pt.y);   /* 印出按下時的座標 */
        LOG_INF("pt.x = %d , py.y = %d ", pt.x , pt.y);   /* 印出放開時的座標 */

        if(press_pt.x > pt.x)   //右往左
        {
            int dx = pt.x - press_pt.x;   /* 水平位移。由右往左時為負值 */
            int dy = pt.y - press_pt.y;   /* 垂直位移，目前沒有用於判斷 */

           if (dx <= -SWIPE_MIN)   /* 向左移動至少 SWIPE_MIN 像素 */
           {
                show_next_page(RtoL);   /* 切到下一頁 */
           }
        }
        else   /* 放開位置在按下位置的右邊，或兩者的 x 相同 */
        {
            int dx = press_pt.x - pt.x;   /* 水平位移。由左往右時為負值 */
            int dy = press_pt.y - pt.y;   /* 垂直位移，目前沒有用於判斷 */
            if (dx <= -SWIPE_MIN)   /* 向右移動至少 SWIPE_MIN 像素 */
            {
                 show_next_page(LtoR);   /* 切到上一頁 */
            }

        }




    }


}
