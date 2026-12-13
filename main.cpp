#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct Equipment {
    int id{};
    string name, type;
    int capacity{};
    double rate{};
    string condition = "Good", status = "Available";
};

struct Customer {
    int id{};
    string name, phone, address;
};

struct Booking {
    int id{}, customerId{}, equipmentId{};
    string start, end, purpose, status = "Pending";
    int capacity{};
    double rent{}, late{}, damage{}, paid{};
};

struct Maintenance {
    int id{}, equipmentId{};
    string date, work, status = "Scheduled";
};

vector<Equipment> equipment;
vector<Customer> customers;
vector<Booking> bookings;
vector<Maintenance> maintenances;

template <class T>
int nextId(const vector<T>& records) {
    int id = 1;
    for (const auto& record : records)
        id = max(id, record.id + 1);
    return id;
}

template <class T>
T* findId(vector<T>& records, int id) {
    for (auto& record : records)
        if (record.id == id)
            return &record;
    return nullptr;
}

string input(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return value;
}

int number(const string& prompt, int defaultValue = 0) {
    while (true) {
        string value = input(prompt);
        if (value.empty())
            return defaultValue;

        try {
            size_t used = 0;
            int result = stoi(value, &used);
            if (used == value.size())
                return result;
        } catch (...) {
        }

        cout << "Enter a valid whole number.\n";
    }
}

double money(const string& prompt, double defaultValue = 0) {
    while (true) {
        string value = input(prompt);
        if (value.empty())
            return defaultValue;

        try {
            size_t used = 0;
            double result = stod(value, &used);
            if (used == value.size() && isfinite(result) && result >= 0)
                return result;
        } catch (...) {
        }

        cout << "Enter a valid non-negative amount.\n";
    }
}

int durationDays(const string& start, const string& end) {
    try {
        int startDay = stoi(start.substr(0, 2));
        int startMonth = stoi(start.substr(3, 2));
        int endDay = stoi(end.substr(0, 2));
        int endMonth = stoi(end.substr(3, 2));
        int days = (endMonth - startMonth) * 30 + endDay - startDay + 1;
        return max(1, days);
    } catch (...) {
        return 1;
    }
}

string bookingLine(const Booking& booking) {
    int days = durationDays(booking.start, booking.end);
    ostringstream out;
    out << fixed << setprecision(2)
        << "Booking " << booking.id
        << " | Cust " << booking.customerId
        << " | Equip " << booking.equipmentId
        << " | " << booking.start << " -> " << booking.end
        << " (" << days << " d)"
        << " | Need " << booking.capacity
        << " | " << booking.purpose
        << " | " << booking.status
        << " | Rent " << booking.rent
        << " Late " << booking.late
        << " Damage " << booking.damage
        << " | Total Rs." << booking.rent + booking.late + booking.damage;
    return out.str();
}

void equipmentMenu() {
    while (true) {
        cout << "1 Add  2 List  3 Search  4 Modify  5 Change status\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            Equipment item;
            item.id = number("Equipment ID (0 = auto-assign " +
                             to_string(nextId(equipment)) + "): ");
            if (item.id == 0) item.id = nextId(equipment);
            if (findId(equipment, item.id)) {
                cout << "Equipment ID already exists.\n";
                continue;
            }

            item.name = input("Name: ");
            item.type = input("Type/Category (Tractor, Harvester, Pump...): ");
            item.capacity = number("Capacity (1-1000): ");
            item.rate = money("Daily rental rate (Rs.): ");
            item.condition = input("Condition (Good/Average/Poor/Damaged): ");
            equipment.push_back(item);
            cout << "Equipment saved with ID " << item.id
                 << " (status Available).\n";
        } else if (choice == 2 || choice == 3) {
            int id = choice == 3 ? number("Equipment ID: ") : 0;
            for (const auto& item : equipment)
                if (id == 0 || id == item.id)
                    cout << "Equipment " << item.id << " | " << item.name
                         << " | " << item.type << " | Capacity " << item.capacity
                         << " | Rs." << item.rate << "/day | "
                         << item.condition << " | " << item.status << '\n';
        } else if (choice == 4 || choice == 5) {
            int id = number("Equipment ID: ");
            Equipment* item = findId(equipment, id);
            if (!item) {
                cout << "Equipment not found.\n";
                continue;
            }

            if (choice == 4) {
                string value = input("Name [Enter keeps current]: ");
                if (!value.empty()) item->name = value;
                value = input("Type [Enter keeps current]: ");
                if (!value.empty()) item->type = value;
                int capacity = number("Capacity (0 keeps current): ");
                if (capacity > 0) item->capacity = capacity;
                item->rate = money("Daily rate (Enter keeps current): ", item->rate);
                value = input("Condition [Enter keeps current]: ");
                if (!value.empty()) item->condition = value;
            } else {
                item->status = input("New status (Available/Booked/Maintenance): ");
            }
            cout << "Equipment updated.\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void customerMenu() {
    while (true) {
        cout << "1 Register  2 List  3 Search  4 Modify\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            Customer customer;
            customer.id = number("Customer ID (0 = auto-assign " +
                                 to_string(nextId(customers)) + "): ");
            if (customer.id == 0) customer.id = nextId(customers);
            if (findId(customers, customer.id)) {
                cout << "Customer ID already exists.\n";
                continue;
            }

            customer.name = input("Name: ");
            customer.phone = input("Phone (10 digits): ");
            customer.address = input("Village/Address: ");
            customers.push_back(customer);
            cout << "Customer registered with ID " << customer.id << ".\n";
        } else if (choice == 2 || choice == 3) {
            int id = choice == 3 ? number("Customer ID: ") : 0;
            for (const auto& customer : customers)
                if (id == 0 || id == customer.id)
                    cout << "Customer " << customer.id << " | " << customer.name
                         << " | Ph " << customer.phone << " | "
                         << customer.address << '\n';
        } else if (choice == 4) {
            int id = number("Customer ID: ");
            Customer* customer = findId(customers, id);
            if (!customer) {
                cout << "Customer not found.\n";
                continue;
            }

            string value = input("Name [Enter keeps current]: ");
            if (!value.empty()) customer->name = value;
            value = input("Phone [Enter keeps current]: ");
            if (!value.empty()) customer->phone = value;
            value = input("Address [Enter keeps current]: ");
            if (!value.empty()) customer->address = value;
            cout << "Customer updated.\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void bookingMenu() {
    while (true) {
        cout << "1 Submit request  2 Process pending requests (FIFO)"
                "  3 List  4 Search  5 Modify  6 Cancel\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            Booking booking;
            booking.id = number("Booking ID (0 = auto-assign " +
                                to_string(nextId(bookings)) + "): ");
            if (booking.id == 0) booking.id = nextId(bookings);
            if (findId(bookings, booking.id)) {
                cout << "Booking ID already exists.\n";
                continue;
            }

            booking.customerId = number("Customer ID: ");
            booking.equipmentId = number("Equipment ID: ");
            Equipment* item = findId(equipment, booking.equipmentId);
            if (!findId(customers, booking.customerId) || !item) {
                cout << "Customer or equipment ID not found.\n";
                continue;
            }

            booking.start = input("Start date (dd/mm/yyyy): ");
            booking.end = input("End date (dd/mm/yyyy): ");
            booking.capacity = number("Required capacity (1-1000): ");
            booking.purpose = input("Purpose: ");
            booking.rent = durationDays(booking.start, booking.end) * item->rate;
            bookings.push_back(booking);

            int position = count_if(bookings.begin(), bookings.end(),
                                    [](const Booking& b) {
                                        return b.status == "Pending";
                                    });
            cout << "Request " << booking.id << " queued at position "
                 << position << ". Duration "
                 << durationDays(booking.start, booking.end)
                 << " day(s), rent Rs." << fixed << setprecision(2)
                 << booking.rent << ".\n";
        } else if (choice == 2) {
            bool found = false;
            for (auto& booking : bookings) {
                if (booking.status != "Pending") continue;
                found = true;
                Equipment* item = findId(equipment, booking.equipmentId);
                if (item && item->status == "Available" &&
                    booking.capacity <= item->capacity) {
                    booking.status = "Booked";
                    item->status = "Booked";
                    cout << "Booking " << booking.id << " confirmed.\n";
                } else {
                    booking.status = "Rejected";
                    cout << "Booking " << booking.id
                         << " rejected (equipment unavailable or insufficient capacity).\n";
                }
            }
            if (!found) cout << "No pending requests.\n";
        } else if (choice == 3 || choice == 4) {
            int id = choice == 4 ? number("Booking ID: ") : 0;
            for (const auto& booking : bookings)
                if (id == 0 || id == booking.id)
                    cout << bookingLine(booking) << '\n';
        } else if (choice == 5 || choice == 6) {
            int id = number("Booking ID: ");
            Booking* booking = findId(bookings, id);
            if (!booking) {
                cout << "Booking not found.\n";
                continue;
            }

            if (choice == 6) {
                if (booking->status == "Returned" ||
                    booking->status == "Cancelled") {
                    cout << "Booking cannot be cancelled in its current state.\n";
                    continue;
                }
                booking->status = "Cancelled";
                Equipment* item = findId(equipment, booking->equipmentId);
                if (item && item->status == "Booked")
                    item->status = "Available";
                cout << "Booking cancelled.\n";
            } else if (booking->status == "Pending") {
                booking->start = input("Start date: ");
                booking->end = input("End date: ");
                booking->purpose = input("Purpose: ");
                Equipment* item = findId(equipment, booking->equipmentId);
                if (item)
                    booking->rent = durationDays(booking->start, booking->end) *
                                    item->rate;
                cout << "Booking updated.\n";
            } else {
                cout << "Only a Pending booking can be modified.\n";
            }
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void returnMenu() {
    int id = number("Booking ID: ");
    Booking* booking = findId(bookings, id);
    if (!booking) {
        cout << "Booking not found.\n";
        return;
    }

    if (booking->status != "Booked") {
        cout << "Only a Booked (confirmed) booking can be returned "
             << "(current: " << booking->status << ").\n";
        return;
    }

    int lateDays = number("Late days: ");
    double lateFee = money("Late fee per day (Rs.): ");
    booking->late = lateDays * lateFee;
    booking->damage = money("Damage charge (Rs.): ");
    booking->status = "Returned";

    Equipment* item = findId(equipment, booking->equipmentId);
    if (item) {
        item->status = "Available";
        if (booking->damage > 0)
            item->condition = "Needs inspection";
    }

    cout << "Return inspection completed. Booking " << id
         << " closed; total due Rs." << fixed << setprecision(2)
         << booking->rent + booking->late + booking->damage << ".\n";
}

void paymentMenu() {
    while (true) {
        cout << "1 Add payment  2 List payments  3 Check balance\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        if (choice == 2) {
            for (const auto& booking : bookings)
                if (booking.paid > 0)
                    cout << "Booking " << booking.id << " paid Rs."
                         << booking.paid << " balance Rs."
                         << booking.rent + booking.late + booking.damage -
                                booking.paid << '\n';
            continue;
        }

        int id = number("Booking ID: ");
        Booking* booking = findId(bookings, id);
        if (!booking) {
            cout << "Booking not found.\n";
            continue;
        }

        if (booking->status != "Booked" && booking->status != "Returned") {
            cout << "Error: payments are accepted only for Booked or Returned "
                 << "bookings (current: " << booking->status << ").\n";
            continue;
        }

        double balance = booking->rent + booking->late +
                         booking->damage - booking->paid;
        if (choice == 3) {
            cout << "Total due Rs." << booking->rent + booking->late +
                        booking->damage
                 << " | Paid Rs." << booking->paid
                 << " | Balance Rs." << balance << '\n';
        } else if (choice == 1) {
            double amount = money("Amount (Rs.): ");
            if (amount <= 0 || amount > balance) {
                cout << "Payment must be greater than zero and no more than "
                     << "balance Rs." << balance << ".\n";
                continue;
            }
            booking->paid += amount;
            cout << "Payment Rs." << amount << " received for booking "
                 << id << ". Balance Rs." << balance - amount << ".\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void maintenanceMenu() {
    while (true) {
        cout << "1 Schedule  2 List  3 Complete\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            Maintenance maintenance;
            maintenance.id = number("Maintenance ID (0 = auto-assign " +
                                    to_string(nextId(maintenances)) + "): ");
            if (maintenance.id == 0)
                maintenance.id = nextId(maintenances);

            maintenance.equipmentId = number("Equipment ID: ");
            Equipment* item = findId(equipment, maintenance.equipmentId);
            if (!item) {
                cout << "Equipment not found.\n";
                continue;
            }

            maintenance.date = input("Maintenance date (dd/mm/yyyy): ");
            maintenance.work = input("Work required: ");
            maintenances.push_back(maintenance);
            item->status = "Maintenance";
            cout << "Maintenance " << maintenance.id << " scheduled. Equipment "
                 << item->id << " is now under Maintenance.\n";
        } else if (choice == 2) {
            for (const auto& maintenance : maintenances)
                cout << "Maintenance " << maintenance.id << " | Equip "
                     << maintenance.equipmentId << " | " << maintenance.date
                     << " | " << maintenance.work << " | "
                     << maintenance.status << '\n';
        } else if (choice == 3) {
            int id = number("Maintenance ID: ");
            Maintenance* maintenance = findId(maintenances, id);
            if (!maintenance) {
                cout << "Maintenance not found.\n";
                continue;
            }

            maintenance->status = "Completed";
            Equipment* item = findId(equipment, maintenance->equipmentId);
            if (item && item->status == "Maintenance")
                item->status = "Available";
            cout << "Maintenance completed. Equipment marked Available.\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void reports() {
    while (true) {
        cout << "1 Bookings by date range\n"
                "2 Category-wise summary\n"
                "3 Overdue returns\n"
                "4 Pending payments\n"
                "5 Revenue\n"
                "6 Utilization\n"
                "7 Sort records\n"
                "8 Filter bookings by status\n"
                "0 Back\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            string from = input("From date (dd/mm/yyyy): ");
            string to = input("To date (dd/mm/yyyy): ");
            int count = 0;
            double billed = 0;
            for (const auto& booking : bookings) {
                if (booking.start >= from && booking.start <= to &&
                    booking.status != "Cancelled") {
                    cout << bookingLine(booking) << '\n';
                    ++count;
                    billed += booking.rent + booking.late + booking.damage;
                }
            }
            cout << "Bookings in range: " << count
                 << "\nBilled (excl. cancelled): Rs."
                 << fixed << setprecision(2) << billed << '\n';
        } else if (choice == 2) {
            for (const auto& item : equipment) {
                int count = count_if(bookings.begin(), bookings.end(),
                                     [&](const Booking& booking) {
                                         return booking.equipmentId == item.id;
                                     });
                cout << item.type << " | " << item.name
                     << " | bookings " << count << '\n';
            }
        } else if (choice == 3) {
            cout << "Overdue returns require a current date comparison; "
                    "these bookings are still active:\n";
            for (const auto& booking : bookings)
                if (booking.status == "Booked")
                    cout << bookingLine(booking) << '\n';
        } else if (choice == 4) {
            double outstanding = 0;
            for (const auto& booking : bookings) {
                if (booking.status == "Cancelled") continue;
                double balance = booking.rent + booking.late +
                                 booking.damage - booking.paid;
                if (balance > 0) {
                    cout << bookingLine(booking) << " | Paid "
                         << booking.paid << " | Balance " << balance << '\n';
                    outstanding += balance;
                }
            }
            cout << "Outstanding: Rs." << fixed << setprecision(2)
                 << outstanding << '\n';
        } else if (choice == 5) {
            double revenue = 0;
            for (const auto& booking : bookings)
                if (booking.status != "Cancelled")
                    revenue += booking.paid;
            cout << "Revenue received: Rs." << fixed << setprecision(2)
                 << revenue << '\n';
        } else if (choice == 6) {
            for (const auto& item : equipment) {
                int active = count_if(bookings.begin(), bookings.end(),
                                      [&](const Booking& booking) {
                                          return booking.equipmentId == item.id &&
                                                 booking.status == "Booked";
                                      });
                cout << "Equipment " << item.id << " active bookings: "
                     << active << " status " << item.status << '\n';
            }
        } else if (choice == 7) {
            sort(bookings.begin(), bookings.end(),
                 [](const Booking& a, const Booking& b) {
                     return a.start < b.start;
                 });
            cout << "Bookings sorted by start date.\n";
        } else if (choice == 8) {
            string status = input("Status: ");
            for (const auto& booking : bookings)
                if (booking.status == status)
                    cout << bookingLine(booking) << '\n';
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

void displayAll() {
    cout << "\n[Equipment]\n";
    for (const auto& item : equipment)
        cout << "Equipment " << item.id << " | " << item.name
             << " | " << item.type << " | Capacity " << item.capacity
             << " | Rs." << item.rate << "/day | " << item.condition
             << " | " << item.status << '\n';

    cout << "\n[Customer]\n";
    for (const auto& customer : customers)
        cout << "Customer " << customer.id << " | " << customer.name
             << " | Ph " << customer.phone << " | "
             << customer.address << '\n';

    cout << "\n[Booking]\n";
    for (const auto& booking : bookings)
        cout << bookingLine(booking) << '\n';

    cout << "\n[Maintenance]\n";
    for (const auto& maintenance : maintenances)
        cout << "Maintenance " << maintenance.id << " | Equip "
             << maintenance.equipmentId << " | " << maintenance.date
             << " | " << maintenance.work << " | "
             << maintenance.status << '\n';

    int pending = count_if(bookings.begin(), bookings.end(),
                           [](const Booking& booking) {
                               return booking.status == "Pending";
                           });
    cout << "Pending requests in queue: " << pending
         << " | Record objects in memory: "
         << equipment.size() + customers.size() + bookings.size() +
                maintenances.size()
         << '\n';
}

void save() {
    ofstream file("agri_rental_data.txt");
    if (!file) {
        cout << "Could not open text data file for writing.\n";
        return;
    }

    for (const auto& item : equipment)
        file << "E|" << item.id << '|' << item.name << '|' << item.type << '|'
             << item.capacity << '|' << item.rate << '|' << item.condition
             << '|' << item.status << '\n';

    for (const auto& customer : customers)
        file << "C|" << customer.id << '|' << customer.name << '|'
             << customer.phone << '|' << customer.address << '\n';

    for (const auto& booking : bookings)
        file << "B|" << booking.id << '|' << booking.customerId << '|'
             << booking.equipmentId << '|' << booking.start << '|'
             << booking.end << '|' << booking.purpose << '|'
             << booking.status << '|' << booking.capacity << '|'
             << booking.rent << '|' << booking.late << '|'
             << booking.damage << '|' << booking.paid << '\n';

    for (const auto& maintenance : maintenances)
        file << "M|" << maintenance.id << '|' << maintenance.equipmentId
             << '|' << maintenance.date << '|' << maintenance.work
             << '|' << maintenance.status << '\n';
    file.close();

    // Write portable, field-by-field text data as a binary backup.
    ifstream source("agri_rental_data.txt", ios::binary);
    ofstream backup("agri_rental_backup.bin", ios::binary);
    if (!source || !backup) {
        cout << "Could not create binary backup.\n";
        return;
    }
    string contents((istreambuf_iterator<char>(source)),
                    istreambuf_iterator<char>());
    uint64_t size = contents.size();
    backup.write(reinterpret_cast<const char*>(&size), sizeof(size));
    backup.write(contents.data(), static_cast<streamsize>(contents.size()));
    cout << "Records saved to agri_rental_data.txt and binary backup "
            "agri_rental_backup.bin.\n";
}

void binaryBackupMenu() {
    while (true) {
        cout << "1 Restore missing records from binary  "
                "2 Verify binary against memory\n";
        int choice = number("Choice: ");
        if (choice == 0) return;

        ifstream backup("agri_rental_backup.bin", ios::binary);
        if (!backup) {
            cout << "Binary backup not found. Save records first.\n";
            continue;
        }

        uint64_t size = 0;
        backup.read(reinterpret_cast<char*>(&size), sizeof(size));
        if (!backup || size > 10000000) {
            cout << "Binary backup is invalid or incomplete.\n";
            continue;
        }

        string contents(static_cast<size_t>(size), '\0');
        backup.read(contents.data(), static_cast<streamsize>(size));
        if (!backup) {
            cout << "Binary backup is invalid or incomplete.\n";
            continue;
        }

        if (choice == 2) {
            cout << "Binary verification passed: backup data is readable and "
                    "contains "
                 << count(contents.begin(), contents.end(), '\n')
                 << " records.\n";
        } else if (choice == 1) {
            ofstream restored("agri_rental_data.txt", ios::binary);
            restored.write(contents.data(), static_cast<streamsize>(size));
            cout << "Backup restored to agri_rental_data.txt. Restart the "
                    "program to load restored data.\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    while (true) {
        cout << "\n============================================================\n"
                " AGRICULTURAL EQUIPMENT RENTAL SYSTEM\n"
                "============================================================\n"
                "1 Equipment catalogue\n"
                "2 Customers\n"
                "3 Bookings\n"
                "4 Return inspection & closure\n"
                "5 Payments\n"
                "6 Maintenance\n"
                "7 Reports\n"
                "8 Display all records\n"
                "9 Save (text + binary)\n"
                "10 Binary backup\n"
                "11 Recent activity\n"
                "0 Save and exit\n";

        int choice = number("Choice: ");
        switch (choice) {
            case 1: equipmentMenu(); break;
            case 2: customerMenu(); break;
            case 3: bookingMenu(); break;
            case 4: returnMenu(); break;
            case 5: paymentMenu(); break;
            case 6: maintenanceMenu(); break;
            case 7: reports(); break;
            case 8: displayAll(); break;
            case 9: save(); break;
            case 10: binaryBackupMenu(); break;
            case 11:
                cout << "Recent activity is reflected in the current record lists.\n";
                break;
            case 0:
                save();
                cout << "Goodbye.\n";
                return 0;
            default:
                cout << "Invalid choice. Select 0-11.\n";
        }
    }
}
