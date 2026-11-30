# T06: Sort Top-K and print report

Functions: `comesBefore()`, `sortRecommendations()`, `printReport()`
Assignee: Hoang | Reviewer: Khanh

## Requirement in the brief

- P3 Section 4: sort by score descending -> rating descending -> price ascending -> product_id ascending, and take the first K products. Print the chosen branch, the products used for inference, the inferred preferences and the budget.
- P3 Section 5: write your own bubble sort or selection sort for Top-K, no `std::sort`.
- P3 Section 6 (Extension): print the reasons after the score and the `Excluded (over budget)` line.

## Assumptions (agreed with T02 and T11)

- Records use the shared struct `Recommendation { Product product; int score; string reasons; }` from T11.
- `scoreProduct` (T02) has the precondition `price <= budget`. Over-budget products are filtered out **before** scoring, in `main` (T07), and passed to `printReport` as `excluded`. So every item in `recs` has a valid score.
- Products have unique `product_id`, so `comesBefore` never has a full tie.

## 1. comesBefore(a, b)

Returns true when recommendation `a` must be placed before recommendation `b`.

![T06 comesBefore](T06-comes-before.drawio.png)

```text
FUNCTION comesBefore(a, b)
    IF a.score != b.score THEN
        RETURN a.score > b.score                          # higher score first
    END IF
    IF a.product.rating != b.product.rating THEN
        RETURN a.product.rating > b.product.rating        # higher rating first
    END IF
    IF a.product.price != b.product.price THEN
        RETURN a.product.price < b.product.price          # lower price first
    END IF
    RETURN a.product.id < b.product.id                    # smaller product_id first
END FUNCTION
```

## 2. sortRecommendations(recs, K)

Own bubble sort using `comesBefore`, then keep the first K items. `recs` is passed by reference because the function changes it.

![T06 sortRecommendations](T06-sort-recommendations.drawio.png)

```text
FUNCTION sortRecommendations(recs, K)
    n = recs.size()
    FOR pass = 0 TO n - 2
        FOR i = 0 TO n - 2 - pass
            IF comesBefore(recs[i + 1], recs[i]) THEN
                swap recs[i] and recs[i + 1]
            END IF
        END FOR
    END FOR
    IF n > K THEN
        keep only the first K items of recs
    END IF
END FUNCTION
```

## 3. printReport(sessionId, branch, customerId, used, pref, top, excluded)

Prints the block of one session. `used` = products used for inference (purchased in branch a, viewed in branch b, empty in branch c). `top` = the sorted Top-K list. `excluded` = over-budget products.

![T06 printReport](T06-print-report.drawio.png)

```text
FUNCTION printReport(sessionId, branch, customerId, used, pref, top, excluded)
    PRINT "SESSION " + sessionId
    IF branch == 'a' THEN
        PRINT "[IDENTIFIED " + customerId + " -> preference from purchase history]"
        PRINT "Purchased: " + ids and names in used
    ELSE IF branch == 'b' THEN
        IF customerId == "" THEN
            PRINT "[ANONYMOUS -> fallback to session views]"
        ELSE
            PRINT "[IDENTIFIED " + customerId + ", no purchase -> fallback to session views]"
        END IF
        PRINT "Viewed: " + ids and names in used
    ELSE
        PRINT "[NO DATA -> recommend by rating]"
    END IF
    PRINT "Inferred: category = " + pref.category + " | brand = " + pref.brand + " | budget = " + pref.budget
    PRINT "TOP " + top.size() + " RECOMMENDATIONS"
    FOR r = 0 TO top.size() - 1
        PRINT (r + 1) + ". " + top[r].product.id + " " + top[r].product.name
              + "  " + top[r].score + "/10  " + top[r].reasons
    END FOR
    IF excluded is not empty THEN
        PRINT "Excluded (over budget): " + excluded.size() + " products (" + ids in excluded + ")"
    END IF
END FUNCTION
```
