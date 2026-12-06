#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
using namespace std;

// ===================== T11: shared structs + helpers (splitCsv, binarySearchProduct, findProduct) =====================
// Owner: Nhan Ngoc Phuong Nhi | Flowcharts: docs/flowcharts/T11-*.drawio.png
// Every record type the team agreed on lives here, so all tasks use the same names.

struct Product {            // one line of products.csv
    string id, name, category, brand;
    long long price;        // money uses long long
    double rating;
};

struct Event {              // one line of customer_events.csv
    string sessionId, timestamp, event, productId;
};

struct Link {               // one line of identity_links.csv
    string sessionId, customerId, linkedAt, linkSource;
};

struct Transaction {        // one line of transactions.csv
    string id, customerId, productId;
    int quantity;
    long long totalAmount;
};

struct Preference {         // inferred preference of one session
    string category, brand;
    long long budget;
};

struct Recommendation {     // one scored product
    Product product;
    int score;
    string reasons;         // extension: "same category +3, ..."
};

// Split one CSV line by ',' into cols. Removes a trailing '\r' (Windows line ending).
void splitCsv(string line, vector<string>& cols) {
    cols.clear();
    if (line.size() > 0 && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    string cur = "";
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == ',') {
            cols.push_back(cur);
            cur = "";
        } else {
            cur = cur + line[i];
        }
    }
    cols.push_back(cur);
}

// Recursive binary search on products sorted by id (ascending).
// Returns the index of the product with this id, or -1 if not found.
int binarySearchProduct(const vector<Product>& products, const string& productId, int left, int right) {
    if (left > right) {
        return -1;                                   // base case: empty range
    }
    int mid = left + (right - left) / 2;         // same formula as Session 6 slides
    if (products[mid].id == productId) {
        return mid;
    }
    int result;
    if (productId < products[mid].id) {
        result = binarySearchProduct(products, productId, left, mid - 1);    // search left half
    } else {
        result = binarySearchProduct(products, productId, mid + 1, right);   // search right half
    }
    return result;
}

// Find a product by id. Precondition: products is sorted by id ascending.
int findProduct(const vector<Product>& products, const string& productId) {
    int result = binarySearchProduct(products, productId, 0, (int)products.size() - 1);
    return result;
}
// =================== end T11 ===================
// ===================== T04: loadEvents, loadIdentityLinks, sessionExists, findLink =====================
// Owner: Nhan Ngoc Phuong Nhi | Flowcharts: docs/flowcharts/T04-*.drawio.png

// struct Event and struct Link are defined in T11 (shared structs).

// Return the index of the link for this session, or -1 if the session is not linked (linear search)
int findLink(const vector<Link>& links, const string& sessionId) {
    for (int i = 0; i < (int)links.size(); i++) {
        if (links[i].sessionId == sessionId) {
            return i;
        }
    }
    return -1;
}

// Return true if some event has sessionId == sid (linear search)
bool sessionExists(const vector<Event>& events, const string& sid) {
    for (int i = 0; i < (int)events.size(); i++) {
        if (events[i].sessionId == sid) {
            return true;
        }
    }
    return false;
}

// Read customer_events.csv into events. Skip bad lines with a warning to cerr.
bool loadEvents(const string& path, const vector<Product>& products, vector<Event>& events) {
    ifstream file(path);
    if (!file.is_open()) {
        cerr << "Cannot open " << path << endl;
        return false;
    }
    string line;
    getline(file, line);            // skip header
    int lineNo = 1;
    vector<string> cols;
    while (getline(file, line)) {
        lineNo = lineNo + 1;
        splitCsv(line, cols);
        if (cols.size() != 4) {
            cerr << "Line " << lineNo << ": wrong column count" << endl;
        } else if ((cols[3] == "-" && cols[2] != "ENTER" && cols[2] != "EXIT") ||
                   (cols[3] != "-" && findProduct(products, cols[3]) == -1)) {   // only ENTER/EXIT may use "-"
            cerr << "Line " << lineNo << ": unknown product" << endl;
        } else {
            events.push_back(Event{cols[0], cols[1], cols[2], cols[3]});
        }
    }
    file.close();
    return true;
}

// Read identity_links.csv into links. Keep the first link if a session is linked twice.
bool loadIdentityLinks(const string& path, const vector<Event>& events, vector<Link>& links) {
    ifstream file(path);
    if (!file.is_open()) {
        cerr << "Cannot open " << path << endl;
        return false;
    }
    string line;
    getline(file, line);            // skip header
    int lineNo = 1;
    vector<string> cols;
    while (getline(file, line)) {
        lineNo = lineNo + 1;
        splitCsv(line, cols);
        if (cols.size() != 4) {
            cerr << "Line " << lineNo << ": wrong column count" << endl;
        } else if (cols[1] == "") {
            cerr << "Line " << lineNo << ": empty customer_id" << endl;
        } else if (!sessionExists(events, cols[0])) {
            cerr << "Line " << lineNo << ": session not in events" << endl;
        } else if (findLink(links, cols[0]) != -1) {
            cerr << "Line " << lineNo << ": session already linked" << endl;
        } else {
            links.push_back(Link{cols[0], cols[1], cols[2], cols[3]});
        }
    }
    file.close();
    return true;
}
// =================== end T04 ===================

// ===================== T05: inferPreferences (+ getPurchased, getViewed, maxPrice, mostFrequent) =====================
// Owner: Nhan Ngoc Phuong Nhi | Flowcharts: docs/flowcharts/T05-*.drawio.png

// Products bought by this customer (GUEST lines are skipped). Same order as transactions.csv.
void getPurchased(const string& customerId, const vector<Transaction>& trans,
                  const vector<Product>& products, vector<Product>& purchased) {
    purchased.clear();
    for (int i = 0; i < (int)trans.size(); i++) {
        if (trans[i].customerId == "GUEST") {
            continue;                                // walk-in customer: not used
        } else if (trans[i].customerId == customerId) {
            int idx = findProduct(products, trans[i].productId);   // always found: loadTransactions skipped unknown ids
            purchased.push_back(products[idx]);
        }
    }
}

// Products viewed (event == "VIEW") in this session. Same order as customer_events.csv.
void getViewed(const string& sid, const vector<Event>& events,
               const vector<Product>& products, vector<Product>& viewed) {
    viewed.clear();
    for (int i = 0; i < (int)events.size(); i++) {
        if (events[i].sessionId == sid && events[i].event == "VIEW") {
            int idx = findProduct(products, events[i].productId);  // always found: loadEvents skipped unknown ids
            viewed.push_back(products[idx]);
        }
    }
}

// Highest price in the list (0 if the list is empty).
long long maxPrice(const vector<Product>& list) {
    long long best = 0;
    for (int i = 0; i < (int)list.size(); i++) {
        if (list[i].price > best) {
            best = list[i].price;
        }
    }
    return best;
}

// Most frequent value. Tie: the value that reaches the highest count first (scan from the start),
// so the test is count > bestCount (strictly greater).
string mostFrequent(const vector<string>& values) {
    string best = "";
    int bestCount = 0;
    for (int i = 0; i < (int)values.size(); i++) {
        int count = 0;
        for (int j = 0; j <= i; j++) {               // count values[i] in values[0..i]
            if (values[j] == values[i]) {
                count = count + 1;
            }
        }
        if (count > bestCount) {
            best = values[i];
            bestCount = count;
        }
    }
    return best;
}

// Infer category, brand and budget for one session, using the branch chosen by selectBranch (T02).
// used = products used for inference (purchased for 'a', viewed for 'b', empty for 'c').
void inferPreferences(char branch, const string& sid, const vector<Product>& products,
                      const vector<Event>& events, const vector<Link>& links,
                      const vector<Transaction>& trans, Preference& pref, vector<Product>& used) {
    if (branch == 'a') {
        int linkIdx = findLink(links, sid);
        getPurchased(links[linkIdx].customerId, trans, products, used);
        pref.budget = maxPrice(used) * 12 / 10;      // x 120%, integers only
    } else if (branch == 'b') {
        getViewed(sid, events, products, used);
        pref.budget = maxPrice(used);
    } else {
        used.clear();
        pref.budget = maxPrice(products);            // highest price in the catalogue
    }

    if (branch != 'c') {
        vector<string> cats;
        vector<string> brands;
        for (int i = 0; i < (int)used.size(); i++) {
            cats.push_back(used[i].category);
            brands.push_back(used[i].brand);
        }
        pref.category = mostFrequent(cats);
        pref.brand = mostFrequent(brands);
    } else {
        pref.category = "";
        pref.brand = "";
    }
}
// =================== end T05 ===================
// ===================== T03: loadProducts, loadTransactions =====================
// Owner: Khanh | Flowcharts: docs/flowcharts/T03-*.drawio.png

bool parseLongLong(const string& s, long long& out) {
    if (s.empty()) return false;
    int start = 0;
    if (s[0] == '-' || s[0] == '+') {
        if (s.size() == 1) return false;
        start = 1;
    }
    long long val = 0;
    for (int i = start; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        val = val * 10 + (s[i] - '0');
    }
    if (s[0] == '-') val = -val;
    out = val;
    return true;
}

bool parseInt(const string& s, int& out) {
    long long tmp = 0;
    if (!parseLongLong(s, tmp)) return false;
    if (tmp < -2147483648LL || tmp > 2147483647LL) return false;
    out = (int)tmp;
    return true;
}

bool parseDouble(const string& s, double& out) {
    if (s.empty()) return false;
    int start = 0;
    if (s[0] == '-' || s[0] == '+') {
        if (s.size() == 1) return false;
        start = 1;
    }
    double val = 0.0;
    double frac = 0.1;
    bool seenDot = false;
    bool seenDigit = false;
    for (int i = start; i < (int)s.size(); i++) {
        if (s[i] == '.') {
            if (seenDot) return false;
            seenDot = true;
        } else if (s[i] >= '0' && s[i] <= '9') {
            seenDigit = true;
            if (!seenDot) {
                val = val * 10.0 + (s[i] - '0');
            } else {
                val += (s[i] - '0') * frac;
                frac *= 0.1;
            }
        } else {
            return false;
        }
    }
    if (!seenDigit) return false;
    if (s[0] == '-') val = -val;
    out = val;
    return true;
}

// Helper: check if product id already exists in loaded vector
bool productIdExists(const vector<Product>& products, const string& id) {
    for (int i = 0; i < (int)products.size(); i++) {
        if (products[i].id == id) {
            return true;
        }
    }
    return false;
}

// Helper: selection sort products ascending by id (ensures binary search in findProduct works)
void sortProductsById(vector<Product>& products) {
    int n = (int)products.size();
    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < n; j++) {
            if (products[j].id < products[minIdx].id) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            Product temp = products[i];
            products[i] = products[minIdx];
            products[minIdx] = temp;
        }
    }
}

// Read products.csv (id,name,category,brand,price,rating) into products.
// Skips invalid or duplicate lines with a warning and line number printed to cerr,
// then sorts products by id ascending.
bool loadProducts(const string& path, vector<Product>& products) {
    ifstream fin(path.c_str());
    if (!fin.is_open()) {
        cerr << "Error: cannot open file " << path << endl;
        return false;
    }

    products.clear();
    string line;
    if (!getline(fin, line)) {
        fin.close();
        return true; // empty file (no header)
    }

    int lineNum = 1;
    vector<string> cols;
    while (getline(fin, line)) {
        lineNum++;
        splitCsv(line, cols);
        if ((int)cols.size() != 6) {
            cerr << "Warning: " << path << " line " << lineNum << ": wrong column count" << endl;
            continue;
        }
        if (cols[0].empty() || cols[1].empty() || cols[2].empty() || cols[3].empty()) {
            cerr << "Warning: " << path << " line " << lineNum << ": empty required field" << endl;
            continue;
        }
        if (productIdExists(products, cols[0])) {
            cerr << "Warning: " << path << " line " << lineNum << ": duplicate product_id " << cols[0] << endl;
            continue;
        }

        long long price = 0;
        double rating = 0.0;
        if (!parseLongLong(cols[4], price) || price <= 0) {
            cerr << "Warning: " << path << " line " << lineNum << ": invalid price" << endl;
            continue;
        }
        if (!parseDouble(cols[5], rating) || rating < 0.0 || rating > 5.0) {
            cerr << "Warning: " << path << " line " << lineNum << ": invalid rating" << endl;
            continue;
        }

        Product p;
        p.id = cols[0];
        p.name = cols[1];
        p.category = cols[2];
        p.brand = cols[3];
        p.price = price;
        p.rating = rating;
        products.push_back(p);
    }

    fin.close();
    sortProductsById(products);
    return true;
}

// Read transactions.csv (transaction_id,customer_id,product_id,quantity,total_amount)
// Skips invalid lines (wrong columns, empty customer_id, unknown product, non-positive quantity/amount)
bool loadTransactions(const string& path, const vector<Product>& products, vector<Transaction>& transactions) {
    ifstream fin(path.c_str());
    if (!fin.is_open()) {
        cerr << "Error: cannot open file " << path << endl;
        return false;
    }

    transactions.clear();
    string line;
    if (!getline(fin, line)) {
        fin.close();
        return true;
    }

    int lineNum = 1;
    vector<string> cols;
    while (getline(fin, line)) {
        lineNum++;
        splitCsv(line, cols);
        if ((int)cols.size() != 5) {
            cerr << "Warning: " << path << " line " << lineNum << ": wrong column count" << endl;
            continue;
        }
        if (cols[0].empty() || cols[1].empty() || cols[2].empty()) {
            cerr << "Warning: " << path << " line " << lineNum << ": empty required field" << endl;
            continue;
        }
        
        if (findProduct(products, cols[2]) == -1) {
            cerr << "Warning: " << path << " line " << lineNum << ": unknown product " << cols[2] << endl;
            continue;
        }

        int qty = 0;
        long long totalAmount = 0;
        if (!parseInt(cols[3], qty) || qty <= 0) {
            cerr << "Warning: " << path << " line " << lineNum << ": invalid quantity" << endl;
            continue;
        }
        if (!parseLongLong(cols[4], totalAmount) || totalAmount <= 0) {
            cerr << "Warning: " << path << " line " << lineNum << ": invalid total_amount" << endl;
            continue;
        }

        Transaction t;
        t.id = cols[0];
        t.customerId = cols[1];
        t.productId = cols[2];
        t.quantity = qty;
        t.totalAmount = totalAmount;
        transactions.push_back(t);
    }

    fin.close();
    return true;
}
// =================== end T03 ===================

// ===================== T02: branch selection + scoring (selectBranch, scoreProduct) =====================
// Owner: Nguyen Ngoc Uyen Khanh | Flowcharts: docs/flowcharts/T02-*.drawio.png

string formatRatingOneDecimal(double rating) {
    int tenths = (int)(rating * 10.0 + 0.5);
    return to_string(tenths / 10) + "." + to_string(tenths % 10);
}

char selectBranch(const string& sessionId,
                  const vector<Link>& links,
                  const vector<Transaction>& transactions,
                  const vector<Event>& events) {
    string customerId = "";
    for (int i = 0; i < (int)links.size(); i++) {
        if (links[i].sessionId == sessionId) {
            customerId = links[i].customerId;
            break;
        }
    }

    bool hasPurchase = false;
    if (!customerId.empty()) {
        for (int i = 0; i < (int)transactions.size(); i++) {
            if (transactions[i].customerId == customerId) {
                hasPurchase = true;
                break;
            }
        }
    }

    bool hasView = false;
    for (int i = 0; i < (int)events.size(); i++) {
        if (events[i].sessionId == sessionId && events[i].event == "VIEW") {
            hasView = true;
            break;
        }
    }

    if (!customerId.empty() && hasPurchase) {
        return 'a';
    } else if (hasView) {
        return 'b';
    } else {
        return 'c';
    }
}

int scoreProduct(const Product& p, const Preference& pref, string& reasons) {
    int score = 0;
    reasons = "";

    if (p.category == pref.category) {
        score += 3;
        if (!reasons.empty()) reasons += ", ";
        reasons += "same category +3";
    }

    if (p.brand == pref.brand) {
        score += 3;
        if (!reasons.empty()) reasons += ", ";
        reasons += "same brand +3";
    }

    if (p.rating >= 4.5) {
        score += 2;
        if (!reasons.empty()) reasons += ", ";
        reasons += "rating " + formatRatingOneDecimal(p.rating) + " +2";
    }

    if (p.price * 10 <= pref.budget * 8) {
        score += 2;
        if (!reasons.empty()) reasons += ", ";
        reasons += "low price +2";
    }

    return score;
}
// =================== end T02 ===================

// ===================== T06: sort Top-K + print report (comesBefore, sortRecommendations, printReport) =====================
// Owner: Ho Nhat Hoang | Flowcharts: docs/flowcharts/T06-*.drawio.png

// Returns true when recommendation a must come before recommendation b.
// Order: score desc -> rating desc -> price asc -> product_id asc.
bool comesBefore(const Recommendation& a, const Recommendation& b) {
    if (a.score != b.score) {
        return a.score > b.score;                         // higher score first
    }
    if (a.product.rating != b.product.rating) {
        return a.product.rating > b.product.rating;       // higher rating first
    }
    if (a.product.price != b.product.price) {
        return a.product.price < b.product.price;         // lower price first
    }
    return a.product.id < b.product.id;                   // smaller product_id first
}

// Own bubble sort (no std::sort), then keep only the first K items.
void sortRecommendations(vector<Recommendation>& recs, int K) {
    int n = (int)recs.size();
    for (int pass = 0; pass < n - 1; pass++) {
        for (int i = 0; i < n - 1 - pass; i++) {
            if (comesBefore(recs[i + 1], recs[i])) {
                Recommendation temp = recs[i];
                recs[i] = recs[i + 1];
                recs[i + 1] = temp;
            }
        }
    }
    if (n > K) {
        recs.resize(K);
    }
}

// Formats a money amount with thousands separators: 2280000 -> "2,280,000".
string formatMoney(long long amount) {
    string digits = to_string(amount);
    string result = "";
    int count = 0;
    for (int i = (int)digits.size() - 1; i >= 0; i--) {
        result = digits[i] + result;
        count++;
        if (count % 3 == 0 && i > 0 && digits[i - 1] != '-') {
            result = "," + result;
        }
    }
    return result;
}

// Prints the report block of one session (format of tests/expected/TC01.txt).
// used = products used for inference, top = sorted Top-K, excluded = over-budget products, K = from the command line.
void printReport(const string& sessionId, char branch, const string& customerId,
                 const vector<Product>& used, const Preference& pref,
                 const vector<Recommendation>& top, const vector<Product>& excluded, int K) {
    cout << "SESSION " << sessionId << " ";
    if (branch == 'a') {
        cout << "[IDENTIFIED " << customerId << " -> preference from purchase history]" << '\n';
        cout << "Purchased: ";
    } else if (branch == 'b') {
        if (customerId == "") {
            cout << "[ANONYMOUS -> fallback to session views]" << '\n';
        } else {
            cout << "[IDENTIFIED " << customerId << ", no purchase -> fallback to session views]" << '\n';
        }
        cout << "Viewed: ";
    } else {
        cout << "[NO DATA -> recommend by rating]" << '\n';
    }

    if (branch == 'a' || branch == 'b') {
        for (int i = 0; i < (int)used.size(); i++) {
            if (i > 0) cout << ", ";
            cout << used[i].id << " " << used[i].name;
        }
        cout << '\n';
    }

    cout << "Inferred: category = " << pref.category
         << " | brand = " << pref.brand
         << " | budget = " << formatMoney(pref.budget) << '\n';

    cout << "TOP " << K << " RECOMMENDATIONS" << '\n';
    for (int r = 0; r < (int)top.size(); r++) {
        string name = top[r].product.name;
        cout << "  " << (r + 1) << ". " << top[r].product.id << " " << name;
        int spaces = 22 - (int)name.size();          // line up the score column
        if (spaces < 1) spaces = 1;
        for (int k = 0; k < spaces; k++) cout << ' ';
        cout << top[r].score << "/10  " << top[r].reasons << '\n';
    }

    if (!excluded.empty()) {
        cout << "Excluded (over budget): " << excluded.size() << " products (";
        for (int i = 0; i < (int)excluded.size(); i++) {
            if (i > 0) cout << ", ";
            cout << excluded[i].id;
        }
        cout << ")" << '\n';
    }
}

// =================== end T06 ================


// ===================== T07: CLI parser + main pipeline (parseArgs, main) =====================
// Owner: Ho Nhat Hoang | Flowcharts: docs/flowcharts/T07-*.drawio.png

// Reads the command line: p3 <data_folder> [session_id] [K].
// Defaults: sessionId = "" (all sessions), K = 3. Returns false if the arguments are wrong.
bool parseArgs(const vector<string>& args, string& dataFolder, string& sessionId, int& K) {
    if (args.size() < 2) {
        cerr << "Usage: p3 <data_folder> [session_id] [K]" << '\n';
        return false;
    }
    dataFolder = args[1];
    sessionId = "";
    K = 3;
    if (args.size() >= 3) {
        sessionId = args[2];
    }
    if (args.size() >= 4) {
        if (!parseInt(args[3], K) || K < 1) {
            cerr << "Error: K must be a positive integer" << '\n';
            return false;
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    // 1. Read the command line (no pointers after this point: copy argv into a vector)
    vector<string> args;
    for (int i = 0; i < argc; i++) {
        args.push_back(argv[i]);
    }
    string dataFolder, onlySession;
    int K;
    if (!parseArgs(args, dataFolder, onlySession, K)) {
        return 1;
    }

    // 2. Load the 4 CSV files (products first: the others check product ids against it)
    vector<Product> products;
    vector<Transaction> trans;
    vector<Event> events;
    vector<Link> links;
    if (!loadProducts(dataFolder + "/products.csv", products)) return 1;
    if (!loadTransactions(dataFolder + "/transactions.csv", products, trans)) return 1;
    if (!loadEvents(dataFolder + "/customer_events.csv", products, events)) return 1;
    if (!loadIdentityLinks(dataFolder + "/identity_links.csv", events, links)) return 1;

    // 3. List the sessions in file order (each session once)
    vector<string> sessions;
    for (int i = 0; i < (int)events.size(); i++) {
        bool seen = false;
        for (int j = 0; j < (int)sessions.size(); j++) {
            if (sessions[j] == events[i].sessionId) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            sessions.push_back(events[i].sessionId);
        }
    }

    // 4. Identity matching summary
    int total = (int)sessions.size();
    int linked = (int)links.size();
    double rate = 0.0;
    if (total > 0) {
        rate = linked * 100.0 / total;   // no division by zero when there are no sessions
    }
    cout << "IDENTITY MATCHING" << '\n';
    cout << "Total sessions : " << total << '\n';
    cout << "Linked sessions: " << linked << '\n';
    for (int i = 0; i < (int)links.size(); i++) {
        cout << "  " << links[i].sessionId << " -> " << links[i].customerId << '\n';
    }
    cout << "Identity match rate: " << fixed << setprecision(2) << rate << "%" << '\n';

    // 5. Check the session asked for on the command line
    if (onlySession != "" && !sessionExists(events, onlySession)) {
        cerr << "Error: session " << onlySession << " not found in customer_events.csv" << '\n';
        return 1;
    }

    // 6. One report block per session
    for (int s = 0; s < (int)sessions.size(); s++) {
        string sid = sessions[s];
        if (onlySession != "" && sid != onlySession) {
            continue;
        }

        char branch = selectBranch(sid, links, trans, events);
        string customerId = "";
        int linkIdx = findLink(links, sid);
        if (linkIdx != -1) {
            customerId = links[linkIdx].customerId;
        }

        Preference pref;
        vector<Product> used;
        inferPreferences(branch, sid, products, events, links, trans, pref, used);

        // Hard constraint: price > budget is excluded BEFORE scoring (scoreProduct needs price <= budget)
        vector<Recommendation> recs;
        vector<Product> excluded;
        for (int i = 0; i < (int)products.size(); i++) {
            if (products[i].price > pref.budget) {
                excluded.push_back(products[i]);
            } else {
                Recommendation r;
                r.product = products[i];
                r.reasons = "";
                r.score = scoreProduct(products[i], pref, r.reasons);
                recs.push_back(r);
            }
        }

        sortRecommendations(recs, K);
        cout << '\n';
        printReport(sid, branch, customerId, used, pref, recs, excluded, K);
    }
    return 0;
}
// =================== end T07 ===================
