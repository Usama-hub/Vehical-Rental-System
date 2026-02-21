#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>

using namespace std;

struct Vehicle {
    int vehicleID;
    string type;
    double rentalRate;
    bool isAvailable;
};
bool isLeap(int year) {
    return year % 4 == 0;
}
int getDaysInMonth(int month, int year)
 {
    if (month == 2)
        return isLeap(year) ? 29 : 28;
    else if (month == 4 || month == 6 || month == 9 || month == 11)
        return 30;
    else
        return 31;
}
int calculateDaysBetween(int d1, int m1, int y1, int d2, int m2, int y2) {
    int days = 0;
    while (d1 != d2 || m1 != m2 || y1 != y2) {
        days++;
        d1++;
        if (d1 > getDaysInMonth(m1, y1)) {
            d1 = 1;
            m1++;
            if (m1 > 12) {
                m1 = 1;
                y1++;
            }
        }
    }
    return days;
}
void initializeVehiclesFile() {
    ifstream check("vehicles.txt");
    if (!check.good()) {
        ofstream file("vehicles.txt");
        file << "101|Car|500|1\n";
        file << "102|Truck|800|1\n";
        file << "103|Bike|200|1\n";
        file.close();
    }
    ofstream rentals("rentals.txt", ios::app);
    rentals.close();
}
vector<Vehicle> loadVehicles() {
    vector<Vehicle> vehicles;
    ifstream file("vehicles.txt");
    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        string temp;
        Vehicle v;
        getline(ss, temp, '|');
        v.vehicleID = stoi(temp);
        getline(ss, v.type, '|');
        getline(ss, temp, '|');
        v.rentalRate = stod(temp);
        getline(ss, temp, '|');
        v.isAvailable = stoi(temp);
        vehicles.push_back(v);
    }
    file.close();
    return vehicles;
}

void saveVehicles(vector<Vehicle>& vehicles) {
    ofstream file("vehicles.txt");
    for (auto& v : vehicles) {
        file << v.vehicleID << "|" << v.type << "|" << v.rentalRate << "|" << v.isAvailable << "\n";
    }
    file.close();
}
void rentVehicle(vector<Vehicle>& vehicles) {
    cout << "\nAvailable Vehicles:\n";
    bool found = false;

    cout << "ID\tType\t\tRate/day\n";
    for (auto& v : vehicles) {
        if (v.isAvailable) {
            cout << v.vehicleID << "\t" << v.type << "\t\tRs. " << v.rentalRate << "\n";
            found = true;
        }
    }

    if (!found) {
        cout << "No vehicles available.\n";
        return;
    }

    int id, rent_dd, rent_mm, rent_yy, ret_dd, ret_mm, ret_yy;
    string renterName;
    cout << "Enter Vehicle ID to rent: ";
    cin >> id;
    cout << "Enter rent date (DD/MM/YYYY): ";
    cin >> rent_dd >> rent_mm >> rent_yy;
    cout << "Enter expected return date (DD/MM/YYYY): ";
    cin >> ret_dd >> ret_mm >> ret_yy;
    cout << "Enter renter's name: ";
    cin.ignore();
    getline(cin, renterName);

    for (auto& v : vehicles) {
        if (v.vehicleID == id && v.isAvailable) {
            v.isAvailable = false;
            saveVehicles(vehicles);

            ofstream file("rentals.txt", ios::app);
            file << id << "|" << v.type << "|" << v.rentalRate << "|"
                 << rent_dd << " " << rent_mm << " " << rent_yy << "|"
                 << ret_dd << " " << ret_mm << " " << ret_yy << "|RENTED|Renter:" << renterName << "\n";
            file.close();

            cout << "Vehicle " << id << " rented successfully.\n";
            return;
        }
    }
    cout << "Invalid Vehicle ID or not available.\n";
}
void returnVehicle(vector<Vehicle>& vehicles) {
    int id;
    cout << "Enter Vehicle ID to return: ";
    cin >> id;
    cout << "Enter actual return date (DD/MM/YYYY): ";
    int return_dd, return_mm, return_yy;
    cin >> return_dd >> return_mm >> return_yy;

    for (auto& v : vehicles) {
        if (v.vehicleID == id && !v.isAvailable) {
            v.isAvailable = true;

            ifstream file("rentals.txt");
            string line;
            double rate = 0;
            int rent_dd = 0, rent_mm = 0, rent_yy = 0;
            int expected_dd = 0, expected_mm = 0, expected_yy = 0;
            string renterName = "";
            string lastRentedLine = "";
            while (getline(file, line)) {
                vector<string> parts;
                stringstream ss(line);
                string part;
                while (getline(ss, part, '|')) {
                    parts.push_back(part);
                }

                if (parts.size() >= 7 && parts[0] == to_string(id) && parts[5] == "RENTED") {
                    lastRentedLine = line;
                    rate = stod(parts[2]);
                    stringstream dateSS(parts[3]);
                    dateSS >> rent_dd >> rent_mm >> rent_yy;
                    stringstream expSS(parts[4]);
                    expSS >> expected_dd >> expected_mm >> expected_yy;
                    renterName = parts[6].substr(parts[6].find(":") + 1);
                }
            }
            file.close();

            if (lastRentedLine.empty()) {
                cout << "Rental record not found.\n";
                return;
            }

            int actualDays = calculateDaysBetween(rent_dd, rent_mm, rent_yy, return_dd, return_mm, return_yy);
            int bookedDays = calculateDaysBetween(rent_dd, rent_mm, rent_yy, expected_dd, expected_mm, expected_yy);
            double fine = 0;
            double total = actualDays * rate;

            if (actualDays > bookedDays) {
                fine = (actualDays - bookedDays) * 500;
                total += fine;
            }

            ofstream out("rentals.txt", ios::app);
            out << id << "|" << v.type << "|" << rate << "|" << return_dd << " " << return_mm << " " << return_yy
                << "|RETURNED|Days:" << actualDays << "|Fine:" << fine << "|Total:" << total << "|Renter:" << renterName << "\n";
            out.close();

            saveVehicles(vehicles);

            cout << "Returned after " << actualDays << " days.\n";
            cout << "Booked: " << bookedDays << " days\n";
            if (fine > 0)
                cout << "Late by " << (actualDays - bookedDays) << " day(s). Fine: Rs. " << fine << "\n";
            cout << " Total Amount: Rs. " << total << "\n";
            return;
        }
    }

    cout << "Vehicle not currently rented or does not exist.\n";
}
void viewAvailableVehicles(vector<Vehicle>& vehicles) {
    cout << "\nAvailable Vehicles:\n";
    cout << "ID\tType\t\tRate/day\n";
    for (auto& v : vehicles)
        if (v.isAvailable)
            cout << v.vehicleID << "\t" << v.type << "\t\tRs. " << v.rentalRate << "\n";
}
void viewRentalHistory() {
    ifstream file("rentals.txt");
    string line;
    vector<string> printed;
    cout << "\nRental History:\n";
    while (getline(file, line)) {
        bool seen = false;
        for (auto& prev : printed) {
            if (prev == line) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            cout << line << endl;
            printed.push_back(line);
        }
    }
    file.close();
}
void addVehicle(vector<Vehicle>& vehicles) {
    Vehicle v;
    cout << "Enter Vehicle ID: ";
    cin >> v.vehicleID;
    cout << "Enter Type (Car/Bike/Truck): ";
    cin >> v.type;
    cout << "Enter Rental Rate: ";
    cin >> v.rentalRate;
    v.isAvailable = true;

    vehicles.push_back(v);
    saveVehicles(vehicles);
    cout << "Vehicle added successfully.\n";
}
int main() {
    initializeVehiclesFile();
    vector<Vehicle> vehicles = loadVehicles();
    int choice;

    while (true) {
        cout << "\nVehicle Rental System\n";
        cout << "1. Rent Vehicle\n";
        cout << "2. Return Vehicle\n";
        cout << "3. View Available Vehicles\n";
        cout << "4. Rental History\n";
        cout << "5. Add New Vehicle \n";
        cout << "6. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch (choice) {
            case 1: rentVehicle(vehicles); break;
            case 2: returnVehicle(vehicles); break;
            case 3: viewAvailableVehicles(vehicles); break;
            case 4: viewRentalHistory(); break;
            case 5: addVehicle(vehicles); break;
            case 6: return 0;
            default: cout << "Invalid choice!\n"; break;
        }
    }
    return 0;
}
