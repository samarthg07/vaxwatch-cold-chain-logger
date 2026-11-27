/**
 * @file ui.h
 * @brief Console menu and the handlers behind each menu option.
 *
 * Every handler reads its own input, validates it, calls the other modules and
 * prints the outcome. Handlers that change the data return their final status
 * so main() knows whether there is anything new to save; read-only handlers
 * report any problem to the user themselves and return nothing.
 */
#ifndef UI_H
#define UI_H

#include "reading.h"
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Options shown in the main menu. */
typedef enum
{
    MENU_SAVE_AND_EXIT = 0,
    MENU_ADD_READING,
    MENU_VIEW_FRIDGE,
    MENU_CORRECT_READING,
    MENU_DELETE_READING,
    MENU_FRIDGE_SUMMARY,
    MENU_ALL_SUMMARIES,
    MENU_ALERT_LIST,
    MENU_EXPORT_REPORT,
    MENU_SAVE_DATA,
    MENU_LAST_OPTION = MENU_SAVE_DATA
} MenuOption_t;

void displayMainMenu(void);

/** @brief Read and validate a menu choice. STATUS_ERR_INPUT_CLOSED at end of input. */
Status_t promptMenuChoice(int *choice);

Status_t handleAddReading(ReadingStore_t *store);
void handleViewFridge(const ReadingStore_t *store);
Status_t handleCorrectReading(ReadingStore_t *store);
Status_t handleDeleteReading(ReadingStore_t *store);
void handleFridgeSummary(const ReadingStore_t *store);
void handleAllSummaries(const ReadingStore_t *store);
void handleAlertList(const ReadingStore_t *store);
void handleExportReport(const ReadingStore_t *store);

#ifdef __cplusplus
}
#endif

#endif /* UI_H */
