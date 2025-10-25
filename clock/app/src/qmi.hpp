
/**
 * https://qstcorp.com/upload/pdf/202202/QMI8658C%20datasheet%20rev%200.9.pdf
 * https://github.com/lewisxhe/SensorLib/blob/master/src/SensorQMI8658.hpp
 */
#ifndef QMI_HPP
#define QMI_HPP

#include <zephyr/device.h>

#include <cstddef>
#include <cstdint>

enum AccelRange {
    ACC_RANGE_2G,
    ACC_RANGE_4G,
    ACC_RANGE_8G,
    ACC_RANGE_16G
};

enum GyroRange {
    GYR_RANGE_16DPS,
    GYR_RANGE_32DPS,
    GYR_RANGE_64DPS,
    GYR_RANGE_128DPS,
    GYR_RANGE_256DPS,
    GYR_RANGE_512DPS,
    GYR_RANGE_1024DPS,
};

enum AccelODR {
    ACC_ODR_1000Hz = 3,
    ACC_ODR_500Hz,
    ACC_ODR_250Hz,
    ACC_ODR_125Hz,
    ACC_ODR_62_5Hz,
    ACC_ODR_31_25Hz,
    ACC_ODR_LOWPOWER_128Hz = 12,
    ACC_ODR_LOWPOWER_21Hz,
    ACC_ODR_LOWPOWER_11Hz,
    ACC_ODR_LOWPOWER_3Hz
};

enum GyroODR {
    GYR_ODR_7174_4Hz,
    GYR_ODR_3587_2Hz,
    GYR_ODR_1793_6Hz,
    GYR_ODR_896_8Hz,
    GYR_ODR_448_4Hz,
    GYR_ODR_224_2Hz,
    GYR_ODR_112_1Hz,
    GYR_ODR_56_05Hz,
    GYR_ODR_28_025Hz
};

enum AeODR {
    AE_ODR_1HZ,
    AE_ODR_2HZ,
    AE_ODR_4HZ,
    AE_ODR_8HZ,
    AE_ODR_16HZ,
    AE_ODR_32HZ,
    AE_ODR_64HZ,
};

enum LpfMode {
    LPF_MODE_0,
    LPF_MODE_1,
    LPF_MODE_2,
    LPF_MODE_3,
    LPF_OFF,
};

#define QMI8658_L_SLAVE_ADDRESS (0x6B)
#define QMI8658_H_SLAVE_ADDRESS (0x6A)

#define DEFAULT_QMI_I2C_DEVICE DEVICE_DT_GET(DT_ALIAS(qmi6858))

class QMI8658 {
   private:
    // @brief  registers default value
    static constexpr uint8_t WHOAMI_DEFAULT = 0x05;
    static constexpr uint8_t STATUS_DEFAULT = 0x03;
    static constexpr uint8_t RESET_DEFAULT = 0xB0;

    // General Purpose Registers
    static constexpr uint8_t REG_WHOAMI = 0x00;
    static constexpr uint8_t REG_REVISION = 0x01;

    // Setup and Control Registers
    static constexpr uint8_t REG_CTRL1 = 0x02;
    static constexpr uint8_t REG_CTRL2 = 0x03;
    static constexpr uint8_t REG_CTRL3 = 0x04;
    // Reserved
    static constexpr uint8_t REG_CTRL5 = 0x06;
    static constexpr uint8_t REG_CTRL6 = 0x08;
    static constexpr uint8_t REG_CTRL7 = 0x08;
    static constexpr uint8_t REG_CTRL8 = 0x09;
    static constexpr uint8_t REG_CTRL9 = 0x0A;

    // Host Controlled Calibration Registers (See CTRL9, Usage is Optional)
    static constexpr uint8_t REG_CAL1_L = 0x0B;
    static constexpr uint8_t REG_CAL1_H = 0x0C;
    static constexpr uint8_t REG_CAL2_L = 0x0D;
    static constexpr uint8_t REG_CAL2_H = 0x0E;
    static constexpr uint8_t REG_CAL3_L = 0x0F;
    static constexpr uint8_t REG_CAL3_H = 0x10;
    static constexpr uint8_t REG_CAL4_L = 0x11;
    static constexpr uint8_t REG_CAL4_H = 0x12;

    // FIFO Registers
    static constexpr uint8_t REG_FIFO_WTM_TH = 0x13;
    static constexpr uint8_t REG_FIFO_CTRL = 0x14;
    static constexpr uint8_t REG_FIFO_COUNT = 0x15;
    static constexpr uint8_t REG_FIFO_STATUS = 0x16;
    static constexpr uint8_t REG_FIFO_DATA = 0x17;

    // Status Registers
    static constexpr uint8_t REG_STATUS_INT = 0x2D;
    static constexpr uint8_t REG_STATUS0 = 0x2E;
    static constexpr uint8_t REG_STATUS1 = 0x2F;

    // Timestamp Register
    static constexpr uint8_t REG_TIMESTAMP_L = 0x30;
    static constexpr uint8_t REG_TIMESTAMP_M = 0x31;
    static constexpr uint8_t REG_TIMESTAMP_H = 0x32;

    // Data Output Registers (16 bits 2’s Complement Except COD Sensor Data)
    static constexpr uint8_t REG_TEMPERATURE_L = 0x33;
    static constexpr uint8_t REG_TEMPERATURE_H = 0x34;
    static constexpr uint8_t REG_AX_L = 0x35;
    static constexpr uint8_t REG_AX_H = 0x36;
    static constexpr uint8_t REG_AY_L = 0x37;
    static constexpr uint8_t REG_AY_H = 0x38;
    static constexpr uint8_t REG_AZ_L = 0x39;
    static constexpr uint8_t REG_AZ_H = 0x3A;
    static constexpr uint8_t REG_GX_L = 0x3B;
    static constexpr uint8_t REG_GX_H = 0x3C;
    static constexpr uint8_t REG_GY_L = 0x3D;
    static constexpr uint8_t REG_GY_H = 0x3E;
    static constexpr uint8_t REG_GZ_L = 0x3F;
    static constexpr uint8_t REG_GZ_H = 0x40;

    // COD Indication and General Purpose Registers

    // Calibration-On-Demand status register
    static constexpr uint8_t REG_COD_STATUS = 0x46;
    static constexpr uint8_t REG_DQW_L = 0x49;
    static constexpr uint8_t REG_DQW_H = 0x4A;
    static constexpr uint8_t REG_DQX_L = 0x4B;
    static constexpr uint8_t REG_DQX_H = 0x4C;

    static constexpr uint8_t REG_DQY_L = 0x4D;
    static constexpr uint8_t REG_DQY_H = 0x4E;
    static constexpr uint8_t REG_DQZ_L = 0x4F;
    static constexpr uint8_t REG_DQZ_H = 0x50;

    static constexpr uint8_t REG_DVX_L = 0x51;
    static constexpr uint8_t REG_DVX_H = 0x52;
    static constexpr uint8_t REG_DVY_L = 0x53;
    static constexpr uint8_t REG_DVY_H = 0x54;
    static constexpr uint8_t REG_DVZ_L = 0x55;
    static constexpr uint8_t REG_DVZ_H = 0x56;

    // Activity Detection Output Registers
    static constexpr uint8_t REG_TAP_STATUS = 0x59;
    static constexpr uint8_t REG_STEP_CNT_LOW = 0x5A;
    static constexpr uint8_t REG_STEP_CNT_MID = 0x5B;
    static constexpr uint8_t REG_STEP_CNT_HIGH = 0x5C;
    static constexpr uint8_t REG_RESET = 0x60;

    // Reset Register
    static constexpr uint8_t REG_RST_RESULT = 0x4D;
    static constexpr uint8_t REG_RST_RESULT_VAL = 0x80;

    static constexpr uint8_t STATUS0_ACCEL_AVAIL = 0x01;
    static constexpr uint8_t STATUS0_GYRO_AVAIL = 0x02;
    static constexpr uint8_t STATUS0_AE_AVAIL = 0x08;

    static constexpr uint8_t ACCEL_LPF_MASK = 0xF9;
    static constexpr uint8_t GYRO_LPF_MASK = 0x9F;

    static constexpr uint8_t ACCEL_EN_MASK = 0x01;
    static constexpr uint8_t GYRO_EN_MASK = 0x02;
    static constexpr uint8_t ACCEL_GYRO_EN_MASK = 0x03;

    static constexpr uint8_t FIFO_MAP_INT1 = 0x04;

   private:
    const device* i2c_dev;
    uint16_t i2c_addr;

    float accel_sensitivity;
    float gyro_sensitivity;

    float quaternion_sensitivity = 16384.0f; // should be constant
    float velocity_sensitivity = 1024.0f; // should be constant

    bool accel_enabled = false;
    bool gyro_enabled = false;
    bool ae_enabled = false;

    bool reset(uint8_t attempts = 10);
    bool init();

    bool read_register(uint8_t reg, uint8_t* data, size_t length);
    bool read_register_val(uint8_t reg, uint8_t* val);

    bool write_register(uint8_t reg, const uint8_t* data, size_t length);
    bool write_register_val(uint8_t reg, uint8_t val);
    bool write_register_mask(uint8_t reg, uint8_t norV, uint8_t orV);

    bool set_register_bit(uint8_t reg, uint8_t bit_pos);
    bool clr_register_bit(uint8_t reg, uint8_t bit_pos);

   public:
    QMI8658(device* i2c_device = nullptr, uint16_t address = QMI8658_L_SLAVE_ADDRESS);
    ~QMI8658() = default;

    bool config_accel(AccelRange range, AccelODR odr, LpfMode lpf);
    bool config_gyro(GyroRange range, GyroODR odr, LpfMode lpf);

    bool disable_gyro();
    bool disable_accel();

    bool read_acc(float& ax, float& ay, float& az);
    bool read_gyro(float& gx, float& gy, float& gz);

    bool read_temp(float& temp_c);

    /**
     * TODO: probably not how it works
     */
    bool config_ae(AeODR odr, bool motion_on_demand = false);
    bool disable_ae();

    bool read_quaternion(float& qw, float& qx, float& qy, float& qz);
    bool read_velocity(float& vx, float& vy, float& vz);

    // wom
    // pedometer
    // tap
    // async/sync
    // fifo
};

#endif  // QMI_HPP