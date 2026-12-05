# T05 — `inferPreferences()`, `getPurchased()`, `getViewed()`, `maxPrice()`, `mostFrequent()`

The branch (`'a'` / `'b'` / `'c'`) is chosen by `selectBranch()` (T02) and passed in.
This task only infers the preference (category, brand, budget) for that branch.

## 1. `inferPreferences(branch, sid, products, events, links, trans, pref, used)`
- **Input:** `branch` (char from `selectBranch`), `sid` (session id), `products`, `events`, `links`, `trans` (loaded data)
- **Output (by reference):** `pref` (category, brand, budget) and `used` (products used for the inference: purchased for (a), viewed for (b), empty for (c))

![Flowchart inferPreferences](T05-infer-preferences.drawio.png)

### Pseudocode
```text
FUNCTION inferPreferences(branch, sid, products, events, links, trans, pref, used)
    IF branch == 'a' THEN
        linkIdx <- findLink(links, sid)
        getPurchased(links[linkIdx].customerId, trans, products, used)
        pref.budget <- maxPrice(used) * 12 / 10          // x 120%, integers only
    ELSE IF branch == 'b' THEN
        getViewed(sid, events, products, used)
        pref.budget <- maxPrice(used)
    ELSE
        used.clear()
        pref.budget <- maxPrice(products)                // highest price in the catalogue
    END IF

    IF branch != 'c' THEN
        cats <- empty list, brands <- empty list
        FOR i <- 0 TO used.size() - 1 DO                 // i < used.size()
            APPEND used[i].category TO cats
            APPEND used[i].brand TO brands
        END FOR
        pref.category <- mostFrequent(cats)
        pref.brand <- mostFrequent(brands)
    ELSE
        pref.category <- ""
        pref.brand <- ""
    END IF
END FUNCTION
```
---

## 2. `getPurchased(customerId, trans, products, purchased)`
- **Input:** `customerId`, `trans` (transactions), `products`
- **Output (by reference):** `purchased`, the products this customer bought, in file order. `GUEST` lines are never used.

![Flowchart getPurchased](T05-get-purchased.drawio.png)

### Pseudocode
```text
FUNCTION getPurchased(customerId, trans, products, purchased)
    purchased.clear()
    FOR i <- 0 TO trans.size() - 1 DO                    // i < trans.size()
        IF trans[i].customerId == "GUEST" THEN
            CONTINUE                                     // walk-in customer: skipped
        ELSE IF trans[i].customerId == customerId THEN
            idx <- findProduct(products, trans[i].productId)   // always found: loadTransactions skipped unknown ids
            APPEND products[idx] TO purchased
        END IF
    END FOR
END FUNCTION
```
---

## 3. `getViewed(sid, events, products, viewed)`
- **Input:** `sid` (session id), `events`, `products`
- **Output (by reference):** `viewed`, the products with `event == "VIEW"` in this session, in file order

![Flowchart getViewed](T05-get-viewed.drawio.png)

### Pseudocode
```text
FUNCTION getViewed(sid, events, products, viewed)
    viewed.clear()
    FOR i <- 0 TO events.size() - 1 DO                   // i < events.size()
        IF events[i].sessionId == sid AND events[i].event == "VIEW" THEN
            idx <- findProduct(products, events[i].productId)  // always found: loadEvents skipped unknown ids
            APPEND products[idx] TO viewed
        END IF
    END FOR
END FUNCTION
```
---

## 4. `maxPrice(list)`
- **Input:** `list` (vector of `Product`)
- **Output:** the highest `price` in the list, or `0` if the list is empty

![Flowchart maxPrice](T05-max-price.drawio.png)

### Pseudocode
```text
FUNCTION maxPrice(list)
    best <- 0
    FOR i <- 0 TO list.size() - 1 DO                     // i < list.size()
        IF list[i].price > best THEN
            best <- list[i].price
        END IF
    END FOR
    RETURN best
END FUNCTION
```
---

## 5. `mostFrequent(values)`
- **Input:** `values` (vector of string: categories or brands)
- **Output:** the most frequent value. Tie rule (brief section 4): the value that reaches the highest count **first** when scanning from the start, so the test is `count > bestCount` (strictly greater, not `>=`).

![Flowchart mostFrequent](T05-most-frequent.drawio.png)

### Pseudocode
```text
FUNCTION mostFrequent(values)
    best <- ""
    bestCount <- 0
    FOR i <- 0 TO values.size() - 1 DO                   // i < values.size()
        count <- 0
        FOR j <- 0 TO i DO                               // count values[i] in values[0..i]
            IF values[j] == values[i] THEN
                count <- count + 1
            END IF
        END FOR
        IF count > bestCount THEN
            best <- values[i]
            bestCount <- count
        END IF
    END FOR
    RETURN best
END FUNCTION
```
---

## Assumption and check on `data/sample`
- "Highest unit price ever bought" = the price of that product in `products.csv`.
- Checked against section 6 of the brief: C001 bought P005, budget = 1,900,000 × 120% = **2,280,000**; C002 bought P001, budget = 3,590,000 × 120% = **4,308,000**; ANON-8822 viewed P002, P006: brand = Adidas, budget = **4,200,000**; ANON-8824 viewed P007: brand = Puma, budget = **2,800,000**.
