#include <iostream>
#include <fstream>
#include <string>
#include <vector>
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
// ===================== T03: loadProducts, loadTransactions =====================
// Owner: Khanh | Flowcharts: docs/flowcharts/T03-*.drawio.png

// Helper: parse non-negative long long from string safely (returns false if invalid)
bool parseLongLong(const string& s, long long& out) {
    if (s.empty()) {
        return false;
    }
    long long val = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        val = val * 10 + (s[i] - '0');
    }
    out = val;
    return true;
}

// Helper: parse non-negative double (e.g., rating "4.5") safely (returns false if invalid)
bool parseDouble(const string& s, double& out) {
    if (s.empty()) {
        return false;
    }
    double val = 0.0;
    double frac = 0.1;
    bool hasDot = false;
    int digits = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] == '.') {
            if (hasDot) {
                return false;
            }
            hasDot = true;
        } else if (s[i] >= '0' && s[i] <= '9') {
            digits++;
            if (!hasDot) {
                val = val * 10.0 + (s[i] - '0');
            } else {
                val = val + (s[i] - '0') * frac;
                frac *= 0.1;
            }
        } else {
            return false;
        }
    }
    if (digits == 0) {
        return false;
    }
    out = val;
    return true;
}

// Read products.csv (id,name,category,brand,price,rating) into products.
// Skips invalid lines with a warning and line number printed to cerr.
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
    return true;
}

// Read transactions.csv (id,customerId,productId,quantity,totalAmount) into transactions.
// Precondition: products is sorted by id ascending (so findProduct binary search works).
// Skips invalid lines (non-positive quantity, unknown productId, empty customerId) to cerr.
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
        return true; // empty file (no header)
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
            cerr << "Warning: " << path << " line " << lineNum << ": empty id/customerId/productId" << endl;
            continue;
        }
        if (findProduct(products, cols[2]) == -1) {
            cerr << "Warning: " << path << " line " << lineNum << ": unknown product_id " << cols[2] << endl;
            continue;
        }

        long long qtyVal = 0;
        long long totalAmount = 0;
        if (!parseLongLong(cols[3], qtyVal) || qtyVal <= 0) {
            cerr << "Warning: " << path << " line " << lineNum << ": non-positive quantity" << endl;
            continue;
        }
        if (!parseLongLong(cols[4], totalAmount) || totalAmount <= 0) {
            cerr << "Warning: " << path << " line " << lineNum << ": invalid totalAmount" << endl;
            continue;
        }

        Transaction tx;
        tx.id = cols[0];
        tx.customerId = cols[1];
        tx.productId = cols[2];
        tx.quantity = (int)qtyVal;
        tx.totalAmount = totalAmount;
        transactions.push_back(tx);
    }

    fin.close();
    return true;
}
// =================== end T03 ===================
