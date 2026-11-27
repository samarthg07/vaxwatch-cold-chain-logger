# Detailed Design

This document is the complete design of **VaxWatch - Vaccine Refrigerator Temperature Excursion Logger and Stock-Safety Advisor**. Section numbers follow the mini-project template. Sections 1-3 (project information, scenario, scope) are in [project_proposal.md](project_proposal.md); sections 17-24 (Git plan, status, results, reflection, checklists) are in [project_report.md](project_report.md).

## 4. Requirements

The functional and non-functional requirements are listed in the proposal (section 4). The traceability tables below were completed after the design and test plan.

### 4.3 Requirement Traceability

| Requirement ID | Module | Function or Feature | Test ID |
|---|---|---|---|
| FR-01 | reading.c | addReading, buildReading | UT-24, UT-26 |
| FR-02 | validation.c | validateFridgeId | UT-01 to UT-06 |
| FR-03 | validation.c | validateTemperature, parseTemperature | UT-07, UT-08, UT-17 |
| FR-04 | validation.c, timeutil.c | validateTimestamp, timestampToMinutes | UT-09 to UT-12, UT-18, UT-19 |
| FR-05 | validation.c | validateRecorderName | UT-13, UT-14 |
| FR-06 | reading.c | insertReading | UT-25 |
| FR-07 | reading.c | classifyTemperature | UT-20 to UT-23 |
| FR-08 | reading.c | insertReading | UT-28 |
| FR-09 | reading.c, ui.c | getFridgeRange, handleViewFridge | UT-33, MT-05 |
| FR-10 | reading.c | correctReadingTemperature | UT-29 to UT-31 |
| FR-11 | reading.c, ui.c | deleteReading, handleDeleteReading | UT-32 |
| FR-12 | report.c | calculateTemperatureStats, buildFridgeSummary | UT-34, UT-42 to UT-44 |
| FR-13 | report.c, timeutil.c | calculateLongestExcursionMinutes | UT-35 to UT-39 |
| FR-14 | report.c | determineStockAdvice | UT-40, UT-41, UT-43 |
| FR-15 | report.c | writeAllSummaries | UT-45, MT-06 |
| FR-16 | report.c | writeAlertList | UT-45, MT-07 |
| FR-17 | report.c | exportReportToFile | UT-45, UT-46 |
| FR-18 | file_handler.c | parseReadingLine, loadReadingsFromFile | UT-47 to UT-54 |
| FR-19 | file_handler.c | saveReadingsToFile | UT-50, UT-55 |
| FR-20 | reading.c | insertReading | UT-27 |
| FR-21 | validation.c, ui.c | parseMenuChoice, promptMenuChoice | UT-15, UT-16, MT-03 |

| Requirement ID | How it is met |
|---|---|
| NFR-01 | Makefile compiles with -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion; zero warnings |
| NFR-02 | 7 modules (ui, reading, report, validation, timeutil, file_handler, status) plus main.c; main.c only loads, loops over the menu and saves |
| NFR-03 | Every input passes a validator; failures return a Status_t and a message |
| NFR-04 | tests/ contains 55 gTest cases in 4 files |
| NFR-05 | Makefile targets all, run, test, clean |
| NFR-06 | Git history with one commit per milestone |
| NFR-07 | fgets/strtol/strtod/snprintf only; no scanf/gets/strcpy |
| NFR-08 | State lives in ReadingStore_t passed by pointer; only relative paths |
| NFR-09 | saveReadingsToFile writes <path>.tmp then rename() |
| NFR-10 | Standard C11 and POSIX-free library calls only |


## 5. High-Level Architecture

### 5.1 Architecture Description

The software has four layers. Each layer only calls the layer(s) below it.

| Layer | Modules | Why it exists |
|---|---|---|
| User interface | `main.c`, `ui.c` | Separates console input/output from the logic so the logic can be unit-tested without typing |
| Application logic | `reading.c`, `report.c` | Data model and rules (classification, sorting, duplicates) and calculations (statistics, excursion, advice) |
| Service | `validation.c`, `timeutil.c`, `file_handler.c` | Reusable rules, calendar arithmetic and persistence |
| Shared definitions | `config.h`, `status.h/.c` | One place for constants and for the status type |

No extra layers were created: there is no separate "data-management" module because the in-memory store is part of the reading model, and report generation is part of `report.c`.

### 5.2 Architecture Diagram

![Software Architecture](architecture.png)

### 5.3 High-Level Workflow

Start -> load file -> menu loop (read choice -> validate -> run handler -> show result) -> save if changed -> exit. See section 13.

## 6. Module Design

### 6.1 Module Summary

| Module Name | Source File | Header File | Responsibility |
|---|---|---|---|
| Main application | main.c | Not applicable | Initialise, load data, run menu loop, save on exit |
| User interface | ui.c | ui.h | Menu text, prompts with retry, one handler per menu option |
| Reading store | reading.c | reading.h | Reading data model, classification, sorted store, CRUD |
| Reports | report.c | report.h | Statistics, excursion duration, stock advice, text reports |
| Validation | validation.c | validation.h | Field validation and safe number parsing |
| Time utility | timeutil.c | timeutil.h | Leap years, days in month, timestamp to minutes |
| File handler | file_handler.c | file_handler.h | Load/save the pipe-delimited data file |
| Status codes | status.c | status.h | Shared Status_t and message text |
| Constants | (header only) | config.h | Limits, thresholds, default paths |

### 6.2 Detailed Module Description

#### Module: Main application
- **Source / header:** `main.c` / not applicable
- **Purpose:** Entry point. Contains no business logic.
- **Responsibilities:** read the optional data-file argument; initialise the store; load stored data (stop if a real read error would risk overwriting data); loop `displayMainMenu` -> `promptMenuChoice` -> `processChoice`; track unsaved changes; save on exit or end of input.
- **Public functions:** `main`.
- **Data used or owned:** one `ReadingStore_t` and a private `AppState_t` (`running`, `hasUnsavedChanges`).
- **Dependencies:** ui, reading, file_handler, config, status.
- **Possible errors:** any `Status_t` from loading or saving; end of input.

#### Module: User interface
- **Source / header:** `ui.c` / `ui.h`
- **Purpose:** All console input and output.
- **Responsibilities:** show the menu; read lines safely with `fgets`; re-prompt up to `MAX_INPUT_ATTEMPTS` times using a validator function pointer; call reading/report functions; print success or error text.
- **Public functions:** `displayMainMenu`, `promptMenuChoice`, `handleAddReading`, `handleViewFridge`, `handleCorrectReading`, `handleDeleteReading`, `handleFridgeSummary`, `handleAllSummaries`, `handleAlertList`, `handleExportReport`.
- **Data used or owned:** `MenuOption_t`; no stored data (the store is passed in).
- **Dependencies:** reading, report, validation, status, config.
- **Possible errors:** `STATUS_ERR_INVALID_CHOICE`, `STATUS_ERR_INPUT_CLOSED`, and every validation or store error (shown to the user).

#### Module: Reading store
- **Source / header:** `reading.c` / `reading.h`
- **Purpose:** Own the `Reading_t` data and the sorted `ReadingStore_t`.
- **Responsibilities:** classify temperatures; validate-and-build readings; insert in sorted order; reject duplicates and overflow; find, correct and delete; locate one fridge's block; count fridges and statuses.
- **Public functions:** `initReadingStore`, `classifyTemperature`, `tempStatusToString`, `isExcursionStatus`, `buildReading`, `insertReading`, `addReading`, `findReadingIndex`, `correctReadingTemperature`, `deleteReading`, `getFridgeRange`, `countFridges`, `countReadingsByStatus`.
- **Data used or owned:** `Reading_t`, `ReadingStore_t`, `TempStatus_t`.
- **Dependencies:** validation, config, status.
- **Possible errors:** `NULL_POINTER`, `DUPLICATE`, `STORE_FULL`, `NOT_FOUND`, `EMPTY`, validation errors.

#### Module: Reports
- **Source / header:** `report.c` / `report.h`
- **Purpose:** Turn readings into decisions and printable output.
- **Responsibilities:** min/max/average; longest excursion; stock advice; per-fridge and all-fridge summaries; alert list; report file.
- **Public functions:** `calculateTemperatureStats`, `calculateLongestExcursionMinutes`, `determineStockAdvice`, `stockAdviceToString`, `buildFridgeSummary`, `printFridgeSummary`, `writeAllSummaries`, `writeAlertList`, `exportReportToFile`.
- **Data used or owned:** `FridgeSummary_t`, `StockAdvice_t`.
- **Dependencies:** reading, timeutil, config, status.
- **Possible errors:** `NULL_POINTER`, `EMPTY`, `NOT_FOUND`, `INVALID_TIMESTAMP`, `FILE_OPEN`, `FILE_IO`.

#### Module: Validation
- **Source / header:** `validation.c` / `validation.h`
- **Purpose:** Decide whether a value is acceptable. Never prints and never modifies input.
- **Public functions:** `validateFridgeId`, `validateTemperature`, `validateTimestamp`, `validateRecorderName`, `parseMenuChoice`, `parseTemperature`.
- **Data used or owned:** none (uses constants from `config.h`).
- **Dependencies:** timeutil, config, status.
- **Possible errors:** `INVALID_FRIDGE_ID`, `INVALID_TEMPERATURE`, `INVALID_TIMESTAMP`, `INVALID_NAME`, `INVALID_CHOICE`, `NULL_POINTER`.

#### Module: Time utility
- **Source / header:** `timeutil.c` / `timeutil.h`
- **Purpose:** Calendar rules and time arithmetic so excursion durations are correct across midnight, months and leap years.
- **Public functions:** `isLeapYear`, `getDaysInMonth`, `timestampToMinutes`.
- **Data used or owned:** none.
- **Dependencies:** config, status.
- **Possible errors:** `INVALID_TIMESTAMP`, `NULL_POINTER`.

#### Module: File handler
- **Source / header:** `file_handler.c` / `file_handler.h`
- **Purpose:** Persistence.
- **Public functions:** `parseReadingLine`, `loadReadingsFromFile`, `saveReadingsToFile`.
- **Data used or owned:** the data file; a temporary `<path>.tmp` during saving.
- **Dependencies:** reading, validation, config, status.
- **Possible errors:** `FILE_OPEN`, `FILE_IO`, `FILE_FORMAT`, `INVALID_ARGUMENT`, `NULL_POINTER`, validation errors.

#### Module: Status codes
- **Source / header:** `status.c` / `status.h`
- **Purpose:** One `Status_t` type for the whole program and `statusToMessage()` for user-facing text.

## 7. Data Design

### 7.1 Structure Definitions

#### Structure: `Reading_t`
**Purpose:** One temperature measurement from one fridge.

```c
typedef struct
{
    char fridgeId[FRIDGE_ID_BUFFER_SIZE];
    char timestamp[TIMESTAMP_BUFFER_SIZE];
    double temperatureC;
    char recordedBy[RECORDER_NAME_BUFFER_SIZE];
    TempStatus_t status;
} Reading_t;
```

| Member | C Type | Valid Range or Size | Description |
|---|---|---|---|
| fridgeId | char[11] | 4-10 chars + '\0' | Fridge identifier, e.g. FR-001 |
| timestamp | char[17] | 16 chars + '\0' | Time of reading, YYYY-MM-DD HH:MM |
| temperatureC | double | -50.0 to 50.0 | Temperature in degrees Celsius |
| recordedBy | char[31] | 1-30 chars + '\0' | Name of the person who took the reading |
| status | TempStatus_t | enum values | Classification, always derived from temperatureC |

#### Structure: `ReadingStore_t`
**Purpose:** Fixed-capacity collection of readings, kept sorted by (fridgeId, timestamp). Readings of one fridge are therefore contiguous (this is the relationship between a fridge and its readings: one fridge has many readings, identified by `fridgeId`).

```c
typedef struct
{
    Reading_t items[MAX_READINGS];
    size_t count;
} ReadingStore_t;
```

| Member | C Type | Valid Range or Size | Description |
|---|---|---|---|
| items | Reading_t[500] | count valid entries | Stored readings |
| count | size_t | 0 to 500 | Number of readings in use |

#### Structure: `FridgeSummary_t`
**Purpose:** Calculated results for one fridge (never stored in a file).

```c
typedef struct
{
    char fridgeId[FRIDGE_ID_BUFFER_SIZE];
    size_t totalReadings;
    size_t statusCounts[TEMP_STATUS_COUNT];
    double minTempC;
    double maxTempC;
    double avgTempC;
    long longestExcursionMinutes;
    StockAdvice_t advice;
} FridgeSummary_t;
```

| Member | C Type | Valid Range or Size | Description |
|---|---|---|---|
| fridgeId | char[11] | valid fridge ID | Fridge summarised |
| totalReadings | size_t | 1 to 500 | Readings of this fridge |
| statusCounts | size_t[5] | each 0 to totalReadings | Count per TempStatus_t |
| minTempC / maxTempC / avgTempC | double | -50.0 to 50.0 | Temperature statistics |
| longestExcursionMinutes | long | 0 or more | Longest continuous excursion |
| advice | StockAdvice_t | enum values | Stock recommendation |

### 7.2 Enumeration Definitions

#### `TempStatus_t` - status of one reading
| Enumeration Constant | Meaning |
|---|---|
| TEMP_STATUS_NORMAL | 2.5 C to 7.5 C inclusive |
| TEMP_STATUS_WARNING | 2.0 to below 2.5 C, or above 7.5 up to 8.0 C (in range but near a limit) |
| TEMP_STATUS_COLD_EXCURSION | 0.0 C to below 2.0 C |
| TEMP_STATUS_HOT_EXCURSION | Above 8.0 C |
| TEMP_STATUS_FREEZE_RISK | Below 0.0 C |
| TEMP_STATUS_COUNT | Number of statuses (array size, not a real status) |

#### `StockAdvice_t` - recommendation for the stock
| Enumeration Constant | Meaning |
|---|---|
| ADVICE_SAFE | No warnings or excursions |
| ADVICE_REVIEW | Warnings or short excursions (30 minutes or less) - supervisor decides |
| ADVICE_QUARANTINE | Freeze risk, or an excursion longer than 30 minutes - do not use until cleared |

#### `Status_t` - result of every operation
See section 11.1.

#### `MenuOption_t` - menu choices
`MENU_SAVE_AND_EXIT` (0), `MENU_ADD_READING` (1), `MENU_VIEW_FRIDGE` (2), `MENU_CORRECT_READING` (3), `MENU_DELETE_READING` (4), `MENU_FRIDGE_SUMMARY` (5), `MENU_ALL_SUMMARIES` (6), `MENU_ALERT_LIST` (7), `MENU_EXPORT_REPORT` (8), `MENU_SAVE_DATA` (9).

### 7.3 Constants (all in `config.h`)

| Constant | Value | Purpose |
|---|---|---|
| FRIDGE_ID_MIN_LEN / FRIDGE_ID_MAX_LEN | 4 / 10 | Fridge ID length limits |
| FRIDGE_ID_BUFFER_SIZE | 11 | Buffer including '\0' |
| TIMESTAMP_LEN / TIMESTAMP_BUFFER_SIZE | 16 / 17 | Length of 'YYYY-MM-DD HH:MM' |
| TIMESTAMP_MIN_YEAR / TIMESTAMP_MAX_YEAR | 2000 / 2099 | Accepted year range |
| RECORDER_NAME_MAX_LEN / _BUFFER_SIZE | 30 / 31 | Recorder name limit |
| MAX_READINGS | 500 | Store capacity |
| SENSOR_MIN_C / SENSOR_MAX_C | -50.0 / 50.0 | Plausible sensor range |
| SAFE_MIN_C / SAFE_MAX_C | 2.0 / 8.0 | Vaccine storage range |
| WARNING_MARGIN_C | 0.5 | Distance from a limit that raises a warning |
| FREEZE_POINT_C | 0.0 | Below this is freeze risk |
| EXCURSION_LIMIT_MINUTES | 30 | Longest tolerated continuous excursion |
| LINE_BUFFER_SIZE | 128 | Input and file line buffer |
| MAX_INPUT_ATTEMPTS | 3 | Retries per prompt |
| DEFAULT_DATA_FILE | "data/readings.txt" | Live data file |
| REPORT_FILE_PATH | "data/fridge_report.txt" | Exported report |

### 7.4 Data Dictionary

| Data Item | C Type | Valid Range or Size | Validation Rule | Description |
|---|---|---|---|---|
| Fridge ID | char[11] | 4-10 characters | A-Z, 0-9, '-'; first character A-Z | Identifies a fridge |
| Timestamp | char[17] | 16 characters | YYYY-MM-DD HH:MM, real calendar time, 2000-2099 | When the reading was taken |
| Temperature | double | -50.0 to 50.0 | Finite number within sensor range | Measured temperature (C) |
| Recorder name | char[31] | 1-30 characters | Letters, space, '.', '-'; starts with a letter | Who recorded it |
| Reading status | TempStatus_t | 5 values | Derived by classifyTemperature() | Result of classification |
| Menu choice | int | 0 to 9 | Whole text is an integer in range | Selected menu option |
| Excursion minutes | long | 0 or more | Computed from validated timestamps | Longest continuous excursion |

## 8. Function Design

Every important function is specified below. Test IDs refer to section 14.

### 8.1 Function: `validateFridgeId`

**Module:** validation.c

**Prototype:**

```c
Status_t validateFridgeId(const char *fridgeId);
```

**Purpose:** Check that a fridge identifier follows the naming rule.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| fridgeId | const char * | Input | Identifier text | 4-10 chars, A-Z/0-9/'-', first char A-Z |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | ID is valid |
| STATUS_ERR_INVALID_FRIDGE_ID | Length or character rule broken |
| STATUS_ERR_NULL_POINTER | fridgeId is NULL |

**Preconditions:** fridgeId is NUL-terminated or NULL.

**Postconditions:** Input is not modified.

**Errors handled:** NULL, empty, too short/long, lowercase, leading digit, spaces, '|'.

**Related requirements:** FR-02

**Planned unit tests:** UT-01, UT-02, UT-03, UT-04, UT-05, UT-06

---

### 8.2 Function: `validateTemperature`

**Module:** validation.c

**Prototype:**

```c
Status_t validateTemperature(double temperatureC);
```

**Purpose:** Check a temperature against the sensor range.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| temperatureC | double | Input | Temperature in degrees Celsius | -50.0 to 50.0 inclusive, not NaN |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | In range |
| STATUS_ERR_INVALID_TEMPERATURE | Out of range or NaN |

**Preconditions:** None.

**Postconditions:** Input is not modified.

**Errors handled:** Out of range, NaN.

**Related requirements:** FR-03

**Planned unit tests:** UT-07, UT-08

---

### 8.3 Function: `validateTimestamp`

**Module:** validation.c

**Prototype:**

```c
Status_t validateTimestamp(const char *timestamp);
```

**Purpose:** Check that a timestamp is a real calendar date and time.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| timestamp | const char * | Input | Text 'YYYY-MM-DD HH:MM' | Years 2000-2099, valid month/day (leap years), 00:00-23:59 |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Valid |
| STATUS_ERR_INVALID_TIMESTAMP | Format or calendar rule broken |
| STATUS_ERR_NULL_POINTER | timestamp is NULL |

**Preconditions:** None.

**Postconditions:** Input is not modified.

**Errors handled:** Bad layout, 30 Feb, 29 Feb in non-leap year, hour 24, minute 60.

**Related requirements:** FR-04

**Planned unit tests:** UT-09, UT-10, UT-11, UT-12

---

### 8.4 Function: `validateRecorderName`

**Module:** validation.c

**Prototype:**

```c
Status_t validateRecorderName(const char *name);
```

**Purpose:** Check the name of the person who recorded a reading.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| name | const char * | Input | Recorder name | 1-30 chars; letters, space, '.', '-'; first char a letter |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Valid |
| STATUS_ERR_INVALID_NAME | Rule broken |
| STATUS_ERR_NULL_POINTER | name is NULL |

**Preconditions:** None.

**Postconditions:** Input is not modified.

**Errors handled:** Empty, too long, '|' delimiter, leading digit.

**Related requirements:** FR-05

**Planned unit tests:** UT-13, UT-14

---

### 8.5 Function: `parseMenuChoice`

**Module:** validation.c

**Prototype:**

```c
Status_t parseMenuChoice(const char *text, int minChoice, int maxChoice, int *choice);
```

**Purpose:** Convert typed menu text to an integer inside a range.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| text | const char * | Input | User text (trailing whitespace allowed) | Whole text must be an integer |
| minChoice | int | Input | Lowest accepted value | Any |
| maxChoice | int | Input | Highest accepted value | Any |
| choice | int * | Output | Receives the value | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | *choice set |
| STATUS_ERR_INVALID_CHOICE | Not a number, trailing junk, empty or out of range |
| STATUS_ERR_NULL_POINTER | Pointer argument NULL |

**Preconditions:** choice points to an int.

**Postconditions:** *choice changes only on success.

**Errors handled:** 'abc', '', '3x', '10', '-1'.

**Related requirements:** FR-21

**Planned unit tests:** UT-15, UT-16

---

### 8.6 Function: `parseTemperature`

**Module:** validation.c

**Prototype:**

```c
Status_t parseTemperature(const char *text, double *temperatureC);
```

**Purpose:** Convert text to a finite number (range is checked separately).

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| text | const char * | Input | User or file text | Whole text must be a finite number |
| temperatureC | double * | Output | Receives the value | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Value stored |
| STATUS_ERR_INVALID_TEMPERATURE | Not a finite number |
| STATUS_ERR_NULL_POINTER | Pointer argument NULL |

**Preconditions:** temperatureC points to a double.

**Postconditions:** *temperatureC changes only on success.

**Errors handled:** 'abc', '4.5C', 'inf', ''.

**Related requirements:** FR-03, FR-18

**Planned unit tests:** UT-17

---

### 8.7 Function: `timestampToMinutes`

**Module:** timeutil.c

**Prototype:**

```c
Status_t timestampToMinutes(const char *timestamp, long *minutes);
```

**Purpose:** Validate a timestamp and convert it to minutes since 2000-01-01 00:00 so durations can be calculated.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| timestamp | const char * | Input | 'YYYY-MM-DD HH:MM' | Valid calendar time |
| minutes | long * | Output | Minute count | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | *minutes set |
| STATUS_ERR_INVALID_TIMESTAMP | Invalid text |
| STATUS_ERR_NULL_POINTER | Pointer argument NULL |

**Preconditions:** None.

**Postconditions:** *minutes changes only on success.

**Errors handled:** Bad layout or calendar value.

**Related requirements:** FR-04, FR-13

**Planned unit tests:** UT-18, UT-19

---

### 8.8 Function: `classifyTemperature`

**Module:** reading.c

**Prototype:**

```c
TempStatus_t classifyTemperature(double temperatureC);
```

**Purpose:** Decide the status of one reading using the 2-8 C vaccine rules.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| temperatureC | double | Input | Temperature | Already validated |

**Return values:**

| Return Value | Meaning |
|---|---|
| TEMP_STATUS_FREEZE_RISK | < 0.0 |
| TEMP_STATUS_COLD_EXCURSION | 0.0 to < 2.0 |
| TEMP_STATUS_WARNING | 2.0 to < 2.5, or > 7.5 to 8.0 |
| TEMP_STATUS_NORMAL | 2.5 to 7.5 |
| TEMP_STATUS_HOT_EXCURSION | > 8.0 |

**Preconditions:** None.

**Postconditions:** No side effects.

**Errors handled:** None (pure function).

**Related requirements:** FR-07

**Planned unit tests:** UT-20, UT-21, UT-22, UT-23

---

### 8.9 Function: `buildReading`

**Module:** reading.c

**Prototype:**

```c
Status_t buildReading(const char *fridgeId, const char *timestamp, double temperatureC, const char *recordedBy, Reading_t *reading);
```

**Purpose:** Validate all four fields and fill a Reading_t including its computed status.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| fridgeId | const char * | Input | Fridge ID | See FR-02 |
| timestamp | const char * | Input | Time | See FR-04 |
| temperatureC | double | Input | Temperature | See FR-03 |
| recordedBy | const char * | Input | Recorder | See FR-05 |
| reading | Reading_t * | Output | Filled structure | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Reading built |
| (validation status) | First failing field's status |
| STATUS_ERR_NULL_POINTER | Any pointer NULL |

**Preconditions:** reading points to writable memory.

**Postconditions:** *reading is unchanged on failure.

**Errors handled:** Any invalid field.

**Related requirements:** FR-01

**Planned unit tests:** UT-24, UT-26

---

### 8.10 Function: `insertReading`

**Module:** reading.c

**Prototype:**

```c
Status_t insertReading(ReadingStore_t *store, const Reading_t *reading);
```

**Purpose:** Insert a reading at its sorted position (fridge ID, then timestamp).

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | ReadingStore_t * | Input-Output | Reading collection | Initialised |
| reading | const Reading_t * | Input | Reading to add | Built by buildReading() |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Inserted |
| STATUS_ERR_DUPLICATE | Same fridge and time exist |
| STATUS_ERR_STORE_FULL | MAX_READINGS reached |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** store initialised.

**Postconditions:** store->count increases by 1 on success; order preserved.

**Errors handled:** Duplicate, capacity reached.

**Related requirements:** FR-06, FR-08, FR-20

**Planned unit tests:** UT-25, UT-27, UT-28

---

### 8.11 Function: `addReading`

**Module:** reading.c

**Prototype:**

```c
Status_t addReading(ReadingStore_t *store, const char *fridgeId, const char *timestamp, double temperatureC, const char *recordedBy);
```

**Purpose:** Convenience operation: build a validated reading and insert it.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | ReadingStore_t * | Input-Output | Collection | Initialised |
| fridgeId, timestamp, temperatureC, recordedBy | see buildReading | Input | Reading fields | See buildReading |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Added |
| (any status of buildReading / insertReading) | Reason for rejection |

**Preconditions:** store initialised.

**Postconditions:** Store unchanged on failure.

**Errors handled:** All validation errors, duplicate, store full.

**Related requirements:** FR-01, FR-06, FR-20

**Planned unit tests:** UT-24, UT-25, UT-26, UT-27

---

### 8.12 Function: `findReadingIndex`

**Module:** reading.c

**Prototype:**

```c
Status_t findReadingIndex(const ReadingStore_t *store, const char *fridgeId, const char *timestamp, size_t *index);
```

**Purpose:** Locate a reading by fridge ID and timestamp.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | const ReadingStore_t * | Input | Collection | Initialised |
| fridgeId | const char * | Input | Key part 1 | Not NULL |
| timestamp | const char * | Input | Key part 2 | Not NULL |
| index | size_t * | Output | Position found | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | *index set |
| STATUS_ERR_NOT_FOUND | No such reading |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** None.

**Postconditions:** Store not modified.

**Errors handled:** Missing record, NULL.

**Related requirements:** FR-10, FR-11

**Planned unit tests:** UT-29

---

### 8.13 Function: `correctReadingTemperature`

**Module:** reading.c

**Prototype:**

```c
Status_t correctReadingTemperature(ReadingStore_t *store, const char *fridgeId, const char *timestamp, double newTemperatureC);
```

**Purpose:** Replace a reading's temperature and re-classify it.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | ReadingStore_t * | Input-Output | Collection | Initialised |
| fridgeId, timestamp | const char * | Input | Identify the reading | Existing reading |
| newTemperatureC | double | Input | Corrected value | -50.0 to 50.0 |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Updated |
| STATUS_ERR_INVALID_TEMPERATURE | Out of range |
| STATUS_ERR_NOT_FOUND | No such reading |
| STATUS_ERR_NULL_POINTER | store NULL |

**Preconditions:** store initialised.

**Postconditions:** Temperature and status updated together.

**Errors handled:** Bad temperature, missing record.

**Related requirements:** FR-10

**Planned unit tests:** UT-30, UT-31

---

### 8.14 Function: `deleteReading`

**Module:** reading.c

**Prototype:**

```c
Status_t deleteReading(ReadingStore_t *store, const char *fridgeId, const char *timestamp);
```

**Purpose:** Remove one reading and close the gap.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | ReadingStore_t * | Input-Output | Collection | Initialised |
| fridgeId, timestamp | const char * | Input | Identify the reading | Existing reading |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Removed |
| STATUS_ERR_NOT_FOUND | No such reading |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** store initialised.

**Postconditions:** count decreases by 1; order preserved.

**Errors handled:** Missing record.

**Related requirements:** FR-11

**Planned unit tests:** UT-32

---

### 8.15 Function: `getFridgeRange`

**Module:** reading.c

**Prototype:**

```c
Status_t getFridgeRange(const ReadingStore_t *store, const char *fridgeId, size_t *start, size_t *count);
```

**Purpose:** Find where one fridge's readings start and how many there are (they are contiguous because the store is sorted).

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | const ReadingStore_t * | Input | Collection | Sorted |
| fridgeId | const char * | Input | Fridge to find | Not NULL |
| start | size_t * | Output | First index | Not NULL |
| count | size_t * | Output | Number of readings | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Range returned |
| STATUS_ERR_EMPTY | Store has no readings |
| STATUS_ERR_NOT_FOUND | Fridge not present |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** Store sorted (guaranteed by insertReading).

**Postconditions:** Store not modified.

**Errors handled:** Empty store, unknown fridge.

**Related requirements:** FR-09, FR-12

**Planned unit tests:** UT-33

---

### 8.16 Function: `calculateTemperatureStats`

**Module:** report.c

**Prototype:**

```c
Status_t calculateTemperatureStats(const Reading_t *readings, size_t count, double *minTempC, double *maxTempC, double *avgTempC);
```

**Purpose:** Compute minimum, maximum and average temperature.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| readings | const Reading_t * | Input | Array of readings | Not NULL |
| count | size_t | Input | Number of readings | > 0 |
| minTempC, maxTempC, avgTempC | double * | Output | Results | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Results set |
| STATUS_ERR_EMPTY | count is 0 |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** readings has count valid elements.

**Postconditions:** Outputs set only on success.

**Errors handled:** Empty input.

**Related requirements:** FR-12

**Planned unit tests:** UT-42

---

### 8.17 Function: `calculateLongestExcursionMinutes`

**Module:** report.c

**Prototype:**

```c
Status_t calculateLongestExcursionMinutes(const Reading_t *readings, size_t count, long *minutes);
```

**Purpose:** Find the longest continuous out-of-range period in one fridge's time-ordered readings. An excursion lasts until the next in-range reading (conservative); if the data ends out of range it lasts to the last reading.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| readings | const Reading_t * | Input | One fridge's readings in time order | Not NULL |
| count | size_t | Input | Number of readings | > 0 |
| minutes | long * | Output | Longest excursion | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | *minutes set (0 if none) |
| STATUS_ERR_EMPTY | count is 0 |
| STATUS_ERR_INVALID_TIMESTAMP | Bad timestamp in data |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** Readings belong to one fridge and are time-ordered.

**Postconditions:** Input not modified.

**Errors handled:** Empty input, invalid timestamp.

**Related requirements:** FR-13

**Planned unit tests:** UT-35, UT-36, UT-37, UT-38, UT-39

---

### 8.18 Function: `determineStockAdvice`

**Module:** report.c

**Prototype:**

```c
StockAdvice_t determineStockAdvice(size_t freezeCount, size_t excursionCount, size_t warningCount, long longestExcursionMinutes);
```

**Purpose:** Decide whether vaccine stock is safe, needs review or must be quarantined.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| freezeCount | size_t | Input | Readings below 0 C | Any |
| excursionCount | size_t | Input | Cold plus hot excursion readings | Any |
| warningCount | size_t | Input | Warning readings | Any |
| longestExcursionMinutes | long | Input | Longest excursion | Any |

**Return values:**

| Return Value | Meaning |
|---|---|
| ADVICE_QUARANTINE | freezeCount > 0 or longest > 30 min |
| ADVICE_REVIEW | Any other excursion or warning |
| ADVICE_SAFE | None of the above |

**Preconditions:** None.

**Postconditions:** No side effects.

**Errors handled:** None (pure function).

**Related requirements:** FR-14

**Planned unit tests:** UT-40, UT-41

---

### 8.19 Function: `buildFridgeSummary`

**Module:** report.c

**Prototype:**

```c
Status_t buildFridgeSummary(const ReadingStore_t *store, const char *fridgeId, FridgeSummary_t *summary);
```

**Purpose:** Combine range lookup, statistics, status counts, excursion analysis and advice for one fridge.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | const ReadingStore_t * | Input | Collection | Sorted |
| fridgeId | const char * | Input | Fridge to summarise | Existing fridge |
| summary | FridgeSummary_t * | Output | Computed summary | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Summary filled |
| STATUS_ERR_EMPTY | Store empty |
| STATUS_ERR_NOT_FOUND | Unknown fridge |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** None.

**Postconditions:** Store not modified.

**Errors handled:** Empty store, unknown fridge, NULL.

**Related requirements:** FR-12, FR-13, FR-14

**Planned unit tests:** UT-43, UT-44

---

### 8.20 Function: `parseReadingLine`

**Module:** file_handler.c

**Prototype:**

```c
Status_t parseReadingLine(const char *line, Reading_t *reading);
```

**Purpose:** Split one 'ID|time|temp|name' line, validate every field and build a reading.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| line | const char * | Input | One text line (newline allowed) | Shorter than LINE_BUFFER_SIZE |
| reading | Reading_t * | Output | Parsed reading | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Parsed |
| STATUS_ERR_FILE_FORMAT | Wrong field count or line too long |
| (validation status) | Field value invalid |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** None.

**Postconditions:** *reading unchanged on failure.

**Errors handled:** Wrong field count, bad fields, over-long line.

**Related requirements:** FR-18

**Planned unit tests:** UT-47, UT-48, UT-49

---

### 8.21 Function: `loadReadingsFromFile`

**Module:** file_handler.c

**Prototype:**

```c
Status_t loadReadingsFromFile(const char *path, ReadingStore_t *store, size_t *loadedCount, size_t *skippedCount);
```

**Purpose:** Read the data file, add every valid line to the store and count lines that had to be skipped.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| path | const char * | Input | Relative file path | Not NULL |
| store | ReadingStore_t * | Input-Output | Receives readings | Initialised |
| loadedCount | size_t * | Output | Lines added | Not NULL |
| skippedCount | size_t * | Output | Lines rejected | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | File processed (even if empty) |
| STATUS_ERR_FILE_OPEN | File missing or unreadable |
| STATUS_ERR_FILE_IO | Read error or close failure |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** store initialised.

**Postconditions:** Valid, non-duplicate lines are in the store.

**Errors handled:** Missing file, invalid/duplicate lines, over-long lines, comments, empty file.

**Related requirements:** FR-18, FR-20

**Planned unit tests:** UT-51, UT-52, UT-53, UT-54

---

### 8.22 Function: `saveReadingsToFile`

**Module:** file_handler.c

**Prototype:**

```c
Status_t saveReadingsToFile(const char *path, const ReadingStore_t *store);
```

**Purpose:** Write all readings to '<path>.tmp' and rename it over the real file so a failed save cannot destroy old data.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| path | const char * | Input | Relative file path | Short enough for the temp path buffer |
| store | const ReadingStore_t * | Input | Readings to save | Not NULL |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Saved |
| STATUS_ERR_FILE_OPEN | Cannot create temp file |
| STATUS_ERR_FILE_IO | Write, close or rename failed |
| STATUS_ERR_INVALID_ARGUMENT | Path too long |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** None.

**Postconditions:** File holds exactly the store's readings, or the old file is untouched.

**Errors handled:** Unwritable path, write failure.

**Related requirements:** FR-19

**Planned unit tests:** UT-50, UT-55

---

### 8.23 Function: `exportReportToFile`

**Module:** report.c

**Prototype:**

```c
Status_t exportReportToFile(const ReadingStore_t *store, const char *path);
```

**Purpose:** Write the all-fridge summaries and the alert list to a text report.

**Parameters:**

| Parameter | C Type | Direction | Description | Valid Values |
|---|---|---|---|---|
| store | const ReadingStore_t * | Input | Readings | Not empty |
| path | const char * | Input | Report file path | Writable |

**Return values:**

| Return Value | Meaning |
|---|---|
| STATUS_SUCCESS | Report written |
| STATUS_ERR_EMPTY | No readings |
| STATUS_ERR_FILE_OPEN | Cannot open file |
| STATUS_ERR_FILE_IO | Write/close failed |
| STATUS_ERR_NULL_POINTER | Pointer NULL |

**Preconditions:** None.

**Postconditions:** Report file contains summaries and alerts.

**Errors handled:** Empty store, unwritable path.

**Related requirements:** FR-15, FR-16, FR-17

**Planned unit tests:** UT-45, UT-46

---

## 9. Input-Validation Plan

| Input | Source | Validation Rule | Invalid Example | Expected Error Behaviour |
|---|---|---|---|---|
| Menu choice | User | Whole text is an integer 0-9 | `abc`, `10`, `3x`, empty | 'Invalid choice' message; menu shown again |
| Fridge ID | User / File | 4-10 chars, A-Z 0-9 '-', starts with a letter | `fr-001`, `FR1`, `1FR-001` | Message and re-prompt (max 3 tries); file line skipped |
| Timestamp | User / File | `YYYY-MM-DD HH:MM`, real date, 2000-2099 | `2026-02-30 10:00`, `2025-1-1 9:00` | Message and re-prompt; file line skipped |
| Temperature | User / File | Finite number, -50.0 to 50.0 (floating point) | `warm`, `4.5C`, `55`, `nan` | Message and re-prompt; file line skipped |
| Recorder name | User / File | 1-30 chars; letters, space, '.', '-' | empty, `A\|B`, 31 letters | Message and re-prompt; file line skipped |
| Delete confirmation | User | Only `y` or `Y` confirms | `n`, anything else | Deletion cancelled |
| Empty input | User | Empty text fails every field rule above | (just Enter) | Same message as an invalid value |
| Over-long input | User | Line must fit LINE_BUFFER_SIZE; rest is discarded | 200 characters | 'Invalid argument or input is too long' |
| Duplicate reading | User / File | Same fridge ID and timestamp not allowed | Add FR-001 08:00 twice | 'Reading already exists'; file line counted as skipped |
| Capacity | User / File | Maximum 500 readings | 501st reading | 'Storage is full'; file line skipped |
| File line | File | Exactly 4 fields separated by `\|`; line shorter than 128 chars; blank and `#` lines ignored | `garbage`, 5 fields | Line skipped and counted; warning shown at start-up |

**Validation strategy.** Text is always read with `fgets` into a bounded buffer. Each field has exactly one validator in `validation.c`; both the interactive path (`ui.c`) and the file path (`file_handler.c`) reach the same validators through `buildReading()`, so a rule is written once and cannot differ between keyboard and file. Numbers are converted with `strtol` / `strtod` and accepted only if the *whole* text was consumed. Validators return a `Status_t`; they never print. A prompt retries up to three times and then abandons the operation instead of looping forever.

## 10. File-Handling Design

### 10.1 File Summary

| File | Purpose | Format | Created By | Read By | Updated By |
|---|---|---|---|---|---|
| data/readings.txt | Live log of all readings | Text, one reading per line | First save (or `make run`, which copies the sample) | `loadReadingsFromFile` at start-up | `saveReadingsToFile` |
| data/sample_data.txt | Example data for demonstration and tests | Text | Developer (tracked in Git) | `make run` (copies it) | Never |
| data/fridge_report.txt | Exported report | Text | `exportReportToFile` | User | Overwritten on each export |
| data/readings.txt.tmp | Temporary file used while saving | Text | `saveReadingsToFile` | Nobody | Renamed over readings.txt, or deleted on failure |

### 10.2 Record Format

```
# VaxWatch readings: FRIDGE_ID|YYYY-MM-DD HH:MM|temperature_C|recorded_by
FR-001|2026-11-10 08:00|4.80|Nurse Anita Rao
FR-002|2026-11-10 16:00|9.20|Ravi Kumar
```

Four fields separated by `|`. Lines starting with `#` and blank lines are ignored. The status is **not** stored; it is recomputed on load, so the file cannot contain a status that disagrees with the temperature. Temperatures are written with two decimals.

### 10.3 File Operations

| Operation | Function or Module | C Library Function | Failure Handling |
|---|---|---|---|
| Open for reading | loadReadingsFromFile | `fopen(path, "r")` | NULL gives `FILE_OPEN`; main starts an empty log for a missing file, exits for other failures |
| Read | loadReadingsFromFile | `fgets`, `fgetc` (discard over-long lines) | `ferror` gives `FILE_IO` |
| Open for writing | saveReadingsToFile | `fopen(tempPath, "w")` | NULL gives `FILE_OPEN`; old file untouched |
| Write | saveReadingsToFile | `fputs`, `fprintf` | Negative return gives `FILE_IO`; temp file removed |
| Update (replace) | saveReadingsToFile | `rename(tempPath, path)` | Non-zero gives `FILE_IO`; temp file removed |
| Close | load / save / export | `fclose` | Non-zero return gives `FILE_IO` |

### 10.4 File Error Conditions

| Error Condition | Detection Method | Expected Behaviour |
|---|---|---|
| File does not exist | `fopen` returns NULL on load | 'No data file found' - start with an empty log; file is created on first save (UT-51, MT-09) |
| File cannot be opened | `fopen` returns NULL on save | 'The file could not be opened. Data was NOT saved.' The program stays in the menu so the user can retry (MT-09) |
| File is empty | No data lines read | Success with 0 loaded, 0 skipped (UT-53, MT-13) |
| File contains invalid data | `parseReadingLine` / `insertReading` fail | Line skipped, counted, warning shown (UT-52, UT-54, MT-10) |
| Read or write fails | `ferror`, negative `fprintf`, failed `fclose` / `rename` | `FILE_IO`; previous file preserved (UT-50, UT-55) |

## 11. Error-Handling Strategy

### 11.1 Status Representation

```c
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
```

### 11.2 Error Catalogue

| Error ID | Error Condition | Detection Location | Returned Status | User-Facing Behaviour |
|---|---|---|---|---|
| ERR-01 | NULL pointer argument | Start of every public function | STATUS_ERR_NULL_POINTER | Internal error message (should never occur in normal use) |
| ERR-02 | Invalid fridge ID | validateFridgeId | STATUS_ERR_INVALID_FRIDGE_ID | Rule explained; re-prompt |
| ERR-03 | Invalid timestamp | timestampToMinutes | STATUS_ERR_INVALID_TIMESTAMP | Format explained; re-prompt |
| ERR-04 | Temperature not a number / out of range | parseTemperature, validateTemperature | STATUS_ERR_INVALID_TEMPERATURE | Range explained; re-prompt |
| ERR-05 | Invalid recorder name | validateRecorderName | STATUS_ERR_INVALID_NAME | Rule explained; re-prompt |
| ERR-06 | Unsupported menu choice | parseMenuChoice | STATUS_ERR_INVALID_CHOICE | Message; menu again |
| ERR-07 | Duplicate reading | insertReading | STATUS_ERR_DUPLICATE | Message; nothing stored |
| ERR-08 | Reading or fridge not found | findReadingIndex, getFridgeRange | STATUS_ERR_NOT_FOUND | 'No matching record was found' |
| ERR-09 | Store full | insertReading | STATUS_ERR_STORE_FULL | 'Storage is full' |
| ERR-10 | No readings to process | report and range functions | STATUS_ERR_EMPTY | 'There are no readings to process' |
| ERR-11 | File cannot be opened | load / save / export | STATUS_ERR_FILE_OPEN | Message; data kept in memory |
| ERR-12 | File read/write failure | load / save / export | STATUS_ERR_FILE_IO | Message; old file preserved |
| ERR-13 | Bad file line | parseReadingLine | STATUS_ERR_FILE_FORMAT / field status | Line skipped and counted |
| ERR-14 | Input stream closed | readInputLine | STATUS_ERR_INPUT_CLOSED | Save if needed, then exit |
| ERR-15 | Over-long input line | readInputLine | STATUS_ERR_INVALID_ARGUMENT | Message; rest of line discarded |

### 11.3 Recovery Strategy

- Every function that can fail returns a `Status_t`; callers check it and none is ignored.
- Invalid user input never changes data: a field is validated *before* anything is stored, and a failed operation leaves the store exactly as it was (tested by UT-26, UT-31).
- The program does not exit on bad input; it explains the problem and returns to the menu.
- If the data file exists but cannot be read, the program exits instead of continuing and later overwriting it.
- Saving uses a temporary file and `rename`, so a failed save keeps the previous file. If saving fails when the user chooses "Save and exit", the program stays open so no data is lost.
- If standard input closes, the program saves any unsaved changes and exits.
- All buffers are fixed-size and bounded by named constants; the project uses no dynamic memory, so there is no allocation failure to handle.

## 12. Coding Standards Plan

### 12.1 Naming Conventions

| Item | Convention | Example |
|---|---|---|
| Source files | lowercase with underscores, `.c` | `file_handler.c` |
| Header files | same base name as the source, `.h` | `file_handler.h` |
| Functions | camelCase starting with a verb | `calculateLongestExcursionMinutes` |
| Local variables | camelCase nouns | `startMinutes` |
| Structures | PascalCase with `_t` | `ReadingStore_t` |
| Enumerations | PascalCase with `_t`; constants UPPER_SNAKE with a prefix | `TempStatus_t`, `TEMP_STATUS_NORMAL` |
| Constants / macros | UPPER_SNAKE_CASE | `EXCURSION_LIMIT_MINUTES` |

### 12.2 Formatting Rules

- **Indentation:** 4 spaces, no tabs.
- **Brace style:** Allman (opening brace on its own line).
- **Maximum line length:** about 100 characters.
- **Compiler warning flags:** `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`, standard `-std=c11`.
- **Comment style:** Doxygen-style `/** */` blocks in headers for purpose, parameters and returns; short `/* */` comments in sources only for non-obvious logic.

### 12.3 Function Rules

- One responsibility per function; validators and calculators do not print.
- Pointer arguments are checked first; read-only parameters are `const`.
- Results are returned as `Status_t`; outputs go through pointer parameters.
- Return values are never ignored (a deliberate best-effort `(void)remove()` is commented).
- Helper functions that are not part of a module's public interface are `static`.

### 12.4 Prohibited Practices

- No `gets`, `scanf` for strings, `strcpy`, `sprintf`.
- No global mutable variables; no absolute or machine-specific paths.
- No magic numbers (named constants or enums are used instead).
- No commented-out code, unused variables or unused functions.
- No function bodies in headers.

## 13. Application Flow

### 13.1 Main Application Flowchart

![Main program flow](flowchart.png)

### 13.2 Operation Flow: Add a Reading

```mermaid
flowchart TD
    A[Menu option 1] --> B[Prompt fridge ID]
    B --> C{validateFridgeId OK?}
    C -- no, tries left --> B
    C -- no, out of tries --> X[Show error and return to menu]
    C -- yes --> D[Prompt timestamp]
    D --> E{validateTimestamp OK?}
    E -- no --> D
    E -- yes --> F[Prompt temperature]
    F --> G{parse and range OK?}
    G -- no --> F
    G -- yes --> H[Prompt recorder name]
    H --> I{validateRecorderName OK?}
    I -- no --> H
    I -- yes --> J[addReading]
    J --> K{Status}
    K -- DUPLICATE / STORE_FULL --> X
    K -- SUCCESS --> L[Show classification and ALERT if not NORMAL]
    L --> M[Mark unsaved changes]
```

### 13.3 Operation Flow: Fridge Summary and Stock Advice

```mermaid
flowchart TD
    A[Menu option 5] --> B[Prompt and validate fridge ID]
    B --> C[getFridgeRange]
    C -->|NOT_FOUND / EMPTY| X[Show error]
    C -->|SUCCESS| D[calculateTemperatureStats]
    D --> E[calculateLongestExcursionMinutes]
    E --> F[Count readings per status]
    F --> G[determineStockAdvice]
    G --> H[printFridgeSummary]
```

### 13.4 Excursion-duration rule

For one fridge's time-ordered readings: find the first out-of-range reading (cold, hot or freeze); extend over the following consecutive out-of-range readings; the excursion ends at the **next in-range reading** (a warning counts as in range), or at the last reading if the data ends out of range; duration is the difference in minutes; the result is the longest such period. Example: 10:00 normal, 10:10 hot, 10:20 hot, 10:40 normal gives 30 minutes (UT-36).

## 14. Unit-Test Plan

### 14.1 Functions Selected for Testing

| Function | Module | Reason for Testing |
|---|---|---|
| validateFridgeId, validateTemperature, validateTimestamp, validateRecorderName | validation.c | Safety of every input; many boundaries |
| parseMenuChoice, parseTemperature | validation.c | Safe text-to-number conversion |
| timestampToMinutes, isLeapYear rules | timeutil.c | Calendar arithmetic drives excursion duration |
| classifyTemperature | reading.c | Core clinical rule with six boundaries |
| addReading, insertReading, correctReadingTemperature, deleteReading, findReadingIndex, getFridgeRange | reading.c | Insertion, deletion, ordering, duplicates, capacity |
| calculateTemperatureStats, calculateLongestExcursionMinutes, determineStockAdvice, buildFridgeSummary | report.c | Calculations and decisions |
| parseReadingLine, loadReadingsFromFile, saveReadingsToFile, exportReportToFile | file_handler.c, report.c | Persistence and file-error behaviour |

Menu printing and prompt functions in `ui.c` are intentionally not unit-tested; they are checked by the application tests (MT-xx) in the project report.

### 14.2 Test Cases (55 tests)

Categories: Positive (normal valid use), Negative (invalid input or error path), Boundary (limits of a rule). The ID in each `/* UT-nn */` comment above the test in `tests/*.cpp` matches this table.

| Test ID | Function | Category | Input or Condition | Expected Result | Requirement ID |
|---|---|---|---|---|---|
| UT-01 | validateFridgeId | Positive | "FR-001", "WARD3-FR2" | STATUS_SUCCESS | FR-02 |
| UT-02 | validateFridgeId | Negative | "" (empty) | INVALID_FRIDGE_ID | FR-02 |
| UT-03 | validateFridgeId | Boundary | "FR-1" (4 chars) and "FR1" (3 chars) | SUCCESS / INVALID_FRIDGE_ID | FR-02 |
| UT-04 | validateFridgeId | Boundary | 10 chars and 11 chars | SUCCESS / INVALID_FRIDGE_ID | FR-02 |
| UT-05 | validateFridgeId | Negative | lowercase, leading digit, space, '\|' | INVALID_FRIDGE_ID | FR-02 |
| UT-06 | validateFridgeId | Negative | NULL pointer | NULL_POINTER | FR-02 |
| UT-07 | validateTemperature | Boundary | -50.0, 50.0, -50.1, 50.1 | SUCCESS, SUCCESS, INVALID, INVALID | FR-03 |
| UT-08 | validateTemperature | Negative | NaN | INVALID_TEMPERATURE | FR-03 |
| UT-09 | validateTimestamp | Positive | 2024-02-29 10:30 (leap day) | STATUS_SUCCESS | FR-04 |
| UT-10 | validateTimestamp | Negative | 2023-02-29 and 2100-02-29 | INVALID_TIMESTAMP | FR-04 |
| UT-11 | validateTimestamp | Boundary | 00:00, 23:59, 24:00, 12:60 | SUCCESS, SUCCESS, INVALID, INVALID | FR-04 |
| UT-12 | validateTimestamp | Negative | empty, 2025-1-1 10:00, slashes, year 1999, NULL | INVALID_TIMESTAMP / NULL_POINTER | FR-04 |
| UT-13 | validateRecorderName | Positive | "Nurse A. Rao" valid; empty, "A\|B", "9Nurse" invalid | SUCCESS / INVALID_NAME | FR-05 |
| UT-14 | validateRecorderName | Boundary | 30 chars and 31 chars | SUCCESS / INVALID_NAME | FR-05 |
| UT-15 | parseMenuChoice | Positive | "3\n", "0", "9" with range 0-9 | SUCCESS with value | FR-21 |
| UT-16 | parseMenuChoice | Negative | "abc", "", "3x", "10", "-1" | INVALID_CHOICE, output unchanged | FR-21 |
| UT-17 | parseTemperature | Positive | "4.5", "-1.25\n" valid; "abc", "4.5C", "inf", "" invalid | SUCCESS / INVALID_TEMPERATURE | FR-03 |
| UT-18 | timestampToMinutes | Positive | 23:50 on 1 Mar to 00:10 on 2 Mar | Difference = 20 min | FR-13 |
| UT-19 | timestampToMinutes | Boundary | 28 Feb to 1 Mar in 2024 and 2023 | 2880 min (leap) / 1440 min | FR-13 |
| UT-20 | classifyTemperature | Positive | 5.0 | NORMAL | FR-07 |
| UT-21 | classifyTemperature | Boundary | 2.5, 2.49, 2.0, 1.99, 0.0 | NORMAL, WARNING, WARNING, COLD, COLD | FR-07 |
| UT-22 | classifyTemperature | Boundary | 7.5, 7.51, 8.0, 8.01 | NORMAL, WARNING, WARNING, HOT | FR-07 |
| UT-23 | classifyTemperature | Boundary | -0.01, -20.0 | FREEZE_RISK | FR-07 |
| UT-24 | addReading | Positive | FR-001, 08:00, 9.1 C, Ravi Kumar | SUCCESS, count 1, HOT_EXCURSION | FR-01 |
| UT-25 | addReading | Negative | Same fridge and time twice | DUPLICATE, count unchanged | FR-06 |
| UT-26 | addReading | Negative | Bad ID / date / temperature / name / NULL store | Matching error, count 0 | FR-01 |
| UT-27 | addReading | Boundary | Fill 500 readings, add a 501st | STORE_FULL, count stays 500 | FR-20 |
| UT-28 | addReading | Positive | Insert FR-002, FR-001 12:00, FR-001 08:00 | Stored sorted by fridge then time | FR-08 |
| UT-29 | findReadingIndex | Positive | Existing and missing keys, NULL fridge ID | SUCCESS index 1 / NOT_FOUND / NULL_POINTER | FR-10 |
| UT-30 | correctReadingTemperature | Positive | 12.0 corrected to 5.0 | Temperature and status become NORMAL | FR-10 |
| UT-31 | correctReadingTemperature | Negative | 80.0 C; unknown time | INVALID_TEMPERATURE / NOT_FOUND, data unchanged | FR-10 |
| UT-32 | deleteReading | Positive | Delete middle of three; delete again | SUCCESS, others shift / NOT_FOUND | FR-11 |
| UT-33 | getFridgeRange | Positive | Three fridges; empty store; unknown fridge | start 1, count 2 / EMPTY / NOT_FOUND | FR-09 |
| UT-34 | countFridges / countReadingsByStatus | Positive | Empty store; two fridges with excursions; NULL store | 0 / 2 fridges, correct counts / 0 | FR-12 |
| UT-35 | calculateLongestExcursionMinutes | Positive | All readings in range | 0 minutes | FR-13 |
| UT-36 | calculateLongestExcursionMinutes | Positive | Out of range 10:10-10:20, recovered 10:40 | 30 minutes | FR-13 |
| UT-37 | calculateLongestExcursionMinutes | Boundary | Data ends while out of range (10:10 to 10:25) | 15 minutes | FR-13 |
| UT-38 | calculateLongestExcursionMinutes | Positive | Two excursions of 10 and 45 minutes | 45 minutes | FR-13 |
| UT-39 | calculateLongestExcursionMinutes | Negative | NULL array; count 0 | NULL_POINTER / EMPTY | FR-13 |
| UT-40 | determineStockAdvice | Boundary | Excursion of exactly 30 and 31 minutes | REVIEW / QUARANTINE | FR-14 |
| UT-41 | determineStockAdvice | Positive | No issues; warnings only; freeze reading | SAFE / REVIEW / QUARANTINE | FR-14 |
| UT-42 | calculateTemperatureStats | Positive | 4.0, 6.0, 8.0; count 0 | min 4, max 8, avg 6 / EMPTY | FR-12 |
| UT-43 | buildFridgeSummary | Positive | 3 readings (5, 9, 5 C) plus another fridge | 3 readings, 1 hot, 60 min, QUARANTINE | FR-12, FR-14 |
| UT-44 | buildFridgeSummary | Negative | Empty store; unknown fridge; NULL summary | EMPTY / NOT_FOUND / NULL_POINTER | FR-12 |
| UT-45 | exportReportToFile | Positive | Two readings, one hot; read file back | File has 'Fridge: FR-001' and 'HOT EXCURSION' | FR-15, FR-16, FR-17 |
| UT-46 | exportReportToFile | Negative | Empty store; unwritable path; NULL path | EMPTY / FILE_OPEN / NULL_POINTER | FR-17 |
| UT-47 | parseReadingLine | Positive | FR-001\|2026-01-01 08:00\|4.75\|Ravi Kumar | All fields parsed, NORMAL | FR-18 |
| UT-48 | parseReadingLine | Negative | 3 fields, 5 fields, empty line | FILE_FORMAT | FR-18 |
| UT-49 | parseReadingLine | Negative | Temperature 'warm' or 75; ID 'x'; NULL | Field's validation status | FR-18 |
| UT-50 | saveReadingsToFile / loadReadingsFromFile | Positive | Save two readings then load them back | Same readings, 0 skipped | FR-18, FR-19 |
| UT-51 | loadReadingsFromFile | Negative | File does not exist | FILE_OPEN, store empty | FR-18 |
| UT-52 | loadReadingsFromFile | Negative | Comment, blank, duplicate, garbage and bad-date lines | 2 loaded, 3 skipped | FR-18 |
| UT-53 | loadReadingsFromFile | Boundary | Empty file | SUCCESS, 0 loaded, 0 skipped | FR-18 |
| UT-54 | loadReadingsFromFile | Boundary | 300-character line followed by a valid line | 1 loaded, 1 skipped | FR-18 |
| UT-55 | saveReadingsToFile | Negative | Directory does not exist; NULL path | FILE_OPEN / NULL_POINTER | FR-19 |

### 14.3 Test Data and Setup

- Test data is created inside each test (no shared state, no dependence on order). Large fills (UT-27) are generated by a small loop.
- Tests that need files write to `build/ut_*_tmp.txt` (the `build/` directory exists because the test binary is built there) and delete the file at the end of the test with `std::remove`, which is itself asserted.
- Missing-file and unwritable-path tests use paths that cannot exist (`build/does_not_exist.txt`, `no_such_directory/...`).
- Each test starts with its own `initReadingStore`, so tests are independent and repeatable.

### 14.4 Expected Test Command

```
make test
```

## 15. Makefile Design

### 15.1 Required Targets

| Target | Purpose | Expected Output |
|---|---|---|
| all | Build the application | `build/vaxwatch`, no warnings |
| run | Build, copy `data/sample_data.txt` to `data/readings.txt` if missing, then start the program | Menu appears; 'Loaded 16 reading(s)' |
| test | Build and execute the gTest suite | One line per test and a final pass count |
| clean | Remove generated files | `build/` removed |

### 15.2 Build Configuration

| Item | Planned Value |
|---|---|
| C compiler | gcc |
| C++ compiler | g++ |
| C compiler flags | `-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -g -MMD -MP` |
| C++ compiler flags | `-std=c++17 -Wall -Wextra -Wpedantic -g -MMD -MP` |
| Include paths | `-Iinclude` |
| gTest libraries | `-lgtest -lgtest_main -lpthread` (override with `GTEST_LIBS=...`) |
| Application executable | `build/vaxwatch` |
| Test executable | `build/run_tests` |

The test executable links all application objects **except** `main.o`, so the real application code is tested. `-MMD -MP` makes Make rebuild objects when a header changes.

## 16. Repository Structure

```
vaxwatch-cold-chain-logger/
|
|-- src/
|   |-- main.c
|   |-- ui.c
|   |-- reading.c
|   |-- report.c
|   |-- validation.c
|   |-- timeutil.c
|   |-- file_handler.c
|   `-- status.c
|
|-- include/
|   |-- config.h
|   |-- status.h
|   |-- timeutil.h
|   |-- validation.h
|   |-- reading.h
|   |-- report.h
|   |-- file_handler.h
|   `-- ui.h
|
|-- tests/
|   |-- test_validation.cpp
|   |-- test_reading.cpp
|   |-- test_report.cpp
|   `-- test_file_handler.cpp
|
|-- data/
|   `-- sample_data.txt
|
|-- docs/
|   |-- project_proposal.md
|   |-- detailed_design.md
|   |-- project_report.md
|   |-- architecture.png
|   `-- flowchart.png
|
|-- Makefile
|-- README.md
|-- .gitignore
`-- LICENSE
```
