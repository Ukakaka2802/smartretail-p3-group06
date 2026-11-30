# T02 — selectBranch(sessionId, links, transactions, events) & scoreProduct(p, pref, reasons)

## 1. selectBranch(sessionId, links, transactions, events)

Input: `sessionId` (string), `links` (vector of Link), `transactions` (vector of Transaction), `events` (vector of Event).  
Output: `char` (`'a'`, `'b'`, or `'c'`).

![Flowchart T02 selectBranch](T02-select-branch.drawio.png)

### Pseudocode

```text
FUNCTION selectBranch(sessionId, links, transactions, events)
    customerId = ""
    FOR i = 0 TO links.size() - 1
        IF links[i].sessionId == sessionId THEN
            customerId = links[i].customerId
            BREAK
        END IF
    END FOR

    hasPurchase = false
    IF customerId != "" THEN
        FOR i = 0 TO transactions.size() - 1
            IF transactions[i].customerId == customerId THEN
                hasPurchase = true
                BREAK
            END IF
        END FOR
    END IF

    hasView = false
    FOR i = 0 TO events.size() - 1
        IF events[i].sessionId == sessionId AND events[i].event == "VIEW" THEN
            hasView = true
            BREAK
        END IF
    END FOR

    IF customerId != "" AND hasPurchase THEN
        RETURN 'a'
    ELSE IF hasView THEN
        RETURN 'b'
    ELSE
        RETURN 'c'
    END IF
END FUNCTION
```
---

## 2. scoreProduct(p, pref, reasons)

Input: `p` (Product), `pref` (Preference, precondition `p.price <= pref.budget`), `reasons` (string passed by reference).  
Output: integer `score` (`0` to `10`), and updates `reasons`.

![Flowchart T02 scoreProduct](T02-score-products.drawio.png)

### Pseudocode
```text

    FUNCTION scoreProduct(p, pref, reasons)
        score = 0
        reasons = ""

        IF p.category == pref.category THEN
            score = score + 3
            append "same category +3" to reasons
        END IF

        IF p.brand == pref.brand THEN
            score = score + 3
            append "same brand +3" to reasons
        END IF

        IF p.rating >= 4.5 THEN
            score = score + 2
            append "rating <p.rating> +2" to reasons
        END IF

        IF p.price * 10 <= pref.budget * 8 THEN
            score = score + 2
            append "low price +2" to reasons
        END IF
        RETURN score
        END FUNCTION
        ```
