# T03 — `loadProducts()` & `loadTransactions()`

## 1. `loadProducts(path, products)`
- **Input:** `path` (string, path to `products.csv`), `products` (vector of `Product` passed by reference)
- **Output:** `true` if file opened and processed (`false` if file cannot be opened)

![Flowchart loadProducts](T03-load-products.drawio.png)

### Pseudocode
```text
FUNCTION loadProducts(path, products)
    OPEN file fin at path
    IF NOT fin.is_open() THEN
        PRINT "Error: cannot open file " + path TO cerr
        RETURN false
    END IF

    CLEAR products
    IF NOT getline(fin, line) THEN
        CLOSE fin
        RETURN true
    END IF

    lineNum <- 1
    WHILE getline(fin, line) DO
        lineNum <- lineNum + 1
        splitCsv(line, cols)
        IF cols.size() != 6 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF cols[0], cols[1], cols[2], or cols[3] is empty THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF NOT parseLongLong(cols[4], price) OR price <= 0 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF NOT parseDouble(cols[5], rating) OR rating < 0.0 OR rating > 5.0 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF

        CREATE Product p from cols[0..3], price, rating
        APPEND p TO products
    END WHILE

    CLOSE fin
    RETURN true
END FUNCTION
---

## 2. `loadTransactions(path, products, transactions)`
- **Input:** `path` (string, path to `transactions.csv`), `products` (sorted vector of `Product`), `transactions` (vector of `Transaction` passed by reference)
- **Output:** `true` if file opened and processed (`false` if file cannot be opened)

![Flowchart loadTransactions](T03-load-transactions.drawio.png)

### Pseudocode
```text
FUNCTION loadTransactions(path, products, transactions)
    OPEN file fin at path
    IF NOT fin.is_open() THEN
        PRINT "Error: cannot open file " + path TO cerr
        RETURN false
    END IF

    CLEAR transactions
    IF NOT getline(fin, line) THEN
        CLOSE fin
        RETURN true
    END IF

    lineNum <- 1
    WHILE getline(fin, line) DO
        lineNum <- lineNum + 1
        splitCsv(line, cols)
        IF cols.size() != 5 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF cols[0], cols[1], or cols[2] is empty THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF findProduct(products, cols[2]) == -1 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF NOT parseLongLong(cols[3], qtyVal) OR qtyVal <= 0 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF
        IF NOT parseLongLong(cols[4], totalAmount) OR totalAmount <= 0 THEN
            PRINT warning with lineNum TO cerr
            CONTINUE
        END IF

        CREATE Transaction tx from cols[0..2], qtyVal, totalAmount
        APPEND tx TO transactions
    END WHILE

    CLOSE fin
    RETURN true
END FUNCTION
```