# Library Management System (C++)

A command-line library management system written in C++. Librarians can manage books, CDs/DVDs and borrowers, lend and return items, search the catalogue, and see overdue items with automatically calculated fines. All data is saved to CSV files, so nothing is lost between sessions.

Built as a 3-person team project for the Programming module (Semester 1, B.Sc. Computer Science, SRH Hochschule Stuttgart, 2025/26).

## Features

- **Books, CDs and DVDs:** add and remove items; adding a book with an existing ISBN increases its copy count instead of creating a duplicate
- **Automatic system IDs:** new items get the next free ID, so duplicate IDs from manual entry are impossible
- **Borrow and return:** checks that the item and borrower exist and that a copy is available, tracks available copies, and records who borrowed what and when
- **Multiple borrowers per title:** each copy on loan is stored with its borrower ID and borrow date
- **Overdue fines:** 30-day loan period; €2 on the first overdue day, then €0.50 per day, capped at €10
- **Search:** case-insensitive search for books (title, author, genre), CDs/DVDs and borrowers
- **Borrower management:** add, remove and search borrowers
- **Overview:** list of every item currently on loan, with borrower and days since borrowing
- **Persistent storage:** loads `books.csv`, `media.csv` and `borrowers.csv` on start and saves after every change; accepts `;` or `,` as the separator and skips broken rows
- **Input validation:** non-numeric or out-of-range menu input is caught, so the program doesn't crash or loop

## How to run

Requires a C++17 compiler (g++ or clang++).

```bash
g++ -std=c++17 -o library main.cpp
./library
```

Run it from this folder so it finds the CSV files. The included CSVs hold a few sample records to try it out.

## Main menu

```
 1. borrow/return book       7. add/remove CD/DVD
 2. search book              8. overdue CD/DVD
 3. add/remove book          9. list of all borrowed items
 4. overdue books           10. add/remove borrower
 5. borrow/return CD/DVD    11. search borrower
 6. search CD/DVD           12. exit
```

## CSV format

`books.csv`

```
title;author;isbn;genre;system ID;publication date;total copies;available copies;borrowed by
```

The `borrowed by` column stores `borrowerID$YYYY-MM-DD`, with `|` between borrowers (for example `100001$2026-10-01|200002$2026-12-01`); `0` means not borrowed. `media.csv` uses the same layout with `type` (CD or DVD) and `creator`. `borrowers.csv` stores `name;borrower ID;sign in date;currently borrowed`.

## Team

- **Ashish Chawla:** overall program logic and abstract design (data-flow, borrowing, return and fine logic); file handling (CSV save/load); add/remove books; borrow/return logic
- **Lucy Born:** team lead, data structures, menu-based CLI, input validation, testing
- **Imane El Ghazali:** search functions, CD/DVD lending, overdue fine calculation

## Tech

C++17 · structs and vectors · file I/O with `fstream` · string parsing with `stringstream` · date handling with `<ctime>`
