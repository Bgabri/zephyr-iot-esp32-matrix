#include "qmi.hpp"

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "error.h"

// LOG_MODULE_REGISTER(qmi_test, LOG_LEVEL_DBG);
LOG_MODULE_REGISTER(qmi_test);
namespace QMI8658_REG {
    // @brief  registers default value
    static constexpr uint8_t WHOAMI_DEFAULT = 0x05;
    static constexpr uint8_t STATUS_DEFAULT = 0x03;
    static constexpr uint8_t RESET_DEFAULT = 0xB0;


    // General Purpose Registers
    static constexpr uint8_t WHOAMI = 0x00;
    static constexpr uint8_t REVISION = 0x01;


    // Setup and Control Registers
    static constexpr uint8_t CTRL1 = 0x02;
    static constexpr uint8_t CTRL2 = 0x03;
    static constexpr uint8_t CTRL3 = 0x04;
    // Reserved
    static constexpr uint8_t CTRL5 = 0x06;
    // Reserved
    static constexpr uint8_t CTRL7 = 0x08;
    static constexpr uint8_t CTRL8 = 0x09;
    static constexpr uint8_t CTRL9 = 0x0A;

    // Host Controlled Calibration Registers (See CTRL9, Usage is Optional)
    static constexpr uint8_t CAL1_L = 0x0B;
    static constexpr uint8_t CAL1_H = 0x0C;
    static constexpr uint8_t CAL2_L = 0x0D;
    static constexpr uint8_t CAL2_H = 0x0E;
    static constexpr uint8_t CAL3_L = 0x0F;
    static constexpr uint8_t CAL3_H = 0x10;
    static constexpr uint8_t CAL4_L = 0x11;
    static constexpr uint8_t CAL4_H = 0x12;

    // FIFO Registers
    static constexpr uint8_t FIFO_WTM_TH = 0x13;
    static constexpr uint8_t FIFO_CTRL = 0x14;
    static constexpr uint8_t FIFO_COUNT = 0x15;
    static constexpr uint8_t FIFO_STATUS = 0x16;
    static constexpr uint8_t FIFO_DATA = 0x17;

    // Status Registers
    static constexpr uint8_t STATUS_INT = 0x2D;
    static constexpr uint8_t STATUS0 = 0x2E;
    static constexpr uint8_t STATUS1 = 0x2F;

    // Timestamp Register
    static constexpr uint8_t TIMESTAMP_L = 0x30;
    static constexpr uint8_t TIMESTAMP_M = 0x31;
    static constexpr uint8_t TIMESTAMP_H = 0x32;

    // Data Output Registers (16 bits 2’s Complement Except COD Sensor Data)
    static constexpr uint8_t TEMPERATURE_L = 0x33;
    static constexpr uint8_t TEMPERATURE_H = 0x34;
    static constexpr uint8_t AX_L = 0x35;
    static constexpr uint8_t AX_H = 0x36;
    static constexpr uint8_t AY_L = 0x37;
    static constexpr uint8_t AY_H = 0x38;
    static constexpr uint8_t AZ_L = 0x39;
    static constexpr uint8_t AZ_H = 0x3A;
    static constexpr uint8_t GX_L = 0x3B;
    static constexpr uint8_t GX_H = 0x3C;
    static constexpr uint8_t GY_L = 0x3D;
    static constexpr uint8_t GY_H = 0x3E;
    static constexpr uint8_t GZ_L = 0x3F;
    static constexpr uint8_t GZ_H = 0x40;

    // COD Indication and General Purpose Registers

    // Calibration-On-Demand status register
    static constexpr uint8_t COD_STATUS = 0x46;
    static constexpr uint8_t DQW_L = 0x49;
    static constexpr uint8_t DQW_H = 0x4A;
    static constexpr uint8_t DQX_L = 0x4B;
    static constexpr uint8_t DQX_H = 0x4C;

    static constexpr uint8_t DQY_L = 0x4D;
    static constexpr uint8_t DQY_H = 0x4E;
    static constexpr uint8_t DQZ_L = 0x4F;
    static constexpr uint8_t DQZ_H = 0x50;

    static constexpr uint8_t DVX_L = 0x51;
    static constexpr uint8_t DVX_H = 0x52;
    static constexpr uint8_t DVY_L = 0x53;
    static constexpr uint8_t DVY_H = 0x54;
    static constexpr uint8_t DVZ_L = 0x55;
    static constexpr uint8_t DVZ_H = 0x56;

    // Activity Detection Output Registers
    static constexpr uint8_t TAP_STATUS = 0x59;
    static constexpr uint8_t STEP_CNT_LOW = 0x5A;
    static constexpr uint8_t STEP_CNT_MID = 0x5B;
    static constexpr uint8_t STEP_CNT_HIGH = 0x5C;
    static constexpr uint8_t RESET = 0x60;

    // Reset Register
    static constexpr uint8_t RST_RESULT = 0x4D;
    static constexpr uint8_t RST_RESULT_VAL = 0x80;

    static constexpr uint8_t STATUS0_ACCEL_AVAIL = 0x01;
    static constexpr uint8_t STATUS0_GYRO_AVAIL = 0x02;
    static constexpr uint8_t QMI8658_ACCEL_LPF_MASK = 0xF9;
    static constexpr uint8_t QMI8658_GYRO_LPF_MASK = 0x9F;

    static constexpr uint8_t QMI8658_ACCEL_EN_MASK = 0x01;
    static constexpr uint8_t QMI8658_GYRO_EN_MASK = 0x02;
    static constexpr uint8_t QMI8658_ACCEL_GYRO_EN_MASK = 0x03;


    static constexpr uint8_t QMI8658_FIFO_MAP_INT1 = 0x04;    // ctrl1
}

static const struct device* i2c_dev = DEVICE_DT_GET(DT_ALIAS(qmi6858));

bool read_register(uint8_t reg, uint8_t* buf, size_t len) {
    int ret = i2c_write_read(i2c_dev, QMI8658_L_SLAVE_ADDRESS, &reg, 1, buf, len);
    LOG_DBG("Read reg 0x%02X, len %d, ret; (%d) %s", reg, len, ret, get_error_msg(ret));

    LOG_HEXDUMP_DBG(buf, len, "Data:");
    return ret == 0;
}

bool read_register_val(uint8_t reg, uint8_t* val) {
    return read_register(reg, val, 1);
}

bool write_register(uint8_t reg, uint8_t* buf, size_t len) {
    uint8_t data[1 + len];
    data[0] = reg;
    memcpy(&data[1], buf, len);
    int ret = i2c_write(i2c_dev, data, 1 + len, QMI8658_L_SLAVE_ADDRESS);
    return ret == 0;
}

bool write_register_val(uint8_t reg, uint8_t val) {
    return write_register(reg, &val, 1);
}

bool write_nor(uint8_t reg, uint8_t norV, uint8_t orV) {
    uint8_t current;
    if (!read_register_val(reg, &current)) return false;
    current &= norV;
    current |= orV;
    return write_register_val(reg, current);
}

bool set_register_bit(uint8_t reg, uint8_t bit) {
    uint8_t current;
    if (!read_register_val(reg, &current)) return false;
    current |= (1 << bit);
    return write_register_val(reg, current);
}

bool qmi_read_acc(float& ax, float& ay, float& az) {
    uint8_t status_int = 0;
    read_register_val(QMI8658_REG_STATUS0, &status_int);
    if (status_int & 0x01 == 0) {
        return false;
    }

    uint8_t raw[12];
    bool ret = read_register(QMI8658_REG_AX_L, raw, 12);
    if (!ret) {
        LOG_ERR("Failed to read sensor data");
        return false;
    }

    int16_t raw_ax = (int16_t)((raw[1] << 8) | raw[0]);
    int16_t raw_ay = (int16_t)((raw[3] << 8) | raw[2]);
    int16_t raw_az = (int16_t)((raw[5] << 8) | raw[4]);

    ax = (float)raw_ax / 8192.0f;
    ay = (float)raw_ay / 8192.0f;
    az = (float)raw_az / 8192.0f;

    return true;
}

bool qmi_read_temp_c(float& temp_c) {
    uint8_t temp_raw[2];
    bool ret = read_register(QMI8658_REG_TEMPERATURE_L, temp_raw, 2);
    if (!ret) {
        LOG_ERR("Failed to read temperature data");
        return false;
    }

    temp_c = (float)temp_raw[1] + ((float)temp_raw[0] / 256.0);

    return true;
}

bool qmi_reset() {
    if (!write_register_val(QMI8658_REG_CTRL3, QMI8658_REG_RESET_DEFAULT)) {
        LOG_ERR("Failed to write reset command");
        return false;
    }

    uint8_t reset_val = 0;
    for (int i = 0; i < 10; i++) {
        read_register_val(QMI8658_REG_RST_RESULT, &reset_val);
        if (reset_val == QMI8658_REG_RST_RESULT_VAL) {
            set_register_bit(QMI8658_REG_CTRL1, 6);
            return true;
        }
        k_msleep(100);
    }

    return false;
}

bool qmi_init() {
    // init
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("I2C device not ready");
        return false;
    }

    if (!qmi_reset()) {
        LOG_ERR("Failed to reset QMI8658");
        return false;
    }
    uint8_t who_am_i = 0;
    if (!read_register_val(QMI8658_REG_WHOAMI, &who_am_i)) {
        LOG_ERR("Failed to read WHO_AM_I register at 0x%02X", QMI8658_REG_WHOAMI);
        return false;
    }

    if (who_am_i != 0x05) {
        LOG_ERR("Unexpected WHO_AM_I value: 0x%02X", who_am_i);
        return false;
    }

    write_register_val(QMI8658_REG_CTRL8, 0x80);

        // Configure accelerometer

        AccelRange range = ACC_RANGE_4G;
    AccelODR odr = ACC_ODR_1000Hz;
    LpfMode lpf = LPF_MODE_0;

    if (!write_nor(QMI8658_REG_CTRL2, 0x8F, (range << 4))) {
        LOG_ERR("Failed to set accelerometer range");
        return false;
    }
    if (!write_nor(QMI8658_REG_CTRL2, 0xF0, odr)) {
        LOG_ERR("Failed to set accelerometer ODR");
        return false;
    }
    if (!write_nor(QMI8658_REG_CTRL5, QMI8658_ACCEL_LPF_MASK, lpf << 1)) {
        LOG_ERR("Failed to set accelerometer LPF");
        return false;
    }

    if (!set_register_bit(QMI8658_REG_CTRL5, 0)) {
        LOG_ERR("Failed to enable accelerometer low pass filter");
        return false;
    }
    if (!set_register_bit(QMI8658_REG_CTRL7, 0)) {
        LOG_ERR("Failed to enable accelerometer");
        return false;
    }

    LOG_INF("QMI8658 initialized successfully");

    return true;
}

void qmi_task(void) {
    if (!qmi_init()) {
        LOG_ERR("QMI8658 init failed");
        return;
    }

    float ax, ay, az, gx, gy, gz;
    float temp_c;
    while (1) {
        if (qmi_read_acc(ax, ay, az)) {
            LOG_INF("Accel: X=%.2f Y=%.2f Z=%.2f | Gyro: X=%.2f Y=%.2f Z=%.2f",
                    ax, ay, az, gx, gy, gz);

            qmi_read_temp_c(temp_c);
            LOG_INF("temp_c: %.2f C", temp_c);
        }
        k_msleep(300);
    }
}
