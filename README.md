# library-management-system-c
File-persisted Library Management System in C using linked lists, dynamic arrays, and CSV storage.
```markdown
# Library Management System (C)

A comprehensive CLI-based Library Automation System built in C using dynamic data structures and persistent CSV file storage.

## Key Technical Highlights
- **Data Structures:**
  - **Doubly Linked List** for student records.
  - **Nested Singly Linked Lists** for books and individual physical book copies.
  - **Sorted Singly Linked List** for authors.
  - **Dynamically Resized Array (`realloc`)** for many-to-many book-author mappings.
  - **Singly Linked List** for borrow/return transaction history.
- **File Persistence:** Reads from and writes to 6 relational CSV files (`yazarlar.csv`, `Ogrenciler.csv`, `KitaplarAna.csv`, `KitapKopyalari.csv`, `KitapYazar.csv`, `OduncIslemleri.csv`).
- **Business Logic:** Book checkout/return tracking, 15-day overdue penalty calculation using `<time.h>`, unique student ID generation, and case-insensitive search.

## Build & Run
```bash
gcc library_management.c -o library_management
./library_management
