
#include "nvs.hpp"

#include <zephyr/storage/flash_map.h>

NVS::NVS(const struct device *dev, off_t offset, uint32_t sector_count) {
    if (dev == nullptr) dev = DEFAULT_NVS_DEVICE;
    if (offset == 0) offset = DEFAULT_NVS_OFFSET;
    fs.flash_device = dev;
    fs.offset = offset;
    init();
}

NVS::~NVS() {}

int NVS::init() {
    int ret;
    if (!device_is_ready(fs.flash_device)) {
        return -1;
    }
    ret = flash_get_page_info_by_offs(fs.flash_device, fs.offset, &info);
    if (ret != 0) return ret;

    fs.sector_size = info.size;
    fs.sector_count = 3U;

    ret = nvs_mount(&fs);
    label = fs.flash_device->name;

    return ret;
}

ssize_t NVS::write(uint16_t id, const void *data, size_t len) {
    return nvs_write(&fs, id, data, len);
}
ssize_t NVS::read(uint16_t id, void *data, size_t len) {
    return nvs_read(&fs, id, data, len);
}
int NVS::remove(uint16_t id) {
    return nvs_delete(&fs, id);
}

int NVS::clear() {
    return nvs_clear(&fs);
}

ssize_t NVS::freeSpace() {
    return nvs_calc_free_space(&fs);
}

ssize_t NVS::history(uint16_t id, void *data, size_t len, uint16_t cnt) {
    return nvs_read_hist(&fs, id, data, len, cnt);
}

int NVS::nextSector() {
    return nvs_sector_use_next(&fs);
}

size_t NVS::sectorFreeSpace() {
    return nvs_sector_max_data_size(&fs);
}

size_t NVS::sectorSize() {
    return fs.sector_size;
}
