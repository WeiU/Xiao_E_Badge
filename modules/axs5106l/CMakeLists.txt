# SPDX-License-Identifier: Apache-2.0
#
# Out-of-tree module: ChipSourceTek AXS5106L touch controller driver
# (backport of upstream Zephyr drivers/input/input_axs5106l.c to NCS v3.4.x / Zephyr 4.4.x)

# =====================================================================
# AXS5106L 外掛模組的建置設定（modules/axs5106l/CMakeLists.txt）
# 用途：這是樹外（out-of-tree）模組，把上游 Zephyr 的 AXS5106L 電容觸控
#       驅動移植到 NCS v3.4.x / Zephyr 4.4.x。
#       當 CONFIG_INPUT_AXS5106L 啟用時，將驅動原始碼編成一個 Zephyr 函式庫。
# 注意：要讓本模組生效，專案的 CMakeLists.txt 必須在 find_package(Zephyr)
#       之前把本模組加入 EXTRA_ZEPHYR_MODULES。
# =====================================================================

if(CONFIG_INPUT_AXS5106L)
  zephyr_library()                                            # 建立本模組的 Zephyr 函式庫
  zephyr_library_sources(drivers/input/input_axs5106l.c)       # 加入 AXS5106L 驅動原始碼
endif()
