#include "status.h"

const char *statusToMessage(Status_t status)
{
    switch (status)
    {
        case STATUS_SUCCESS:
            return "Operation completed successfully.";
        case STATUS_ERR_NULL_POINTER:
            return "Internal error: a required pointer was missing.";
        case STATUS_ERR_INVALID_ARGUMENT:
            return "Invalid argument or input is too long.";
        case STATUS_ERR_INVALID_FRIDGE_ID:
            return "Invalid fridge ID. Use 4-10 characters: A-Z, 0-9 or '-', starting with a letter.";
        case STATUS_ERR_INVALID_TIMESTAMP:
            return "Invalid timestamp. Use the format YYYY-MM-DD HH:MM (years 2000-2099).";
        case STATUS_ERR_INVALID_TEMPERATURE:
            return "Invalid temperature. Enter a number between -50.0 and 50.0.";
        case STATUS_ERR_INVALID_NAME:
            return "Invalid name. Use 1-30 letters, spaces, '.' or '-'.";
        case STATUS_ERR_INVALID_CHOICE:
            return "Invalid choice. Please enter one of the listed numbers.";
        case STATUS_ERR_DUPLICATE:
            return "A reading for this fridge and time already exists.";
        case STATUS_ERR_NOT_FOUND:
            return "No matching record was found.";
        case STATUS_ERR_STORE_FULL:
            return "Storage is full. No more readings can be added.";
        case STATUS_ERR_EMPTY:
            return "There are no readings to process.";
        case STATUS_ERR_FILE_OPEN:
            return "The file could not be opened.";
        case STATUS_ERR_FILE_IO:
            return "A file read or write operation failed.";
        case STATUS_ERR_FILE_FORMAT:
            return "The file line is not in the expected format.";
        case STATUS_ERR_INPUT_CLOSED:
            return "Input stream was closed.";
        default:
            return "Unknown status code.";
    }
}
