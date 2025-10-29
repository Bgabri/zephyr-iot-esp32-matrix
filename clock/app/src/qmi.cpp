#include "qmi.hpp"

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>

#include "errors.h"

LOG_MODULE_REGISTER(qmi);
// LOG_MODULE_REGISTER(qmi, LOG_LEVEL_DBG);

// helper funcs
bool QMI8658::read_register(uint8_t reg, uint8_t* buf, size_t len) {
    int ret = i2c_write_read(i2c_dev, i2c_addr, &reg, 1, buf, len);
    LOG_DBG("Read reg 0x%02X, len %d, ret; (%d) %s", reg, len, ret, get_error_msg(ret));

    LOG_HEXDUMP_DBG(buf, len, "Data:");
    return ret == 0;
}

bool QMI8658::read_register_val(uint8_t reg, uint8_t* val) {
    return read_register(reg, val, 1);
}

bool QMI8658::write_register(uint8_t reg, const uint8_t* buf, size_t len) {
    uint8_t data[1 + len];
    data[0] = reg;
    memcpy(&data[1], buf, len);
    int ret = i2c_write(i2c_dev, data, 1 + len, i2c_addr);
    return ret == 0;
}

bool QMI8658::write_register_val(uint8_t reg, uint8_t val) {
    return write_register(reg, &val, 1);
}

bool QMI8658::write_register_mask(uint8_t reg, uint8_t norV, uint8_t orV) {
    uint8_t current;
    if (!read_register_val(reg, &current)) return false;
    current &= norV;
    current |= orV;
    return write_register_val(reg, current);
}

bool QMI8658::set_register_bit(uint8_t reg, uint8_t bit) {
    uint8_t current;
    if (!read_register_val(reg, &current)) return false;
    current |= (1 << bit);
    return write_register_val(reg, current);
}

bool QMI8658::clr_register_bit(uint8_t reg, uint8_t bit) {
    uint8_t current;
    if (!read_register_val(reg, &current)) return false;
    current &= ~(1 << bit);
    return write_register_val(reg, current);
}

QMI8658::QMI8658(device* dev, uint16_t address) {
    if (dev == nullptr) i2c_dev = DEFAULT_QMI_I2C_DEVICE;
    else i2c_dev = dev;

    i2c_addr = address;

    if (!init()) {
        LOG_ERR("QMI8658 init failed");
        return;
    }
    LOG_DBG("QMI8658 initialized successfully");
}

bool QMI8658::init() {
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("I2C device not ready");
        return false;
    }

    if (!reset()) {
        LOG_ERR("QMI8658 reset failed");
        return false;
    }

    uint8_t who_am_i = 0;
    read_register_val(QMI8658::REG_WHOAMI, &who_am_i);

    if (who_am_i != QMI8658::WHOAMI_DEFAULT) {
        LOG_ERR("Unexpected WHO_AM_I value: 0x%02X", who_am_i);
        return false;
    }

    return write_register_val(QMI8658::REG_CTRL8, 0x80);
}

bool QMI8658::reset(uint8_t attempts) {
    if (!write_register_val(QMI8658::REG_CTRL3, QMI8658::RESET_DEFAULT)) {
        LOG_ERR("Failed to write reset command");
        return false;
    }

    uint8_t reset_val = 0;
    for (int i = 0; i < attempts; i++) {
        read_register_val(QMI8658::REG_RST_RESULT, &reset_val);
        if (reset_val == QMI8658::REG_RST_RESULT_VAL) {
            set_register_bit(QMI8658::REG_CTRL1, 6);
            return true;
        }
        k_msleep(50);
    }

    return false;
}

bool QMI8658::config_accel(AccelRange range, AccelODR odr, LpfMode lpf) {
    if (!write_register_mask(QMI8658::REG_CTRL2, 0x8F, (range << 4))) {
        LOG_ERR("Failed to set accelerometer range");
        return false;
    }

    switch (range) {
        case ACC_RANGE_2G:
            accel_sensitivity = 16384.0f;
            break;
        case ACC_RANGE_4G:
            accel_sensitivity = 8192.0f;
            break;
        case ACC_RANGE_8G:
            accel_sensitivity = 4096.0f;
            break;
        case ACC_RANGE_16G:
            accel_sensitivity = 2048.0f;
            break;
    }

    if (!write_register_mask(QMI8658::REG_CTRL2, 0xF0, odr)) {
        LOG_ERR("Failed to set accelerometer ODR");
        return false;
    }
    if (lpf != LPF_OFF) {
        if (!write_register_mask(QMI8658::REG_CTRL5, QMI8658::ACCEL_LPF_MASK, lpf << 1)) {
            LOG_ERR("Failed to set accelerometer LPF");
            return false;
        }
        set_register_bit(QMI8658::REG_CTRL5, 0);
    } else {
        clr_register_bit(QMI8658::REG_CTRL5, 0);
    }

    if (!set_register_bit(QMI8658::REG_CTRL7, 0)) {
        LOG_ERR("Failed to enable accelerometer");
        return false;
    }

    accel_enabled = true;
    return true;
}

bool QMI8658::read_acc(float& ax, float& ay, float& az) {
    if (!accel_enabled) return false;
    uint8_t status0 = 0;
    read_register_val(QMI8658::REG_STATUS0, &status0);

    if ((status0 & QMI8658::STATUS0_ACCEL_AVAIL) == 0) return false;

    uint16_t data[3];
    if (!read_register(QMI8658::REG_AX_L, (uint8_t*)data, 6)) {
        LOG_ERR("Failed to read accelerometer data");
        return false;
    }

    int16_t raw_ax = sys_le16_to_cpu(data[0]);
    int16_t raw_ay = sys_le16_to_cpu(data[1]);
    int16_t raw_az = sys_le16_to_cpu(data[2]);

    ax = static_cast<float>(raw_ax) / accel_sensitivity;
    ay = static_cast<float>(raw_ay) / accel_sensitivity;
    az = static_cast<float>(raw_az) / accel_sensitivity;

    return true;
}

bool QMI8658::config_gyro(GyroRange range, GyroODR odr, LpfMode lpf) {
    if (!write_register_mask(QMI8658::REG_CTRL3, 0x8F, (range << 4))) {
        LOG_ERR("Failed to set gyroscope range");
        return false;
    }

    switch (range) {
        case GYR_RANGE_16DPS:
            gyro_sensitivity = 2048.0f;
            break;
        case GYR_RANGE_32DPS:
            gyro_sensitivity = 1024.0f;
            break;
        case GYR_RANGE_64DPS:
            gyro_sensitivity = 512.0f;
            break;
        case GYR_RANGE_128DPS:
            gyro_sensitivity = 256.0f;
            break;
        case GYR_RANGE_256DPS:
            gyro_sensitivity = 128.0f;
            break;
        case GYR_RANGE_512DPS:
            gyro_sensitivity = 64.0f;
            break;
        case GYR_RANGE_1024DPS:
            gyro_sensitivity = 32.0f;
            break;
    }

    if (!write_register_mask(QMI8658::REG_CTRL3, 0xF0, odr)) {
        LOG_ERR("Failed to set gyroscope ODR");
        return false;
    }
    if (lpf != LPF_OFF) {
        if (!write_register_mask(QMI8658::REG_CTRL5, QMI8658::GYRO_LPF_MASK, lpf << 5)) {
            LOG_ERR("Failed to set gyroscope LPF");
            return false;
        }
        set_register_bit(QMI8658::REG_CTRL5, 4);
    } else {
        clr_register_bit(QMI8658::REG_CTRL5, 4);
    }

    if (!set_register_bit(QMI8658::REG_CTRL7, 1)) {
        LOG_ERR("Failed to enable gyroscope");
        return false;
    }

    gyro_enabled = true;
    return true;
}

bool QMI8658::read_gyro(float& gx, float& gy, float& gz) {
    if (!gyro_enabled) return false;
    uint8_t status0 = 0;
    read_register_val(QMI8658::REG_STATUS0, &status0);

    if ((status0 & QMI8658::STATUS0_GYRO_AVAIL) == 0) return false;

    uint16_t data[3];
    if (!read_register(QMI8658::REG_GX_L, (uint8_t*)data, 6)) {
        LOG_ERR("Failed to read gyroscope data");
        return false;
    }

    int16_t raw_gx = sys_le16_to_cpu(data[0]);
    int16_t raw_gy = sys_le16_to_cpu(data[1]);
    int16_t raw_gz = sys_le16_to_cpu(data[2]);

    gx = static_cast<float>(raw_gx) / gyro_sensitivity;
    gy = static_cast<float>(raw_gy) / gyro_sensitivity;
    gz = static_cast<float>(raw_gz) / gyro_sensitivity;

    return true;
}

bool QMI8658::disable_gyro() {
    if (!clr_register_bit(QMI8658::REG_CTRL7, 1)) {
        LOG_ERR("Failed to disable gyroscope");
        return false;
    }
    gyro_enabled = false;
    return true;
}

bool QMI8658::disable_accel() {
    if (!clr_register_bit(QMI8658::REG_CTRL7, 0)) {
        LOG_ERR("Failed to disable accelerometer");
        return false;
    }
    accel_enabled = false;
    return true;
}

bool QMI8658::read_temp(float& temp_c) {
    uint16_t temp_data;
    if (!read_register(QMI8658::REG_TEMPERATURE_L, (uint8_t*)&temp_data, 2)) {
        LOG_ERR("Failed to read temperature data");
        return false;
    }

    int16_t raw_temp = sys_le16_to_cpu(temp_data);
    temp_c = static_cast<float>(raw_temp) / 256.0f;

    return true;
}

bool QMI8658::config_ae(AeODR odr, bool motion_on_demand) {
    if (!write_register_mask(QMI8658::REG_CTRL6, 0b11111000, odr)) {
        LOG_ERR("Failed to set AE ODR");
        return false;
    }

    if (motion_on_demand) {
        set_register_bit(QMI8658::REG_CTRL6, 7);
    } else {
        clr_register_bit(QMI8658::REG_CTRL6, 7);
    }

    if (!set_register_bit(QMI8658::REG_CTRL7, 3)) {
        LOG_ERR("Failed to enable AE");
        return false;
    }
    ae_enabled = true;

    return true;
}

bool QMI8658::disable_ae() {
    if (!clr_register_bit(QMI8658::REG_CTRL7, 3)) {
        LOG_ERR("Failed to disable AE");
        return false;
    }
    ae_enabled = false;
    return true;
}

bool QMI8658::read_quaternion(float& qw, float& qx, float& qy, float& qz) {
    if (!ae_enabled) return false;
    uint8_t status0 = 0;
    read_register_val(QMI8658::REG_STATUS0, &status0);

    if ((status0 & QMI8658::STATUS0_AE_AVAIL) == 0) return false;

    uint16_t data[4];
    if (!read_register(QMI8658::REG_DQW_L, (uint8_t*)data, 8)) {
        LOG_ERR("Failed to read quaternion data");
        return false;
    }

    int16_t raw_qw = sys_le16_to_cpu(data[0]);
    int16_t raw_qx = sys_le16_to_cpu(data[1]);
    int16_t raw_qy = sys_le16_to_cpu(data[2]);
    int16_t raw_qz = sys_le16_to_cpu(data[3]);

    qw = static_cast<float>(raw_qw) / quaternion_sensitivity;
    qx = static_cast<float>(raw_qx) / quaternion_sensitivity;
    qy = static_cast<float>(raw_qy) / quaternion_sensitivity;
    qz = static_cast<float>(raw_qz) / quaternion_sensitivity;

    return true;
}

bool QMI8658::read_velocity(float& vx, float& vy, float& vz) {
    if (!ae_enabled) return false;
    uint8_t status0 = 0;
    read_register_val(QMI8658::REG_STATUS0, &status0);

    if ((status0 & QMI8658::STATUS0_AE_AVAIL) == 0) return false;

    uint16_t data[3];
    if (!read_register(QMI8658::REG_DQX_L, (uint8_t*)data, 6)) {
        LOG_ERR("Failed to read velocity data");
        return false;
    }

    int16_t raw_vx = sys_le16_to_cpu(data[0]);
    int16_t raw_vy = sys_le16_to_cpu(data[1]);
    int16_t raw_vz = sys_le16_to_cpu(data[2]);

    vx = static_cast<float>(raw_vx) / velocity_sensitivity;
    vy = static_cast<float>(raw_vy) / velocity_sensitivity;
    vz = static_cast<float>(raw_vz) / velocity_sensitivity;

    return true;
}