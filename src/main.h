#ifndef __MAIN_H__
#define __MAIN_H__

/* =====================================================================
 * 主程式標頭檔（src/main.h）
 * 用途：集中引入 main.c 需要的標頭檔，並防止重複引入。
 * ===================================================================== */

#include <stdio.h>                    /* 標準輸入輸出（snprintf） */
#include <zephyr/kernel.h>            /* Zephyr 核心（k_msleep 等） */
#include <zephyr/device.h>            /* 裝置 API（device_is_ready、DEVICE_DT_GET） */
#include <zephyr/devicetree.h>        /* 設備樹巨集（DT_NODELABEL、DT_CHOSEN） */
#include <zephyr/drivers/display.h>   /* 顯示器驅動 API（display_blanking_off） */
#include <zephyr/drivers/gpio.h>      /* GPIO 驅動 API（背光控制） */
#include <zephyr/drivers/i2c.h>       /* I2C 驅動 API（i2c_read） */
#include <zephyr/logging/log.h>       /* Zephyr 日誌系統 */
#include <lvgl.h>                     /* LVGL 圖形庫 */


#endif /* __MAIN_H__ */