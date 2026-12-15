# 上游來源

- Zephyr main，commit a6cb704bc2910e9ac1b4f63333d7ce1902487b26
  "drivers: input: add AXS5106L touch controller driver"（作者 Benjamin Cabé；commit 日期 2026-10-29 UTC，原始提交日 2026-09-28）
- 該 commit 之後這個 driver 沒有其他修改（查到的 commit 清單只有這一筆）
- 檔案（raw）：
  - https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/main/drivers/input/input_axs5106l.c
  - https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/main/drivers/input/Kconfig.axs5106l
  - https://raw.githubusercontent.com/zephyrproject-rtos/zephyr/main/dts/bindings/input/chipsourcetek,axs5106l.yaml
  - 官方 shield（參考節點寫法）：boards/shields/seeed_xiao_display_gadgets/seeed_xiao_display_1_47.overlay
- v4.4.0 / v4.4.2 / v4.4-branch 都「沒有」這個 driver（404），所以才需要外掛。
- 原始檔留在 upstream/ 供 diff。
