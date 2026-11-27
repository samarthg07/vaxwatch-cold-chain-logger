# Project Proposal

## 1. Project Information

### 1.1 Project Title

**VaxWatch: Vaccine Refrigerator Temperature Excursion Logger and Stock-Safety Advisor**

### 1.2 Engineering Domain

Healthcare (vaccine cold-chain management)

### 1.3 Team Details

| Field | Details |
|---|---|
| Student name | [Enter your name] |
| Roll number | [Enter your roll number] |
| Division / batch | [Enter your division / batch] |
| Repository name | vaxwatch-cold-chain-logger |
| GitHub repository link | [Paste your GitHub link after publishing] |

### 1.4 Individual Project Declaration

I confirm that this project is my individual work. I understand the design, source code, unit tests, Makefile and documentation included in this repository, and I am prepared to explain or modify any part during evaluation.

Student signature or acknowledgement: **[Enter acknowledgement]**

---

## 2. Engineering Scenario

### 2.1 Scenario Description

**Where it occurs.** Every clinic, primary health centre, pharmacy and hospital immunisation room keeps vaccines in a purpose-built refrigerator. Most refrigerated vaccines (for example MMR, DPT, hepatitis B and influenza vaccines) must stay between **2 C and 8 C**. Going above 8 C degrades them; dropping below 0 C can freeze and permanently destroy some of them, often with no visible sign.

**Who is involved.** Nurses or pharmacy staff read the fridge thermometer at fixed times (typically twice a day, or more often), and a supervisor or immunisation officer decides whether the stock is still safe to use.

**Current working method.** Readings are written on a paper chart stuck to the fridge door or typed into a loose spreadsheet. When a reading looks wrong, someone has to work out by eye how long the fridge was out of range and whether the vaccines can still be used.

**Information that must be managed.** Fridge identifier, date and time, temperature, and who recorded it.

**Problems in the current method.**
- Impossible dates, mistyped temperatures and duplicate entries go unnoticed.
- Nobody calculates how *long* a temperature excursion lasted, although duration decides whether stock is safe.
- Readings near the limits (for example 7.9 C) are not flagged, so a fridge that is slowly drifting is noticed too late.
- A freezing event (below 0 C) is easy to miss on a paper chart.
- Reports for audits must be compiled by hand.

### 2.2 Problem Statement

In vaccine immunisation rooms and clinic pharmacies, nurses and pharmacy supervisors currently face the problem of checking vaccine-fridge temperatures by hand on paper charts or spreadsheets. The current method results in unnoticed out-of-range readings, mistyped or duplicate entries, no calculation of how long a fridge stayed outside 2-8 C, and slow, error-prone audit reports. The proposed software will provide validated temperature logging, automatic classification of every reading, excursion-duration calculation, and a clear stock recommendation (SAFE, REVIEW or QUARANTINE) so that users can decide quickly and consistently whether vaccines may still be used.

### 2.3 Proposed Solution

VaxWatch is a menu-driven command-line program written in C. It will:

- Accept temperature readings and **validate every field** (fridge ID, real calendar date and time, sensor-range temperature, recorder name).
- **Classify each reading** as NORMAL (2.5-7.5 C), WARNING (within 0.5 C of a limit), COLD EXCURSION (0 to below 2 C), HOT EXCURSION (above 8 C) or FREEZE RISK (below 0 C).
- Keep readings **sorted by fridge and time** and store them in a text file so the log survives between sessions.
- **Calculate** per-fridge minimum, maximum and average temperature, the count of each status, and the **longest continuous excursion in minutes**, using real calendar arithmetic (including leap years).
- **Decide** a stock recommendation: QUARANTINE if any freeze risk exists or an excursion lasted more than 30 minutes; REVIEW if there were warnings or shorter excursions; otherwise SAFE.
- **Report**: per-fridge summary, all-fridge summary, alert list, and an exported text report for audits.

### 2.4 Target Users

| User Type | Responsibility | How the User Will Use the Application |
|---|---|---|
| Nurse / pharmacy assistant | Reads the fridge thermometer and records it | Adds readings; corrects or deletes a wrongly typed reading |
| Immunisation officer / supervisor | Decides if stock can be used | Views fridge summary and stock advice; reads the alert list |
| Clinic administrator / auditor | Keeps compliance records | Exports the report file and reviews all fridges |

---

## 3. Project Scope

### 3.1 In-Scope Features

- Adding, viewing, correcting and deleting temperature readings
- Field-level validation with clear error messages and limited retries
- Automatic classification of every reading against the 2-8 C rule
- Per-fridge statistics, longest-excursion calculation and stock recommendation
- All-fridge summary, alert list and exported text report
- Persistent storage in a pipe-delimited text file with safe loading and saving

### 3.2 Out-of-Scope Features

- Connecting to real temperature sensors or data loggers
- Sending SMS, e-mail or sound alarms
- Tracking individual vaccine batches, expiry dates or patients
- A graphical or web interface
- Different temperature ranges for different vaccine types (the standard 2-8 C range is used)

### 3.3 Assumptions

- All monitored vaccines use the 2-8 C refrigerated range.
- Readings are entered in degrees Celsius and in local time.
- A fridge stays out of range until the next in-range reading is recorded (a conservative estimate).
- The 30-minute excursion limit and 0.5 C warning margin are teaching defaults held in one configuration header and can be changed.
- The recommendation supports, but does not replace, the decision of the responsible health professional and the vaccine manufacturer's guidance.

### 3.4 Constraints

- Command-line interface only
- File-based storage in a text file
- Maximum of 500 readings held in memory
- Individual project written in C11 with gTest unit tests
- Relative file paths only

---

## 4. Requirements

### 4.1 Functional Requirements

| ID | Functional Requirement | Priority | Verification Method |
|---|---|---|---|
| FR-01 | The system shall record a temperature reading with fridge ID, timestamp, temperature and recorder name. | High | Test / Demonstration |
| FR-02 | The system shall validate fridge IDs (4-10 characters, A-Z, 0-9, '-', starting with a letter). | High | Test |
| FR-03 | The system shall accept only temperatures within the sensor range of -50.0 to 50.0 C. | High | Test |
| FR-04 | The system shall accept only real calendar timestamps in the form YYYY-MM-DD HH:MM. | High | Test |
| FR-05 | The system shall validate the recorder name (1-30 letters, spaces, '.', '-'). | Medium | Test |
| FR-06 | The system shall reject a second reading for the same fridge and time. | High | Test |
| FR-07 | The system shall classify each reading as normal, warning, cold excursion, hot excursion or freeze risk. | High | Test |
| FR-08 | The system shall keep readings sorted by fridge ID and then by time. | Medium | Test |
| FR-09 | The system shall list all readings of a chosen fridge. | Medium | Demonstration / Test |
| FR-10 | The system shall allow the temperature of an existing reading to be corrected and re-classified. | Medium | Test |
| FR-11 | The system shall delete a chosen reading after user confirmation. | Medium | Test / Demonstration |
| FR-12 | The system shall calculate minimum, maximum and average temperature and the count of each status per fridge. | High | Test |
| FR-13 | The system shall calculate the longest continuous temperature excursion of a fridge in minutes. | High | Test |
| FR-14 | The system shall recommend SAFE, REVIEW or QUARANTINE for the stock in a fridge. | High | Test |
| FR-15 | The system shall show a summary of all fridges. | Medium | Demonstration / Test |
| FR-16 | The system shall list every reading that is not normal. | Medium | Demonstration / Test |
| FR-17 | The system shall export the summaries and alerts to a text report file. | Medium | Test |
| FR-18 | The system shall load readings from a text file at start-up and skip and count invalid lines. | High | Test |
| FR-19 | The system shall save all readings to the text file without risking existing data. | High | Test |
| FR-20 | The system shall reject new readings when 500 readings are stored. | Medium | Test |
| FR-21 | The system shall reject unsupported menu choices and invalid typed input without crashing. | High | Test / Negative testing |

### 4.2 Non-Functional Requirements

| ID | Non-Functional Requirement | Verification Method |
|---|---|---|
| NFR-01 | The source code shall compile without warnings using -Wall -Wextra -Wpedantic (plus -Wshadow -Wconversion). | Build output |
| NFR-02 | The project shall use a modular multi-file structure; main.c shall only control the workflow. | Code review |
| NFR-03 | The application shall handle invalid input without crashing. | Negative testing, MT-03 to MT-13 |
| NFR-04 | Important functions shall be tested using gTest. | Unit-test output (55 tests) |
| NFR-05 | The project shall build using a Makefile with all, run, test and clean targets. | Build demonstration |
| NFR-06 | The project shall be maintained in a GitHub repository with meaningful commits. | Repository review |
| NFR-07 | All user input shall be read with bounded functions (fgets) and all string copies shall be size-checked. | Code review, UT-12, UT-54 |
| NFR-08 | The program shall not use global mutable variables or absolute file paths. | Code review |
| NFR-09 | Saving shall never destroy the previous data file if the save fails (temporary file then rename). | UT-50, UT-55, MT-09 |
| NFR-10 | The program shall build and run on Linux and macOS with a C11 compiler. | Build demonstration |

The full requirement-to-module-to-test traceability table is in [detailed_design.md](detailed_design.md), section 4.3.

---

## 5. High-Level Architecture

### 5.1 Architecture Description

The program is organised in four layers. Lower layers never call upward.

- **User-interface layer** - `main.c` initialises the program, loads data, runs the menu loop and saves; `ui.c` shows the menu, prompts for input, retries on invalid input and calls the lower layers.
- **Application-logic layer** - `reading.c` owns the reading data model and the in-memory store (add, find, correct, delete, classify, sorted order). `report.c` performs calculations and decisions (statistics, excursion duration, stock advice) and writes reports.
- **Service layer** - `validation.c` (field rules and safe text-to-number conversion), `timeutil.c` (calendar arithmetic) and `file_handler.c` (loading and saving the text file).
- **Shared definitions** - `config.h` holds every constant and threshold; `status.h/.c` defines one `Status_t` return type used by all modules.

### 5.2 Architecture Diagram

![Software Architecture](architecture.png)

### 5.3 High-Level Workflow

![Main program flow](flowchart.png)

1. Start; load `data/readings.txt` (invalid lines are skipped and counted; a missing file starts an empty log).
2. Display the menu and read a choice; reject anything that is not a listed number.
3. Run the chosen operation (add, view, correct, delete, summaries, alerts, export, save).
4. Show a success message or a clear error message and return to the menu.
5. On "Save and exit" (or end of input), save if anything changed, then exit.

### 5.4 Initial Modules

| Module | Source File | Header File | Responsibility |
|---|---|---|---|
| Main application | main.c | - | Start-up, load, menu loop, save, exit |
| User interface | ui.c | ui.h | Menu, prompts, handlers |
| Reading store | reading.c | reading.h | Data model, classification, add / find / correct / delete |
| Reports | report.c | report.h | Statistics, excursion duration, stock advice, report output |
| Validation | validation.c | validation.h | Field validation, safe number parsing |
| Time utility | timeutil.c | timeutil.h | Leap years, timestamp to minutes |
| File handler | file_handler.c | file_handler.h | Load and save the data file |
| Status codes | status.c | status.h | Shared `Status_t` and message text |

### 5.5 Planned C Concepts

| Concept | Where it is used |
|---|---|
| Structures | `Reading_t`, `ReadingStore_t`, `FridgeSummary_t` |
| Enumerations | `TempStatus_t`, `StockAdvice_t`, `Status_t`, `MenuOption_t` |
| Arrays | Fixed-capacity `items[MAX_READINGS]`; local line buffers |
| Strings | Bounded copying with `snprintf`, `strcmp`, `strchr`, `strcspn` |
| Pointers and `const` | Output parameters, read-only views of the store |
| Function pointers | `TextValidator_t` used by the generic prompt function |
| Dynamic data movement | `memmove` for sorted insertion and deletion |
| File handling | `fopen`, `fgets`, `fprintf`, `fclose`, `rename`, `remove` with every result checked |
| Input handling | `fgets` + `strtol` / `strtod` with full-string checks (no `scanf`) |
| Sorting / ordering | Sorted insertion by (fridge ID, timestamp) |
| Calendar logic | Leap-year rules and date-to-minutes conversion |
| Macros and constants | Named constants in `config.h`; header guards; `extern "C"` for C++ tests |
| Multi-file build | Makefile with dependency tracking and a separate gTest target |
