# Project Report

Sections 17-24 of the mini-project template for **VaxWatch - Vaccine Refrigerator Temperature Excursion Logger and Stock-Safety Advisor**. Sections 1-5 are in [project_proposal.md](project_proposal.md) and sections 4-16 in [detailed_design.md](detailed_design.md).

## 17. Git and GitHub Plan

### 17.1 Repository Information

| Field | Value |
|---|---|
| Repository name | vaxwatch-cold-chain-logger |
| Repository visibility | Public / As instructed |
| Main branch | main |
| GitHub link | [Paste your GitHub link after publishing] |

### 17.2 Commit Milestones

| Milestone | Commit Message | Status |
|---|---|---|
| Repository creation | Create initial project structure and shared constants | Complete |
| Data design and core modules | Add validation and reading store modules | Complete |
| File handling and reports | Add report module and file-storage module | Complete |
| Interface and Makefile | Add menu interface, main control loop, Makefile and sample data | Complete |
| Unit testing | Add gtest unit tests for validation, reading, report and file modules | Complete |
| Refinement | Use handler results to track unsaved changes and add architecture diagrams | Complete |
| Documentation | Add project proposal / Add detailed design / Add README and project report | Complete |

Commit history (oldest first):

| Commit | Message |
|---|---|
| `0f62ead` | Create initial project structure and shared constants |
| `7db03fa` | Add validation and reading store modules |
| `616066e` | Add report module and file-storage module |
| `692396b` | Add menu interface, main control loop, Makefile and sample data |
| `fff3552` | Add gtest unit tests for validation, reading, report and file modules |
| `94dddfd` | Use handler results to track unsaved changes and add architecture diagrams |
| `5c8fa81` | Add project proposal |
| `027f66b` | Add detailed design with function specifications and unit-test plan |

### 17.3 Files to Ignore

`.gitignore` contains: `build/`, `*.o`, `*.d`, `*.out`, `*.exe`, `data/readings.txt`, `data/readings.txt.tmp`, `data/fridge_report.txt`, `*.log`, `core`, editor and IDE files. The runtime data file is ignored so that using the program never modifies tracked files; `data/sample_data.txt` is the tracked example.

## 18. Implementation Status

| Work Item | Status | Evidence or Commit |
|---|---|---|
| Proposal | Complete | `5c8fa81` |
| Detailed design | Complete | `027f66b` |
| Module: reading store | Complete | `7db03fa` |
| Module: validation and time utility | Complete | `0f62ead` (timeutil), `7db03fa` (validation) |
| Module: reports | Complete | `616066e` |
| File handling | Complete | `616066e` |
| User interface and main | Complete | `692396b`, `94dddfd` |
| Unit tests | Complete (55 tests) | `fff3552` |
| Makefile | Complete | `692396b` |
| README | Complete | README commit (last in history) |
| Repository verification | Complete - clean clone built, tested and run (section 19) | This report |

## 19. Test Execution Results

### 19.1 Build Result

Command: `make all`

Result: **Pass**

Warnings or errors: **None.** Compiled with `-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion` using GCC 13.3. The program was also built and run with `-fsanitize=address,undefined`; no memory or undefined-behaviour errors were reported by either the application scenarios or the unit tests.

### 19.2 Unit-Test Result

Command: `make test`

- Total tests: **55**
- Passed: **55**
- Failed: **0**

> **Important - how this was run.** The environment used to prepare this project had no Google Test library installed and no network access. The 55 tests are written for the real gTest API (`TEST`, `EXPECT_EQ`, `ASSERT_EQ`, `EXPECT_STREQ`, `EXPECT_DOUBLE_EQ`, `EXPECT_NEAR`) and were executed against a small stand-in implementation of those macros. **Before submission, run `make test` on your own machine with gTest installed and paste the real output below.** (Ubuntu/Debian: `sudo apt install libgtest-dev`; if only sources are installed, build the libraries as described in the README.)

Output obtained with the stand-in runner (format will differ slightly with real gTest):

```
[  OK  ] Classification.LowerBoundaries
[  OK  ] Classification.UpperBoundaries
[  OK  ] AddReading.StoreCapacityBoundary
[  OK  ] Excursion.RunEndsAtNextInRangeReading
[  OK  ] StockAdvice.ExcursionLimitBoundary
[  OK  ] SaveAndLoad.RoundTripKeepsAllReadings
...
55 tests, 55 passed, 0 failed
```

Replace this block with your real `make test` output: [paste here]

### 19.3 Application Test Results

Each row was executed against the real program (`build/vaxwatch`) with scripted input.

| ID | Scenario | Input or Condition | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| MT-01 | Normal use | Load sample data; option 5, fridge FR-002 | Summary with advice | Loaded 16 readings. FR-002: min 5.20, max 9.60, avg 7.32; normal 3, warning 1, hot 2; longest excursion 70 min; QUARANTINE | Pass |
| MT-02 | Normal use | Add FR-001, 2026-11-12 08:00, 8.4, Ravi Kumar | Stored and flagged | 'Reading added.' Classification: HOT EXCURSION; ALERT shown | Pass |
| MT-03 | Invalid input | Menu choices `abc` and `99` | Rejected, menu shown again | 'Invalid choice. Please enter one of the listed numbers.' | Pass |
| MT-04 | Invalid input | Fridge ID `fr-001` | Rule explained, re-prompt | 'Invalid fridge ID. Use 4-10 characters...' then asked again | Pass |
| MT-05 | Normal use | Option 2, FR-001 after MT-02 | Readings in time order | Table with 6 readings, new reading last, HOT EXCURSION | Pass |
| MT-06 | Normal use | Option 6 | One summary per fridge | FR-001 SAFE, FR-002 QUARANTINE, FR-003 QUARANTINE | Pass |
| MT-07 | Normal use | Option 7 | Only non-normal readings | '5 reading(s) need attention' with 2 warnings, 2 hot, 1 freeze risk | Pass |
| MT-08 | Invalid input | Timestamp `2026-02-30 00:00` three times | Rejected each time, operation cancelled | Error shown 3 times, then returned to menu; nothing stored | Pass |
| MT-09 | File failure | Data path in a directory that does not exist; add a reading; save | Starts empty; save fails safely | 'No data file found... Starting with an empty log'; 'The file could not be opened. Data was NOT saved.'; program stayed in menu | Pass |
| MT-10 | File failure | Data file with a garbage line, a duplicate and an invalid date | Valid line loaded, others skipped | 'Loaded 1 reading(s)'; 'Warning: 3 invalid or duplicate line(s) were skipped.' | Pass |
| MT-11 | Boundary value | Temperatures 8.0, 8.01 and 55 | WARNING, HOT EXCURSION, rejected | WARNING; HOT EXCURSION; 'Invalid temperature. Enter a number between -50.0 and 50.0.' then accepted 6 | Pass |
| MT-12 | Missing record | Option 2 with fridge FR-009 | Not-found message | 'No matching record was found.' | Pass |
| MT-13 | Missing record / empty data | Empty data file; options 6 and 5 | Empty message | 'Loaded 0 reading(s)'; 'There are no readings to process.' | Pass |
| MT-14 | Normal use | Correct FR-003 2026-11-10 16:00 from -1.30 to 3.5; summary | Freeze risk cleared | 'Reading corrected.'; normal 4, warning 1; longest excursion 0 min; REVIEW | Pass |
| MT-15 | Normal use | Option 8 | Report file written | 'Report written to data/fridge_report.txt'; file starts 'VaxWatch Cold-Chain Report / Fridges monitored: 3' | Pass |
| MT-16 | Invalid input | Add the same fridge and time twice | Rejected | 'A reading for this fridge and time already exists.' | Pass |
| MT-17 | Normal use | Delete a reading and confirm with `y` | Removed | 'Reading deleted.' | Pass |
| MT-18 | Boundary value | Input stream closed after adding a reading | Saved, then exit | 'Input closed. Saving and exiting.' 'Data saved'; new line present in file | Pass |
| MT-19 | Normal use | Exit with no changes | No needless write | 'No unsaved changes.' 'Goodbye.' | Pass |

## 20. README Content Checklist

README.md contains: project title, engineering domain, problem statement, proposed solution, features, functional-requirements summary, architecture diagram, module descriptions, folder structure, C concepts used, coding standards, prerequisites, build / run / test instructions, sample input, sample output, unit-testing summary, error-handling summary, student information, known limitations, future enhancements and the GitHub link placeholder.

## 21. Demonstration Plan

| Sequence | Demonstration Item | Approximate Time |
|---|---|---|
| 1 | Introduce the vaccine cold-chain scenario (2-8 C rule, why duration matters) | 1 min |
| 2 | Explain the problem statement | 1 min |
| 3 | Present functional and non-functional requirements | 1 min |
| 4 | Explain the architecture diagram and layers | 2 min |
| 5 | Show the repository structure | 1 min |
| 6 | Build using `make all` (no warnings) | 1 min |
| 7 | Run using `make run` | 1 min |
| 8 | Add a normal and an out-of-range reading; show fridge summary, alerts, report export (FR-002 gives 70 min and QUARANTINE) | 3 min |
| 9 | Invalid input: bad ID, 30 February, 55 C, menu `abc`, duplicate reading | 2 min |
| 10 | Execute `make test` and explain boundary tests UT-21, UT-22, UT-27, UT-40 | 2 min |
| 11 | Show commit history (`git log --oneline`) | 1 min |
| 12 | Explain limitations and improvements | 1 min |

## 22. Reflection

> This is a draft based on how the project was actually developed. Read it, check that it matches your own experience and rewrite it in your own words before submitting.

### 22.1 What Worked Well?

Splitting the program into small modules made each part easy to test on its own. Putting every threshold in `config.h` meant the clinical rules (2-8 C, 0.5 C warning margin, 30-minute limit) are stated once. Sharing one `buildReading()` function between keyboard input and file loading meant a validation rule is written once and behaves identically in both places. Writing the status enum first made every function's error handling consistent.

### 22.2 Challenges Faced

- Working out excursion *duration* correctly: it needs real date arithmetic across midnight, months and leap years, and a clear rule for when an excursion ends.
- Keeping saves safe: a crash or full disk during a save must not destroy the existing log.
- The guidelines forbid ignoring return values, which exposed places where the menu handlers' results were being thrown away.
- A function written for convenience (`countReadingsByStatus`) was initially used only by tests, which conflicts with the "no unused code" rule.
- Google Test was not available in the build environment used to prepare the project.

### 22.3 How Were the Challenges Resolved?

- Added `timeutil.c` and tested midnight and leap-year cases (UT-18, UT-19), and documented the excursion rule in the design (section 13.4).
- Saved to `<file>.tmp` and then `rename()`d it, and tested both success and failure (UT-50, UT-55).
- Made data-changing handlers return a status that sets an "unsaved changes" flag in `main.c`, and made read-only handlers return `void`; the flag also avoids needless writes on exit.
- Used `countReadingsByStatus` in the alert list so it serves the program, not only the tests.
- Wrote the tests with the standard gTest macros and ran them through a stand-in implementation; the Makefile accepts `GTEST_LIBS` so the real library can be used anywhere.

### 22.4 What Did You Learn?

- **C programming:** safe input with `fgets` and `strtol`/`strtod`, bounded string copies, `memmove` for sorted insertion, output parameters and `const` correctness.
- **Modular design:** layering so that logic never prints and can be unit-tested; the cost of a module should be justified by a clear responsibility.
- **Coding standards:** named constants, consistent naming, checking every return value.
- **Unit testing:** boundary tests (2.49 vs 2.5, 30 vs 31 minutes, 500 vs 501 readings) find the mistakes that ordinary tests miss; tests must clean up their temporary files.
- **Makefiles:** separate application and test builds, header dependency tracking with `-MMD -MP`, and linking everything except `main.o` into the test binary.
- **Git and GitHub:** small commits with meaningful messages, ignoring generated files, and verifying with a fresh clone.

### 22.5 Known Limitations

- Holds at most 500 readings; there is no archive or rotation.
- One fixed temperature range (2-8 C) for all fridges.
- Excursion duration is estimated from the gaps between manual readings, so it is an upper-bound estimate, not a continuous sensor measurement.
- Saving by `rename()` replaces an existing file on Linux and macOS; on Windows `rename` fails if the target exists.
- Fridge IDs must be typed in capital letters.
- Recorder names accept letters only (no digits or accented characters).

### 22.6 Future Enhancements

- Per-fridge temperature ranges (for example freezer vaccines at -25 to -15 C).
- Reading data from a logger file or sensor instead of manual entry.
- Dynamic storage with `malloc`/`realloc` and binary search by fridge and time.
- Date-range filters and a CSV export for audit software.
- Optional alert sounds or messages when an excursion is entered.

## 23. Final Submission Checklist

### Proposal and Design
- [x] Project title is clear.
- [x] Engineering scenario is realistic.
- [x] Problem statement is specific.
- [x] Target users are identified.
- [x] Scope is defined.
- [x] Functional requirements are documented.
- [x] Non-functional requirements are documented.
- [x] Architecture diagram is included.
- [x] Modules are identified.
- [x] Data structures are designed.
- [x] Major functions are specified.
- [x] Error-handling strategy is defined.
- [x] Unit-test plan is complete.

### Implementation
- [x] Multiple C source files are used (7 modules plus `main.c`).
- [x] Header files are provided.
- [x] `main.c` contains high-level control only.
- [x] Structures are used meaningfully.
- [x] Functions have clear parameters and return values.
- [x] Input validation is implemented.
- [x] File operations are checked.
- [x] Errors are handled.
- [x] Coding standards are followed.
- [x] Code compiles without warnings.
- [x] No unnecessary or unused code remains.

### Unit Testing
- [x] gTest is used (tests are written with the gTest API).
- [x] At least three important functions are tested.
- [x] At least ten meaningful tests are included (55).
- [x] Positive, negative and boundary tests are included.
- [x] Tests are independent and repeatable.
- [ ] `make test` works with real gTest on your machine - **you must confirm this and paste the output in section 19.2**.
- [ ] All tests pass with real gTest.

### Makefile
- [x] `make all` works.
- [x] `make run` works.
- [x] `make test` works (verified with the stand-in runner; confirm with real gTest).
- [x] `make clean` works.

### Git and GitHub
- [x] Git was used throughout development.
- [x] Multiple meaningful commits are present.
- [x] `.gitignore` is configured.
- [x] Generated files are not committed.
- [ ] GitHub contains the complete project - **push it and add the link**.
- [x] The repository was cloned and verified independently (local clone).
- [ ] The correct repository link is submitted.

### Documentation
- [x] README is complete (fill in your student details).
- [x] Architecture is documented.
- [x] Repository structure is documented.
- [x] Build, run and test instructions are included.
- [x] Sample output is included.
- [x] Limitations and future enhancements are documented.

## 24. Final Submission Information

| Item | Value |
|---|---|
| Project title | VaxWatch: Vaccine Refrigerator Temperature Excursion Logger and Stock-Safety Advisor |
| Engineering domain | Healthcare |
| Student name | [Enter student name] |
| Roll number | [Enter roll number] |
| Division / batch | [Enter division or batch] |
| GitHub repository link | [Enter accessible GitHub repository link] |
| Project proposal location | docs/project_proposal.md |
| Detailed design location | docs/detailed_design.md |
| README location | README.md |
| Build command | make all |
| Run command | make run |
| Unit-test command | make test |
| Clean command | make clean |
| Submission date | [Enter date] |
