# VaxWatch - Vaccine Refrigerator Temperature Excursion Logger and Stock-Safety Advisor

**Engineering domain:** Healthcare (vaccine cold-chain management)

A menu-driven command-line program in C that logs vaccine-fridge temperatures, flags readings that are out of range, calculates how long a fridge stayed out of range, and tells staff whether the vaccines in that fridge are **SAFE**, need **REVIEW**, or must be **QUARANTINED**.

## Problem Statement

In vaccine immunisation rooms and clinic pharmacies, nurses and pharmacy supervisors currently check vaccine-fridge temperatures by hand on paper charts or spreadsheets. This leads to unnoticed out-of-range readings, mistyped or duplicate entries, no calculation of how long a fridge stayed outside the safe 2-8 C range, and slow, error-prone audit reports.

## Proposed Solution

VaxWatch validates every reading as it is entered, classifies it against the 2-8 C rule, keeps a sorted log in a text file, calculates per-fridge statistics and the **longest continuous excursion in minutes**, and recommends what to do with the stock. Reports can be shown on screen or exported to a file.

## Features

- Add, view, correct and delete temperature readings
- Validation of fridge ID, real calendar date/time (including leap years), temperature range and recorder name, with retries
- Classification: `NORMAL` (2.5-7.5 C), `WARNING` (within 0.5 C of a limit), `COLD EXCURSION` (0 to <2 C), `HOT EXCURSION` (>8 C), `FREEZE RISK` (<0 C)
- Per-fridge minimum, maximum, average, status counts and longest excursion
- Stock advice: `SAFE`, `REVIEW`, `QUARANTINE` (freeze risk, or excursion longer than 30 minutes)
- Summary of all fridges, alert list, exported report file
- Persistent text-file storage; invalid file lines are skipped and counted; saves cannot destroy the previous file

## Functional Requirements Summary

| ID | Requirement (short) | ID | Requirement (short) |
|---|---|---|---|
| FR-01 | Record a reading | FR-12 | Min / max / average / status counts |
| FR-02 | Validate fridge ID | FR-13 | Longest excursion in minutes |
| FR-03 | Validate temperature | FR-14 | SAFE / REVIEW / QUARANTINE advice |
| FR-04 | Validate timestamp | FR-15 | All-fridge summary |
| FR-05 | Validate recorder name | FR-16 | Alert list |
| FR-06 | Reject duplicates | FR-17 | Export report file |
| FR-07 | Classify each reading | FR-18 | Load file, skip bad lines |
| FR-08 | Keep readings sorted | FR-19 | Safe save |
| FR-09 | View one fridge | FR-20 | Capacity limit (500) |
| FR-10 | Correct a temperature | FR-21 | Reject bad menu/typed input |
| FR-11 | Delete with confirmation | | |

Full requirements, traceability and tests: [docs/project_proposal.md](docs/project_proposal.md), [docs/detailed_design.md](docs/detailed_design.md).

## Software Architecture

![Software Architecture](docs/architecture.png)

Four layers, each calling only the layers below: user interface (`main.c`, `ui.c`), application logic (`reading.c`, `report.c`), services (`validation.c`, `timeutil.c`, `file_handler.c`) and shared definitions (`config.h`, `status.h/.c`).

## Module Descriptions

| Module | Responsibility |
|---|---|
| `main.c` | Start-up, load data, menu loop, save on exit. No business logic. |
| `ui.c` / `ui.h` | Menu, safe line input, prompts with retry, one handler per menu option |
| `reading.c` / `reading.h` | `Reading_t` and the sorted `ReadingStore_t`; classify, add, find, correct, delete |
| `report.c` / `report.h` | Statistics, excursion duration, stock advice, summaries, alert list, report export |
| `validation.c` / `validation.h` | Field validation and safe text-to-number parsing |
| `timeutil.c` / `timeutil.h` | Leap years and timestamp-to-minutes conversion |
| `file_handler.c` / `file_handler.h` | Load and save the pipe-delimited data file |
| `status.c` / `status.h` | Shared `Status_t` return type and message text |
| `config.h` | All constants and clinical thresholds |

## Folder Structure

```
vaxwatch-cold-chain-logger/
|-- src/        main.c ui.c reading.c report.c validation.c timeutil.c file_handler.c status.c
|-- include/    config.h status.h timeutil.h validation.h reading.h report.h file_handler.h ui.h
|-- tests/      test_validation.cpp test_reading.cpp test_report.cpp test_file_handler.cpp
|-- data/       sample_data.txt
|-- docs/       project_proposal.md detailed_design.md project_report.md architecture.png flowchart.png
|-- Makefile
|-- README.md
|-- .gitignore
`-- LICENSE
```

## C Concepts Used

Structures and enumerations; fixed-size arrays and strings with bounded copying (`snprintf`); pointers and `const` parameters; output parameters; a function pointer (`TextValidator_t`); `memmove` for sorted insertion and deletion; file handling (`fopen`, `fgets`, `fprintf`, `fclose`, `rename`); safe numeric input (`strtol`, `strtod`); leap-year calendar arithmetic; header guards and `extern "C"` linkage for C++ tests; multi-file build with a Makefile.

## Coding Standards Followed

Four-space indentation, Allman braces, camelCase functions, `PascalCase_t` types, `UPPER_SNAKE_CASE` constants, no magic numbers, no global mutable variables, no unsafe input functions, every return value checked, one responsibility per function, Doxygen-style header comments. Built with `-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion` and **zero warnings**.

## Prerequisites

- GCC (C11) and G++ (C++17), GNU Make
- Google Test (only needed for `make test`)
  - Ubuntu / Debian: `sudo apt install build-essential libgtest-dev`
  - Fedora: `sudo dnf install gcc gcc-c++ make gtest-devel`
  - macOS: `brew install googletest` and run tests with  
    `make test GTEST_INC=-I/opt/homebrew/include GTEST_LIBS="-L/opt/homebrew/lib -lgtest -lgtest_main -lpthread"`
  - If your Linux package ships only sources, build the libraries once:  
    `cd /usr/src/googletest && sudo cmake . && sudo make && sudo cp lib/*.a /usr/lib`

## Build Instructions

```bash
git clone <your-repository-link>
cd vaxwatch-cold-chain-logger
make all        # creates build/vaxwatch
```

## Run Instructions

```bash
make run
```

`make run` copies `data/sample_data.txt` to `data/readings.txt` the first time (so the tracked sample is never modified), then starts the program. You can also run `./build/vaxwatch path/to/your_file.txt`.

## Test Instructions

```bash
make test
```

## Sample Input

`data/sample_data.txt` (format `FRIDGE_ID|YYYY-MM-DD HH:MM|temperature_C|recorded_by`):

```
FR-002|2026-11-10 08:00|5.60|Nurse Anita Rao
FR-002|2026-11-10 12:00|7.80|Nurse Anita Rao
FR-002|2026-11-10 16:00|9.20|Ravi Kumar
FR-002|2026-11-10 16:20|9.60|Ravi Kumar
FR-002|2026-11-10 17:10|6.50|Ravi Kumar
```

Menu session: `5` (fridge summary), then `FR-002`.

## Sample Output

```
Loaded 16 reading(s) from 'data/readings.txt'.

===== VaxWatch: Vaccine Fridge Cold-Chain Logger =====
 1. Add temperature reading
 2. View readings of a fridge
 3. Correct a reading's temperature
 4. Delete a reading
 5. Fridge summary and stock advice
 6. Summary of all fridges
 7. List all alerts
 8. Export report to file
 9. Save data
 0. Save and exit
Enter choice: 5
Fridge ID: FR-002
Fridge: FR-002
  Readings          : 6
  Temperature (C)   : min 5.20 | max 9.60 | avg 7.32
  Status counts     : normal 3 | warning 1 | cold 0 | hot 2 | freeze 0
  Longest excursion : 70 min
  Stock advice      : QUARANTINE - do not use until cleared
```

Alert list (option 7):

```
Alerts:
  5 reading(s) need attention:
  FR-002 | 2026-11-10 12:00 |   7.80 C | WARNING        | Nurse Anita Rao
  FR-002 | 2026-11-10 16:00 |   9.20 C | HOT EXCURSION  | Ravi Kumar
  FR-002 | 2026-11-10 16:20 |   9.60 C | HOT EXCURSION  | Ravi Kumar
  FR-003 | 2026-11-10 12:00 |   2.20 C | WARNING        | Sunita Desai
  FR-003 | 2026-11-10 16:00 |  -1.30 C | FREEZE RISK    | Sunita Desai
```

Invalid input (option 1):

```
Fridge ID (e.g. FR-001): fr-001
  Error: Invalid fridge ID. Use 4-10 characters: A-Z, 0-9 or '-', starting with a letter.
Fridge ID (e.g. FR-001): FR-001
Timestamp (YYYY-MM-DD HH:MM): 2026-02-30 08:00
  Error: Invalid timestamp. Use the format YYYY-MM-DD HH:MM (years 2000-2099).
```

## Unit-Testing Summary

55 Google Test cases in four files cover validation (fridge ID, temperature, timestamp, name, menu and number parsing), calendar arithmetic, temperature classification, the reading store (add, duplicate, capacity, sorted order, find, correct, delete, ranges), report calculations (statistics, excursion duration, stock advice, summaries, report export) and file handling (parse, save/load round trip, missing, empty, corrupt and over-long data). Tests include positive, negative and boundary cases (for example 2.49 vs 2.5 C, 30 vs 31 minutes, 500 vs 501 readings, leap-day dates). Each test creates its own data and removes any temporary file. The complete test table is in section 14 of [docs/detailed_design.md](docs/detailed_design.md).

## Error-Handling Summary

Every operation returns a `Status_t`; nothing is ignored. Invalid input is explained to the user and never changes stored data; prompts retry up to three times. Bad lines in the data file are skipped and counted. If the data file exists but cannot be read, the program exits rather than risk overwriting it. Saving writes a temporary file and renames it, so a failed save keeps the old file; if "Save and exit" fails the program stays open. End of input saves any unsaved changes and exits.

## Student Information

| Field | Details |
|---|---|
| Student name | [Enter your name] |
| Roll number | [Enter your roll number] |
| Division / batch | [Enter your division / batch] |

## Known Limitations

- Maximum of 500 readings; one fixed 2-8 C range for every fridge.
- Excursion duration is estimated from the gaps between manual readings (the excursion is assumed to last until the next in-range reading).
- `rename()` replacement of an existing file is for Linux/macOS; it fails on Windows if the target exists.
- Fridge IDs must be typed in capital letters; recorder names accept letters only.
- The advice supports, and does not replace, the judgement of the responsible health professional and the vaccine manufacturer's guidance.

## Future Enhancements

- Per-fridge temperature ranges (for example freezer vaccines)
- Import from data-logger files or sensors
- Dynamic storage and binary search
- Date-range filters and CSV export
- Alerts when a fridge first leaves the safe range

## GitHub Repository Link

[Paste your GitHub repository link here]

## License

MIT - see [LICENSE](LICENSE).
