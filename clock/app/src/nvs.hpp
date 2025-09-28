#ifndef NVS_H
#define NVS_H

#include <zephyr/drivers/flash.h>
#include <zephyr/fs/nvs.h>

#define DEFAULT_NVS_DEVICE FIXED_PARTITION_DEVICE(storage_partition)
#define DEFAULT_NVS_OFFSET FIXED_PARTITION_OFFSET(storage_partition)

class NVS {
   private:
    struct nvs_fs fs;
    struct flash_pages_info info;
    const char *label;

   public:
    NVS(
        const struct device *dev = nullptr,
        off_t offset = 0,
        uint32_t sector_count = 3U  //
    );

    ~NVS();

    int init();
    ssize_t write(uint16_t id, const void *data, size_t len);
    ssize_t read(uint16_t id, void *data, size_t len);

    int remove(uint16_t id);
    int clear();
    ssize_t history(uint16_t id, void *data, size_t len, uint16_t cnt);

    int nextSector();
    size_t sectorFreeSpace();
    size_t sectorSize();

    ssize_t freeSpace();
};

#endif  // NVS_H
