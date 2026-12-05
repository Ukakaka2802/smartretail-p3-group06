# T04 — `loadEvents()`, `loadIdentityLinks()`, `sessionExists()`, `findLink()`

## 1. `loadEvents(path, products, events)`
- **Input:** `path` (string, path to `customer_events.csv`), `products` (vector of `Product`, sorted by `product_id`), `events` (vector of `Event` passed by reference)
- **Output:** `true` if the file was opened and processed, `false` if the file cannot be opened
- **Note:** `ENTER` / `EXIT` lines have `product_id = "-"`. They are valid lines (they still count as a session), so they are kept without a warning. Any other event (`VIEW`, `PICK`, `PURCHASE`, ...) with `product_id = "-"` is a bad line and is skipped with "unknown product" (e.g. `data/full` line 790: `ANON-9006,12:05,PICK,-`).

![Flowchart loadEvents](T04-load-events.drawio.png)

### Pseudocode
```text
FUNCTION loadEvents(path, products, events)
    OPEN file at path
    IF NOT file.is_open() THEN
        PRINT "Cannot open " + path TO cerr
        RETURN false
    END IF

    READ first line (header, skipped)
    lineNo <- 1
    WHILE getline(file, line) DO
        lineNo <- lineNo + 1
        splitCsv(line, cols)
        IF cols.size() != 4 THEN
            PRINT "Line " + lineNo + ": wrong column count" TO cerr
        ELSE IF (cols[3] == "-" AND cols[2] != "ENTER" AND cols[2] != "EXIT")
             OR (cols[3] != "-" AND findProduct(products, cols[3]) == -1) THEN   // only ENTER/EXIT may use "-"
            PRINT "Line " + lineNo + ": unknown product" TO cerr
        ELSE
            APPEND Event{cols[0], cols[1], cols[2], cols[3]} TO events
        END IF
    END WHILE

    CLOSE file
    RETURN true
END FUNCTION
```
---

## 2. `loadIdentityLinks(path, events, links)`
- **Input:** `path` (string, path to `identity_links.csv`), `events` (vector of `Event`, already loaded), `links` (vector of `Link` passed by reference)
- **Output:** `true` if the file was opened and processed, `false` if the file cannot be opened. If a session is linked twice, the first line is kept.

![Flowchart loadIdentityLinks](T04-load-identity-links.drawio.png)

### Pseudocode
```text
FUNCTION loadIdentityLinks(path, events, links)
    OPEN file at path
    IF NOT file.is_open() THEN
        PRINT "Cannot open " + path TO cerr
        RETURN false
    END IF

    READ first line (header, skipped)
    lineNo <- 1
    WHILE getline(file, line) DO
        lineNo <- lineNo + 1
        splitCsv(line, cols)
        IF cols.size() != 4 THEN
            PRINT "Line " + lineNo + ": wrong column count" TO cerr
        ELSE IF cols[1] == "" THEN
            PRINT "Line " + lineNo + ": empty customer_id" TO cerr
        ELSE IF NOT sessionExists(events, cols[0]) THEN
            PRINT "Line " + lineNo + ": session not in events" TO cerr
        ELSE IF findLink(links, cols[0]) != -1 THEN
            PRINT "Line " + lineNo + ": session already linked" TO cerr
        ELSE
            APPEND Link{cols[0], cols[1], cols[2], cols[3]} TO links
        END IF
    END WHILE

    CLOSE file
    RETURN true
END FUNCTION
```
---

## 3. `sessionExists(events, sid)`
- **Input:** `events` (vector of `Event`), `sid` (string, session id)
- **Output:** `true` if some event has `sessionId == sid`, otherwise `false` (linear search)

![Flowchart sessionExists](T04-session-exists.drawio.png)

### Pseudocode
```text
FUNCTION sessionExists(events, sid)
    FOR i <- 0 TO events.size() - 1 DO          // i < events.size()
        IF events[i].sessionId == sid THEN
            RETURN true
        END IF
    END FOR
    RETURN false
END FUNCTION
```
---

## 4. `findLink(links, sessionId)`
- **Input:** `links` (vector of `Link`), `sessionId` (string)
- **Output:** index of the link for this session, or `-1` if the session is not linked (linear search)
- **Used by:** `loadIdentityLinks` (keep the first link), `inferPreferences` (T05), `main` (count identified sessions)

![Flowchart findLink](T04-find-link.drawio.png)

### Pseudocode
```text
FUNCTION findLink(links, sessionId)
    FOR i <- 0 TO links.size() - 1 DO           // i < links.size()
        IF links[i].sessionId == sessionId THEN
            RETURN i
        END IF
    END FOR
    RETURN -1
END FUNCTION
```
