#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <cmath>

using namespace std;

// ================= INPUT VALIDATION =================

int readInt(const string& prompt, int minimum, int maximum) {
    int value;

    while (true) {
        cout << prompt;

        if (cin >> value && value >= minimum && value <= maximum) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Invalid input. Enter a value from "
             << minimum << " to " << maximum << ".\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

double readDouble(const string& prompt) {
    double value;

    while (true) {
        cout << prompt;

        if (cin >> value && value >= 0 && isfinite(value)) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Invalid input. Enter a valid non-negative number.\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readString(const string& prompt) {
    string value;

    while (true) {
        cout << prompt;
        getline(cin, value);

        if (!value.empty())
            return value;

        cout << "Input cannot be empty. Try again.\n";
    }
}

// ================= BASE CLASS =================

class CarpoolRide {
protected:
    int rideID;
    string driverName;
    string source;
    string destination;
    string travelDate;

    int totalSeats;
    int bookedSeats;

    double fuelCost;
    double tollCost;
    double parkingCost;
    double otherCost;

public:

    CarpoolRide()
        : rideID(0), driverName(""), source(""),
          destination(""), travelDate(""),
          totalSeats(0), bookedSeats(0),
          fuelCost(0), tollCost(0),
          parkingCost(0), otherCost(0) {}

    virtual ~CarpoolRide() {
        // Virtual destructor
    }

    int getRideID() const {
        return rideID;
    }

    int getAvailableSeats() const {
        return totalSeats - bookedSeats;
    }

    int getTotalOccupants() const {
        return bookedSeats + 1;
    }

    virtual double calculateExpense() const {
        return fuelCost + tollCost + parkingCost + otherCost;
    }

    // Type conversion: CarpoolRide object to double
    operator double() const {
        return calculateExpense();
    }

    // Virtual function for runtime polymorphism
    virtual string getRideType() const {
        return "Carpool Ride";
    }

    virtual void displayRide(ostream& out) const {
        out << fixed << setprecision(2);

        out << "\n--------------------------------------------\n";
        out << "Ride ID           : " << rideID << '\n';
        out << "Ride Type         : " << getRideType() << '\n';
        out << "Driver            : " << driverName << '\n';
        out << "Source            : " << source << '\n';
        out << "Destination       : " << destination << '\n';
        out << "Travel Date       : " << travelDate << '\n';
        out << "Total Seats       : " << totalSeats << '\n';
        out << "Booked Passengers : " << bookedSeats << '\n';
        out << "Available Seats   : " << getAvailableSeats() << '\n';
        out << "Total Occupants   : " << getTotalOccupants() << '\n';

        out << "Fuel Expense     : Rs. " << fuelCost << '\n';
        out << "Toll Expense     : Rs. " << tollCost << '\n';
        out << "Parking Expense  : Rs. " << parkingCost << '\n';
        out << "Other Expense    : Rs. " << otherCost << '\n';

        out << "Total Expense    : Rs. "
             << calculateExpense() << '\n';

        out << "Share Per Person : Rs. "
             << calculateExpense() / getTotalOccupants() << '\n';

        out << "--------------------------------------------\n";
    }

    // Accept common ride details
    void inputDetails(bool includeID) {

        if (includeID)
            rideID = readInt("Enter unique Ride ID: ", 1, 999999);

        driverName = readString("Driver name: ");
        source = readString("Source: ");
        destination = readString("Destination: ");
        travelDate = readString("Travel date (DD-MM-YYYY): ");

        totalSeats = readInt("Total seats (including driver): ", 1, 20);

        bookedSeats = readInt(
            "Passenger seats already booked: ", 0, totalSeats - 1
        );

        fuelCost = readDouble("Fuel expense (Rs.): ");
        tollCost = readDouble("Toll expense (Rs.): ");
        parkingCost = readDouble("Parking expense (Rs.): ");
        otherCost = readDouble("Other expense (Rs.): ");
    }

    void updateDetails() {
        cout << "\nEnter updated ride information:\n";
        inputDetails(false);
    }

    // Equality operator: compare ride IDs
    bool operator==(const CarpoolRide& other) const {
        return rideID == other.rideID;
    }

    // Less-than operator: compare total expenses
    bool operator<(const CarpoolRide& other) const {
        return calculateExpense() < other.calculateExpense();
    }

    // Addition operator: combine expenses of two rides
    double operator+(const CarpoolRide& other) const {
        return calculateExpense() + other.calculateExpense();
    }

    // Stream input operator
    friend istream& operator>>(istream& in, CarpoolRide& ride);

    // Stream output operator
    friend ostream& operator<<(ostream& out, const CarpoolRide& ride);
};

// ================= DERIVED CLASS 1 =================

class RegularRide : public CarpoolRide {
public:

    string getRideType() const override {
        return "Regular Ride";
    }

    double calculateExpense() const override {
        return fuelCost + tollCost + parkingCost + otherCost;
    }

    void displayRide(ostream& out) const override {
        CarpoolRide::displayRide(out);
    }
};

// ================= DERIVED CLASS 2 =================

class PremiumRide : public CarpoolRide {
private:
    double serviceCharge;

public:

    PremiumRide() : serviceCharge(100.0) {}

    string getRideType() const override {
        return "Premium Ride";
    }

    double calculateExpense() const override {
        return fuelCost + tollCost + parkingCost
               + otherCost + serviceCharge;
    }

    void displayRide(ostream& out) const override {
        CarpoolRide::displayRide(out);

        out << "Premium Service Charge: Rs. "
            << serviceCharge << '\n';

        out << "Premium Total Expense: Rs. "
            << calculateExpense() << '\n';
    }
};

// ================= OPERATOR DEFINITIONS =================

istream& operator>>(istream& in, CarpoolRide& ride) {
    ride.inputDetails(true);
    return in;
}

ostream& operator<<(ostream& out, const CarpoolRide& ride) {
    ride.displayRide(out);
    return out;
}

// ================= MAIN PROGRAM =================

int main() {

    const int MAX_RIDES = 50;

    // Dynamic memory allocation
    CarpoolRide* rides[MAX_RIDES] = {nullptr};

    int count = 0;
    int choice;

    do {

        cout << "\n========== CARPOOL SEAT AND EXPENSE SPLITTER ==========\n";
        cout << "1. Create Ride\n";
        cout << "2. Display All Rides\n";
        cout << "3. Search Ride by ID\n";
        cout << "4. Update Ride\n";
        cout << "5. Delete Ride\n";
        cout << "6. Compare Two Rides\n";
        cout << "7. Calculate Combined Expense\n";
        cout << "8. Exit\n";

        choice = readInt("\nEnter your choice: ", 1, 8);

        // ================= CREATE RIDE =================

        if (choice == 1) {

            if (count >= MAX_RIDES) {
                cout << "Ride storage is full.\n";
                continue;
            }

            int type = readInt(
                "Select ride type (1-Regular, 2-Premium): ", 1, 2
            );

            CarpoolRide* newRide = nullptr;

            if (type == 1)
                newRide = new RegularRide();
            else
                newRide = new PremiumRide();

            cin >> *newRide;

            bool duplicate = false;

            for (int i = 0; i < count; i++) {
                if (*rides[i] == *newRide) {
                    duplicate = true;
                    break;
                }
            }

            if (duplicate) {
                cout << "Ride ID already exists. Ride not added.\n";
                delete newRide;
            }
            else {
                rides[count] = newRide;
                count++;

                cout << "\nRide created successfully!\n";
            }
        }

        // ================= DISPLAY RIDES =================

        else if (choice == 2) {

            if (count == 0) {
                cout << "\nNo rides available.\n";
                continue;
            }

            cout << "\nTotal rides: " << count << '\n';

            for (int i = 0; i < count; i++) {
                cout << *rides[i];
            }
        }

        // ================= SEARCH RIDE =================

        else if (choice == 3) {

            if (count == 0) {
                cout << "No rides available to search.\n";
                continue;
            }

            int searchID = readInt("Enter Ride ID to search: ", 1, 999999);
            bool found = false;

            for (int i = 0; i < count; i++) {

                if (rides[i]->getRideID() == searchID) {

                    cout << "\nRide found!\n";
                    cout << *rides[i];

                    found = true;
                    break;
                }
            }

            if (!found)
                cout << "Ride ID not found.\n";
        }

        // ================= UPDATE RIDE =================

        else if (choice == 4) {

            int updateID = readInt(
                "Enter Ride ID to update: ", 1, 999999
            );

            int index = -1;

            for (int i = 0; i < count; i++) {
                if (rides[i]->getRideID() == updateID) {
                    index = i;
                    break;
                }
            }

            if (index == -1) {
                cout << "Ride ID not found.\n";
                continue;
            }

            rides[index]->updateDetails();

            cout << "\nRide updated successfully!\n";
        }

        // ================= DELETE RIDE =================

        else if (choice == 5) {

            int deleteID = readInt(
                "Enter Ride ID to delete: ", 1, 999999
            );

            int index = -1;

            for (int i = 0; i < count; i++) {
                if (rides[i]->getRideID() == deleteID) {
                    index = i;
                    break;
                }
            }

            if (index == -1) {
                cout << "Ride ID not found.\n";
                continue;
            }

            cout << *rides[index];

            int confirm = readInt(
                "Confirm deletion (1-Yes, 2-No): ", 1, 2
            );

            if (confirm == 1) {

                delete rides[index];

                for (int i = index; i < count - 1; i++) {
                    rides[i] = rides[i + 1];
                }

                rides[count - 1] = nullptr;
                count--;

                cout << "Ride deleted successfully.\n";
            }
            else {
                cout << "Deletion cancelled.\n";
            }
        }

        // ================= COMPARE RIDES =================

        else if (choice == 6) {

            if (count < 2) {
                cout << "At least two rides are required to compare.\n";
                continue;
            }

            int id1 = readInt("Enter first Ride ID: ", 1, 999999);
            int id2 = readInt("Enter second Ride ID: ", 1, 999999);

            int index1 = -1;
            int index2 = -1;

            for (int i = 0; i < count; i++) {

                if (rides[i]->getRideID() == id1)
                    index1 = i;

                if (rides[i]->getRideID() == id2)
                    index2 = i;
            }

            if (index1 == -1 || index2 == -1) {
                cout << "One or both ride IDs were not found.\n";
                continue;
            }

            if (*rides[index1] == *rides[index2]) {
                cout << "Both rides have the same Ride ID.\n";
            }
            else if (*rides[index1] < *rides[index2]) {
                cout << "First ride has lower total expense.\n";
            }
            else {
                cout << "Second ride has lower total expense.\n";
            }
        }

        // ================= COMBINED EXPENSE =================

        else if (choice == 7) {

            if (count < 2) {
                cout << "At least two rides are required.\n";
                continue;
            }

            int id1 = readInt("Enter first Ride ID: ", 1, 999999);
            int id2 = readInt("Enter second Ride ID: ", 1, 999999);

            int index1 = -1;
            int index2 = -1;

            for (int i = 0; i < count; i++) {

                if (rides[i]->getRideID() == id1)
                    index1 = i;

                if (rides[i]->getRideID() == id2)
                    index2 = i;
            }

            if (index1 == -1 || index2 == -1) {
                cout << "One or both ride IDs were not found.\n";
                continue;
            }

            double combinedExpense = *rides[index1] + *rides[index2];

            cout << fixed << setprecision(2);
            cout << "Combined expense of both rides: Rs. "
                 << combinedExpense << '\n';

            // Demonstrating type conversion
            double firstExpense = *rides[index1];

            cout << "First ride expense converted to double: Rs. "
                 << firstExpense << '\n';
        }

        // ================= EXIT =================

        else if (choice == 8) {

            cout << "\nThank you for using Carpool Seat "
                 << "and Expense Splitter!\n";
        }

    } while (choice != 8);

    // ================= FREE DYNAMIC MEMORY =================

    for (int i = 0; i < count; i++) {
        delete rides[i];
        rides[i] = nullptr;
    }

    return 0;
}