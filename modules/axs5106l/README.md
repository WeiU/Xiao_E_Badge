# axs5106l 外掛模組（NCS v3.4.1 / Zephyr 4.4.2）

放進你的專案：  C:\Wii_Tool\NCS\Wii\000.Wii_helloWorld_LVGL147_Xiao\modules\axs5106l\
只需要這些檔案（upstream/、example-app/、build-check/、app-changes/ 不用複製）：
  zephyr/module.yml  CMakeLists.txt  Kconfig
  drivers/input/input_axs5106l.c  drivers/input/Kconfig.axs5106l
  dts/bindings/input/chipsourcetek,axs5106l.yaml

接著照 app-changes/ 裡三個檔案修改你的 CMakeLists.txt、overlay、prj.conf，然後 Pristine Build。
