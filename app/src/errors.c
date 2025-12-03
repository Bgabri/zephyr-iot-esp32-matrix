
#include "errors.h"

#include <string.h>

/**
 * @brief Get error message string from error code
 *
 * @param code Error code
 * @return const char* Error message string
 */
char* get_error_msg(err code) {
    if (code == 0) return "success";
    if (code < 0) code = -code;
    return strerror(code);
}
