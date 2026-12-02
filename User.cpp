#include "User.h"
#include <iomanip>
#include <sstream>

// ============================================================================
// User (Base Class) Implementation
// ============================================================================

User::User()
    : id(""), name(""), email(""), password(""), role(""),
      department(""), designation(""), salary(0.0) {}

User::User(const std::string& id,
           const std::string& name,
           const std::string& email,
           const std::string& password,
           const std::string& role,
           const std::string& department,
           const std::string& designation,
           double salary)
    : id(id), name(name), email(email), password(password), role(role),
      department(department), designation(designation),
      salary(salary < 0.0 ? 0.0 : salary) {}

std::string User::getId() const { return id; }
std::string User::getName() const { return name; }
std::string User::getEmail() const { return email; }
std::string User::getPassword() const { return password; }
std::string User::getRole() const { return role; }
std::string User::getDepartment() const { return department; }
std::string User::getDesignation() const { return designation; }
double User::getSalary() const { return salary; }

void User::setId(const std::string& id) { this->id = id; }
void User::setName(const std::string& name) { this->name = name; }
void User::setEmail(const std::string& email) { this->email = email; }
void User::setPassword(const std::string& password) { this->password = password; }
void User::setRole(const std::string& role) { this->role = role; }
void User::setDepartment(const std::string& department) { this->department = department; }
void User::setDesignation(const std::string& designation) { this->designation = designation; }
void User::setSalary(double salary) { this->salary = (salary < 0.0 ? 0.0 : salary); }

std::string User::escapeJSON(const std::string& input) {
    std::ostringstream oss;
    for (size_t i = 0; i < input.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(input[i]);
        switch (c) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b";  break;
            case '\f': oss << "\\f";  break;
            case '\n': oss << "\\n";  break;
            case '\r': oss << "\\r";  break;
            case '\t': oss << "\\t";  break;
            default:
                if (c < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(c) << std::dec;
                } else {
                    oss << static_cast<char>(c);
                }
                break;
        }
    }
    return oss.str();
}

std::string User::escapeCSV(const std::string& input) {
    bool needsQuotes = (input.find(',') != std::string::npos ||
                        input.find('"') != std::string::npos ||
                        input.find('\n') != std::string::npos ||
                        input.find('\r') != std::string::npos);
    if (!needsQuotes) {
        return input;
    }
    std::string out = "\"";
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '"') {
            out += "\"\"";
        } else {
            out += input[i];
        }
    }
    out += "\"";
    return out;
}

std::string User::buildBaseJSONFields(bool includeSalary) const {
    std::ostringstream oss;
    oss << "\"id\":\"" << escapeJSON(id) << "\","
        << "\"name\":\"" << escapeJSON(name) << "\","
        << "\"email\":\"" << escapeJSON(email) << "\","
        << "\"role\":\"" << escapeJSON(role) << "\","
        << "\"department\":\"" << escapeJSON(department) << "\","
        << "\"designation\":\"" << escapeJSON(designation) << "\",";

    if (includeSalary) {
        std::ostringstream salStream;
        salStream << std::fixed << std::setprecision(2) << salary;
        oss << "\"salary\":" << salStream.str() << ","
            << "\"salaryVisible\":true,"
            << "\"salaryDisplay\":\"" << salStream.str() << "\"";
    } else {
        oss << "\"salary\":null,"
            << "\"salaryVisible\":false,"
            << "\"salaryDisplay\":\"Restricted\"";
    }
    return oss.str();
}

std::string User::toJSON(bool includeSalary) const {
    return "{" + buildBaseJSONFields(includeSalary) + "}";
}

std::string User::toCSV() const {
    std::ostringstream oss;
    oss << escapeCSV(id) << ","
        << escapeCSV(name) << ","
        << escapeCSV(email) << ","
        << escapeCSV(password) << ","
        << escapeCSV(role) << ","
        << escapeCSV(department) << ","
        << escapeCSV(designation) << ","
        << std::fixed << std::setprecision(2) << salary;
    return oss.str();
}

// ============================================================================
// Head (Derived Class) Implementation
// ============================================================================

Head::Head() : User() {
    role = "Head";
}

Head::Head(const std::string& id,
           const std::string& name,
           const std::string& email,
           const std::string& password,
           const std::string& department,
           const std::string& designation,
           double salary)
    : User(id, name, email, password, "Head", department, designation, salary) {}

std::vector<std::string> Head::getPermissions() const {
    return {
        "VIEW_ALL_USERS",
        "VIEW_ALL_SALARIES",
        "ADD_MANAGER",
        "REMOVE_MANAGER",
        "ADD_EMPLOYEE",
        "REMOVE_EMPLOYEE",
        "ASSIGN_TASK_TO_MANAGER",
        "VIEW_ALL_TASKS",
        "RECEIVE_VERIFIED_NOTIFICATIONS"
    };
}

bool Head::canViewUser(const User& target) const {
    return (target.getRole() == "Manager" || target.getRole() == "Employee");
}

bool Head::canViewSalaryOf(const User& /*target*/) const {
    return true; // Head has full salary visibility across the organization
}

std::string Head::toJSON(bool includeSalary) const {
    std::ostringstream oss;
    oss << "{" << buildBaseJSONFields(includeSalary)
        << ",\"accessTier\":\"Executive\""
        << ",\"hierarchyLevel\":1}";
    return oss.str();
}

// ============================================================================
// Manager (Derived Class) Implementation
// ============================================================================

Manager::Manager() : User() {
    role = "Manager";
}

Manager::Manager(const std::string& id,
                 const std::string& name,
                 const std::string& email,
                 const std::string& password,
                 const std::string& department,
                 const std::string& designation,
                 double salary)
    : User(id, name, email, password, "Manager", department, designation, salary) {}

std::vector<std::string> Manager::getPermissions() const {
    return {
        "VIEW_MANAGERS_AND_EMPLOYEES",
        "VIEW_EMPLOYEE_SALARIES_ONLY",
        "ADD_EMPLOYEE",
        "REMOVE_EMPLOYEE",
        "RECEIVE_HEAD_TASKS",
        "DELEGATE_TASK_TO_EMPLOYEE",
        "VERIFY_EMPLOYEE_TASKS"
    };
}

bool Manager::canViewUser(const User& target) const {
    return (target.getRole() == "Manager" || target.getRole() == "Employee");
}

bool Manager::canViewSalaryOf(const User& target) const {
    // Strict backend masking: Managers can view Employee salaries ONLY.
    return (target.getRole() == "Employee");
}

std::string Manager::toJSON(bool includeSalary) const {
    std::ostringstream oss;
    oss << "{" << buildBaseJSONFields(includeSalary)
        << ",\"accessTier\":\"Management\""
        << ",\"hierarchyLevel\":2}";
    return oss.str();
}

// ============================================================================
// Employee (Derived Class) Implementation
// ============================================================================

Employee::Employee() : User() {
    role = "Employee";
}

Employee::Employee(const std::string& id,
                   const std::string& name,
                   const std::string& email,
                   const std::string& password,
                   const std::string& department,
                   const std::string& designation,
                   double salary)
    : User(id, name, email, password, "Employee", department, designation, salary) {}

std::vector<std::string> Employee::getPermissions() const {
    return {
        "VIEW_PEER_EMPLOYEES",
        "VIEW_ASSIGNED_TASKS",
        "UPDATE_TASK_PROGRESS",
        "SUBMIT_TASK_FOR_REVIEW"
    };
}

bool Employee::canViewUser(const User& target) const {
    return (target.getRole() == "Employee");
}

bool Employee::canViewSalaryOf(const User& /*target*/) const {
    return false; // Employees cannot view any salaries in the directory
}

std::string Employee::toJSON(bool includeSalary) const {
    std::ostringstream oss;
    oss << "{" << buildBaseJSONFields(includeSalary)
        << ",\"accessTier\":\"Staff\""
        << ",\"hierarchyLevel\":3}";
    return oss.str();
}
