#include <bits/stdc++.h>
using namespace std;
class GrievanceException
: public runtime_error {
public:
    explicit GrievanceException(const string& m) : runtime_error(m) {}
};
class ValidationException
: public GrievanceException {
public:
    explicit ValidationException(const string& m) : GrievanceException(m) {}
};
class DuplicateException
: public GrievanceException {
public:
    explicit DuplicateException(const string& m) : GrievanceException(m) {}
};
class NotFoundException
: public GrievanceException {
public:
    explicit NotFoundException(const string& m) : GrievanceException(m) {}
};
class TransitionException
: public GrievanceException {
public:
    explicit TransitionException(const string& m) : GrievanceException(m) {}
};
class FileException
: public GrievanceException {
public:
    explicit FileException(const string& m) : GrievanceException(m) {}
};
struct InputEnded {};
const int NUM_CATEGORIES = 8;
const char* const CATEGORIES[NUM_CATEGORIES] = {
    "Roads", "Water Supply", "Drainage", "Sanitation",
    "Streetlights", "Waste Collection", "Public Facilities", "Other"};

enum class Status { Submitted = 0, Acknowledged, Assigned, InProgress, Resolved, Reopened, Closed };
const int NUM_STATUS = 7;
const char* const STATUS_NAMES[NUM_STATUS] = {
    "Submitted", "Acknowledged", "Assigned", "In Progress", "Resolved", "Reopened", "Closed"};
const char* const STATUS_SHORT[NUM_STATUS] = {"Sub", "Ack", "Asg", "InP", "Res", "Reo", "Clo"};

const char* const PRIORITY_NAMES[3] = {"Low", "Medium", "High"};
const int SLA_DAYS[4] = {0, 15, 7, 3};
const int TRANSITIONS[NUM_STATUS][NUM_STATUS] = {
    {0, 1, 0, 0, 0, 0, 0},
    {0, 0, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0},
    {0, 0, 0, 0, 0, 1, 1},
    {0, 0, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0}};

const string F_CITIZENS = "citizens.txt";
const string F_DEPTS = "departments.txt";
const string F_ASSIGN = "assignments.txt";
const string F_HISTORY = "history.txt";
const string F_GRIEV = "grievances.dat";    // binary
const string F_FEEDBACK = "feedback.dat";   // binary

inline const char* statusName(Status s) { return STATUS_NAMES[static_cast<int>(s)]; }
inline const char* priorityName(int p) { return (p >= 1 && p <= 3) ? PRIORITY_NAMES[p - 1] : "?"; }
inline bool isBlank(const string& s) {
    for (unsigned char c : s)
        if (!isspace(c)) return false;
    return true;
}

void trim(string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) { s.clear(); return; }
    size_t e = s.find_last_not_of(" \t\r\n");
    s = s.substr(b, e - b + 1);
}

string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return s;
}
string toUpper(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}
string sanitize(string s) {   // keeps text files parseable: '|' and control chars removed
    for (char& c : s) {
        if (c == '|') c = '/';
        else if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    }
    trim(s);
    return s;
}
bool allDigits(const string& s) {
    return !s.empty() && all_of(s.begin(), s.end(), [](unsigned char c) { return isdigit(c) != 0; });
}
string pad(const string& s, size_t w) {
    return s.size() >= w ? s.substr(0, w) : s + string(w - s.size(), ' ');
}
string zeroPad(int v, int w) {
    ostringstream o;
    o << setfill('0') << setw(w) << v;
    return o.str();
}
vector<string> splitFields(const string& line, char delim = '|') {
    vector<string> out;
    string cur;
    for (char c : line) {
        if (c == delim) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
template <typename T>
T maxOf(T a, T b) { return a > b ? a : b; }

template <typename T>
T cumulativeSum(const vector<T>& v, size_t idx = 0) {
    if (idx >= v.size()) return T();
    return v[idx] + cumulativeSum(v, idx + 1);
}

template <typename T>
string toStr(const T& v) {
    ostringstream o;
    o << v;
    return o.str();
}
template <>   // specialization for bool
string toStr<bool>(const bool& v) { return v ? "Yes" : "No"; }

// ---- console output helpers (overloading + default arguments) ----
void printLine(char ch = '-', int n = 78) { cout << string(n, ch) << '\n'; }
void printHeader(const string& title, char ch = '=') {
    cout << '\n';
    printLine(ch);
    cout << "  " << title << '\n';
    printLine(ch);
}
void field(const string& label, const string& value) { cout << ' ' << pad(label, 14) << ": " << value << '\n'; }
void field(const string& label, int value) { field(label, to_string(value)); }
struct Date {
    int day, month, year;

    Date() : day(1), month(1), year(1970) {}
    Date(int d, int m, int y) : day(d), month(m), year(y) {}

    static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
    static int daysInMonth(int m, int y) {
        static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return (m == 2 && isLeap(y)) ? 29 : dm[m - 1];
    }
    static bool isValid(int d, int m, int y) {
        if (y < 1900 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
        return d <= daysInMonth(m, y);
    }
    long serial() const {   // days since 1970-01-01
        int yy = year - (month <= 2 ? 1 : 0);
        long era = (yy >= 0 ? yy : yy - 399) / 400;
        long yoe = yy - era * 400;
        long doy = (153L * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
        long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + doe - 719468;
    }
    static Date today() {
        time_t t = time(nullptr);
        tm* lt = localtime(&t);
        return Date(lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900);
    }
    static Date parse(string s) {
        trim(s);
        for (char& c : s)
            if (c == '/') c = '-';
        vector<string> parts = splitFields(s, '-');
        if (parts.size() != 3) throw ValidationException("Invalid date '" + s + "'. Use DD-MM-YYYY.");
        for (const string& p : parts)
            if (!allDigits(p) || p.size() > 4) throw ValidationException("Invalid date '" + s + "'. Use DD-MM-YYYY.");
        int d = stoi(parts[0]), m = stoi(parts[1]), y = stoi(parts[2]);
        if (!isValid(d, m, y)) throw ValidationException("Invalid date '" + s + "' (not a real calendar date).");
        return Date(d, m, y);
    }
    string str() const { return zeroPad(day, 2) + "-" + zeroPad(month, 2) + "-" + zeroPad(year, 4); }
    int operator-(const Date& o) const { return static_cast<int>(serial() - o.serial()); }
    bool operator<(const Date& o) const { return serial() < o.serial(); }
    bool operator>(const Date& o) const { return serial() > o.serial(); }
    bool operator==(const Date& o) const { return serial() == o.serial(); }
    friend ostream& operator<<(ostream& os, const Date& d) { return os << d.str(); }
};
int daysBetween(const Date& from, const Date& to) { return to - from; }
int daysBetween(const Date& from) { return Date::today() - from; }
void validateId(const string& id, const string& label) {
    if (isBlank(id)) throw ValidationException(label + " ID cannot be blank.");
    if (id.size() > 15) throw ValidationException(label + " ID is too long (max 15 characters).");
    for (unsigned char c : id)
        if (!isalnum(c) && c != '-')
            throw ValidationException(label + " ID may contain only letters, digits and '-'.");
}
bool validPhone(const string& p) { return allDigits(p) && p.size() == 10; }

bool validPersonName(const string& n) {
    if (isBlank(n)) return false;
    bool hasAlpha = false;
    for (unsigned char c : n) {
        if (isalpha(c)) hasAlpha = true;
        else if (!isspace(c) && c != '.' && c != '\'' && c != '-') return false;
    }
    return hasAlpha;
}

int categoryIndex(const string& c) {
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        if (c == CATEGORIES[i]) return i;
    return -1;
}

string normalizeCategory(string in, bool allowGeneral) {
    trim(in);
    if (in.empty()) throw ValidationException("Category cannot be blank.");
    if (allDigits(in)) {
        if (in.size() > 3) throw ValidationException("Invalid category number '" + in + "'.");
        int n = stoi(in);
        if (n >= 1 && n <= NUM_CATEGORIES) return CATEGORIES[n - 1];
        if (allowGeneral && n == NUM_CATEGORIES + 1) return "General";
        throw ValidationException("Invalid category number '" + in + "'.");
    }
    string low = toLower(in);
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        if (toLower(CATEGORIES[i]) == low) return CATEGORIES[i];
    if (allowGeneral && low == "general") return "General";
    throw ValidationException("Invalid category '" + in + "'.");
}
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw InputEnded();
    trim(s);
    return s;
}
string readRequired(const string& prompt, const string& fieldName) {
    string s = readLine(prompt);
    if (isBlank(s)) throw ValidationException(fieldName + " cannot be blank.");
    return sanitize(s);
}
string readOptional(const string& prompt) { return sanitize(readLine(prompt)); }

int readInt(const string& prompt, int lo, int hi, const string& label = "Value") {
    string s = readLine(prompt);
    if (s.empty()) throw ValidationException(label + " cannot be empty.");
    size_t pos = 0;
    int v = 0;
    try {
        v = stoi(s, &pos);
    } catch (const exception&) {
        throw ValidationException(label + " '" + s + "' is not a valid number.");
    }
    if (pos != s.size()) throw ValidationException(label + " '" + s + "' is not a valid number.");
    if (v < lo || v > hi)
        throw ValidationException(label + " must be between " + to_string(lo) + " and " + to_string(hi) + ".");
    return v;
}
string readId(const string& prompt, const string& label) {
    string s = readLine(prompt);
    validateId(s, label);
    return toUpper(s);
}
bool readYesNo(const string& prompt) {
    string s = toLower(readLine(prompt));
    if (s == "y" || s == "yes") return true;
    if (s == "n" || s == "no") return false;
    throw ValidationException("Please answer Y or N.");
}
Date readDate(const string& prompt) {
    string s = readLine(prompt);
    if (s.empty()) return Date::today();
    return Date::parse(s);
}
string promptCategory(bool allowGeneral) {
    cout << "Categories:\n";
    for (int i = 0; i < NUM_CATEGORIES; ++i) cout << "  " << (i + 1) << ". " << CATEGORIES[i] << '\n';
    if (allowGeneral) cout << "  " << (NUM_CATEGORIES + 1) << ". General (handles every category)\n";
    while (true) {   // re-prompts until a valid category is entered
        string in = readLine("Category (number or name, 0 to cancel): ");
        if (in == "0") throw ValidationException("Operation cancelled.");
        try {
            return normalizeCategory(in, allowGeneral);
        } catch (const ValidationException& e) {
            cout << "[Error] " << e.what() << " Please enter a valid category.\n";
        }
    }
}
struct StatusEntry {
    Date date;
    Status status;
    string remarks;
    string actor;
};

struct AssignmentRecord {
    string grievanceId;
    string deptId;
    string staff;
    Date date;
    string reason;
};
class FileStore;
class Record
{
public:
    virtual ~Record() {}
    virtual string key() const = 0;
    virtual string summary() const = 0;
    virtual void display() const = 0;
    virtual string typeName() const { return "Record"; }
};
class Person
: public Record {
protected:
    string name, contact;
public:
    Person() {}
    Person(const string& n, const string& c) : name(n), contact(c) {}
    virtual ~Person() {}
    const string& getName() const { return name; }
    const string& getContact() const { return contact; }
    string typeName() const override { return "Person"; }
};

class Citizen
: public Person {
private:
    string id, address;
    Date regDate;
    static int totalCitizens;
    friend class FileStore;
public:
    Citizen() : Person(), id(), address(), regDate() { ++totalCitizens; }
    Citizen(const string& id, const string& name, const string& address, const string& contact, const Date& regDate)
        : Person(name, contact), id(id), address(address), regDate(regDate) { ++totalCitizens; }
    Citizen(const Citizen& o) : Person(o), id(o.id), address(o.address), regDate(o.regDate) { ++totalCitizens; }
    ~Citizen() override { --totalCitizens; }

    static int count() { return totalCitizens; }
    const string& getId() const { return id; }
    const string& getAddress() const { return address; }
    const Date& getRegDate() const { return regDate; }

    Citizen& setName(const string& name) { this->name = name; return *this; }
    Citizen& setAddress(const string& address) { this->address = address; return *this; }
    Citizen& setContact(const string& contact) { this->contact = contact; return *this; }

    string key() const override { return id; }
    string typeName() const override { return "Citizen"; }
    string summary() const override {
        return pad(id, 10) + pad(name, 22) + pad(contact, 13) + pad(regDate.str(), 12) + address;
    }
    void display() const override {
        field("Citizen ID", id);
        field("Name", name);
        field("Address", address);
        field("Contact", contact);
        field("Registered on", regDate.str());
    }
    bool operator==(const Citizen& o) const { return id == o.id; }
};
int Citizen::totalCitizens = 0;

class Department
: public Record {
private:
    string id, name, category, contact, staff;
    bool active;
    friend class FileStore;
public:
    Department() : id(), name(), category(), contact(), staff(), active(true) {}
    Department(const string& id, const string& name, const string& category, const string& contact,
               const string& staff, bool active = true)
        : id(id), name(name), category(category), contact(contact), staff(staff), active(active) {}

    const string& getId() const { return id; }
    const string& getName() const { return name; }
    const string& getCategory() const { return category; }
    const string& getContact() const { return contact; }
    const string& getStaff() const { return staff; }
    bool isActive() const { return active; }
    void setActive(bool a) { active = a; }
    bool serves(const string& cat) const { return category == "General" || category == cat; }

    string key() const override { return id; }
    string typeName() const override { return "Department"; }
    string summary() const override {
        return pad(id, 8) + pad(name, 24) + pad(category, 19) + pad(active ? "Active" : "Inactive", 10) + staff;
    }
    void display() const override {
        field("Department ID", id);
        field("Name", name);
        field("Service", category);
        field("Contact", contact);
        field("Staff", staff);
        field("Active", toStr(active));
    }
};

class Feedback
: public Record {
private:
    string id, grievanceId, citizenId, comments;
    int rating;
    bool satisfied;
    Date date;
    static int nextSeq;
    friend class FileStore;
public:
    Feedback() : id(), grievanceId(), citizenId(), comments(), rating(0), satisfied(true), date() {}
    Feedback(const string& id, const string& gid, const string& cid, int rating, const string& comments,
             bool satisfied, const Date& date)
        : id(id), grievanceId(gid), citizenId(cid), comments(comments), rating(rating),
          satisfied(satisfied), date(date) {}

    static string nextId() { return "FB" + zeroPad(nextSeq++, 4); }
    static void syncSeq(int used) { if (used >= nextSeq) nextSeq = used + 1; }

    const string& getId() const { return id; }
    const string& getGrievanceId() const { return grievanceId; }
    const string& getCitizenId() const { return citizenId; }
    const string& getComments() const { return comments; }
    int getRating() const { return rating; }
    bool isSatisfied() const { return satisfied; }
    const Date& getDate() const { return date; }

    string key() const override { return id; }
    string typeName() const override { return "Feedback"; }
    string summary() const override {
        return pad(id, 8) + pad(grievanceId, 8) + pad(citizenId, 8) + pad(to_string(rating) + "/5", 6) +
               pad(satisfied ? "Satisfied" : "Unresolved", 12) + pad(date.str(), 12) + comments;
    }
    void display() const override {
        field("Feedback ID", id);
        field("Grievance", grievanceId);
        field("Citizen", citizenId);
        field("Rating", to_string(rating) + " / 5");
        field("Satisfied", toStr(satisfied));
        field("Date", date.str());
        field("Comments", comments.empty() ? "-" : comments);
    }
};
int Feedback::nextSeq = 1;

class Grievance
: public Record {
private:
    string id, reference, citizenId, category, subject, description, location;
    Date submitDate;
    int priority;
    Status status;
    string deptId, staff, resolutionDesc, closureDetails;
    Date resolvedDate, closedDate;
    bool hasResolvedDate;
    int reopenCount;
    vector<StatusEntry> history;

    static int nextSeq;
    static int liveCount;

    friend class FileStore;
    friend ostream& operator<<(ostream& os, const Grievance& g);

    void validateAction(Status next, const Date& when, bool deptRequired) const {
        if (!TRANSITIONS[static_cast<int>(status)][static_cast<int>(next)])
            throw TransitionException(string("Invalid status transition: ") + statusName(status) + " -> " +
                                      statusName(next) + ".");
        if (deptRequired && deptId.empty())
            throw TransitionException(string("Cannot move to '") + statusName(next) +
                                      "': the grievance is not assigned to any department (use the Assign option).");
        validateDate(when);
    }
    void commit(Status next, const Date& when, const string& remarks, const string& actor) {
        status = next;
        history.push_back(StatusEntry{when, next, remarks, actor});
    }

public:
    Grievance()
        : id(), reference(), citizenId(), category(), subject(), description(), location(), submitDate(),
          priority(1), status(Status::Submitted), deptId(), staff(), resolutionDesc(), closureDetails(),
          resolvedDate(), closedDate(), hasResolvedDate(false), reopenCount(0), history() { ++liveCount; }

    Grievance(const string& citizenId, const string& category, const string& subject,
              const string& description, const string& location, const Date& date, int priority)
        : id(), reference(), citizenId(citizenId), category(category), subject(subject),
          description(description), location(location), submitDate(date), priority(priority),
          status(Status::Submitted), deptId(), staff(), resolutionDesc(), closureDetails(),
          resolvedDate(), closedDate(), hasResolvedDate(false), reopenCount(0), history() {
        int seq = nextSeq++;
        this->id = formatId(seq);
        this->reference = "GRV-" + to_string(date.year) + "-" + zeroPad(seq, 4);
        history.push_back(StatusEntry{date, Status::Submitted, "Grievance registered", "Citizen"});
        ++liveCount;
    }

    Grievance(const Grievance& o)
        : Record(o), id(o.id), reference(o.reference), citizenId(o.citizenId), category(o.category),
          subject(o.subject), description(o.description), location(o.location), submitDate(o.submitDate),
          priority(o.priority), status(o.status), deptId(o.deptId), staff(o.staff),
          resolutionDesc(o.resolutionDesc), closureDetails(o.closureDetails), resolvedDate(o.resolvedDate),
          closedDate(o.closedDate), hasResolvedDate(o.hasResolvedDate), reopenCount(o.reopenCount),
          history(o.history) { ++liveCount; }
    Grievance& operator=(const Grievance&) = default;
    ~Grievance() override { --liveCount; }
    static string formatId(int seq) { return "G" + zeroPad(seq, 4); }
    static int numberFromId(const string& gid) {
        return (gid.size() > 1 && allDigits(gid.substr(1))) ? stoi(gid.substr(1)) : 0;
    }
    static void syncSeq(int used) { if (used >= nextSeq) nextSeq = used + 1; }
    static int objectsAlive() { return liveCount; }
    const string& getId() const { return id; }
    const string& getReference() const { return reference; }
    const string& getCitizenId() const { return citizenId; }
    const string& getCategory() const { return category; }
    const string& getSubject() const { return subject; }
    const string& getDescription() const { return description; }
    const string& getLocation() const { return location; }
    const Date& getSubmitDate() const { return submitDate; }
    int getPriority() const { return priority; }
    Status getStatus() const { return status; }
    const string& getDeptId() const { return deptId; }
    const string& getStaff() const { return staff; }
    const string& getResolutionDesc() const { return resolutionDesc; }
    const string& getClosureDetails() const { return closureDetails; }
    bool hasResolution() const { return hasResolvedDate; }
    const Date& getResolvedDate() const { return resolvedDate; }
    int getReopenCount() const { return reopenCount; }
    const vector<StatusEntry>& getHistory() const { return history; }
    bool isPending() const { return status != Status::Resolved && status != Status::Closed; }
    void validateDate(const Date& when) const {
        if (Date::today() < when)
            throw ValidationException("Date " + when.str() + " is in the future.");
        if (!history.empty() && when < history.back().date)
            throw ValidationException("Date " + when.str() + " is earlier than the previous update (" +
                                      history.back().date.str() + ").");
    }
    void changeStatus(Status next, const Date& when, const string& remarks, const string& actor = "Officer") {
        bool deptNeeded = !(next == Status::Acknowledged || next == Status::Reopened);
        validateAction(next, when, deptNeeded);
        commit(next, when, remarks.empty() ? string("Status changed to ") + statusName(next) : remarks, actor);
    }
    void acknowledge(const Date& when, const string& remarks = "Grievance acknowledged") {
        changeStatus(Status::Acknowledged, when, remarks);
    }
    void markAssigned(const string& dept, const string& staffName, const Date& when, const string& remarks) {
        validateAction(Status::Assigned, when, false);
        deptId = dept;
        staff = staffName;
        commit(Status::Assigned, when, remarks, "Officer");
    }
    void startWork(const Date& when, const string& remarks = "Work started") {
        changeStatus(Status::InProgress, when, remarks, staff.empty() ? "Staff" : staff);
    }
    void resolve(const string& desc, const Date& when, const string& remarks = "") {
        if (isBlank(desc)) throw ValidationException("Resolution description cannot be blank.");
        validateAction(Status::Resolved, when, true);
        resolutionDesc = desc;
        resolvedDate = when;
        hasResolvedDate = true;
        commit(Status::Resolved, when, "Resolved: " + desc + (remarks.empty() ? "" : " (remarks: " + remarks + ")"),
               staff.empty() ? "Staff" : staff);
    }
    void close(const string& details, const Date& when) {
        if (isBlank(details)) throw ValidationException("Closure details cannot be blank.");
        validateAction(Status::Closed, when, true);
        if (isBlank(resolutionDesc))
            throw ValidationException("Cannot close a grievance without a resolution description.");
        closureDetails = details;
        closedDate = when;
        commit(Status::Closed, when, "Closed: " + details, "Officer");
    }
    void reopen(const string& reason, const Date& when) {
        if (status != Status::Resolved && status != Status::Closed)
            throw TransitionException(string("Only a Resolved or Closed grievance can be reopened (current status: ") +
                                      statusName(status) + ").");
        if (isBlank(reason)) throw ValidationException("Reason for reopening cannot be blank.");
        validateAction(Status::Reopened, when, false);
        ++reopenCount;
        hasResolvedDate = false;
        resolutionDesc.clear();
        closureDetails.clear();
        commit(Status::Reopened, when, "Reopened: " + reason, "Citizen");
    }
    void reassign(const string& newDept, const string& newStaff, const Date& when, const string& reason) {
        validateDate(when);
        string old = deptId;
        deptId = newDept;
        staff = newStaff;
        history.push_back(StatusEntry{when, status, "Reassigned from " + old + " to " + newDept +
                                                        ". Reason: " + reason, "Officer"});
    }
    void addNote(const string& text, const Date& when) {
        if (deptId.empty())
            throw TransitionException("Actions can be recorded only for assigned grievances; this one is not assigned.");
        if (status != Status::Assigned && status != Status::InProgress && status != Status::Reopened)
            throw TransitionException(string("Cannot record an action while status is '") + statusName(status) + "'.");
        if (isBlank(text)) throw ValidationException("Staff remark cannot be blank.");
        validateDate(when);
        history.push_back(StatusEntry{when, status, text, staff.empty() ? "Staff" : staff});
    }
    string key() const override { return id; }
    string typeName() const override { return "Grievance"; }
    string summary() const override {
        return pad(id, 7) + pad(reference, 14) + pad(citizenId, 8) + pad(category, 18) + pad(priorityName(priority), 9) +
               pad(statusName(status), 13) + pad(submitDate.str(), 12) + subject;
    }
    void display() const override {
        field("Reference", reference + "   (ID: " + id + ")");
        field("Citizen ID", citizenId);
        field("Category", category);
        field("Subject", subject);
        field("Description", description);
        field("Location", location);
        field("Submitted on", submitDate.str());
        field("Priority", priorityName(priority));
        field("Status", statusName(status));
        field("Department", deptId.empty() ? "(not assigned)" : deptId + "  Staff: " + (staff.empty() ? "-" : staff));
        if (!resolutionDesc.empty()) field("Resolution", resolutionDesc);
        if (!closureDetails.empty()) field("Closure", closureDetails);
        field("Reopened", to_string(reopenCount) + " time(s)");
    }
    void displayHistory() const {
        cout << " Status history:\n";
        cout << "   " << pad("Date", 12) << pad("Status", 14) << pad("By", 14) << "Remarks\n";
        for (const StatusEntry& e : history)
            cout << "   " << pad(e.date.str(), 12) << pad(statusName(e.status), 14) << pad(e.actor, 14) << e.remarks << '\n';
        stack<StatusEntry> st;
        for (const StatusEntry& e : history) st.push(e);
        if (!st.empty()) cout << " Latest action   : " << st.top().remarks << " (" << st.top().date << ")\n";
    }

    bool operator==(const Grievance& o) const { return id == o.id; }
    bool operator<(const Grievance& o) const {
        if (priority != o.priority) return priority > o.priority;
        if (!(submitDate == o.submitDate)) return submitDate < o.submitDate;
        return id < o.id;
    }
};
int Grievance::nextSeq = 1;
int Grievance::liveCount = 0;

ostream& operator<<(ostream& os, const Grievance& g) {
    return os << g.reference << " [" << statusName(g.status) << "] " << g.subject;
}
template <typename T>
class Repository
{
private:
    string label;
    vector<T*> items;
public:
    explicit Repository(const string& lbl) : label(lbl) {}
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;
    ~Repository() { clear(); }

    void add(T* p) {
        string k = p->key();
        if (find(k) != nullptr) {
            delete p;
            throw DuplicateException(label + " ID '" + k + "' already exists.");
        }
        items.push_back(p);
    }
    T* find(const string& k) const {
        auto it = find_if(items.begin(), items.end(), [&](const T* x) { return x->key() == k; });
        return it == items.end() ? nullptr : *it;
    }
    T* findBinary(const string& k) {
        sort(items.begin(), items.end(), [](const T* a, const T* b) { return a->key() < b->key(); });
        size_t lo = 0, hi = items.size();
        while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            const string mk = items[mid]->key();
            if (mk == k) return items[mid];
            if (mk < k) lo = mid + 1;
            else hi = mid;
        }
        return nullptr;
    }
    vector<T*>& all() { return items; }
    const vector<T*>& all() const { return items; }
    size_t size() const { return items.size(); }
    void clear() {
        for (T* p : items) delete p;
        items.clear();
    }
};
class GrievanceSystem
{
public:
    Repository<Citizen> citizens;
    Repository<Department> departments;
    Repository<Grievance> grievances;
    Repository<Feedback> feedbacks;
    vector<AssignmentRecord> assignments;
    list<string> activityLog;

    GrievanceSystem()
        : citizens("Citizen"), departments("Department"), grievances("Grievance"), feedbacks("Feedback") {}

    void log(const string& msg) {
        activityLog.push_back(Date::today().str() + "  " + msg);
        if (activityLog.size() > 25) activityLog.pop_front();
    }
    Citizen& getCitizen(const string& id) {
        Citizen* c = citizens.find(toUpper(id));
        if (!c) throw NotFoundException("Citizen ID '" + id + "' does not exist. Register the citizen first.");
        return *c;
    }
    Department& getDepartment(const string& id) {
        Department* d = departments.find(toUpper(id));
        if (!d) throw NotFoundException("Department ID '" + id + "' does not exist.");
        return *d;
    }
    Grievance& getGrievance(const string& ref) {
        string r = toUpper(ref);
        for (Grievance* g : grievances.all())
            if (g->getId() == r || toUpper(g->getReference()) == r) return *g;
        throw NotFoundException("Grievance '" + ref + "' was not found.");
    }
    Citizen& registerCitizen(const string& id, const string& name, const string& address,
                             const string& contact, const Date& regDate) {
        validateId(id, "Citizen");
        if (!validPersonName(name)) throw ValidationException("Invalid citizen name (letters, spaces, . ' - only).");
        if (isBlank(address)) throw ValidationException("Address cannot be blank.");
        if (!validPhone(contact)) throw ValidationException("Contact number must be exactly 10 digits.");
        if (Date::today() < regDate) throw ValidationException("Registration date cannot be in the future.");
        Citizen* c = new Citizen(toUpper(id), name, address, contact, regDate);
        citizens.add(c);
        log("Citizen registered: " + c->getId());
        return *c;
    }
    void modifyCitizen(const string& id, const string& name, const string& address, const string& contact) {
        Citizen& c = getCitizen(id);
        if (!name.empty() && !validPersonName(name)) throw ValidationException("Invalid citizen name.");
        if (!contact.empty() && !validPhone(contact)) throw ValidationException("Contact number must be exactly 10 digits.");
        if (!name.empty()) c.setName(name);
        if (!address.empty()) c.setAddress(address);
        if (!contact.empty()) c.setContact(contact);
        log("Citizen modified: " + c.getId());
    }
    Department& registerDepartment(const string& id, const string& name, const string& category,
                                   const string& contact, const string& staff) {
        validateId(id, "Department");
        if (isBlank(name)) throw ValidationException("Department name cannot be blank.");
        string cat = normalizeCategory(category, true);
        if (isBlank(contact)) throw ValidationException("Department contact details cannot be blank.");
        Department* d = new Department(toUpper(id), name, cat, contact, isBlank(staff) ? "Duty Officer" : staff, true);
        departments.add(d);
        log("Department registered: " + d->getId());
        return *d;
    }
    Grievance& registerGrievance(const string& citizenId, const string& category, const string& subject,
                                 const string& description, const string& location, const Date& date, int priority) {
        getCitizen(citizenId);
        string cat = normalizeCategory(category, false);
        if (isBlank(subject)) throw ValidationException("Subject cannot be blank.");
        if (isBlank(description)) throw ValidationException("Description cannot be blank.");
        if (isBlank(location)) throw ValidationException("Location cannot be blank.");
        if (priority < 1 || priority > 3) throw ValidationException("Priority must be 1 (Low), 2 (Medium) or 3 (High).");
        if (Date::today() < date) throw ValidationException("Submission date cannot be in the future.");
        Grievance* g = new Grievance(toUpper(citizenId), cat, subject, description, location, date, priority);
        grievances.add(g);
        log("Grievance registered: " + g->getReference());
        return *g;
    }
    void assignGrievance(const string& ref, const string& deptId, const string& staffName, const Date& when,
                         const string& reason, bool reassign) {
        Grievance& g = getGrievance(ref);
        Department& d = getDepartment(deptId);
        if (!d.isActive())
            throw ValidationException("Department '" + d.getId() + "' is inactive and cannot receive grievances.");
        if (!d.serves(g.getCategory()))
            throw ValidationException("Department '" + d.getId() + "' handles '" + d.getCategory() +
                                      "' only; it is unsuitable for a '" + g.getCategory() + "' grievance.");
        Status st = g.getStatus();
        string who = isBlank(staffName) ? d.getStaff() : staffName;

        if (reassign) {
            if (st != Status::Assigned && st != Status::InProgress)
                throw TransitionException("Only Assigned or In Progress grievances can be reassigned. Use 'Assign' instead.");
            if (isBlank(reason)) throw ValidationException("A reason is required for reassignment.");
            if (g.getDeptId() == d.getId() && g.getStaff() == who)
                throw ValidationException("The grievance is already assigned to this department and staff.");
        } else {
            if (st == Status::Assigned || st == Status::InProgress)
                throw TransitionException("The grievance is already assigned. Use 'Reassign' and give a reason.");
            if (st == Status::Resolved || st == Status::Closed)
                throw TransitionException("A Resolved/Closed grievance cannot be assigned; reopen it first.");
        }
        g.validateDate(when);

        Grievance backup(g);
        try {
            if (reassign) {
                g.reassign(d.getId(), who, when, reason);
            } else {
                if (st == Status::Submitted) g.acknowledge(when, "Auto-acknowledged at assignment");
                g.markAssigned(d.getId(), who, when, "Assigned to " + d.getName() + " (" + who + ")");
            }
        } catch (...) {
            g = backup;
            throw;
        }
        assignments.push_back(AssignmentRecord{g.getId(), d.getId(), who, when,
                                               reason.empty() ? string("Initial assignment") : reason});
        log("Assigned " + g.getReference() + " to " + d.getId());
    }
    void updateStatus(const string& ref, Status target, const Date& when, const string& remarks, const string& text) {
        Grievance& g = getGrievance(ref);
        switch (target) {
            case Status::Resolved: g.resolve(text, when, remarks); break;
            case Status::Closed: g.close(text, when); break;
            case Status::Reopened: g.reopen(text, when); break;
            default: g.changeStatus(target, when, remarks); break;
        }
        log(g.getReference() + " -> " + statusName(g.getStatus()));
    }
    Feedback& addFeedback(const string& ref, int rating, const string& comments, bool satisfied, const Date& when) {
        Grievance& g = getGrievance(ref);
        if (g.isPending())
            throw TransitionException(string("Feedback is accepted only after resolution (current status: ") +
                                      statusName(g.getStatus()) + ").");
        if (rating < 1 || rating > 5) throw ValidationException("Rating must be between 1 and 5.");
        g.validateDate(when);
        Feedback* f = new Feedback(Feedback::nextId(), g.getId(), g.getCitizenId(), rating, comments, satisfied, when);
        feedbacks.add(f);
        if (!satisfied) {   // feedback says the issue remains -> reopen
            g.reopen("Citizen feedback: issue still unresolved" + (comments.empty() ? string() : " - " + comments), when);
            log("Grievance reopened via feedback: " + g.getReference());
        }
        log("Feedback recorded for " + g.getReference());
        return *f;
    }
};
class FileStore
{
private:
    static void wInt(ostream& o, int32_t v) { o.write(reinterpret_cast<const char*>(&v), sizeof v); }
    static int32_t rInt(istream& in) {
        int32_t v = 0;
        in.read(reinterpret_cast<char*>(&v), sizeof v);
        if (!in) throw FileException("Unexpected end of binary file.");
        return v;
    }
    static void wStr(ostream& o, const string& s) {
        wInt(o, static_cast<int32_t>(s.size()));
        o.write(s.data(), static_cast<streamsize>(s.size()));
    }
    static string rStr(istream& in) {
        int32_t n = rInt(in);
        if (n < 0 || n > 1000000) throw FileException("Corrupt string length in binary file.");
        string s(static_cast<size_t>(n), '\0');
        if (n > 0) in.read(&s[0], n);
        if (!in) throw FileException("Unexpected end of binary file.");
        return s;
    }
    static void wDate(ostream& o, const Date& d) { wInt(o, d.day); wInt(o, d.month); wInt(o, d.year); }
    static Date rDate(istream& in) {
        int d = rInt(in), m = rInt(in), y = rInt(in);
        if (!Date::isValid(d, m, y)) throw FileException("Corrupt date in binary file.");
        return Date(d, m, y);
    }
    static int toInt(const string& s, const string& ctx) {
        try { return stoi(s); }
        catch (const exception&) { throw FileException("Bad number '" + s + "' in " + ctx); }
    }
    static void checkMagic(istream& in, const string& magic, const string& fn) {
        char m[4] = {0, 0, 0, 0};
        in.read(m, 4);
        if (!in || string(m, 4) != magic) throw FileException(fn + " is not a valid data file.");
    }
    static bool openText(const string& fn, ifstream& in) {
        in.open(fn);
        if (!in) {
            cout << "[Info] '" << fn << "' not found - starting with no records from it.\n";
            return false;
        }
        return true;
    }
    static bool nextLine(ifstream& in, string& line) {
        while (getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!isBlank(line)) return true;
        }
        return false;
    }
    static void saveCitizens(const GrievanceSystem& s) {
        ofstream out(F_CITIZENS);
        if (!out) throw FileException("Cannot open '" + F_CITIZENS + "' for writing.");
        for (const Citizen* c : s.citizens.all())
            out << c->id << '|' << sanitize(c->name) << '|' << sanitize(c->address) << '|' << sanitize(c->contact) << '|' << c->regDate.str() << '\n';
        if (!out) throw FileException("Write failed for '" + F_CITIZENS + "'.");
    }
    static void saveDepartments(const GrievanceSystem& s) {
        ofstream out(F_DEPTS);
        if (!out) throw FileException("Cannot open '" + F_DEPTS + "' for writing.");
        for (const Department* d : s.departments.all())
            out << d->id << '|' << sanitize(d->name) << '|' << d->category << '|' << sanitize(d->contact) << '|' << sanitize(d->staff) << '|'
                << (d->active ? 1 : 0) << '\n';
        if (!out) throw FileException("Write failed for '" + F_DEPTS + "'.");
    }
    static void saveAssignments(const GrievanceSystem& s) {
        ofstream out(F_ASSIGN);
        if (!out) throw FileException("Cannot open '" + F_ASSIGN + "' for writing.");
        for (const AssignmentRecord& a : s.assignments)
            out << a.grievanceId << '|' << a.deptId << '|' << sanitize(a.staff) << '|' << a.date.str() << '|' << sanitize(a.reason) << '\n';
        if (!out) throw FileException("Write failed for '" + F_ASSIGN + "'.");
    }
    static void saveHistory(const GrievanceSystem& s) {
        ofstream out(F_HISTORY);
        if (!out) throw FileException("Cannot open '" + F_HISTORY + "' for writing.");
        for (const Grievance* g : s.grievances.all())
            for (const StatusEntry& e : g->history)
                out << g->id << '|' << e.date.str() << '|' << static_cast<int>(e.status) << '|' << sanitize(e.actor) << '|'
                    << sanitize(e.remarks) << '\n';
        if (!out) throw FileException("Write failed for '" + F_HISTORY + "'.");
    }
    static void saveGrievancesBinary(const GrievanceSystem& s) {
        ofstream out(F_GRIEV, ios::binary);
        if (!out) throw FileException("Cannot open '" + F_GRIEV + "' for writing.");
        out.write("GRV1", 4);
        wInt(out, static_cast<int32_t>(s.grievances.size()));
        for (const Grievance* g : s.grievances.all()) {
            wStr(out, g->id); wStr(out, g->reference); wStr(out, g->citizenId); wStr(out, g->category);
            wStr(out, g->subject); wStr(out, g->description); wStr(out, g->location);
            wDate(out, g->submitDate);
            wInt(out, g->priority); wInt(out, static_cast<int>(g->status));
            wStr(out, g->deptId); wStr(out, g->staff);
            wStr(out, g->resolutionDesc); wInt(out, g->hasResolvedDate ? 1 : 0); wDate(out, g->resolvedDate);
            wStr(out, g->closureDetails); wDate(out, g->closedDate);
            wInt(out, g->reopenCount);
        }
        if (!out) throw FileException("Write failed for '" + F_GRIEV + "'.");
    }
    static void saveFeedbackBinary(const GrievanceSystem& s) {
        ofstream out(F_FEEDBACK, ios::binary);
        if (!out) throw FileException("Cannot open '" + F_FEEDBACK + "' for writing.");
        out.write("FDB1", 4);
        wInt(out, static_cast<int32_t>(s.feedbacks.size()));
        for (const Feedback* f : s.feedbacks.all()) {
            wStr(out, f->id); wStr(out, f->grievanceId); wStr(out, f->citizenId);
            wInt(out, f->rating); wStr(out, f->comments); wInt(out, f->satisfied ? 1 : 0); wDate(out, f->date);
        }
        if (!out) throw FileException("Write failed for '" + F_FEEDBACK + "'.");
    }
    static void loadCitizens(GrievanceSystem& s) {
        ifstream in;
        if (!openText(F_CITIZENS, in)) return;
        string line;
        int ln = 0;
        while (nextLine(in, line)) {
            ++ln;
            vector<string> f = splitFields(line);
            if (f.size() != 5) throw FileException(F_CITIZENS + ": malformed record (record " + to_string(ln) + ")");
            s.citizens.add(new Citizen(f[0], f[1], f[2], f[3], Date::parse(f[4])));
        }
    }
    static void loadDepartments(GrievanceSystem& s) {
        ifstream in;
        if (!openText(F_DEPTS, in)) return;
        string line;
        int ln = 0;
        while (nextLine(in, line)) {
            ++ln;
            vector<string> f = splitFields(line);
            if (f.size() != 6) throw FileException(F_DEPTS + ": malformed record (record " + to_string(ln) + ")");
            s.departments.add(new Department(f[0], f[1], f[2], f[3], f[4], f[5] == "1"));
        }
    }
    static void loadGrievancesBinary(GrievanceSystem& s) {
        ifstream in(F_GRIEV, ios::binary);
        if (!in) {
            cout << "[Info] '" << F_GRIEV << "' not found - starting with no grievances.\n";
            return;
        }
        checkMagic(in, "GRV1", F_GRIEV);
        int n = rInt(in);
        if (n < 0) throw FileException(F_GRIEV + ": negative record count.");
        int maxSeq = 0;
        for (int i = 0; i < n; ++i) {
            unique_ptr<Grievance> g(new Grievance());
            g->id = rStr(in); g->reference = rStr(in); g->citizenId = rStr(in); g->category = rStr(in);
            g->subject = rStr(in); g->description = rStr(in); g->location = rStr(in);
            g->submitDate = rDate(in);
            g->priority = rInt(in);
            int st = rInt(in);
            if (st < 0 || st >= NUM_STATUS || g->priority < 1 || g->priority > 3)
                throw FileException(F_GRIEV + ": corrupt status/priority value.");
            g->status = static_cast<Status>(st);
            g->deptId = rStr(in); g->staff = rStr(in);
            g->resolutionDesc = rStr(in); g->hasResolvedDate = rInt(in) == 1; g->resolvedDate = rDate(in);
            g->closureDetails = rStr(in); g->closedDate = rDate(in);
            g->reopenCount = rInt(in);
            maxSeq = maxOf(maxSeq, Grievance::numberFromId(g->id));
            s.grievances.add(g.release());
        }
        Grievance::syncSeq(maxSeq);
    }
    static void loadHistory(GrievanceSystem& s) {
        ifstream in;
        if (!openText(F_HISTORY, in)) return;
        string line;
        int ln = 0;
        while (nextLine(in, line)) {
            ++ln;
            vector<string> f = splitFields(line);
            if (f.size() < 5) throw FileException(F_HISTORY + ": malformed record (record " + to_string(ln) + ")");
            for (size_t k = 5; k < f.size(); ++k) f[4] += "|" + f[k];   // tolerate stray '|' inside remarks
            Grievance* g = s.grievances.find(f[0]);
            if (!g) continue;   // orphan entry - ignore
            int st = toInt(f[2], F_HISTORY);
            if (st < 0 || st >= NUM_STATUS) throw FileException(F_HISTORY + ": invalid status value.");
            g->history.push_back(StatusEntry{Date::parse(f[1]), static_cast<Status>(st), f[4], f[3]});
        }
    }
    static void loadAssignments(GrievanceSystem& s) {
        ifstream in;
        if (!openText(F_ASSIGN, in)) return;
        string line;
        int ln = 0;
        while (nextLine(in, line)) {
            ++ln;
            vector<string> f = splitFields(line);
            if (f.size() != 5) throw FileException(F_ASSIGN + ": malformed record (record " + to_string(ln) + ")");
            s.assignments.push_back(AssignmentRecord{f[0], f[1], f[2], Date::parse(f[3]), f[4]});
        }
    }
    static void loadFeedbackBinary(GrievanceSystem& s) {
        ifstream in(F_FEEDBACK, ios::binary);
        if (!in) {
            cout << "[Info] '" << F_FEEDBACK << "' not found - starting with no feedback.\n";
            return;
        }
        checkMagic(in, "FDB1", F_FEEDBACK);
        int n = rInt(in);
        if (n < 0) throw FileException(F_FEEDBACK + ": negative record count.");
        int maxSeq = 0;
        for (int i = 0; i < n; ++i) {
            unique_ptr<Feedback> f(new Feedback());
            f->id = rStr(in); f->grievanceId = rStr(in); f->citizenId = rStr(in);
            f->rating = rInt(in); f->comments = rStr(in); f->satisfied = rInt(in) == 1; f->date = rDate(in);
            if (f->id.size() > 2 && allDigits(f->id.substr(2))) maxSeq = maxOf(maxSeq, stoi(f->id.substr(2)));
            s.feedbacks.add(f.release());
        }
        Feedback::syncSeq(maxSeq);
    }
    template <typename Fn>
    static void guarded(const string& fileName, Fn fn) {
        try {
            fn();
        } catch (const GrievanceException& e) {
            cerr << "[Load error] (" << fileName << ") " << e.what() << '\n';
            throw;
        }
    }

public:
    static void saveAll(const GrievanceSystem& s) {
        saveCitizens(s);
        saveDepartments(s);
        saveGrievancesBinary(s);
        saveHistory(s);
        saveAssignments(s);
        saveFeedbackBinary(s);
    }
    static void loadAll(GrievanceSystem& s) {
        int failures = 0;
        string first;
        auto attempt = [&](const string& fn, auto loader) {
            try {
                guarded(fn, loader);
            } catch (const GrievanceException& e) {   // already reported by guarded()
                ++failures;
                if (first.empty()) first = e.what();
            }
        };
        attempt(F_CITIZENS, [&] { loadCitizens(s); });
        attempt(F_DEPTS, [&] { loadDepartments(s); });
        attempt(F_GRIEV, [&] { loadGrievancesBinary(s); });
        attempt(F_HISTORY, [&] { loadHistory(s); });
        attempt(F_ASSIGN, [&] { loadAssignments(s); });
        attempt(F_FEEDBACK, [&] { loadFeedbackBinary(s); });
        if (failures > 0)
            throw FileException(to_string(failures) + " data file(s) had problems; first problem: " + first);
    }
    static void backupAll() {
        const string names[] = {F_CITIZENS, F_DEPTS, F_GRIEV, F_HISTORY, F_ASSIGN, F_FEEDBACK};
        for (const string& n : names) {
            ifstream in(n, ios::binary);
            if (!in) continue;
            ofstream out(n + ".bak", ios::binary);
            if (out) out << in.rdbuf();
        }
    }
};
typedef bool (*SortFn)(const Grievance*, const Grievance*);
typedef bool (*FilterFn)(const Grievance*);

bool byId(const Grievance* a, const Grievance* b) { return a->getId() < b->getId(); }
bool byDate(const Grievance* a, const Grievance* b) {
    if (!(a->getSubmitDate() == b->getSubmitDate())) return a->getSubmitDate() < b->getSubmitDate();
    return a->getId() < b->getId();
}
bool byPriority(const Grievance* a, const Grievance* b) { return *a < *b; }   // uses operator<
bool byStatus(const Grievance* a, const Grievance* b) {
    if (a->getStatus() != b->getStatus()) return static_cast<int>(a->getStatus()) < static_cast<int>(b->getStatus());
    return a->getId() < b->getId();
}
bool filterAll(const Grievance*) { return true; }
bool filterPending(const Grievance* g) { return g->isPending(); }
bool filterDone(const Grievance* g) { return !g->isPending(); }
bool filterReopened(const Grievance* g) { return g->getReopenCount() > 0 || g->getStatus() == Status::Reopened; }
void printGrievanceTableHeader() {
    cout << pad("ID", 7) << pad("Reference", 14) << pad("Citizen", 8) << pad("Category", 18) << pad("Priority", 9)
         << pad("Status", 13) << pad("Submitted", 12) << "Subject\n";
    printLine();
}
void listGrievances(GrievanceSystem& s, SortFn cmp, FilterFn filt = filterAll) {
    vector<Grievance*> v;
    for (Grievance* g : s.grievances.all())
        if (filt(g)) v.push_back(g);
    sort(v.begin(), v.end(), cmp);
    if (v.empty()) { cout << "No matching grievances.\n"; return; }
    printGrievanceTableHeader();
    for (const Grievance* g : v) cout << g->summary() << '\n';
    cout << v.size() << " grievance(s) listed.\n";
}
void reportCategory(GrievanceSystem& s) {
    printHeader("CATEGORY-WISE GRIEVANCE COUNT");
    int matrix[NUM_CATEGORIES][NUM_STATUS] = {};   // 2-D array: category x status
    int* totals = new int[NUM_CATEGORIES]();       // dynamic array
    set<string> citizensSeen;
    for (const Grievance* g : s.grievances.all()) {
        int ci = categoryIndex(g->getCategory());
        if (ci < 0) continue;
        ++matrix[ci][static_cast<int>(g->getStatus())];
        ++*(totals + ci);   // pointer arithmetic
        citizensSeen.insert(g->getCitizenId());
    }
    cout << pad("Category", 20) << pad("Total", 7);
    for (int j = 0; j < NUM_STATUS; ++j) cout << pad(STATUS_SHORT[j], 5);
    cout << '\n';
    printLine();
    for (int i = 0; i < NUM_CATEGORIES; ++i) {
        cout << pad(CATEGORIES[i], 20) << pad(toStr(*(totals + i)), 7);
        for (int j = 0; j < NUM_STATUS; ++j) cout << pad(toStr(matrix[i][j]), 5);
        cout << '\n';
    }
    printLine();
    int grand = accumulate(totals, totals + NUM_CATEGORIES, 0);
    cout << "Total grievances : " << grand << '\n';
    cout << "Distinct citizens: " << citizensSeen.size() << '\n';
    if (grand > 0) {
        int* top = max_element(totals, totals + NUM_CATEGORIES);
        cout << "Most complaints  : " << CATEGORIES[top - totals] << " (" << *top << ")\n";
    }
    cout << "Legend: Sub=Submitted Ack=Acknowledged Asg=Assigned InP=In Progress Res=Resolved Reo=Reopened Clo=Closed\n";
    delete[] totals;
}

void reportWorkload(GrievanceSystem& s) {
    printHeader("DEPARTMENT-WISE WORKLOAD");
    string id = readLine("Department ID (blank = all departments): ");
    vector<Department*> list_;
    if (id.empty()) list_ = s.departments.all();
    else list_.push_back(&s.getDepartment(id));
    if (list_.empty()) { cout << "No departments registered.\n"; return; }
    cout << pad("Dept", 8) << pad("Name", 24) << pad("Active", 9) << pad("Assigned", 10) << pad("Pending", 9) << "Resolved/Closed\n";
    printLine();
    int worst = 0;
    for (const Department* d : list_) {
        int assigned = static_cast<int>(count_if(s.grievances.all().begin(), s.grievances.all().end(),
                           [&](const Grievance* g) { return g->getDeptId() == d->getId(); }));
        int pending = static_cast<int>(count_if(s.grievances.all().begin(), s.grievances.all().end(),
                           [&](const Grievance* g) { return g->getDeptId() == d->getId() && g->isPending(); }));
        worst = maxOf(worst, pending);
        cout << pad(d->getId(), 8) << pad(d->getName(), 24) << pad(toStr(d->isActive()), 9) << pad(toStr(assigned), 10)
             << pad(toStr(pending), 9) << (assigned - pending) << '\n';
    }
    cout << "Highest pending load: " << worst << '\n';
}

void reportPending(GrievanceSystem& s) {
    printHeader("PENDING GRIEVANCES (highest priority first)");
    vector<const Grievance*> v;
    for (const Grievance* g : s.grievances.all())
        if (g->isPending()) v.push_back(g);
    sort(v.begin(), v.end(), byPriority);
    if (v.empty()) { cout << "No pending grievances.\n"; return; }
    printGrievanceTableHeader();
    for (const Grievance* g : v)
        cout << g->summary() << "  [age " << daysBetween(g->getSubmitDate()) << " day(s)]\n";
    cout << v.size() << " pending grievance(s).\n";
}

void reportOverdue(GrievanceSystem& s) {
    printHeader("OVERDUE GRIEVANCES");
    int allowed = readInt("Allowed days to resolve (0 = use priority SLA: High 3, Medium 7, Low 15): ", 0, 365, "Allowed days");
    Date asOf = readDate("As-of date DD-MM-YYYY (Enter = today): ");
    vector<const Grievance*> v;
    for (const Grievance* g : s.grievances.all()) {
        if (!g->isPending()) continue;
        int age = daysBetween(g->getSubmitDate(), asOf);
        int limit = allowed > 0 ? allowed : SLA_DAYS[g->getPriority()];
        if (age > limit) v.push_back(g);
    }
    sort(v.begin(), v.end(), byDate);
    if (v.empty()) { cout << "No overdue grievances as of " << asOf << ".\n"; return; }
    printGrievanceTableHeader();
    for (const Grievance* g : v) {
        int age = daysBetween(g->getSubmitDate(), asOf);
        int limit = allowed > 0 ? allowed : SLA_DAYS[g->getPriority()];
        cout << g->summary() << "  [open " << age << "d, limit " << limit << "d, overdue by " << (age - limit) << "d]\n";
    }
    cout << v.size() << " overdue grievance(s) as of " << asOf << ".\n";
}

void reportResolutionTime(GrievanceSystem& s) {
    printHeader("RESOLUTION-TIME SUMMARY");
    vector<int> days;
    map<string, vector<int>> perCategory;
    cout << pad("Reference", 14) << pad("Category", 18) << pad("Submitted", 12) << pad("Resolved", 12) << "Days\n";
    printLine();
    for (const Grievance* g : s.grievances.all()) {
        if (g->isPending() || !g->hasResolution()) continue;
        int d = daysBetween(g->getSubmitDate(), g->getResolvedDate());
        days.push_back(d);
        perCategory[g->getCategory()].push_back(d);
        cout << pad(g->getReference(), 14) << pad(g->getCategory(), 18) << pad(g->getSubmitDate().str(), 12)
             << pad(g->getResolvedDate().str(), 12) << d << '\n';
    }
    if (days.empty()) { cout << "No resolved grievances yet.\n"; return; }
    printLine();
    int total = cumulativeSum(days);   // recursive
    cout << "Resolved cases : " << days.size() << '\n';
    cout << "Total days     : " << total << '\n';
    cout << fixed << setprecision(1) << "Average days   : " << static_cast<double>(total) / static_cast<double>(days.size()) << '\n';
    cout << "Fastest / Slowest: " << *min_element(days.begin(), days.end()) << " / "
         << *max_element(days.begin(), days.end()) << " day(s)\n";
    cout << "Average by category:\n";
    for (const auto& kv : perCategory)
        cout << "  " << pad(kv.first, 20) << static_cast<double>(cumulativeSum(kv.second)) / static_cast<double>(kv.second.size()) << " day(s)\n";
    cout.unsetf(ios::floatfield);
}
void reportReopened(GrievanceSystem& s) {
    printHeader("REOPENED GRIEVANCES");
    vector<const Grievance*> v;
    for (const Grievance* g : s.grievances.all())
        if (filterReopened(g)) v.push_back(g);
    if (v.empty()) { cout << "No reopened grievances.\n"; return; }
    printGrievanceTableHeader();
    for (const Grievance* g : v) cout << g->summary() << "  [reopened " << g->getReopenCount() << "x]\n";
    cout << v.size() << " reopened grievance(s).\n";
}
void reportFeedback(GrievanceSystem& s) {
    printHeader("CITIZEN FEEDBACK REPORT");
    const vector<Feedback*>& fb = s.feedbacks.all();
    if (fb.empty()) { cout << "No feedback recorded.\n"; return; }
    cout << pad("ID", 8) << pad("Griev.", 8) << pad("Citizen", 8) << pad("Rate", 6) << pad("Outcome", 12) << pad("Date", 12) << "Comments\n";
    printLine();
    map<int, int> dist;
    vector<int> ratings;
    for (const Feedback* f : fb) {
        cout << f->summary() << '\n';
        ++dist[f->getRating()];
        ratings.push_back(f->getRating());
    }
    printLine();
    cout << fixed << setprecision(2) << "Average rating : " << static_cast<double>(accumulate(ratings.begin(), ratings.end(), 0)) / static_cast<double>(ratings.size()) << " / 5\n";
    cout.unsetf(ios::floatfield);
    cout << "Rating distribution:\n";
    for (int r = 1; r <= 5; ++r) cout << "  " << r << " star : " << string(static_cast<size_t>(dist[r]), '*') << " (" << dist[r] << ")\n";
    int unresolved = static_cast<int>(count_if(fb.begin(), fb.end(), [](const Feedback* f) { return !f->isSatisfied(); }));
    cout << "Feedback marked 'issue unresolved': " << unresolved << '\n';
}

typedef void (*ReportFn)(GrievanceSystem&);
struct ReportItem {
    const char* title;
    ReportFn fn;
};
const ReportItem REPORTS[] = {
    {"Category-wise grievance count", reportCategory},
    {"Department-wise workload", reportWorkload},
    {"Pending grievances", reportPending},
    {"Overdue grievances", reportOverdue},
    {"Resolution-time summary", reportResolutionTime},
    {"Reopened cases", reportReopened},
    {"Citizen feedback report", reportFeedback}};
const int NUM_REPORTS = static_cast<int>(sizeof(REPORTS) / sizeof(REPORTS[0]));
void globalLookup(GrievanceSystem& s) {
    string k = toUpper(readRequired("Enter any ID (citizen / department / grievance / feedback): ", "ID"));
    vector<Record*> all;
    for (Citizen* c : s.citizens.all()) all.push_back(c);
    for (Department* d : s.departments.all()) all.push_back(d);
    for (Grievance* g : s.grievances.all()) all.push_back(g);
    for (Feedback* f : s.feedbacks.all()) all.push_back(f);
    bool found = false;
    for (const Record* r : all)
        if (r->key() == k) {
            printHeader(r->typeName() + " details", '-');
            r->display();   // virtual call
            found = true;
        }
    if (!found) throw NotFoundException("No record with ID '" + k + "'.");
}

void showActivityLog(GrievanceSystem& s) {
    printHeader("RECENT ACTIVITY (this session + loaded actions)");
    if (s.activityLog.empty()) { cout << "No activity yet.\n"; return; }
    for (list<string>::const_iterator it = s.activityLog.begin(); it != s.activityLog.end(); ++it) cout << "  " << *it << '\n';
}
typedef void (*MenuHandler)(GrievanceSystem&, int);

void subMenu(GrievanceSystem& s, const string& title, const vector<string>& options, MenuHandler handler) {
    while (true) {
        try {
            printHeader(title);
            for (size_t i = 0; i < options.size(); ++i) cout << "  " << (i + 1) << ". " << options[i] << '\n';
            cout << "  0. Back\n";
            int ch = readInt("Enter choice: ", 0, static_cast<int>(options.size()), "Menu choice");
            if (ch == 0) return;
            handler(s, ch);
        } catch (const GrievanceException& e) {
            cout << "\n[Error] " << e.what() << '\n';
        } catch (const exception& e) {
            cout << "\n[Unexpected error] " << e.what() << '\n';
        }
    }
}
void citizenHandler(GrievanceSystem& s, int ch) {
    switch (ch) {
        case 1: {
            string id = readId("Citizen ID (e.g. C101): ", "Citizen");
            if (s.citizens.find(id)) throw DuplicateException("Citizen ID '" + id + "' already exists.");
            string name = readRequired("Name: ", "Name");
            string addr = readRequired("Address: ", "Address");
            string contact = readRequired("Contact number (10 digits): ", "Contact number");
            Date d = readDate("Registration date DD-MM-YYYY (Enter = today): ");
            s.registerCitizen(id, name, addr, contact, d);
            cout << "\nCitizen registered successfully.\n";
            break;
        }
        case 2: {
            string id = readId("Citizen ID to modify: ", "Citizen");
            Citizen& c = s.getCitizen(id);
            c.display();
            cout << "Leave a field blank to keep the current value.\n";
            string name = readOptional("New name: ");
            string addr = readOptional("New address: ");
            string contact = readOptional("New contact (10 digits): ");
            s.modifyCitizen(id, name, addr, contact);
            cout << "\nCitizen record updated.\n";
            break;
        }
        case 3: {
            int mode = readInt("Search by 1) ID  2) Name : ", 1, 2, "Search mode");
            if (mode == 1) {
                string id = readId("Citizen ID: ", "Citizen");
                Citizen* c = s.citizens.findBinary(id);
                if (!c) throw NotFoundException("Citizen ID '" + id + "' not found.");
                printHeader("Citizen details", '-');
                c->display();
            } else {
                string part = toLower(readRequired("Name contains: ", "Search text"));
                bool any = false;
                for (const Citizen* c : s.citizens.all())
                    if (toLower(c->getName()).find(part) != string::npos) {
                        if (!any) cout << pad("ID", 10) << pad("Name", 22) << pad("Contact", 13) << pad("Registered", 12) << "Address\n";
                        cout << c->summary() << '\n';
                        any = true;
                    }
                if (!any) throw NotFoundException("No citizen matches '" + part + "'.");
            }
            break;
        }
        case 4: {
            if (s.citizens.size() == 0) { cout << "No citizens registered.\n"; break; }
            vector<Citizen*> v = s.citizens.all();
            sort(v.begin(), v.end(), [](const Citizen* a, const Citizen* b) { return a->getId() < b->getId(); });
            cout << pad("ID", 10) << pad("Name", 22) << pad("Contact", 13) << pad("Registered", 12) << "Address\n";
            printLine();
            for (const Citizen* c : v) cout << c->summary() << '\n';
            cout << v.size() << " citizen(s).\n";
            break;
        }
    }
}
void grievanceHandler(GrievanceSystem& s, int ch) {
    switch (ch) {
        case 1: {
            string cid = readId("Citizen ID: ", "Citizen");
            Citizen& c = s.getCitizen(cid);   // rejects unknown citizens immediately
            cout << "Citizen: " << c.getName() << '\n';
            string cat = promptCategory(false);
            string subject = readRequired("Subject: ", "Subject");
            string desc = readRequired("Description: ", "Description");
            string loc = readRequired("Location: ", "Location");
            int pr = readInt("Priority (1=Low, 2=Medium, 3=High): ", 1, 3, "Priority");
            Date d = readDate("Submission date DD-MM-YYYY (Enter = today): ");
            Grievance& g = s.registerGrievance(cid, cat, subject, desc, loc, d, pr);
            cout << "\nGrievance registered successfully.\n";
            cout << "  Reference number : " << g.getReference() << '\n';
            cout << "  Grievance ID     : " << g.getId() << '\n';
            cout << "  Keep the reference number to track your complaint.\n";
            break;
        }
        case 2: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            printHeader("Grievance details", '-');
            g.display();
            g.displayHistory();
            break;
        }
        case 3: {
            int sk = readInt("Sort by 1) ID  2) Date  3) Priority  4) Status : ", 1, 4, "Sort option");
            int fk = readInt("Show 1) All  2) Pending  3) Resolved/Closed  4) Reopened : ", 1, 4, "Filter option");
            SortFn sorters[] = {byId, byDate, byPriority, byStatus};
            FilterFn filters[] = {filterAll, filterPending, filterDone, filterReopened};
            listGrievances(s, sorters[sk - 1], filters[fk - 1]);
            break;
        }
        case 4: {
            int mode = readInt("Search by 1) Citizen ID  2) Keyword  3) Category : ", 1, 3, "Search mode");
            vector<const Grievance*> v;
            if (mode == 1) {
                string cid = readId("Citizen ID: ", "Citizen");
                for (const Grievance* g : s.grievances.all())
                    if (g->getCitizenId() == cid) v.push_back(g);
            } else if (mode == 2) {
                string kw = toLower(readRequired("Keyword: ", "Keyword"));
                for (const Grievance* g : s.grievances.all())
                    if (toLower(g->getSubject() + " " + g->getDescription() + " " + g->getLocation()).find(kw) != string::npos)
                        v.push_back(g);
            } else {
                string cat = promptCategory(false);
                for (const Grievance* g : s.grievances.all())
                    if (g->getCategory() == cat) v.push_back(g);
            }
            if (v.empty()) { cout << "No matching grievances found.\n"; break; }
            printGrievanceTableHeader();
            for (const Grievance* g : v) cout << g->summary() << '\n';
            cout << v.size() << " grievance(s) found.\n";
            break;
        }
    }
}
void departmentHandler(GrievanceSystem& s, int ch) {
    switch (ch) {
        case 1: {
            string id = readId("Department ID (e.g. D01): ", "Department");
            if (s.departments.find(id)) throw DuplicateException("Department ID '" + id + "' already exists.");
            string name = readRequired("Department name: ", "Department name");
            string cat = promptCategory(true);
            string contact = readRequired("Contact details (phone/e-mail): ", "Contact details");
            string staff = readOptional("Assigned staff (blank = Duty Officer): ");
            s.registerDepartment(id, name, cat, contact, staff);
            cout << "\nDepartment registered successfully.\n";
            break;
        }
        case 2: {
            string id = readId("Department ID: ", "Department");
            Department& d = s.getDepartment(id);
            cout << "Current state: " << (d.isActive() ? "Active" : "Inactive") << '\n';
            bool act = readYesNo("Set department ACTIVE? (Y = active, N = inactive): ");
            d.setActive(act);
            s.log(string("Department ") + d.getId() + (act ? " activated" : " deactivated"));
            cout << "Department is now " << (act ? "Active" : "Inactive") << ".\n";
            break;
        }
        case 3: {
            if (s.departments.size() == 0) { cout << "No departments registered.\n"; break; }
            cout << pad("ID", 8) << pad("Name", 24) << pad("Service", 19) << pad("State", 10) << "Staff\n";
            printLine();
            for (const Department* d : s.departments.all()) cout << d->summary() << '\n';
            break;
        }
        case 4:
        case 5: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            cout << "Grievance " << g << "  (category: " << g.getCategory() << ")\n";
            string did = readId("Department ID: ", "Department");
            string staff = readOptional("Staff member (blank = department default): ");
            string reason = (ch == 5) ? readLine("Reason for reassignment: ") : readOptional("Note (optional): ");
            Date d = readDate("Date DD-MM-YYYY (Enter = today): ");
            s.assignGrievance(ref, did, staff, d, sanitize(reason), ch == 5);
            cout << "\nAssignment saved.\n";
            break;
        }
        case 6: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            bool any = false;
            for (const AssignmentRecord& a : s.assignments)
                if (a.grievanceId == g.getId()) {
                    if (!any) cout << pad("Date", 12) << pad("Dept", 8) << pad("Staff", 20) << "Reason\n";
                    cout << pad(a.date.str(), 12) << pad(a.deptId, 8) << pad(a.staff, 20) << a.reason << '\n';
                    any = true;
                }
            if (!any) cout << "No assignments recorded for " << g.getReference() << ".\n";
            break;
        }
    }
}
void progressHandler(GrievanceSystem& s, int ch) {
    switch (ch) {
        case 1: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            cout << "Current status: " << statusName(g.getStatus()) << '\n';
            for (int i = 0; i < NUM_STATUS; ++i) cout << "  " << (i + 1) << ". " << STATUS_NAMES[i] << '\n';
            Status target = static_cast<Status>(readInt("New status (1-7): ", 1, NUM_STATUS, "Status choice") - 1);
            string text;
            if (target == Status::Resolved) text = readLine("Resolution description: ");
            else if (target == Status::Closed) text = readLine("Closure details: ");
            else if (target == Status::Reopened) text = readLine("Reason for reopening: ");
            string remarks = readOptional("Staff remarks (optional): ");
            Date d = readDate("Date DD-MM-YYYY (Enter = today): ");
            s.updateStatus(ref, target, d, remarks, sanitize(text));
            cout << "\nStatus updated. Current status: " << statusName(g.getStatus()) << '\n';
            break;
        }
        case 2: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            string note = readLine("Action taken / staff remark: ");
            Date d = readDate("Date DD-MM-YYYY (Enter = today): ");
            g.addNote(sanitize(note), d);
            s.log("Action recorded on " + g.getReference());
            cout << "\nAction recorded; history updated.\n";
            break;
        }
        case 3: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            string res = readLine("Resolution description: ");
            string remarks = readOptional("Staff remarks (optional): ");
            Date d = readDate("Resolution date DD-MM-YYYY (Enter = today): ");
            s.updateStatus(ref, Status::Resolved, d, remarks, sanitize(res));
            cout << "\nResolution recorded. Status is now " << statusName(g.getStatus()) << ".\n";
            break;
        }
        case 4: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            string det = readLine("Closure details: ");
            Date d = readDate("Closure date DD-MM-YYYY (Enter = today): ");
            s.updateStatus(ref, Status::Closed, d, "", sanitize(det));
            cout << "\nGrievance " << g.getReference() << " closed.\n";
            break;
        }
        case 5: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            string reason = readLine("Reason for reopening: ");
            Date d = readDate("Date DD-MM-YYYY (Enter = today): ");
            s.updateStatus(ref, Status::Reopened, d, "", sanitize(reason));
            cout << "\nGrievance " << g.getReference() << " reopened. Status: " << statusName(g.getStatus()) << ".\n";
            break;
        }
        case 6: {
            vector<Grievance*> waiting;
            for (Grievance* g : s.grievances.all())
                if (g->getStatus() == Status::Submitted) waiting.push_back(g);
            if (waiting.empty()) { cout << "No grievances are waiting for acknowledgement.\n"; break; }
            sort(waiting.begin(), waiting.end(), byPriority);
            queue<Grievance*> q;   // STL queue: FIFO in priority order
            for (Grievance* g : waiting) q.push(g);
            Grievance* next = q.front();
            q.pop();
            Date d = readDate("Acknowledgement date DD-MM-YYYY (Enter = today): ");
            next->acknowledge(d);
            s.log("Acknowledged " + next->getReference());
            cout << "\nAcknowledged " << next->getReference() << " (" << priorityName(next->getPriority())
                 << " priority). " << q.size() << " more waiting.\n";
            break;
        }
    }
}
void feedbackHandler(GrievanceSystem& s, int ch) {
    switch (ch) {
        case 1: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            if (g.isPending())
                throw TransitionException(string("Feedback is accepted only after resolution (current status: ") +
                                          statusName(g.getStatus()) + ").");
            int rating = readInt("Satisfaction rating (1-5): ", 1, 5, "Rating");
            bool satisfied = readYesNo("Is the issue resolved to your satisfaction? (Y/N): ");
            string comments = readOptional("Comments (optional): ");
            Date d = readDate("Date DD-MM-YYYY (Enter = today): ");
            s.addFeedback(ref, rating, comments, satisfied, d);
            cout << "\nFeedback saved.\n";
            if (!satisfied) cout << "The grievance has been REOPENED because the issue remains unresolved.\n";
            break;
        }
        case 2: {
            string ref = readRequired("Grievance reference or ID: ", "Reference");
            Grievance& g = s.getGrievance(ref);
            bool any = false;
            for (const Feedback* f : s.feedbacks.all())
                if (f->getGrievanceId() == g.getId()) { cout << f->summary() << '\n'; any = true; }
            if (!any) cout << "No feedback recorded for " << g.getReference() << ".\n";
            break;
        }
    }
}
void reportHandler(GrievanceSystem& s, int ch) {
    if (ch >= 1 && ch <= NUM_REPORTS) REPORTS[ch - 1].fn(s);   // call through function pointer
    else if (ch == NUM_REPORTS + 1) globalLookup(s);
    else if (ch == NUM_REPORTS + 2) showActivityLog(s);
}
void mainMenu(GrievanceSystem& s) {
    vector<string> reportOpts;
    for (int i = 0; i < NUM_REPORTS; ++i) reportOpts.push_back(REPORTS[i].title);
    reportOpts.push_back("Look up any record by ID");
    reportOpts.push_back("Recent activity log");

    while (true) {
        try {
            printHeader("PUBLIC GRIEVANCE REGISTRATION & RESOLUTION TRACKING SYSTEM", '#');
            cout << "  1. Citizen Management\n"
                    "  2. Grievance Registration & Tracking\n"
                    "  3. Departments & Assignment\n"
                    "  4. Progress & Resolution\n"
                    "  5. Citizen Feedback\n"
                    "  6. Reports\n"
                    "  7. Save Data\n"
                    "  0. Save & Exit\n";
            int ch = readInt("Enter choice: ", 0, 7, "Menu choice");
            switch (ch) {
                case 1:
                    subMenu(s, "CITIZEN MANAGEMENT",
                            {"Register citizen", "Modify citizen", "Search citizen", "Display all citizens"}, citizenHandler);
                    break;
                case 2:
                    subMenu(s, "GRIEVANCE REGISTRATION & TRACKING",
                            {"Register grievance", "Track grievance (status + history)", "List grievances (sorted / filtered)",
                             "Search grievances"}, grievanceHandler);
                    break;
                case 3:
                    subMenu(s, "DEPARTMENTS & ASSIGNMENT",
                            {"Register department", "Activate / deactivate department", "Display departments",
                             "Assign grievance to department", "Reassign grievance (reason required)",
                             "View assignment history of a grievance"}, departmentHandler);
                    break;
                case 4:
                    subMenu(s, "PROGRESS & RESOLUTION",
                            {"Update status", "Record action / staff remark", "Record resolution", "Close grievance",
                             "Reopen grievance", "Acknowledge next waiting grievance (priority queue)"}, progressHandler);
                    break;
                case 5:
                    subMenu(s, "CITIZEN FEEDBACK", {"Record feedback / rating", "View feedback for a grievance"}, feedbackHandler);
                    break;
                case 6:
                    subMenu(s, "REPORTS", reportOpts, reportHandler);
                    break;
                case 7:
                    FileStore::saveAll(s);
                    cout << "\nAll data saved successfully.\n";
                    break;
                case 0:
                    return;
            }
        } catch (const GrievanceException& e) {
            cout << "\n[Error] " << e.what() << '\n';
        } catch (const exception& e) {
            cout << "\n[Unexpected error] " << e.what() << '\n';
        }
    }
}
int main() {
    GrievanceSystem system_;
    cout << "Loading saved records...\n";
    try {
        FileStore::loadAll(system_);
        cout << "Loaded: " << system_.citizens.size() << " citizen(s), " << system_.departments.size()
             << " department(s), " << system_.grievances.size() << " grievance(s), "
             << system_.feedbacks.size() << " feedback record(s).\n";
    } catch (const GrievanceException& e) {   // rethrown from FileStore::guarded
        FileStore::backupAll();
        cout << "[Warning] " << e.what() << "\nOriginal files were copied to *.bak before continuing with the records loaded so far.\n";
    }
    try {
        mainMenu(system_);
    } catch (const InputEnded&) {
        cout << "\nInput closed - saving and exiting.\n";
    }
    try {
        FileStore::saveAll(system_);
        cout << "\nData saved. Thank you for using the Grievance Tracking System.\n";
    } catch (const GrievanceException& e) {
        cout << "\n[Error] Could not save data: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
