#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>
using namespace std;

const char* DATA_FILE = "rides.dat";
const int MAX_RIDES = 50;


class RideException : public runtime_error {
public:
    explicit RideException(const string& m) : runtime_error(m) {}
};

template <typename T>
T readValue(const string& prompt, T lo, T hi) {
    T v;
    while (true) {
        cout << prompt;
        try {
            if (!(cin >> v) || v != v) throw RideException("Not a valid number.");
            if (v < lo || v > hi)
                throw RideException("Value must be between " + to_string(lo) + " and " + to_string(hi) + ".");
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        } catch (const RideException& e) {
            if (cin.eof()) throw runtime_error("Input closed.");
            cout << "Error: " << e.what() << '\n';
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
}

string readString(const string& prompt, size_t maxLen = 29) {
    string s;
    while (true) {
        cout << prompt;
        if (!getline(cin, s)) throw runtime_error("Input closed.");
        if (!s.empty() && s.size() <= maxLen && s.find(',') == string::npos) return s;
        cout << "Error: 1-" << maxLen << " characters, no commas.\n";
    }
}

template <typename T>
class UndoStack {
    vector<T> items;
public:
    void push(const T& t) { items.push_back(t); }
    T pop() {
        if (items.empty()) throw RideException("Nothing to undo.");
        T t = items.back();
        items.pop_back();
        return t;
    }
};

struct Rec {
    int id, type, total, booked;
    char driver[30], src[30], dst[30], date[12];
    double cost[4];
};

class CarpoolRide {
protected:
    int id = 0, total = 1, booked = 0;
    string driver, src, dst, date;
    double cost[4] = {0, 0, 0, 0};   // fuel, toll, parking, other
public:
    virtual ~CarpoolRide() {}
    int getID() const { return id; }
    int occupants() const { return booked + 1; }
    int seatsLeft() const { return total - booked; }

    virtual int code() const = 0;
    virtual string type() const = 0;
    virtual double surcharge() const { return 0; }
    virtual double expense() const { return cost[0] + cost[1] + cost[2] + cost[3] + surcharge(); }
    virtual void print(ostream& o) const {
        o << fixed << setprecision(2) << "\n------------------------------------\n"
          << "Ride ID    : " << id << "  (" << type() << ")\n"
          << "Driver     : " << driver << "\nRoute      : " << src << " -> " << dst
          << "\nDate       : " << date << "\nSeats      : " << total << " total, "
          << seatsLeft() << " free\nCosts (Rs) : fuel " << cost[0] << ", toll " << cost[1]
          << ", parking " << cost[2] << ", other " << cost[3] << ", service " << surcharge()
          << "\nTotal      : Rs. " << expense() << "\nPer person : Rs. "
          << expense() / occupants() << "\n------------------------------------\n";
    }

    void input(bool withID = true) {
        if (withID) id = readValue<int>("Ride ID (1-999999): ", 1, 999999);
        driver = readString("Driver name: ");
        src = readString("Source: ");
        dst = readString("Destination: ");
        date = readString("Date (DD-MM-YYYY): ", 10);
        total = readValue<int>("Total seats incl. driver (1-20): ", 1, 20);
        booked = readValue<int>("Passengers booked: ", 0, total - 1);
        const char* names[4] = {"Fuel", "Toll", "Parking", "Other"};
        for (int i = 0; i < 4; i++)
            cost[i] = readValue<double>(string(names[i]) + " expense (Rs.): ", 0.0, 10000000.0);
    }

    Rec pack() const {
        Rec r{};
        r.id = id; r.type = code(); r.total = total; r.booked = booked;
        strncpy(r.driver, driver.c_str(), 29); strncpy(r.src, src.c_str(), 29);
        strncpy(r.dst, dst.c_str(), 29);       strncpy(r.date, date.c_str(), 11);
        memcpy(r.cost, cost, sizeof cost);
        return r;
    }
    void unpack(const Rec& r) {
        id = r.id; total = r.total; booked = r.booked;
        driver = r.driver; src = r.src; dst = r.dst; date = r.date;
        memcpy(cost, r.cost, sizeof cost);
    }
    string csv() const {
        return to_string(id) + "," + type() + "," + driver + "," + src + "," + dst + "," + date + "," +
               to_string(total) + "," + to_string(booked) + "," + to_string(expense());
    }

    // Operator overloading + type conversion
    operator double() const { return expense(); }
    bool operator==(const CarpoolRide& o) const { return id == o.id; }
    bool operator<(const CarpoolRide& o) const { return expense() < o.expense(); }
    double operator+(const CarpoolRide& o) const { return expense() + o.expense(); }
    friend ostream& operator<<(ostream& o, const CarpoolRide& r) { r.print(o); return o; }
    friend istream& operator>>(istream& i, CarpoolRide& r) { r.input(); return i; }
};

class RegularRide : public CarpoolRide {
public:
    int code() const override { return 1; }
    string type() const override { return "Regular"; }
};

class PremiumRide : public CarpoolRide {
public:
    int code() const override { return 2; }
    string type() const override { return "Premium"; }
    double surcharge() const override { return 100.0; }
};

typedef vector<CarpoolRide*> Rides;

CarpoolRide* make(int code) {
    if (code == 2) return new PremiumRide();
    return new RegularRide();
}

Rides::iterator findRide(Rides& v, int id) {
    auto it = find_if(v.begin(), v.end(), [id](CarpoolRide* r) { return r->getID() == id; });
    if (it == v.end()) throw RideException("Ride ID " + to_string(id) + " not found.");
    return it;
}

void save(const Rides& v) {
    ofstream f(DATA_FILE, ios::binary | ios::trunc);
    for (auto* r : v) { Rec x = r->pack(); f.write((char*)&x, sizeof x); }
    if (!f) throw RideException("Could not write data file.");
}

void load(Rides& v) {
    ifstream f(DATA_FILE, ios::binary);
    Rec x;
    while (f.read((char*)&x, sizeof x)) {
        CarpoolRide* r = make(x.type);
        r->unpack(x);
        v.push_back(r);
    }
}

int askID(const string& p) { return readValue<int>(p, 1, 999999); }

int main() {
    Rides rides;
    UndoStack<Rec> undo;
    int ch = -1;
    try {
        load(rides);
        cout << rides.size() << " ride(s) loaded from " << DATA_FILE << ".\n";
        do {
            cout << "\n===== CARPOOL SEAT AND EXPENSE SPLITTER =====\n"
                    " 1 Create      2 Display all   3 Search      4 Update\n"
                    " 5 Delete      6 Compare/Add   7 Sort by cost 8 Statistics\n"
                    " 9 Export CSV 10 Backup       11 Undo delete  0 Exit\n";
            ch = readValue<int>("Choice: ", 0, 11);
            try {
                switch (ch) {
                case 1: {
                    if ((int)rides.size() >= MAX_RIDES) throw RideException("Storage full.");
                    CarpoolRide* r = make(readValue<int>("Type (1-Regular, 2-Premium): ", 1, 2));
                    try {
                        cin >> *r;
                        if (any_of(rides.begin(), rides.end(), [r](CarpoolRide* x) { return *x == *r; }))
                            throw RideException("Ride ID already exists.");
                    } catch (...) { delete r; throw; }
                    rides.push_back(r); save(rides);
                    cout << "Ride created.\n";
                    break;
                }
                case 2:
                    if (rides.empty()) cout << "No rides.\n";
                    for (auto* r : rides) cout << *r;
                    break;
                case 3: cout << **findRide(rides, askID("Ride ID to search: ")); break;
                case 4: {
                    auto it = findRide(rides, askID("Ride ID to update: "));
                    (*it)->input(false); save(rides);
                    cout << "Ride updated.\n";
                    break;
                }
                case 5: {
                    auto it = findRide(rides, askID("Ride ID to delete: "));
                    cout << **it;
                    if (readValue<int>("Confirm delete (1-Yes, 2-No): ", 1, 2) == 1) {
                        undo.push((*it)->pack());
                        delete *it; rides.erase(it); save(rides);
                        cout << "Ride deleted.\n";
                    } else cout << "Cancelled.\n";
                    break;
                }
                case 6: {
                    CarpoolRide &a = **findRide(rides, askID("First Ride ID: ")),
                                &b = **findRide(rides, askID("Second Ride ID: "));
                    if (a == b) cout << "Same ride selected.\n";
                    else cout << "Ride " << (a < b ? a : b).getID() << " is cheaper.\n";
                    cout << fixed << setprecision(2) << "Combined expense: Rs. " << a + b << '\n';
                    break;
                }
                case 7: {
                    Rides s = rides;
                    sort(s.begin(), s.end(), [](CarpoolRide* a, CarpoolRide* b) { return *a < *b; });
                    for (auto* r : s) cout << *r;
                    break;
                }
                case 8: {
                    double sum = 0;
                    for (auto* r : rides) sum += *r;   // uses operator double
                    cout << "Total rides: " << rides.size() << "\nPremium rides: "
                         << count_if(rides.begin(), rides.end(), [](CarpoolRide* r) { return r->code() == 2; })
                         << "\nRides with free seats: "
                         << count_if(rides.begin(), rides.end(), [](CarpoolRide* r) { return r->seatsLeft() > 0; })
                         << "\nSum of all expenses: Rs. " << fixed << setprecision(2) << sum << '\n';
                    break;
                }
                case 9: {
                    ofstream f("rides.csv");
                    f << "ID,Type,Driver,Source,Destination,Date,TotalSeats,Booked,TotalExpense\n";
                    for (auto* r : rides) f << r->csv() << '\n';
                    if (!f) throw RideException("Could not write CSV.");
                    cout << "Exported to rides.csv\n";
                    break;
                }
                case 10: {
                    save(rides);
                    ifstream in(DATA_FILE, ios::binary);
                    ofstream out("rides.bak", ios::binary | ios::trunc);
                    out << in.rdbuf();
                    out.clear();
                    cout << "Backup saved to rides.bak\n";
                    break;
                }
                case 11: {
                    Rec x = undo.pop();
                    if (any_of(rides.begin(), rides.end(), [&](CarpoolRide* r) { return r->getID() == x.id; }))
                        throw RideException("Cannot restore: Ride ID is in use now.");
                    CarpoolRide* r = make(x.type);
                    r->unpack(x); rides.push_back(r); save(rides);
                    cout << "Ride " << x.id << " restored.\n";
                    break;
                }
                }
            } catch (const RideException& e) {
                cout << "Error: " << e.what() << '\n';
            }
        } while (ch != 0);
    } catch (const exception& e) {
        cout << "\nFatal: " << e.what() << '\n';
    }
    for (auto* r : rides) delete r;   // free dynamic memory
    return 0;
}
