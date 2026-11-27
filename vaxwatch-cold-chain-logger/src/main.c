/**
 * @file main.c
 * @brief VaxWatch entry point: loads data, runs the menu loop, saves on exit.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "config.h"
#include "file_handler.h"
#include "reading.h"
#include "ui.h"

/* Application state shared by the menu loop. */
typedef struct
{
    bool running;
    bool hasUnsavedChanges;
} AppState_t;

static Status_t loadStoredData(const char *path, ReadingStore_t *store)
{
    size_t loaded = 0;
    size_t skipped = 0;
    Status_t status = loadReadingsFromFile(path, store, &loaded, &skipped);

    if (status == STATUS_ERR_FILE_OPEN)
    {
        printf("No data file found at '%s'. Starting with an empty log.\n", path);
        return STATUS_SUCCESS;
    }
    if (status == STATUS_SUCCESS)
    {
        printf("Loaded %zu reading(s) from '%s'.\n", loaded, path);
        if (skipped > 0)
        {
            printf("Warning: %zu invalid or duplicate line(s) were skipped.\n", skipped);
        }
    }
    return status;
}

static Status_t saveAndReport(const char *path, const ReadingStore_t *store)
{
    Status_t status = saveReadingsToFile(path, store);

    if (status == STATUS_SUCCESS)
    {
        printf("Data saved to '%s'.\n", path);
    }
    else
    {
        printf("Error: %s Data was NOT saved.\n", statusToMessage(status));
    }
    return status;
}

/* Save only when something changed since the last save. */
static Status_t saveIfChanged(const char *path, const ReadingStore_t *store, AppState_t *state)
{
    if (!state->hasUnsavedChanges)
    {
        printf("No unsaved changes.\n");
        return STATUS_SUCCESS;
    }

    Status_t status = saveAndReport(path, store);

    if (status == STATUS_SUCCESS)
    {
        state->hasUnsavedChanges = false;
    }
    return status;
}

static void processChoice(int choice, ReadingStore_t *store, const char *path, AppState_t *state)
{
    bool changed = false;

    switch (choice)
    {
        case MENU_ADD_READING:
            changed = (handleAddReading(store) == STATUS_SUCCESS);
            break;
        case MENU_VIEW_FRIDGE:
            handleViewFridge(store);
            break;
        case MENU_CORRECT_READING:
            changed = (handleCorrectReading(store) == STATUS_SUCCESS);
            break;
        case MENU_DELETE_READING:
            changed = (handleDeleteReading(store) == STATUS_SUCCESS);
            break;
        case MENU_FRIDGE_SUMMARY:
            handleFridgeSummary(store);
            break;
        case MENU_ALL_SUMMARIES:
            handleAllSummaries(store);
            break;
        case MENU_ALERT_LIST:
            handleAlertList(store);
            break;
        case MENU_EXPORT_REPORT:
            handleExportReport(store);
            break;
        case MENU_SAVE_DATA:
            (void)saveIfChanged(path, store, state);
            break;
        case MENU_SAVE_AND_EXIT:
            /* Stay in the menu if saving failed so the user does not lose data. */
            state->running = (saveIfChanged(path, store, state) != STATUS_SUCCESS);
            break;
        default:
            break;
    }
    if (changed)
    {
        state->hasUnsavedChanges = true;
    }
}

int main(int argc, char *argv[])
{
    const char *dataPath = (argc > 1) ? argv[1] : DEFAULT_DATA_FILE;
    ReadingStore_t store;
    AppState_t state = {true, false};

    initReadingStore(&store);
    if (loadStoredData(dataPath, &store) != STATUS_SUCCESS)
    {
        printf("Error: could not read '%s'. Exiting to protect existing data.\n", dataPath);
        return EXIT_FAILURE;
    }

    while (state.running)
    {
        int choice = 0;

        displayMainMenu();

        Status_t status = promptMenuChoice(&choice);

        if (status == STATUS_ERR_INPUT_CLOSED)
        {
            printf("\nInput closed. Saving and exiting.\n");
            return (saveIfChanged(dataPath, &store, &state) == STATUS_SUCCESS) ? EXIT_SUCCESS
                                                                                 : EXIT_FAILURE;
        }
        if (status != STATUS_SUCCESS)
        {
            printf("Error: %s\n", statusToMessage(status));
            continue;
        }
        processChoice(choice, &store, dataPath, &state);
    }
    printf("Goodbye.\n");
    return EXIT_SUCCESS;
}
