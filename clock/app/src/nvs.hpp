#ifndef NVS_HPP
#define NVS_HPP

#include <zephyr/device.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/fs/nvs.h>
#include <zephyr/storage/flash_map.h>

#include "errors.h"

#define NVS_DEFAULT_PARTITION storage_partition
#define NVS_DEFAULT_PARTITION_DEVICE FIXED_PARTITION_DEVICE(NVS_DEFAULT_PARTITION)
#define NVS_DEFAULT_PARTITION_OFFSET FIXED_PARTITION_OFFSET(NVS_DEFAULT_PARTITION)

class NVS {
   private:
    struct nvs_fs fs = {};

   public:
    NVS(struct device* dev = NULL, off_t offset = -1, uint16_t sectors = 3);
    ~NVS() = default;

    ssize_t init(uint16_t id, void* data, void* def, size_t len);
    ssize_t read(uint16_t id, void* data, size_t len);
    ssize_t read_hist(uint16_t id, void* data, size_t len, uint16_t cnt);
    ssize_t write(uint16_t id, const void* data, size_t len);
    err remove(uint16_t id);

    err clear();

    ssize_t free_space();
    // ssize_t sector_size();
};

#endif  // NVS_HPP