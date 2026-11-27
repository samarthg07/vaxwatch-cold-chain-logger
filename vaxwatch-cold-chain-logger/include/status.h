/**
 * @file status.h
 * @brief Status codes shared by every module.
 */
#ifndef STATUS_H
#define STATUS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    STATUS_SUCCESS = 0,
    STATUS_ERR_NULL_POINTER,
    STATUS_ERR_INVALID_ARGUMENT,
    STATUS_ERR_INVALID_FRIDGE_ID,
    STATUS_ERR_INVALID_TIMESTAMP,
    STATUS_ERR_INVALID_TEMPERATURE,
    STATUS_ERR_INVALID_NAME,
    STATUS_ERR_INVALID_CHOICE,
    STATUS_ERR_DUPLICATE,
    STATUS_ERR_NOT_FOUND,
    STATUS_ERR_STORE_FULL,
    STATUS_ERR_EMPTY,
    STATUS_ERR_FILE_OPEN,
    STATUS_ERR_FILE_IO,
    STATUS_ERR_FILE_FORMAT,
    STATUS_ERR_INPUT_CLOSED
} Status_t;

/**
 * @brief Convert a status code to a user-readable message.
 * @param status Status code.
 * @return Pointer to a constant string; never NULL.
 */
const char *statusToMessage(Status_t status);

#ifdef __cplusplus
}
#endif

#endif /* STATUS_H */
