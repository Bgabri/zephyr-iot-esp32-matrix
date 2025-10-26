#include "utils.hpp"

#include <zephyr/kernel.h>
#include <zephyr/kernel/thread.h>
#include <zephyr/sys/printk.h>

void print_current_thread_info() {
#if CONFIG_THREAD_STACK_INFO
    struct k_thread* t = k_current_get();
    size_t unused = 0;
    size_t total = t->stack_info.size;
    k_thread_stack_space_get(t, &unused);
    size_t used = total - unused;

    struct k_thread_runtime_stats thread_stats;
    k_thread_runtime_stats_get(t, &thread_stats);
    struct k_thread_runtime_stats cpu_stats;
    k_thread_runtime_stats_all_get(&cpu_stats);

    int cpu = thread_stats.execution_cycles * 100 / cpu_stats.execution_cycles;

    printk("%s\tSTACK: unused %zu used %zu/%zu (%zu%%)\tCPU: %d%%\n", t->name, unused, used, total, (used * 100) / total, cpu);
#endif
}

/**
 * <url> ::= <path> '?' <query>
 * <query> ::= <param> ('&' <param>)*
 * <param> ::= <key> '=' <value>
 */

const char* get_query_param(const char* url, const char* key, size_t* len) {
    const char* query = strchr(url, '?');
    if (!query) return NULL;
    query++;  // skip '?'

    const char* param = strstr(query, key);
    if (!param) return NULL;
    param += strlen(key);

    if (*param != '=') return NULL;
    param++;  // skip '='

    const char* end = strchr(param, '&');
    if (!end) end = url + strlen(url);
    size_t length = end - param;

    *len = length;
    return (char*)param;
}