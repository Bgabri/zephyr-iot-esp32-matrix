#ifndef ERROR_H
#define ERROR_H

#define err int
#define ESUCCESS 0

#ifdef __cplusplus
extern "C" {
#endif

char *get_error_msg(err code);

#ifdef __cplusplus
}
#endif
#endif  // ERROR_H