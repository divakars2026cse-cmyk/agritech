#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <list>
#include <set>
#include <map>
#include <queue>
#include <stack>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <limits>
#include <ctime>
#include <cctype>
#include <cmath>
using namespace std;

template<typename T> string typeLabel(T v) { ostringstream os; os << v; return os.str(); }
template<> string typeLabel<int>(int v) { return "ID-" + to_string(v); }

// Agricultural Equipment Rental & Booking Management System
// Course: U26CS391 - Problem Solving using C++
// Data files are field-wise serialized in the application folder.

const string EQUIP_FILE = "equipment.dat";
const string FARMER_FILE = "farmers.dat";
const string BOOKING_FILE = "bookings.dat";
const string MAINT_FILE = "maintenance.dat";
const double LATE_FEE_PER_DAY = 100.0;

struct Money {
    double amount{};
    Money(double a=0) : amount(a) {}
    Money operator+(const Money& other) const { return Money(amount + other.amount); }
    friend ostream& operator<<(ostream& os, const Money& m) {
        return os << fixed << setprecision(2) << m.amount;
    }
};

struct Farmer {
    int id{};
    string name, phone, village;
};

struct Booking {
    int id{}, farmerId{}, equipmentId{};
    string startDate, endDate, purpose, status;
    int durationDays{};
    double baseCharge{}, damageCharge{}, lateCharge{}, paid{};
};

struct Maintenance {
    int id{}, equipmentId{};
    string date, description, status;
};

class Equipment {
protected:
    int id;
    string type, condition, capacityUnit;
    double capacity, dailyRate;
    bool available;
public:
    Equipment(int i=0, string t="Equipment", double c=1, string u="unit",
              double r=0, string cond="Good", bool av=true)
        : id(i), type(t), condition(cond), capacity(c), capacityUnit(u),
          dailyRate(r), available(av) {}
    virtual ~Equipment() = default;
    virtual string category() const = 0;
    virtual double rate() const { return dailyRate; }
    int getId() const { return id; }
    string getType() const { return type; }
    string getCondition() const { return condition; }
    double getCapacity() const { return capacity; }
    string getCapacityUnit() const { return capacityUnit; }
    bool isAvailable() const { return available; }
    void setAvailable(bool v) { available = v; }
    void update(double c, string u, double r, string cond) {
        if (c <= 0 || r <= 0) throw invalid_argument("Capacity and rate must be positive.");
        capacity=c; capacityUnit=u; dailyRate=r; condition=cond;
    }
    virtual void save(ofstream& f) const {
        f << id << '\n' << category() << '\n' << type << '\n' << capacity << '\n'
          << capacityUnit << '\n' << dailyRate << '\n' << condition << '\n' << available << '\n';
    }
    static unique_ptr<Equipment> load(ifstream& f);
};
class Tractor : public Equipment {
public:
    using Equipment::Equipment;
    string category() const override { return "Tractor"; }
};
class Pump : public Equipment {
public:
    using Equipment::Equipment;
    string category() const override { return "Pump"; }
};
unique_ptr<Equipment> Equipment::load(ifstream& f) {
    int i; string cat,t,u,cond; double c,r; bool av;
    if (!(f>>i)) return nullptr;
    f.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(f,cat); getline(f,t); f>>c; f.ignore(numeric_limits<streamsize>::max(),'\n');
    getline(f,u); f>>r; f.ignore(numeric_limits<streamsize>::max(),'\n');
    getline(f,cond); f>>av; f.ignore(numeric_limits<streamsize>::max(),'\n');
    if(cat=="Tractor") return make_unique<Tractor>(i,t,c,u,r,cond,av);
    return make_unique<Pump>(i,t,c,u,r,cond,av);
}

class RentalSystem {
    vector<unique_ptr<Equipment>> equipment;
    vector<Farmer> farmers;
    vector<Booking> bookings;
    list<Maintenance> maintenance;
    set<int> equipmentIds, farmerIds, bookingIds;
    map<int,double> revenueByEquipment;
    queue<int> pendingQueue;
    stack<int> recentBookings;
    static int nextEquipmentId, nextFarmerId, nextBookingId, nextMaintenanceId;
    int nextMaintenance = 1;

    static string readLine(const string& prompt) {
        cout << prompt;
        string s; getline(cin,s);
        if(s.find('|')!=string::npos) throw invalid_argument("The character '|' is not allowed.");
        return s;
    }
    static int readInt(const string& prompt, int minValue=1) {
        cout << prompt; string s; getline(cin,s);
        size_t pos=0; int v;
        try { v=stoi(s,&pos); } catch(...) { throw invalid_argument("Enter a valid whole number."); }
        if(pos!=s.size() || v<minValue) throw invalid_argument("Number is outside the allowed range.");
        return v;
    }
    static double readDouble(const string& prompt, double minValue=0.01) {
        cout << prompt; string s; getline(cin,s);
        size_t pos=0; double v;
        try { v=stod(s,&pos); } catch(...) { throw invalid_argument("Enter a valid number."); }
        if(pos!=s.size() || !isfinite(v) || v<minValue)
            throw invalid_argument("Enter a finite value within the allowed range.");
        return v;
    }
    static bool validDate(const string& d) {
        if(d.size()!=10 || d[4]!='-' || d[7]!='-') return false;
        for(int i=0;i<10;i++) if(i!=4 && i!=7 && !isdigit((unsigned char)d[i])) return false;
        int y=stoi(d.substr(0,4)), m=stoi(d.substr(5,2)), day=stoi(d.substr(8,2));
        if(y<2020 || m<1 || m>12 || day<1) return false;
        const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        int maxd=days[m-1];
        bool leap=(y%400==0 || (y%4==0 && y%100!=0));
        if(m==2 && leap) maxd=29;
        return day<=maxd;
    }
    Equipment* findEquipment(int id) {
        for(auto& p:equipment) if(p->getId()==id) return p.get();
        return nullptr;
    }
    Farmer* findFarmer(int id) {
        for(auto& f:farmers) if(f.id==id) return &f;
        return nullptr;
    }
    Booking* findBooking(int id) {
        for(auto& b:bookings) if(b.id==id) return &b;
        return nullptr;
    }
    bool overlaps(int equipmentId, const string& start, const string& end, int ignoreId=0) const {
        for(const auto& b:bookings) {
            if(b.equipmentId==equipmentId && b.id!=ignoreId &&
               (b.status=="Booked" || b.status=="Overdue") &&
               !(end < b.startDate || start > b.endDate)) return true;
        }
        return false;
    }
    void saveAll() {
        ofstream e(EQUIP_FILE); if(!e) throw runtime_error("Cannot write equipment file.");
        e << equipment.size() << '\n'; for(const auto& p:equipment) p->save(e); e.close();
        ofstream f(FARMER_FILE); if(!f) throw runtime_error("Cannot write farmer file.");
        f << farmers.size() << '\n';
        for(const auto& x:farmers) f<<x.id<<'\n'<<x.name<<'\n'<<x.phone<<'\n'<<x.village<<'\n';
        f.close();
        ofstream b(BOOKING_FILE); if(!b) throw runtime_error("Cannot write booking file.");
        b<<bookings.size()<<'\n';
        for(const auto& x:bookings) b<<x.id<<'\n'<<x.farmerId<<'\n'<<x.equipmentId<<'\n'
          <<x.startDate<<'\n'<<x.endDate<<'\n'<<x.purpose<<'\n'<<x.status<<'\n'
          <<x.durationDays<<'\n'<<x.baseCharge<<'\n'<<x.damageCharge<<'\n'<<x.lateCharge<<'\n'<<x.paid<<'\n';
        b.close();
        ofstream m(MAINT_FILE); if(!m) throw runtime_error("Cannot write maintenance file.");
        m<<maintenance.size()<<'\n';
        for(const auto& x:maintenance) m<<x.id<<'\n'<<x.equipmentId<<'\n'<<x.date<<'\n'<<x.description<<'\n'<<x.status<<'\n';
    }
    void loadAll() {
        ifstream e(EQUIP_FILE);
        if(e) { size_t n; if(e>>n) { e.ignore(); for(size_t i=0;i<n;i++){ auto p=Equipment::load(e); if(p){equipmentIds.insert(p->getId()); nextEquipmentId=max(nextEquipmentId,p->getId()+1); equipment.push_back(move(p));}}}}
        ifstream f(FARMER_FILE);
        if(f) { size_t n; if(f>>n){f.ignore(); for(size_t i=0;i<n;i++){Farmer x; f>>x.id; f.ignore(); getline(f,x.name); getline(f,x.phone); getline(f,x.village); farmers.push_back(x); farmerIds.insert(x.id); nextFarmerId=max(nextFarmerId,x.id+1);}}}
        ifstream b(BOOKING_FILE);
        if(b) { size_t n; if(b>>n){b.ignore(); for(size_t i=0;i<n;i++){Booking x; b>>x.id; b.ignore(); b>>x.farmerId; b.ignore(); b>>x.equipmentId; b.ignore(); getline(b,x.startDate); getline(b,x.endDate); getline(b,x.purpose); getline(b,x.status); b>>x.durationDays>>x.baseCharge>>x.damageCharge>>x.lateCharge>>x.paid; b.ignore(); bookings.push_back(x); bookingIds.insert(x.id); nextBookingId=max(nextBookingId,x.id+1); if(x.status=="Pending")pendingQueue.push(x.id); recentBookings.push(x.id);}}}
        ifstream m(MAINT_FILE);
        if(m) { size_t n; if(m>>n){m.ignore(); for(size_t i=0;i<n;i++){Maintenance x; m>>x.id; m.ignore(); m>>x.equipmentId; m.ignore(); getline(m,x.date); getline(m,x.description); getline(m,x.status); maintenance.push_back(x); nextMaintenance=max(nextMaintenance,x.id+1);}}}
    }
    template<typename T> static void showPair(const string& label, const T& value) { cout<<label<<": "<<value<<'\n'; }
    inline bool isActive(const Booking& b) const { return b.status=="Booked" || b.status=="Overdue"; }
    static bool byRate(const unique_ptr<Equipment>& a, const unique_ptr<Equipment>& b) { return a->rate()<b->rate(); }
    static bool isOverdue(const Booking& b) { return b.status=="Overdue"; }
    static double recursiveRevenue(const vector<Booking>& v, size_t i=0) {
        if(i>=v.size()) return 0;
        return v[i].baseCharge+v[i].damageCharge+v[i].lateCharge+recursiveRevenue(v,i+1);
    }
    void addEquipment() {
        string cat=readLine("Type (Tractor/Pump): ");
        if(cat!="Tractor" && cat!="Pump") throw invalid_argument("Choose Tractor or Pump.");
        string name=readLine("Equipment name/model: ");
        double cap=readDouble("Capacity (positive): ");
        string unit=readLine("Capacity unit (HP/Litre etc.): ");
        double rate=readDouble("Daily rental rate: ");
        string cond=readLine("Condition (Good/Fair/Needs service): ");
        int id=nextEquipmentId++;
        if(cat=="Tractor") equipment.push_back(make_unique<Tractor>(id,name,cap,unit,rate,cond,true));
        else equipment.push_back(make_unique<Pump>(id,name,cap,unit,rate,cond,true));
        equipmentIds.insert(id); saveAll(); cout<<"Equipment added. ID = "<<id<<"\n";
    }
    void listEquipment() const {
        if(equipment.empty()){cout<<"No equipment records.\n";return;}
        vector<Equipment*> sorted; for(const auto& p:equipment) sorted.push_back(p.get());
        sort(sorted.begin(),sorted.end(),[](Equipment* a, Equipment* b){return a->getType()<b->getType();});
        for(auto p:sorted) cout<<"ID "<<p->getId()<<" | "<<p->category()<<" | "<<p->getType()
          <<" | Capacity "<<p->getCapacity()<<' '<<p->getCapacityUnit()<<" | Rs "<<p->rate()
          <<" /day | "<<p->getCondition()<<" | "<<(p->isAvailable()?"Available":"Unavailable")<<'\n';
    }
    void updateEquipment() {
        int id=readInt("Equipment ID: "); auto p=findEquipment(id);
        if(!p) throw runtime_error("Equipment not found.");
        double c=readDouble("New capacity: "); string u=readLine("Capacity unit: ");
        double r=readDouble("New daily rate: "); string cond=readLine("Condition: ");
        p->update(c,u,r,cond); saveAll(); cout<<"Equipment updated.\n";
    }
    void addFarmer() {
        Farmer f; f.id=nextFarmerId++; f.name=readLine("Farmer name: ");
        f.phone=readLine("Phone: "); f.village=readLine("Village: ");
        if(f.name.empty()||f.phone.empty()||f.village.empty()) throw invalid_argument("All farmer fields are required.");
        if(f.phone.size()<10) throw invalid_argument("Phone must contain at least 10 characters.");
        farmers.push_back(f); farmerIds.insert(f.id); saveAll(); cout<<"Farmer registered. ID = "<<f.id<<"\n";
    }
    void listFarmers() const {
        if(farmers.empty()){cout<<"No farmer records.\n";return;}
        for(const auto& f:farmers) cout<<"ID "<<f.id<<" | "<<f.name<<" | "<<f.phone<<" | "<<f.village<<'\n';
    }
    void updateFarmer() {
        int id=readInt("Farmer ID: "); auto f=findFarmer(id);
        if(!f) throw runtime_error("Farmer not found.");
        f->name=readLine("New name: "); f->phone=readLine("New phone: "); f->village=readLine("New village: ");
        if(f->name.empty()||f->phone.empty()||f->village.empty()) throw invalid_argument("Fields cannot be blank.");
        saveAll(); cout<<"Farmer updated.\n";
    }
    void createBooking() {
        int fid=readInt("Farmer ID: "); if(!findFarmer(fid)) throw runtime_error("Unknown farmer ID.");
        int eid=readInt("Equipment ID: "); auto eq=findEquipment(eid);
        if(!eq) throw runtime_error("Unknown equipment ID.");
        string s=readLine("Start date (YYYY-MM-DD): "), e=readLine("End date (YYYY-MM-DD): ");
        if(!validDate(s)||!validDate(e)||e<s) throw invalid_argument("Invalid date range. Use YYYY-MM-DD.");
        if(overlaps(eid,s,e)) throw runtime_error("Equipment is already booked for an overlapping period.");
        int days=1;
        // Inclusive duration from ISO date strings; a simple calendar calculation is used.
        tm a={},z={}; a.tm_year=stoi(s.substr(0,4))-1900; a.tm_mon=stoi(s.substr(5,2))-1; a.tm_mday=stoi(s.substr(8,2));
        z.tm_year=stoi(e.substr(0,4))-1900; z.tm_mon=stoi(e.substr(5,2))-1; z.tm_mday=stoi(e.substr(8,2));
        time_t ta=mktime(&a), tz=mktime(&z); days=int(difftime(tz,ta)/(60*60*24))+1;
        string purpose=readLine("Purpose of rental: "); if(purpose.empty()) throw invalid_argument("Purpose is required.");
        Booking b; b.id=nextBookingId++; b.farmerId=fid; b.equipmentId=eid; b.startDate=s; b.endDate=e;
        b.durationDays=days; b.purpose=purpose; b.status="Booked"; b.baseCharge=days*eq->rate();
        bookings.push_back(b); bookingIds.insert(b.id); recentBookings.push(b.id); revenueByEquipment[eid]+=b.baseCharge;
        saveAll(); cout<<"Booking confirmed. Booking ID = "<<b.id<<" | Base charge = Rs "<<Money(b.baseCharge)<<"\n";
    }
    void listBookings() const {
        if(bookings.empty()){cout<<"No bookings.\n";return;}
        for(const auto& b:bookings) cout<<"Booking "<<b.id<<" | Farmer "<<b.farmerId<<" | Equipment "<<b.equipmentId
          <<" | "<<b.startDate<<" to "<<b.endDate<<" | "<<b.durationDays<<" days | "<<b.status
          <<" | Total Rs "<<Money(b.baseCharge+b.damageCharge+b.lateCharge)<<" | Paid Rs "<<Money(b.paid)<<'\n';
    }
    void searchBooking() {
        int id=readInt("Booking ID: "); auto b=findBooking(id);
        if(!b) throw runtime_error("Booking not found.");
        cout<<"Booking "<<b->id<<" | Farmer "<<b->farmerId<<" | Equipment "<<b->equipmentId
            <<" | Purpose: "<<b->purpose<<" | "<<b->startDate<<" to "<<b->endDate
            <<" | Status: "<<b->status<<"\n";
    }
    void returnEquipment() {
        int id=readInt("Booking ID to return: "); auto b=findBooking(id);
        if(!b || !isActive(*b)) throw runtime_error("Active booking not found.");
        string cond=readLine("Return condition (Good/Damaged): ");
        if(cond!="Good" && cond!="Damaged") throw invalid_argument("Enter Good or Damaged.");
        int late=readInt("Late days (0 if on time): ",0);
        if(late>0) b->lateCharge=late*LATE_FEE_PER_DAY;
        if(cond=="Damaged") b->damageCharge=readDouble("Damage charge: ");
        b->status="Returned";
        auto eq=findEquipment(b->equipmentId); if(eq) eq->setAvailable(true);
        saveAll(); cout<<"Return recorded. Amount due = Rs "<<Money(b->baseCharge+b->lateCharge+b->damageCharge-b->paid)<<"\n";
    }
    void recordPayment() {
        int id=readInt("Booking ID: "); auto b=findBooking(id);
        if(!b) throw runtime_error("Booking not found.");
        double amount=readDouble("Payment amount: ");
        double due=b->baseCharge+b->damageCharge+b->lateCharge-b->paid;
        if(amount>due+0.0001) throw invalid_argument("Payment exceeds outstanding amount.");
        b->paid+=amount; saveAll(); cout<<"Payment saved. Outstanding = Rs "<<Money(due-amount)<<"\n";
    }
    void addMaintenance() {
        int eid=readInt("Equipment ID: "); if(!findEquipment(eid)) throw runtime_error("Unknown equipment.");
        string d=readLine("Maintenance date (YYYY-MM-DD): ");
        if(!validDate(d)) throw invalid_argument("Invalid date.");
        string desc=readLine("Maintenance description: ");
        if(desc.empty()) throw invalid_argument("Description required.");
        maintenance.push_back({nextMaintenance++,eid,d,desc,"Scheduled"}); saveAll();
        cout<<"Maintenance scheduled.\n";
    }
    void showMaintenance() const {
        if(maintenance.empty()){cout<<"No maintenance schedules.\n";return;}
        for(const auto& m:maintenance) cout<<"Maintenance "<<m.id<<" | Equipment "<<m.equipmentId<<" | "<<m.date<<" | "<<m.description<<" | "<<m.status<<'\n';
    }
    void reports() {
        cout<<"\n--- REPORTS ---\n";
        cout<<"Equipment count: "<<equipment.size()<<"\nFarmer count: "<<farmers.size()<<"\nBooking count: "<<bookings.size()<<'\n';
        cout<<"Total billed (recursive calculation): Rs "<<Money(recursiveRevenue(bookings))<<'\n';
        double collected=0; for(const auto& b:bookings) collected+=b.paid;
        cout<<"Total collected: Rs "<<Money(collected)<<"\nOutstanding: Rs "<<Money(recursiveRevenue(bookings)-collected)<<'\n';
        int overdue=count_if(bookings.begin(),bookings.end(),isOverdue);
        cout<<"Overdue bookings: "<<overdue<<"\n";
        // Function pointer selects a booking filter for this report.
        bool (*filter)(const Booking&) = isOverdue;
        cout<<"Overdue report entries:\n";
        bool any=false; for(const auto& b:bookings) if(filter(b)){cout<<"  Booking "<<b.id<<'\n';any=true;}
        if(!any) cout<<"  None\n";
        // 2-D array: compact monthly booking summary (months x {bookings,revenue}).
        double monthly[12][2]={};
        for(const auto& b:bookings) { int m=stoi(b.startDate.substr(5,2))-1; if(m>=0&&m<12){monthly[m][0]++;monthly[m][1]+=b.baseCharge;} }
        cout<<"Monthly summary (month: bookings, base revenue):\n";
        for(int i=0;i<12;i++) if(monthly[i][0]) cout<<i+1<<": "<<monthly[i][0]<<", Rs "<<monthly[i][1]<<'\n';
        // STL algorithms and iterator use.
        vector<double> rates; for(const auto& p:equipment) rates.push_back(p->rate());
        if(!rates.empty()) cout<<"Highest daily rate: Rs "<<*max_element(rates.begin(),rates.end())<<'\n';
        cout<<"Completed/returned bookings: "<<count_if(bookings.begin(),bookings.end(),[](const Booking& b){return b.status=="Returned";})<<'\n';
        // Pointer arithmetic and dynamic allocation for a variable-size snapshot.
        size_t n=equipment.size(); Equipment** snapshot = new Equipment*[n ? n : 1];
        for(size_t i=0;i<n;i++) snapshot[i]=equipment[i].get();
        for(Equipment** p=snapshot; p<snapshot+n; ++p) { (void)*p; }
        delete[] snapshot;
    }
    void sortEquipment() {
        sort(equipment.begin(),equipment.end(),byRate);
        cout<<"Equipment sorted by daily rental rate:\n"; listEquipment();
    }
    void demonstrateContainers() {
        set<string> statuses; map<string,int> statusCount; queue<int> q; stack<int> st;
        list<int> ids;
        for(const auto& b:bookings){statuses.insert(b.status);statusCount[b.status]++;q.push(b.id);st.push(b.id);ids.push_back(b.id);}
        cout<<"Unique statuses (set): "; for(const auto& s:statuses) cout<<s<<' '; cout<<"\n";
        cout<<"Status counts (map): "; for(const auto& p:statusCount) cout<<p.first<<'='<<p.second<<' '; cout<<"\n";
        if(!q.empty()){cout<<"Oldest queued booking ID: "<<q.front()<<"\n"; q.pop();}
        if(!st.empty()) cout<<"Most recent booking ID (stack): "<<st.top()<<"\n";
        cout<<"Booking IDs (list/iterator): "; for(auto it=ids.begin();it!=ids.end();++it) cout<<*it<<' '; cout<<"\n";
        // Function template and class template are used by the generic utility below.
        if(!bookings.empty()) cout<<"Largest booking ID: "<<typeLabel(genericMax(bookings.front().id,bookings.back().id))<<"\n";
        Box<double> sampleRate(equipment.empty()?0.0:equipment.front()->rate());
        cout<<"Template Box sample daily rate: Rs "<<sampleRate.get()<<"\n";
    }
    template<typename T> static T genericMax(T a,T b) { return a>b?a:b; }
    template<typename T> class Box {
        T value;
    public: explicit Box(T v):value(v){} T get() const{return value;}
    };
    void modifyBooking() {
        int id=readInt("Booking ID: "); auto b=findBooking(id);
        if(!b || b->status!="Booked") throw runtime_error("Only an active booking can be modified.");
        string s=readLine("New start date YYYY-MM-DD: "), e=readLine("New end date YYYY-MM-DD: ");
        if(!validDate(s)||!validDate(e)||e<s||overlaps(b->equipmentId,s,e,id)) throw invalid_argument("Invalid or overlapping date range.");
        b->startDate=s;b->endDate=e;
        tm a={},z={}; a.tm_year=stoi(s.substr(0,4))-1900;a.tm_mon=stoi(s.substr(5,2))-1;a.tm_mday=stoi(s.substr(8,2));
        z.tm_year=stoi(e.substr(0,4))-1900;z.tm_mon=stoi(e.substr(5,2))-1;z.tm_mday=stoi(e.substr(8,2));
        b->durationDays=int(difftime(mktime(&z),mktime(&a))/(60*60*24))+1;
        auto eq=findEquipment(b->equipmentId); b->baseCharge=b->durationDays*eq->rate(); saveAll(); cout<<"Booking updated.\n";
    }
    void deleteFarmer() {
        int id=readInt("Farmer ID to delete: ");
        if(!findFarmer(id)) throw runtime_error("Farmer not found.");
        for(const auto& b:bookings) if(b.farmerId==id && isActive(b)) throw runtime_error("Cannot delete farmer with active bookings.");
        farmers.erase(remove_if(farmers.begin(),farmers.end(),[&](const Farmer& f){return f.id==id;}),farmers.end());
        farmerIds.erase(id); saveAll(); cout<<"Farmer deleted.\n";
    }
    void deleteEquipment() {
        int id=readInt("Equipment ID to delete: ");
        if(!findEquipment(id)) throw runtime_error("Equipment not found.");
        for(const auto& b:bookings) if(b.equipmentId==id && isActive(b)) throw runtime_error("Cannot delete equipment with active bookings.");
        equipment.erase(remove_if(equipment.begin(),equipment.end(),[&](const unique_ptr<Equipment>& p){return p->getId()==id;}),equipment.end());
        equipmentIds.erase(id); saveAll(); cout<<"Equipment deleted.\n";
    }
public:
    RentalSystem() { loadAll(); }
    ~RentalSystem() { try { saveAll(); } catch(...) {} }
    RentalSystem(const RentalSystem&)=delete;
    RentalSystem& operator=(const RentalSystem&)=delete;
    void run() {
        while(true) {
            cout<<"\n========== AGRICULTURAL EQUIPMENT RENTAL SYSTEM ==========\n"
                <<"1. Add equipment\n2. View equipment\n3. Modify equipment\n4. Delete equipment\n"
                <<"5. Register farmer\n6. View/search farmers\n7. Modify farmer\n8. Delete farmer\n"
                <<"9. Create rental booking\n10. View bookings\n11. Search booking\n12. Modify booking dates\n"
                <<"13. Return inspection / close booking\n14. Record payment\n15. Schedule maintenance\n"
                <<"16. View maintenance\n17. Reports\n18. Sort equipment by rate\n19. STL/container summary\n"
                <<"0. Save and exit\nChoice: ";
            string choice; getline(cin,choice);
            try {
                if(choice=="0"){saveAll();cout<<"Data saved. Goodbye.\n";break;}
                else if(choice=="1") addEquipment();
                else if(choice=="2") listEquipment();
                else if(choice=="3") updateEquipment();
                else if(choice=="4") deleteEquipment();
                else if(choice=="5") addFarmer();
                else if(choice=="6") { listFarmers(); }
                else if(choice=="7") updateFarmer();
                else if(choice=="8") deleteFarmer();
                else if(choice=="9") createBooking();
                else if(choice=="10") listBookings();
                else if(choice=="11") searchBooking();
                else if(choice=="12") modifyBooking();
                else if(choice=="13") returnEquipment();
                else if(choice=="14") recordPayment();
                else if(choice=="15") addMaintenance();
                else if(choice=="16") showMaintenance();
                else if(choice=="17") reports();
                else if(choice=="18") sortEquipment();
                else if(choice=="19") demonstrateContainers();
                else throw invalid_argument("Invalid menu option. Choose 0-19.");
            } catch(const invalid_argument& ex) {
                cerr<<"Input error: "<<ex.what()<<"\n";
            } catch(const exception& ex) {
                cerr<<"Operation error: "<<ex.what()<<"\n";
                try { throw; } catch(const exception& nested) { cerr<<"Handled and rethrown context: "<<nested.what()<<"\n"; }
            }
        }
    }
};
int RentalSystem::nextEquipmentId=1;
int RentalSystem::nextFarmerId=1;
int RentalSystem::nextBookingId=1;
int RentalSystem::nextMaintenanceId=1;

int main() {
    try {
        RentalSystem app;
        app.run();
    } catch(const exception& e) {
        cerr<<"Fatal startup error: "<<e.what()<<'\n';
        return 1;
    }
    return 0;
}
