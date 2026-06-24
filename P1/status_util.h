#ifndef STATUS_UTIL_H
#define STATUS_UTIL_H

#define IF_RETURN_VALUE_MATCHES_THEN_JUMP(func_call, error_value, label) \
    do { \
        if ((func_call) == (error_value)) { \
            goto label; \
        } \
    } while (0)

#define IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(func_call, error_value, pre_jump_func, label) \
    do { \
        if ((func_call) == (error_value)) { \
            pre_jump_func; \
            goto label; \
        } \
    } while (0)

#define IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(func_call, error_value) \
    do { \
        if ((func_call) == (error_value)) { \
            return -1; \
        } \
    } while (0)

#define IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(func_call, error_value, pre_return_func) \
    do { \
        if ((func_call) == (error_value)) { \
            pre_return_func; \
            return -1; \
        } \
    } while (0)

#endif //STATUS_UTIL_H
