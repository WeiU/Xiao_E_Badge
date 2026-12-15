/*
 * Copyright (c) 2012-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/* =====================================================================
 * 主程式（src/main.c）
 * 用途：在 Seeed XIAO nRF52840 搭配螢幕上，用 LVGL 顯示一個「Click me!」
 *       按鈕與點擊次數「Taps: N」。
 * 流程：
 *   1. 確認顯示器裝置就緒
 *   2. 將背光腳位（overlay 中的 backlight0）設為輸出並點亮
 *   3. 掃描 I2C 匯流排，把找到的裝置位址印到 Log
 *   4. 建立按鈕與文字標籤，按鈕被點擊時累加次數
 *      （目前按鈕的點擊回呼已移除；改在整個畫面上註冊按下與放開事件）
 *   5. 關閉顯示器 blanking，進入迴圈持續處理 LVGL 計時器
 * ===================================================================== */

#include "main.h"
#include "Touch_method.h"   /* 宣告 on_screen_event()：畫面按下與放開事件的回呼 */

LOG_MODULE_REGISTER(app , LOG_LEVEL_DBG);   /* 註冊本模組的 Log，等級為 DBG */

/* 依 LVGL 版本選擇 API 名稱：v9 用 lv_screen_active / lv_button_create，
 * v8 用 lv_scr_act / lv_btn_create */
#if LVGL_VERSION_MAJOR >= 9
#define SCREEN()   lv_screen_active()
#define BTN_CREATE(p)  lv_button_create(p)
#else
#define SCREEN()   lv_scr_act()
#define BTN_CREATE(p)  lv_btn_create(p)
#endif

/* 背光 GPIO：取自設備樹中標籤為 backlight0 的節點（定義於 overlay） */
static const struct gpio_dt_spec bl = GPIO_DT_SPEC_GET(DT_NODELABEL(backlight0), gpios);
/* I2C 匯流排：設備樹中標籤為 i2c1 的節點（XIAO 的 I2C，觸控晶片接在這條匯流排上） */
static const struct device *i2c = DEVICE_DT_GET(DT_NODELABEL(i2c1));

static lv_obj_t *tap_label;   /* 顯示點擊次數的文字標籤 */
static unsigned int taps;     /* 按鈕被點擊的累計次數 */

/* ---------------------------------------------------------------------
 * 函式：i2c_scan
 * 功能：掃描 I2C 匯流排上 0x08～0x77 的位址，對每個位址嘗試讀取 1 個位元組，
 *       有回應（回傳 0）就用 LOG_INF 印出該位址，可用來確認觸控晶片是否存在。
 * 參數：無
 * 回傳值：無（I2C 裝置未就緒時印出錯誤並直接返回）
 * --------------------------------------------------------------------- */
void i2c_scan(void)
{
	if(!device_is_ready(i2c)) {
		LOG_ERR("I2C device not ready");
		return;
	}
	for(uint8_t addr = 0x08 ; addr < 0x78; addr++) {
		uint8_t dummy;
		if (i2c_read(i2c, &dummy, 1, addr) == 0) {
			LOG_INF("found device at 0x%02x", addr);
		}
	}
	LOG_INF("scan done");
}


/* ---------------------------------------------------------------------
 * 函式：main
 * 功能：程式進入點。初始化顯示器與背光、掃描 I2C、建立 LVGL 畫面，
 *       之後在迴圈中持續呼叫 lv_timer_handler() 處理 LVGL 的畫面更新與觸控輸入。
 * 參數：無
 * 回傳值：正常情況不會返回；顯示器或背光未就緒時回傳 -ENODEV
 * --------------------------------------------------------------------- */
int main(void)
{
	/* 取得 chosen 節點 zephyr,display 指定的顯示器 */
	const struct device *disp = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
	if (!device_is_ready(disp)) {
		LOG_ERR("Display device not ready");
		return -ENODEV;
	}	
    
	/* 設定背光腳位為輸出，並設為有效電位（點亮背光） */
	if(gpio_is_ready_dt(&bl)){
		gpio_pin_configure_dt(&bl, GPIO_OUTPUT_ACTIVE);
	}
	else{
		LOG_ERR("Backlight device not ready");
		return -ENODEV;
	}

	i2c_scan();   /* 掃描 I2C 裝置並印出位址 */
 
    /* 取得目前的作用中畫面，準備讓整個畫面接收觸控事件 */
    lv_obj_t *scr = SCREEN();
	lv_obj_add_flag(scr , LV_OBJ_FLAG_CLICKABLE);              /* 讓畫面可以被點擊，才能收到按下事件 */
	lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);           /* 關閉畫面捲動，避免滑動被當成捲動 */
	lv_obj_add_event_cb(scr , on_screen_event , LV_EVENT_PRESSED, NULL);    /* 手指按下時呼叫 on_screen_event */
	lv_obj_add_event_cb(scr , on_screen_event , LV_EVENT_RELEASED, NULL);   /* 手指放開時呼叫 on_screen_event */

		/* 在目前畫面中央偏上建立按鈕，並註冊點擊事件回呼 */
	lv_obj_t *btn = BTN_CREATE(SCREEN());
	lv_obj_align(btn, LV_ALIGN_CENTER, 0, -20);
	/* 原本註冊在按鈕上的點擊回呼 on_click 已移除，按鈕目前不會累加 Taps */

		/* 在按鈕內建立文字「Click me!」 */
	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, "Click me!");

	/* 在畫面中央偏下建立顯示點擊次數的標籤 */
	tap_label = lv_label_create(SCREEN());
	lv_label_set_text(tap_label, "Taps: 0");
	lv_obj_align(tap_label, LV_ALIGN_CENTER, 0, 40);


	lv_timer_handler();            /* 先處理一次 LVGL，把畫面畫出來 */
	display_blanking_off(disp);    /* 關閉顯示器的 blanking（讓畫面顯示出來） */

	/* 主迴圈：持續處理 LVGL 計時器，並依它建議的等待時間休眠（限制在 5～30 毫秒） */
	while(1){
        uint32_t wait = lv_timer_handler();
		 
		k_msleep(wait <5 ? 5 : (wait >30 ? 30 : wait));
	}

}
