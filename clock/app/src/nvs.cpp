
#include "nvs.hpp"

#include <zephyr/device.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/fs/nvs.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/storage/flash_map.h>

#include "errors.h"

LOG_MODULE_REGISTER(nvs);

NVS::NVS(struct device* dev, off_t offset, uint16_t sectors) {
    int ret;
    struct flash_pages_info info = {};
    if (dev == NULL) {
        fs.flash_device = NVS_DEFAULT_PARTITION_DEVICE;
        fs.offset = NVS_DEFAULT_PARTITION_OFFSET;
    } else {
        __ASSERT(offset >= 0, "Invalid offset");
        fs.flash_device = dev;
        fs.offset = offset;
    }

    if (!device_is_ready(fs.flash_device)) {
        LOG_ERR("Flash device %s is not ready", fs.flash_device->name);
        return;
    }

    ret = flash_get_page_info_by_offs(fs.flash_device, fs.offset, &info);

    if (ret) {
        LOG_ERR("Unable to get page info");
        return;
    }
    fs.sector_size = info.size;
    fs.sector_count = sectors;

    ret = nvs_mount(&fs);
    if (ret) {
        LOG_ERR("NVS mount failed");
        return;
    }

    LOG_DBG("NVS mounted on %s, offset 0x%08lx, sector size %u, sector count %u",
            fs.flash_device->name, fs.offset, fs.sector_size, fs.sector_count);
}
ssize_t NVS::init(uint16_t id, void* data, void* def, size_t len) {
    ssize_t n = read(id, data, len);
    if (n < 0) write(id, def, len);
    return read(id, data, len);
}

ssize_t NVS::read(u_int16_t id, void* data, size_t len) {
    return nvs_read(&fs, id, data, len);
}

ssize_t NVS::read_hist(u_int16_t id, void* data, size_t len, u_int16_t cnt) {
    return nvs_read_hist(&fs, id, data, len, cnt);
}

ssize_t NVS::write(u_int16_t id, const void* data, size_t len) {
    return nvs_write(&fs, id, data, len);
}

err NVS::remove(u_int16_t id) {
    return nvs_delete(&fs, id);
}

err NVS::clear() {
    return nvs_clear(&fs);
}

ssize_t NVS::free_space() {
    return nvs_calc_free_space(&fs);
}
