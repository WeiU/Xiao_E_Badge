#ifndef __SCREEN_H__
#define __SCREEN_H__

/* =====================================================================
 * 多頁畫面標頭檔（src/Screen.h）
 * 用途：定義頁面數量 PAGE_COUNT、滑動方向 RtoL 與 LtoR，
 *       並宣告 pages_create() 與 show_next_page()。
 * ===================================================================== */
#include "main.h"   /* 引入 LVGL 與 Zephyr 相關標頭檔 */

#define PAGE_COUNT 4   /* 要建立的畫面頁數 */
#define RtoL 0   /* 滑動方向：由右往左，切到下一頁 */
#define LtoR 1   /* 滑動方向：由左往右，切到上一頁 */

void pages_create(void);   /* 建立所有頁面，並顯示第 0 頁 */
void show_next_page(int direction);   /* 依滑動方向切換上一頁或下一頁 */

#endif