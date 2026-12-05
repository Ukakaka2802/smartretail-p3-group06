# T03 — loadProducts(path, products) & loadTransactions(path, products, transactions)

## 1. loadProducts(path, products) & sortProductsById(products)

Input: `path` (string), `products` (vector of Product passed by reference).
Output: `bool` (`true` if file opened successfully, `false` otherwise), populates `products` with unique valid products sorted ascending by `id`, and skips invalid or duplicate lines with warnings to `cerr`.

![Flowchart T03 loadProducts](T03-load-products.drawio.png)

### Pseudocode

```text
FUNCTION loadProducts(path, products)
    OPEN file fin at path
    IF NOT fin.is_open() THEN
        PRINT error to cerr
        RETURN false
    END IF

    products.clear()
    READ header line into line
    IF fin.fail() THEN
        fin.close()
        RETURN true
    END IF

    lineNum = 1
    WHILE getline(fin, line) DO
        lineNum = lineNum + 1
        splitCsv(line, cols)
        IF cols.size() != 6 OR empty id/name/category/brand OR invalid price <= 0 OR invalid rating < 0 OR rating > 5 THEN
            PRINT warning with lineNum to cerr
            CONTINUE
        END IF
        IF productIdExists(products, cols[0]) THEN
            PRINT warning duplicate product_id with lineNum to cerr
            CONTINUE
        END IF
        ADD Product(cols[0..5]) to products
    END WHILE

    fin.close()
    sortProductsById(products)
    RETURN true
END FUNCTION

FUNCTION sortProductsById(products)
    n = products.size()
    FOR i = 0 TO n - 2 DO
        minIdx = i
        FOR j = i + 1 TO n - 1 DO
            IF products[j].id < products[minIdx].id THEN
                minIdx = j
            END IF
        END FOR
        IF minIdx != i THEN
            SWAP products[i], products[minIdx]
        END IF
    END FOR
END FUNCTION
```

---

## 2. loadTransactions(path, products, transactions)

Input: `path` (string), `products` (vector of Product sorted by `id` ascending), `transactions` (vector of Transaction passed by reference).
Output: `bool` (`true` if file opened successfully, `false` otherwise), populates `transactions` and skips invalid lines with warnings to `cerr`.

![Flowchart T03 loadTransactions](T03-load-transactions.drawio.png)

### Pseudocode

```text
FUNCTION loadTransactions(path, products, transactions)
    OPEN file fin at path
    IF NOT fin.is_open() THEN
        PRINT error to cerr
        RETURN false
    END IF

    transactions.clear()
    READ header line into line
    IF fin.fail() THEN
        fin.close()
        RETURN true
    END IF

    lineNum = 1
    WHILE getline(fin, line) DO
        lineNum = lineNum + 1
        splitCsv(line, cols)
        IF cols.size() != 5 OR empty id/customerId/productId OR findProduct(products, cols[2]) == -1 OR invalid quantity <= 0 OR invalid totalAmount <= 0 THEN
            PRINT warning with lineNum to cerr
            CONTINUE
        END IF
        ADD Transaction(cols[0..4]) to transactions
    END WHILE

    fin.close()
    RETURN true
END FUNCTION
```