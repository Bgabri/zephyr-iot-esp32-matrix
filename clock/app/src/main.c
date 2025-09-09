
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

int main() {
    while (1) {
        printk("hello world\n");
        k_msleep(1000);
    }
    return 0;
}