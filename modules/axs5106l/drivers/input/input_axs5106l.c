/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 * 透過zephyr官方的 github 下載
 * https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/input/input_axs5106l.c 
 */

/* =====================================================================
 * AXS5106L 電容觸控控制器驅動（modules/axs5106l/drivers/input/input_axs5106l.c）
 * 用途：透過 I2C 讀取 ChipSourceTek AXS5106L 的觸控資料，並以 Zephyr
 *       輸入子系統回報觸控座標（X、Y）與按下／放開事件，供 LVGL 使用。
 * 運作方式：
 *   - 初始化時重置觸控晶片（若有 reset-gpios），並設定中斷腳。
 *   - 中斷腳觸發時，排程一個延遲工作（k_work_delayable）去讀取觸控資料。
 *   - 觸控持續期間以 CONFIG_INPUT_AXS5106L_PERIOD_MS 為週期重複讀取，
 *     直到放開為止；沒有中斷腳時則一直週期性讀取。
 * 注意：這是外部來源的驅動，本檔只加上註解，不修改任何程式邏輯。
 * ===================================================================== */

#define DT_DRV_COMPAT chipsourcetek_axs5106l   /* 對應設備樹 compatible "chipsourcetek,axs5106l" */

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/input/input.h>
#include <zephyr/input/input_touch.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(axs5106l, CONFIG_INPUT_LOG_LEVEL);   /* 註冊本驅動的 Log */

/*
 * The touch report starts at register 0x01: gesture, number of touch points,
 * then 6 bytes per touch point starting with the big endian X and Y positions.
 */
/* 觸控報告從暫存器 0x01 開始：先是手勢、觸控點數量，
 * 之後每個觸控點佔 6 個位元組，開頭是大端序（big endian）的 X、Y 座標。 */
#define AXS5106L_REG_TOUCH_DATA 0x01U          /* 觸控資料起始暫存器位址 */
#define AXS5106L_REPORT_LEN     14U            /* 一次讀取的報告長度（位元組） */
#define AXS5106L_COUNT_POS      1U             /* 報告中「觸控點數量」所在的索引 */
#define AXS5106L_X_POS          2U             /* 報告中 X 座標高位元組的索引 */
#define AXS5106L_Y_POS          4U             /* 報告中 Y 座標高位元組的索引 */
#define AXS5106L_COUNT_MASK     GENMASK(3, 0)  /* 觸控點數量只取低 4 位元 */
#define AXS5106L_POS_MASK       GENMASK(11, 0) /* 座標只取低 12 位元 */

/* Minimum delay between the register address write and the data read */
#define AXS5106L_READ_DELAY_US 50U             /* 寫入暫存器位址後、讀取資料前的最短等待時間（微秒） */

/* Reset timings from the vendor reference code */
/* 以下重置時間取自廠商參考程式 */
#define AXS5106L_RESET_ASSERT_MS 200           /* 重置腳保持有效的時間（毫秒） */
#define AXS5106L_RESET_DELAY_MS  300           /* 重置後等待晶片就緒才第一次讀取的時間（毫秒） */

/* 驅動設定（唯讀，來自設備樹） */
struct axs5106l_config {
	struct input_touchscreen_common_config common; /* 觸控共用設定（screen-width、inverted-x 等），必須放在第一個 */
	struct i2c_dt_spec i2c;                        /* I2C 匯流排與裝置位址 */
	struct gpio_dt_spec int_gpio;                  /* 中斷腳 irq-gpios（可省略） */
	struct gpio_dt_spec reset_gpio;                /* 重置腳 reset-gpios（可省略） */
};

INPUT_TOUCH_STRUCT_CHECK(struct axs5106l_config);   /* 確認 common 位於結構開頭，供觸控共用程式使用 */

/* 驅動執行期資料（可讀寫） */
struct axs5106l_data {
	const struct device *dev;          /* 指向本驅動的裝置實例 */
	struct k_work_delayable work;      /* 讀取觸控資料的延遲工作 */
	struct gpio_callback int_gpio_cb;  /* 中斷腳的 GPIO 回呼 */
	bool pressed;                      /* 目前是否回報為「按下」狀態 */
	bool read_failed;                  /* 上一次讀取是否失敗（用來避免重複印錯誤） */
};

/* ---------------------------------------------------------------------
 * 函式：axs5106l_read_report
 * 功能：從觸控晶片讀取一份觸控報告。先寫入起始暫存器位址，等待一小段時間，
 *       再讀回 AXS5106L_REPORT_LEN 個位元組。
 * 參數：dev - 驅動裝置實例
 *       buf - 存放讀回資料的緩衝區，長度需至少 AXS5106L_REPORT_LEN
 * 回傳值：成功回傳 0；I2C 傳輸失敗回傳負的錯誤碼
 * --------------------------------------------------------------------- */
static int axs5106l_read_report(const struct device *dev, uint8_t *buf)
{
	const struct axs5106l_config *config = dev->config;
	uint8_t reg = AXS5106L_REG_TOUCH_DATA;
	int ret;

	/*
	 * The controller does not support repeated start conditions: the register
	 * address is written in its own transfer, followed by a short delay.
	 */
	/* 此控制器不支援重複起始（repeated start）：暫存器位址要獨立寫入一次，
	 * 之後再等待一小段時間才讀取。 */
	ret = i2c_write_dt(&config->i2c, &reg, sizeof(reg));
	if (ret < 0) {
		return ret;
	}

	k_busy_wait(AXS5106L_READ_DELAY_US);

	return i2c_read_dt(&config->i2c, buf, AXS5106L_REPORT_LEN);
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_report_release
 * 功能：若目前處於按下狀態，就回報觸控放開事件（INPUT_BTN_TOUCH = 0），
 *       並清除 pressed 旗標；已經是放開狀態則不做任何事。
 * 參數：dev - 驅動裝置實例
 * 回傳值：無
 * --------------------------------------------------------------------- */
static void axs5106l_report_release(const struct device *dev)
{
	struct axs5106l_data *data = dev->data;

	if (data->pressed) {
		input_report_key(dev, INPUT_BTN_TOUCH, 0, true, K_FOREVER);
		data->pressed = false;
	}
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_process
 * 功能：讀取一份觸控報告並處理：
 *       - 讀取失敗：只在連續失敗的第一次印錯誤，並回報放開，避免一直停在按下狀態
 *       - 觸控點數量為 0：回報放開
 *       - 有觸控點：取出第一點的 X、Y 座標，回報座標與按下事件
 * 參數：dev - 驅動裝置實例
 * 回傳值：成功回傳 0；讀取失敗回傳負的錯誤碼
 * --------------------------------------------------------------------- */
static int axs5106l_process(const struct device *dev)
{
	struct axs5106l_data *data = dev->data;
	uint8_t buf[AXS5106L_REPORT_LEN];
	uint16_t x;
	uint16_t y;
	int ret;

	ret = axs5106l_read_report(dev, buf);
	if (ret < 0) {
		/*
		 * Only log the first of consecutive failures, as the read may be
		 * retried every period.
		 */
		/* 連續失敗時只記錄第一次，因為每個週期都可能重試讀取 */
		if (!data->read_failed) {
			LOG_ERR("Could not read touch data: %d", ret);
			data->read_failed = true;
		}

		/* Do not leave the panel reported as touched */
		/* 不要讓面板一直維持在「被觸控」的回報狀態 */
		axs5106l_report_release(dev);

		return ret;
	}

	data->read_failed = false;

	/* 觸控點數量為 0，表示手指已離開 */
	if (FIELD_GET(AXS5106L_COUNT_MASK, buf[AXS5106L_COUNT_POS]) == 0U) {
		axs5106l_report_release(dev);

		return 0;
	}

	/* 取出大端序的 X、Y 座標，並只保留低 12 位元 */
	x = sys_get_be16(&buf[AXS5106L_X_POS]) & AXS5106L_POS_MASK;
	y = sys_get_be16(&buf[AXS5106L_Y_POS]) & AXS5106L_POS_MASK;

	LOG_DBG("x: %u, y: %u", x, y);

	/* 回報觸控座標（會依設備樹設定做反轉／交換），接著回報按下，sync = true 表示一組事件結束 */
	input_touchscreen_report_pos(dev, x, y, K_FOREVER);
	input_report_key(dev, INPUT_BTN_TOUCH, 1, true, K_FOREVER);
	data->pressed = true;

	return 0;
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_work_handler
 * 功能：延遲工作的處理函式。呼叫 axs5106l_process() 讀取並回報觸控狀態，
 *       若仍在按下、沒有中斷腳、或中斷腳仍為有效電位，就在
 *       CONFIG_INPUT_AXS5106L_PERIOD_MS 毫秒後再次排程自己。
 * 參數：work - 觸發此處理函式的工作項目
 * 回傳值：無
 * --------------------------------------------------------------------- */
static void axs5106l_work_handler(struct k_work *work)
{
	struct k_work_delayable *dwork = k_work_delayable_from_work(work);
	struct axs5106l_data *data = CONTAINER_OF(dwork, struct axs5106l_data, work);
	const struct axs5106l_config *config = data->dev->config;

	(void)axs5106l_process(data->dev);

	/*
	 * Keep reading the touch data while the panel is touched, so that movement
	 * and release are reported, and while the interrupt line stays asserted, as
	 * the controller only releases it once the touch data has been read. Read
	 * it all the time without an interrupt GPIO.
	 */
	/* 面板仍被觸控時持續讀取，才能回報移動與放開；
	 * 中斷腳仍維持有效時也要繼續讀，因為控制器要等觸控資料被讀走才會釋放中斷腳。
	 * 若沒有設定中斷 GPIO，則一直持續讀取。 */
	if (data->pressed || (config->int_gpio.port == NULL) ||
	    (gpio_pin_get_dt(&config->int_gpio) > 0)) {
		k_work_reschedule(&data->work, K_MSEC(CONFIG_INPUT_AXS5106L_PERIOD_MS));
	}
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_isr_handler
 * 功能：中斷腳的 GPIO 中斷回呼。中斷觸發時立即排程讀取觸控資料的工作。
 * 參數：port - 觸發中斷的 GPIO 埠（未使用）
 *       cb   - 觸發的 GPIO 回呼結構，用來找回對應的驅動資料
 *       pins - 觸發中斷的腳位遮罩（未使用）
 * 回傳值：無
 * --------------------------------------------------------------------- */
static void axs5106l_isr_handler(const struct device *port, struct gpio_callback *cb, uint32_t pins)
{
	struct axs5106l_data *data = CONTAINER_OF(cb, struct axs5106l_data, int_gpio_cb);

	ARG_UNUSED(port);
	ARG_UNUSED(pins);

	k_work_reschedule(&data->work, K_NO_WAIT);
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_reset
 * 功能：若設備樹有設定 reset-gpios，就將重置腳拉到有效電位
 *       AXS5106L_RESET_ASSERT_MS 毫秒後再釋放，以重置觸控晶片。
 *       沒有設定重置腳時直接返回。
 * 參數：dev - 驅動裝置實例
 * 回傳值：成功或沒有重置腳時回傳 0；GPIO 未就緒回傳 -ENODEV；
 *         GPIO 設定失敗回傳負的錯誤碼
 * --------------------------------------------------------------------- */
static int axs5106l_reset(const struct device *dev)
{
	const struct axs5106l_config *config = dev->config;
	int ret;

	if (config->reset_gpio.port == NULL) {
		return 0;
	}

	if (!gpio_is_ready_dt(&config->reset_gpio)) {
		LOG_ERR_DEVICE_NOT_READY(config->reset_gpio.port);
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&config->reset_gpio, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		LOG_ERR("Could not configure reset GPIO: %d", ret);
		return ret;
	}

	k_msleep(AXS5106L_RESET_ASSERT_MS);

	ret = gpio_pin_set_dt(&config->reset_gpio, 0);
	if (ret < 0) {
		LOG_ERR("Could not release reset: %d", ret);
		return ret;
	}

	return 0;
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_init_interrupt
 * 功能：將中斷腳設為輸入，註冊 GPIO 回呼，並設定在轉為有效電位的邊緣觸發中斷。
 * 參數：dev - 驅動裝置實例
 * 回傳值：成功回傳 0；GPIO 未就緒回傳 -ENODEV；設定失敗回傳負的錯誤碼
 * --------------------------------------------------------------------- */
static int axs5106l_init_interrupt(const struct device *dev)
{
	const struct axs5106l_config *config = dev->config;
	struct axs5106l_data *data = dev->data;
	int ret;

	if (!gpio_is_ready_dt(&config->int_gpio)) {
		LOG_ERR_DEVICE_NOT_READY(config->int_gpio.port);
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&config->int_gpio, GPIO_INPUT);
	if (ret < 0) {
		LOG_ERR("Could not configure interrupt GPIO: %d", ret);
		return ret;
	}

	gpio_init_callback(&data->int_gpio_cb, axs5106l_isr_handler, BIT(config->int_gpio.pin));

	ret = gpio_add_callback_dt(&config->int_gpio, &data->int_gpio_cb);
	if (ret < 0) {
		LOG_ERR("Could not add interrupt GPIO callback: %d", ret);
		return ret;
	}

	ret = gpio_pin_interrupt_configure_dt(&config->int_gpio, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) {
		LOG_ERR("Could not configure interrupt GPIO interrupt: %d", ret);
		return ret;
	}

	return 0;
}

/* ---------------------------------------------------------------------
 * 函式：axs5106l_init
 * 功能：驅動初始化（由 Zephyr 在開機時呼叫）。確認 I2C 匯流排就緒、
 *       初始化延遲工作、重置觸控晶片、設定中斷腳（若有），
 *       最後在 AXS5106L_RESET_DELAY_MS 毫秒後排程第一次讀取。
 * 參數：dev - 驅動裝置實例
 * 回傳值：成功回傳 0；I2C 未就緒回傳 -ENODEV；重置或中斷設定失敗回傳負的錯誤碼
 * --------------------------------------------------------------------- */
static int axs5106l_init(const struct device *dev)
{
	const struct axs5106l_config *config = dev->config;
	struct axs5106l_data *data = dev->data;
	int ret;

	if (!i2c_is_ready_dt(&config->i2c)) {
		LOG_ERR_DEVICE_NOT_READY(config->i2c.bus);
		return -ENODEV;
	}

	data->dev = dev;
	k_work_init_delayable(&data->work, axs5106l_work_handler);

	ret = axs5106l_reset(dev);
	if (ret < 0) {
		return ret;
	}

	if (config->int_gpio.port != NULL) {
		ret = axs5106l_init_interrupt(dev);
		if (ret < 0) {
			return ret;
		}
	}

	/*
	 * Read the touch data once the controller is ready after its reset. This
	 * also releases the interrupt line if it was asserted before the interrupt
	 * was enabled, for example when the controller was reset by the display.
	 */
	/* 等控制器在重置後就緒，再讀一次觸控資料。
	 * 若中斷腳在中斷啟用前就已經有效（例如控制器被螢幕一起重置），
	 * 這次讀取也會讓中斷腳被釋放。 */
	k_work_reschedule(&data->work, K_MSEC(AXS5106L_RESET_DELAY_MS));

	return 0;
}

/* 為設備樹中每一個狀態為 okay 的 AXS5106L 節點產生設定、資料與裝置實例 */
#define AXS5106L_DEFINE(inst)                                                                      \
	static const struct axs5106l_config axs5106l_config_##inst = {                             \
		.common = INPUT_TOUCH_DT_INST_COMMON_CONFIG_INIT(inst),                            \
		.i2c = I2C_DT_SPEC_INST_GET(inst),                                                 \
		.int_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, irq_gpios, {0}),                        \
		.reset_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, reset_gpios, {0}),                    \
	};                                                                                         \
	static struct axs5106l_data axs5106l_data_##inst;                                          \
	DEVICE_DT_INST_DEFINE(inst, axs5106l_init, NULL, &axs5106l_data_##inst,                    \
			      &axs5106l_config_##inst, POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY,    \
			      NULL);

DT_INST_FOREACH_STATUS_OKAY(AXS5106L_DEFINE)
