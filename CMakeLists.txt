# SPDX-License-Identifier: Apache-2.0

# =====================================================================
# 專案建置設定檔（CMakeLists.txt）
# 用途：設定 nRF Connect SDK / Zephyr 專案的建置方式。
# 本專案（000.Wii_helloWorld_LVGL147_Xiao_r）使用 Seeed XIAO nRF52840，
# 並套用 Zephyr 內建的 seeed_xiao_round_display shield（圓形螢幕擴充板），
# 用 LVGL 在螢幕上顯示按鈕與點擊次數。
# 注意：本資料夾雖附有 modules/axs5106l 觸控驅動模組，但這裡沒有用
#       EXTRA_ZEPHYR_MODULES 把它加進建置，所以該模組目前不會被編譯。
# =====================================================================

cmake_minimum_required(VERSION 3.20.0)

# 指定 shield 為 seeed_xiao_round_display：會自動套用該 shield 的設備樹 overlay，
# 其中定義了 GC9A01 螢幕（zephyr,display）與 CHSC6X 觸控（zephyr,touch）
set(SHIELD seeed_xiao_round_display)
# 載入 Zephyr 建置系統（必須放在 project() 之前）
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(hello_world)

# 將應用程式原始碼加入編譯：src/main.c、觸控事件處理 src/Touch_method.c、多頁畫面 src/Screen.c
target_sources(app PRIVATE src/main.c
                           src/Touch_method.c
                           src/Screen.c)

