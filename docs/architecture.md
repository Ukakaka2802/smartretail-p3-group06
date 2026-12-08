# Architecture — SmartRetail P3 (Group 06)

> **Status: final (8/12).** Every struct and function name below matches `src/main.cpp` on `main`
> (all tasks T02–T07 and T11 merged).

Per-task flowcharts and pseudocode live in [`docs/flowcharts/`](flowcharts/). This file keeps the
overall flow, the function and data diagram, the input/output files, and the algorithms.

---

## 1. Overall program flow

![Overall program flow](images/overall-flow.drawio.png)

Source file for editing: [`images/overall-flow.drawio`](images/overall-flow.drawio) (open with draw.io).

Run command: `./bin/p3 <dataDir> [session_id] [K]`, for example `./bin/p3 data/sample` (K = 3 by default).

| Step | What happens | Function |
| :--- | :--- | :--- |
| 1. Read files | Read the 4 CSV files into `vector<struct>`. Bad lines are skipped with a warning and line number on `cerr`. | `loadProducts`, `loadTransactions`, `loadEvents`, `loadIdentityLinks` |
| 1a. File cannot be opened | Print a clear error on `cerr` and stop with `return 1` (no crash). | inside each `load...` (returns `false`) + `main` |
| 2. Check data | Skip duplicate product ids, sort products by id so binary search works, link sessions to customers (first link kept). | `productIdExists`, `sortProductsById` (inside `loadProducts`), `findLink` |
| 3. Process | For each session: choose branch (a)/(b)/(c), infer preference, score every product, sort, keep Top-K. | `selectBranch`, `inferPreferences`, `scoreProduct`, `sortRecommendations` |
| 4. Print report | Identity matching summary (rate = 0 when there is no session), then one block per session. | `main`, `printReport`, `formatMoney` |

---

## 2. Core function: `selectBranch` (session 1 row of the spec)

Full flowchart: [`flowcharts/T02-select-branch.drawio.png`](flowcharts/T02-select-branch.drawio.png) ·
details: [`flowcharts/T02-score-products.md`](flowcharts/T02-score-products.md)

```text
FUNCTION selectBranch(sessionId, links, transactions, events)
    customerId = ""
    FOR i = 0 TO links.size() - 1                      // i < links.size()
        IF links[i].sessionId == sessionId THEN
            customerId = links[i].customerId
            BREAK
        END IF
    END FOR

    hasPurchase = false
    IF customerId != "" THEN
        FOR i = 0 TO transactions.size() - 1           // i < transactions.size()
            IF transactions[i].customerId == customerId THEN
                hasPurchase = true
                BREAK
            END IF
        END FOR
    END IF

    hasView = false
    FOR i = 0 TO events.size() - 1                     // i < events.size()
        IF events[i].sessionId == sessionId AND events[i].event == "VIEW" THEN
            hasView = true
            BREAK
        END IF
    END FOR

    IF customerId != "" AND hasPurchase THEN  RETURN 'a'
    ELSE IF hasView THEN                      RETURN 'b'
    ELSE                                      RETURN 'c'
    END IF
END FUNCTION
```

**Boundaries (`<` / `<=`) used in the program**

| Place | Condition | Why |
| :--- | :--- | :--- |
| Every loop over a vector | `i < v.size()` (not `<=`) | Last valid index is `size() - 1`. |
| Rating rule (+2) | `p.rating >= 4.5` | Spec says "rating ≥ 4.5", so 4.5 itself gets the points. |
| Low price rule (+2) | `p.price * 10 <= pref.budget * 8` | "price ≤ 80% of budget", compared with integers only (no `0.8`). |
| Hard constraint | `p.price > pref.budget` → excluded | A product that costs exactly the budget is still scored. |
| Binary search stop | `left > right` → return -1 | Empty range = not found. |
| Bubble sort inner loop | `i < n - 1 - pass` | The last `pass` items are already in place. |

---

## 3. Function and data diagram

### 3.1 Call tree (`main` calls the functions in this order)

```text
main                                   (T07)
├── parseArgs                          (T07)
│     └── parseInt                     (T03)
├── loadProducts                       (T03)
│     ├── splitCsv                     (T11)
│     ├── productIdExists              (T03, skip duplicate id)
│     ├── parseLongLong                (T03)
│     ├── parseDouble                  (T03)
│     └── sortProductsById             (T03, selection sort)
├── loadTransactions                   (T03)
│     ├── splitCsv
│     ├── findProduct                  (T11)
│     │     └── binarySearchProduct    (T11, recursive)
│     ├── parseInt
│     └── parseLongLong
├── loadEvents                         (T04)
│     ├── splitCsv
│     └── findProduct
│           └── binarySearchProduct    (recursive)
├── loadIdentityLinks                  (T04)
│     ├── splitCsv
│     ├── sessionExists                (T04)
│     └── findLink                     (T04)
├── sessionExists                      (check the session_id given on the command line)
└── for each session:
      ├── selectBranch                 (T02)
      ├── findLink                     (customer id of the session)
      ├── inferPreferences             (T05)
      │     ├── findLink
      │     ├── getPurchased           (T05, GUEST skipped)
      │     ├── getViewed              (T05, VIEW only)
      │     ├── maxPrice               (T05)
      │     └── mostFrequent           (T05)
      ├── scoreProduct                 (T02)
      │     └── formatRatingOneDecimal (T02)
      ├── sortRecommendations          (T06)
      │     └── comesBefore            (T06)
      └── printReport                  (T06)
            └── formatMoney            (T06)
```

### 3.2 Structs (all defined once in the T11 block of `src/main.cpp`)

| struct | Fields | Used in |
| :--- | :--- | :--- |
| `Product` | `id`, `name`, `category`, `brand`, `price` (long long), `rating` (double) | every function that reads the catalogue |
| `Event` | `sessionId`, `timestamp`, `event`, `productId` | `loadEvents`, `sessionExists`, `selectBranch`, `inferPreferences` |
| `Link` | `sessionId`, `customerId`, `linkedAt`, `linkSource` | `loadIdentityLinks`, `findLink`, `selectBranch` |
| `Transaction` | `id`, `customerId`, `productId`, `quantity` (int), `totalAmount` (long long) | `loadTransactions`, `selectBranch`, `inferPreferences` |
| `Preference` | `category`, `brand`, `budget` (long long) | `inferPreferences`, `scoreProduct`, `printReport` |
| `Recommendation` | `product` (Product), `score` (int), `reasons` (string) | `scoreProduct` result, `sortRecommendations`, `printReport` |

All money values (`price`, `totalAmount`, `budget`) use `long long`.

---

## 4. Input and output data

### 4.1 Files read (from the folder given on the command line)

| File | Columns | Loaded by | Lines that are skipped (warning + line number on `cerr`) |
| :--- | :--- | :--- | :--- |
| `products.csv` | product_id, name, category, brand, price, rating | `loadProducts` | wrong column count, empty field, duplicate product_id (first line kept), price not a positive integer, rating not in 0–5 |
| `transactions.csv` | transaction_id, customer_id, product_id, quantity, total_amount | `loadTransactions` | wrong column count, empty field, unknown product, quantity or total_amount not a positive number |
| `customer_events.csv` | session_id, timestamp, event, product_id | `loadEvents` | wrong column count, unknown product, `product_id = "-"` on an event other than ENTER/EXIT |
| `identity_links.csv` | session_id, customer_id, linked_at, link_source | `loadIdentityLinks` | wrong column count, empty customer_id, session not in events, session already linked (first line is kept) |

If a file cannot be opened, the loader prints an error on `cerr` and returns `false`; `main` stops with `return 1`.

### 4.2 Output

- Everything is printed to the screen (`cout`): the identity matching summary, then one block per session
  (branch, products used for inference, inferred preference and budget, Top-K with scores and reasons,
  products excluded because they are over budget).
- Warnings and errors go to `cerr`.
- The program **does not write any file**.

### 4.3 What this project does NOT do (spec boundary)

- It uses `identity_links.csv` **only** to link sessions to customers; it never guesses a link by itself.
- It does not create new behaviour events.
- It does not decide stock levels, inventory or orders.
- It does not change any input file.

---

## 5. Algorithms

| Need | Algorithm | Function | Why |
| :--- | :--- | :--- | :--- |
| Find a product by id (used for every event and transaction line) | **Binary search, recursive** | `binarySearchProduct` (called by `findProduct`) | O(log n) instead of O(n); it is also the required recursive function. Needs products sorted by id first. |
| Sort products by id | **Selection sort**, hand-written | `sortProductsById` (called at the end of `loadProducts`) | Precondition of binary search; `products.csv` is not guaranteed to be in id order. |
| Find the link of a session | Linear search | `findLink` | Links are not sorted; the list is small. Returns index or -1. |
| Check a session exists | Linear search | `sessionExists` | Events are not sorted by session. |
| Rank recommendations | **Bubble sort**, hand-written (no `std::sort`) | `sortRecommendations` + `comesBefore` | Required by the spec. `comesBefore` keeps the tie-break order: score ↓, rating ↓, price ↑, product_id ↑. Then keep the first K. |
| Most frequent category / brand | One loop with counting; on a tie keep the value that reached the count first | `mostFrequent` (called by `inferPreferences`) | Spec rule for ties: the test is `count > bestCount` (strict), so the first value to reach the top count wins. |

Complexity of one full run: reading is O(L · log P) (L lines, P products); scoring is O(S · P) and
sorting is O(S · P²) in the worst case (S sessions).
