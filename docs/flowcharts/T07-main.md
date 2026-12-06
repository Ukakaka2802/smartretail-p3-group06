# T07: `parseArgs()` and `main()`

Functions: `parseArgs()`, `main()`
Assignee: Hoang | Reviewer: Nhi

## Requirement in the brief

- CLI: `p3 <data_folder> [session_id] [K]`. `data_folder` is required, `session_id` is optional (all sessions when missing), `K` is optional (default 3).
- Print the identity matching summary (total sessions, linked sessions, match rate with 2 decimals).
- For each session: choose the branch (T02), infer preferences (T05), exclude products with `price > budget`, score (T02), sort Top-K and print the report (T06).
- No pointers in project code: `argv` is copied into a `vector<string>` at the start of `main`.

## 1. parseArgs(args, dataFolder, sessionId, K)

![T07 parseArgs](T07-parse-args.drawio.png)

```text
FUNCTION parseArgs(args, dataFolder, sessionId, K)
    IF args.size() < 2 THEN
        PRINT "Usage: p3 <data_folder> [session_id] [K]" TO cerr
        RETURN false
    END IF
    dataFolder = args[1]
    sessionId = ""                     # default: all sessions
    K = 3                              # default
    IF args.size() >= 3 THEN
        sessionId = args[2]
    END IF
    IF args.size() >= 4 THEN
        K = args[3] as integer
        IF args[3] is not an integer OR K < 1 THEN
            PRINT "Error: K must be a positive integer" TO cerr
            RETURN false
        END IF
    END IF
    RETURN true
END FUNCTION
```

## 2. main(argc, argv)

![T07 main](T07-main.drawio.png)

```text
FUNCTION main(argc, argv)
    args = argv copied into a vector<string>
    IF NOT parseArgs(args, dataFolder, onlySession, K) THEN RETURN 1

    loadProducts, loadTransactions, loadEvents, loadIdentityLinks     # stop with RETURN 1 if a file cannot be opened

    sessions = session ids from events, each once, in file order
    total = sessions.size(), linked = links.size()
    rate = 0 if total == 0, else linked * 100 / total                  # no division by zero
    PRINT "IDENTITY MATCHING", total, linked, every link, rate with 2 decimals

    IF onlySession != "" AND NOT sessionExists(events, onlySession) THEN
        PRINT "Error: session ... not found" TO cerr
        RETURN 1
    END IF

    FOR each sid in sessions
        IF onlySession != "" AND sid != onlySession THEN CONTINUE
        branch = selectBranch(sid, links, trans, events)
        customerId = customer of sid in links, or "" if not linked
        inferPreferences(branch, sid, products, events, links, trans, pref, used)
        recs = empty, excluded = empty
        FOR each product p
            IF p.price > pref.budget THEN add p to excluded             # hard constraint, before scoring
            ELSE add {p, scoreProduct(p, pref, reasons), reasons} to recs
        END FOR
        sortRecommendations(recs, K)
        printReport(sid, branch, customerId, used, pref, recs, excluded, K)
    END FOR
    RETURN 0
END FUNCTION
```

## Change in T06 (printReport) made in this PR

To match `tests/expected/TC01.txt`: the branch label is on the `SESSION` line, the budget uses thousands separators (`formatMoney`), the heading prints `TOP K` from the command line, and the Top-K lines are indented with the name column padded to 22 characters.

## Test results

| Test | Command | Result |
|---|---|---|
| TC01 | `./bin/p3 data/sample` | Output identical to `tests/expected/TC01.txt` |
| TC02 | `./bin/p3 data/full` | Total 120, linked 48, rate 40.00% |
| TC03 | `./bin/p3 data/full ANON-9100 3` | Branch b, Asics, 4,300,000, Top 3 P039, P009, P010 |
| TC04 | `./bin/p3 data/full` | Warnings for products 42-45, transactions 235-236, events 788/790, links 50-51 |
| TC05/TC06 | `./bin/p3 data/edge/empty` | Total 0, rate 0.00%, no crash |
| TC06 | `./bin/p3 data/full ANON-8821 3` | Uses first link C001, GUEST ignored |
| TC07 | `./bin/p3 data/sample ANON-8823 3` | P003, P001, P005 tie order correct |
| Bad args | `./bin/p3`, `... ANON-8821 abc`, `... NOPE` | Usage / K error / session not found, exit 1 |
