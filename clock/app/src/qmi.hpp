
/**
 * https://qstcorp.com/upload/pdf/202202/QMI8658C%20datasheet%20rev%200.9.pdf
 * https://github.com/lewisxhe/SensorLib/blob/master/src/SensorQMI8658.hpp
 */
#ifndef QMI_HPP
#define QMI_HPP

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

enum LpfMode {
    LPF_MODE_0,
    LPF_MODE_1,
    LPF_MODE_2,
    LPF_MODE_3,
    LPF_OFF,
};

#define QMI8658_L_SLAVE_ADDRESS (0x6B)
#define QMI8658_H_SLAVE_ADDRESS (0x6A)


class QMI8658 {
   private:
    bool qmi_reset();
    bool qmi_init();

    bool read_register(uint8_t reg, uint8_t* data, size_t length);
    bool read_register_val(uint8_t reg, uint8_t* val);

    bool write_register(uint8_t reg, const uint8_t* data, size_t length);
    bool write_register_val(uint8_t reg, uint8_t val);
    bool write_register_nor(uint8_t reg, const uint8_t* data, size_t length);
    bool set_register_bit(uint8_t reg, uint8_t bit_pos);
    bool clr_register_bit(uint8_t reg, uint8_t bit_pos);

   public:
    bool qmi_read_acc(float& ax, float& ay, float& az);
    bool qmi_read_gyro(float& gx, float& gy, float& gz);
    bool qmi_read_temp(float& temp_c);
};

#endif  // QMI_HPP