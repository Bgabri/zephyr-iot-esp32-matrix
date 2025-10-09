#ifndef ERROR_H
#define ERROR_H


#ifdef __cplusplus
typedef int err;
#else
#define err int
#endif
#define ESUCCESS 0

#ifdef __cplusplus
extern "C" {
#endif

#define ERR_CHECK_NO_MSG(err) \
    if ((err) < 0) return (err);

#define ERR_CHECK_MSG(err, msg)                 \
    {                                           \
        if ((err) < 0) {                        \
            LOG_ERR(msg ": (%d) %s",            \
                    (err), get_error_msg(err)); \
            return (err);                       \
        }                                       \
    }

#define EXPAND(x) x
#define GET_MACRO(_1, _2, name, ...) name
#define ERR_CHECK(...) EXPAND(GET_MACRO(__VA_ARGS__, ERR_CHECK_MSG, ERR_CHECK_NO_MSG)(__VA_ARGS__))

char *get_error_msg(err code);

#ifdef __cplusplus
}
#endif
#endif  // ERROR_H