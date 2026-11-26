# Agricultural Equipment Rental & Booking Management System
**Course:** U26CS391 – Problem Solving using C++  
**Application:** Menu-driven, console-based C++ application  
**Team size:** 2 students  
**Project duration:** 30 hours

## Team details
- Student 1: ____________________  Register No.: ____________________
- Student 2: ____________________  Register No.: ____________________

## 1. Problem definition
Farmers often need tractors, pumps and other agricultural equipment for limited periods. Informal rental arrangements can lead to double booking, unclear charges and maintenance conflicts. This application maintains an equipment catalogue, farmer records, rental bookings, availability, billing, returns and maintenance schedules.

## 2. Objectives
1. Maintain equipment and farmer/customer information.
2. Create bookings with date-range validation and prevent overlapping allocation.
3. Calculate rental charges and record damage, late fees and payments.
4. Track returns and maintenance schedules.
5. Generate utilization, booking, revenue and overdue summaries.
6. Persist records across application restarts.
7. Demonstrate the 15 required C++ concept categories through project features.

## 3. Functional requirements implemented
- Equipment: add, list, modify, delete, search by listing/ID-based operations; type, capacity, rate, condition and availability.
- Farmers: register, list, modify and delete subject to active-booking checks.
- Bookings: create, list, search, modify dates, calculate duration and base charge.
- Availability: reject overlapping active bookings for the same equipment.
- Returns: record condition, late days, damage fee and close the booking.
- Payments: record partial/full payments and calculate outstanding balance.
- Maintenance: schedule and display maintenance.
- Reports: counts, billed/collected/outstanding totals, overdue entries and monthly summary.
- Persistence: field-wise text serialization to `.dat` files and reload at startup.

## 4. System design
### Main classes and structures
- `Equipment` (abstract base): encapsulates equipment details and virtual category/save operations.
- `Tractor`, `Pump`: derived equipment types.
- `RentalSystem`: controls menus, validation, CRUD, bookings, reports and persistence.
- `Farmer`: farmer/customer record.
- `Booking`: booking period, purpose, charges, payment and status.
- `Maintenance`: maintenance schedule.
- `Money`: amount wrapper with overloaded `+` and stream output.

### Data structures
- `vector<unique_ptr<Equipment>>`: polymorphic equipment catalogue.
- `vector<Farmer>` and `vector<Booking>`: farmer and booking records.
- `list<Maintenance>`: maintenance schedules.
- `set<int>`: unique identifiers.
- `map<int,double>` / `map<string,int>`: summary values.
- `queue<int>` and `stack<int>`: booking order demonstrations.
- `double monthly[12][2]`: month-wise booking and revenue summary.

## 5. Booking algorithm
1. Read farmer ID and verify it exists.
2. Read equipment ID and verify it exists.
3. Read start and end dates in `YYYY-MM-DD` format.
4. Validate calendar dates and ensure end date is not before start date.
5. Compare the requested interval with all active bookings for that equipment.
6. Reject if intervals overlap; otherwise calculate inclusive rental days.
7. Calculate `daily rate × duration`, create the booking and save all records.

Two inclusive date intervals overlap when `newEnd >= existingStart` and `newStart <= existingEnd`.

## 6. Class/function design
- `addEquipment`, `updateEquipment`, `deleteEquipment`, `listEquipment`
- `addFarmer`, `updateFarmer`, `deleteFarmer`, `listFarmers`
- `createBooking`, `modifyBooking`, `searchBooking`, `returnEquipment`
- `recordPayment`, `addMaintenance`, `showMaintenance`, `reports`
- `saveAll`, `loadAll`, `overlaps`, `validDate`, `recursiveRevenue`

## 7. Mandatory C++ concept mapping
| No. | Required concept | Project implementation |
|---|---|---|
| 1 | Fundamentals | Menu, numeric fields, conditions, loops, arithmetic, conversions |
| 2 | Functions | Modular member functions, parameters, references, inline helper, overload via `Money` constructors/operators |
| 3 | Recursion | `recursiveRevenue()` calculates total billed amount |
| 4 | Arrays, strings, structures | Monthly 2-D array; strings; `Farmer`, `Booking`, `Maintenance` structures |
| 5 | Searching/sorting | ID searches, overlap search, `sort()` by rental rate |
| 6 | Pointers/dynamic memory | `unique_ptr`, dynamically allocated snapshot array, pointer arithmetic and `delete[]` |
| 7 | Function pointers | Booking report filter callback |
| 8 | OOP | Encapsulation, abstract class, constructors, initializer lists, destructor, `this`-based accessors/design, static ID counters |
| 9 | Inheritance/polymorphism | Abstract `Equipment`, `Tractor`/`Pump`, virtual `category`, base pointers |
| 10 | Operator overloading | `Money::operator+` and stream output |
| 11 | Friend function/class | Not yet implemented in this baseline; add a justified friend audit/report helper before submission |
| 12 | Templates | Generic maximum helper and `Box<T>`; add a specialization if required by instructor |
| 13 | STL | vector, list, set, map, queue, stack; iterators; sort, count_if, max_element, remove_if, find-compatible algorithms |
| 14 | Exceptions | throw/try/catch, standard exceptions and rethrow handling |
| 15 | File handling | Field-wise text serialization/deserialization and persistence |

**Important gap to close before final submission:** The code baseline still needs an explicit friend function/class, a visible class-template use, a meaningful template specialization, full modify/search/delete coverage for each record category if your instructor interprets CRUD strictly, and stronger binary serialization to satisfy the detailed project brief. Do not claim these are complete until added and tested.

## 8. Build and run
Use a C++17 compiler:
```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o agri_rental
./agri_rental
```
On Windows with MinGW:
```powershell
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o agri_rental.exe
.\agri_rental.exe
```

The application creates/uses `equipment.dat`, `farmers.dat`, `bookings.dat`, and `maintenance.dat` in the current working directory. Back up these files before manual editing.

## 9. Test plan
Run the scenarios in `test_cases.csv`. At minimum demonstrate:
- valid and duplicate IDs;
- valid and invalid dates;
- overlapping booking rejection;
- unknown farmer/equipment references;
- partial payment and overpayment rejection;
- return with and without damage/late fee;
- maintenance schedule;
- empty reports;
- save, exit, restart and reload.

## 10. Limitations and assumptions
- Dates use `YYYY-MM-DD`; booking duration is inclusive.
- Late fee is a configurable constant of Rs. 100 per day in this prototype.
- Payments are recorded against the booking; no payment gateway is connected.
- The prototype stores data in local text files; it is intended for a single local operator, not simultaneous multi-user access.
- Availability is computed by checking active booking date intervals. Equipment's displayed availability flag is not a substitute for the date-overlap check.
- Calendar day calculation uses the local C runtime date functions; test date boundaries on the target platform.

## 11. Conclusion
The prototype models the main workflow of agricultural equipment rental: catalogue management, farmer registration, booking, overlap prevention, return, billing, payment, maintenance and summary reporting. Before final assessment, close the concept gaps listed above and execute all test cases on the lab computer.
