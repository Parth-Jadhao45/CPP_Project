#include "EMSController.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

// ============================================================================
// JsonRequest Helper Methods
// ============================================================================

bool JsonRequest::hasString(const std::string& key) const {
    return strings.find(key) != strings.end();
}

bool JsonRequest::hasNumber(const std::string& key) const {
    if (numbers.find(key) != numbers.end()) {
        return true;
    }
    std::map<std::string, std::string>::const_iterator it = strings.find(key);
    if (it != strings.end() && !it->second.empty()) {
        char* endPtr = nullptr;
        std::strtod(it->second.c_str(), &endPtr);
        return (endPtr != it->second.c_str() && *endPtr == '\0');
    }
    return false;
}

bool JsonRequest::hasArray(const std::string& key) const {
    return arrays.find(key) != arrays.end();
}

std::string JsonRequest::getString(const std::string& key, const std::string& fallback) const {
    std::map<std::string, std::string>::const_iterator it = strings.find(key);
    if (it != strings.end()) {
        return it->second;
    }
    return fallback;
}

double JsonRequest::getNumber(const std::string& key, double fallback) const {
    std::map<std::string, double>::const_iterator numIt = numbers.find(key);
    if (numIt != numbers.end()) {
        return numIt->second;
    }
    std::map<std::string, std::string>::const_iterator strIt = strings.find(key);
    if (strIt != strings.end() && !strIt->second.empty()) {
        char* endPtr = nullptr;
        double val = std::strtod(strIt->second.c_str(), &endPtr);
        if (endPtr != strIt->second.c_str() && *endPtr == '\0') {
            return val;
        }
    }
    return fallback;
}

int JsonRequest::getInt(const std::string& key, int fallback) const {
    if (!hasNumber(key)) {
        return fallback;
    }
    return static_cast<int>(getNumber(key, static_cast<double>(fallback)) + 0.5);
}

std::vector<std::string> JsonRequest::getArray(const std::string& key) const {
    std::map<std::string, std::vector<std::string>>::const_iterator arrIt = arrays.find(key);
    if (arrIt != arrays.end()) {
        return arrIt->second;
    }
    std::map<std::string, std::string>::const_iterator strIt = strings.find(key);
    if (strIt != strings.end() && !strIt->second.empty()) {
        std::vector<std::string> out;
        std::istringstream iss(strIt->second);
        std::string item;
        while (std::getline(iss, item, ',')) {
            size_t a = 0;
            while (a < item.size() && std::isspace(static_cast<unsigned char>(item[a]))) ++a;
            size_t b = item.size();
            while (b > a && std::isspace(static_cast<unsigned char>(item[b - 1]))) --b;
            if (b > a) {
                out.push_back(item.substr(a, b - a));
            }
        }
        return out;
    }
    return std::vector<std::string>();
}

// ============================================================================
// EMSController Construction & Initialization
// ============================================================================

EMSController::EMSController(const std::string& usersFile,
                             const std::string& tasksFile,
                             const std::string& logsFile)
    : usersFilePath(usersFile), tasksFilePath(tasksFile), logsFilePath(logsFile) {}

void EMSController::initialize() {
    if (!loadUsers() || users.empty()) {
        seedDefaultUsers();
        saveUsers();
    }
    if (!loadTasks()) {
        seedDefaultTasks();
        saveTasks();
    }
}

std::unique_ptr<User> EMSController::createUserByRole(const std::string& id,
                                                      const std::string& name,
                                                      const std::string& email,
                                                      const std::string& password,
                                                      const std::string& role,
                                                      const std::string& department,
                                                      const std::string& designation,
                                                      double salary) const {
    if (role == "Head") {
        return std::unique_ptr<User>(new Head(id, name, email, password, department, designation, salary));
    }
    if (role == "Manager") {
        return std::unique_ptr<User>(new Manager(id, name, email, password, department, designation, salary));
    }
    if (role == "Employee") {
        return std::unique_ptr<User>(new Employee(id, name, email, password, department, designation, salary));
    }
    return nullptr;
}

// ============================================================================
// Seed Data (First Run)
// ============================================================================

void EMSController::seedDefaultUsers() {
    users.clear();

    // 1 Head
    users.push_back(createUserByRole(
        "HEAD001", "Dr. Arvind Mehta", "arvind.mehta@ems.com", "head123",
        "Head", "Executive", "Chief Technology Head", 240000.0));

    // 4 Managers
    users.push_back(createUserByRole(
        "MGR001", "Priya Sharma", "priya.sharma@ems.com", "mgr123",
        "Manager", "Engineering", "Engineering Manager", 145000.0));
    users.push_back(createUserByRole(
        "MGR002", "Rohan Kulkarni", "rohan.kulkarni@ems.com", "mgr123",
        "Manager", "Product", "Product Manager", 138000.0));
    users.push_back(createUserByRole(
        "MGR003", "Sneha Nair", "sneha.nair@ems.com", "mgr123",
        "Manager", "QA & Security", "QA Manager", 132000.0));
    users.push_back(createUserByRole(
        "MGR004", "Vikram Joshi", "vikram.joshi@ems.com", "mgr123",
        "Manager", "Cloud Ops", "DevOps Manager", 140000.0));

    // 8 Employees
    users.push_back(createUserByRole(
        "EMP001", "Aarav Patel", "aarav.patel@ems.com", "emp123",
        "Employee", "Engineering", "Backend Developer", 78000.0));
    users.push_back(createUserByRole(
        "EMP002", "Diya Verma", "diya.verma@ems.com", "emp123",
        "Employee", "Engineering", "Frontend Engineer", 76000.0));
    users.push_back(createUserByRole(
        "EMP003", "Kabir Singh", "kabir.singh@ems.com", "emp123",
        "Employee", "Product", "UI/UX Designer", 72000.0));
    users.push_back(createUserByRole(
        "EMP004", "Meera Iyer", "meera.iyer@ems.com", "emp123",
        "Employee", "Product", "Product Analyst", 70000.0));
    users.push_back(createUserByRole(
        "EMP005", "Arjun Reddy", "arjun.reddy@ems.com", "emp123",
        "Employee", "QA & Security", "QA Automation Engineer", 74000.0));
    users.push_back(createUserByRole(
        "EMP006", "Ananya Das", "ananya.das@ems.com", "emp123",
        "Employee", "QA & Security", "Security Analyst", 79000.0));
    users.push_back(createUserByRole(
        "EMP007", "Siddharth Rao", "siddharth.rao@ems.com", "emp123",
        "Employee", "Cloud Ops", "Site Reliability Engineer", 82000.0));
    users.push_back(createUserByRole(
        "EMP008", "Ishita Kapoor", "ishita.kapoor@ems.com", "emp123",
        "Employee", "Engineering", "Database Engineer", 75000.0));
}

void EMSController::seedDefaultTasks() {
    // Start with zero pre-populated tasks; tasks are created dynamically via Head -> Manager -> Employee workflow.
    tasks.clear();
}

// ============================================================================
// CSV Persistence (<fstream>)
// ============================================================================

bool EMSController::loadUsers() {
    std::ifstream file(usersFilePath.c_str());
    if (!file.is_open()) {
        return false;
    }

    users.clear();
    std::string line;
    bool isHeader = true;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        if (isHeader) {
            isHeader = false;
            if (line.find("id,name,email") == 0) {
                continue;
            }
        }
        std::vector<std::string> cols = parseCSVLine(line);
        if (cols.size() < 8) {
            continue;
        }
        double sal = std::strtod(cols[7].c_str(), nullptr);
        std::unique_ptr<User> u = createUserByRole(
            cols[0], cols[1], cols[2], cols[3], cols[4], cols[5], cols[6], sal);
        if (u) {
            users.push_back(std::move(u));
        }
    }
    return !users.empty();
}

bool EMSController::saveUsers() const {
    std::ofstream file(usersFilePath.c_str(), std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file << "id,name,email,password,role,department,designation,salary\n";
    for (size_t i = 0; i < users.size(); ++i) {
        file << users[i]->toCSV() << "\n";
    }
    return file.good();
}

bool EMSController::loadTasks() {
    std::ifstream file(tasksFilePath.c_str());
    if (!file.is_open()) {
        return false;
    }

    tasks.clear();
    std::string line;
    bool isHeader = true;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        if (isHeader) {
            isHeader = false;
            if (line.find("taskId,title") == 0) {
                continue;
            }
        }
        std::vector<std::string> cols = parseCSVLine(line);
        if (cols.size() < 10) {
            continue;
        }
        int progress = std::atoi(cols[8].c_str());
        std::vector<std::string> groupIds;
        if (cols.size() >= 11 && !trim(cols[10]).empty()) {
            groupIds = splitAndTrim(cols[10], ';');
        }
        tasks.push_back(Task(
            cols[0], cols[1], cols[2], cols[3], cols[4],
            cols[5], cols[6], cols[7], progress, cols[9], groupIds));
    }
    return true;
}

bool EMSController::saveTasks() const {
    std::ofstream file(tasksFilePath.c_str(), std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file << "taskId,title,description,assignedBy,assignedTo,parentTaskId,deadline,priority,progressPercent,status,assignedToIds\n";
    for (size_t i = 0; i < tasks.size(); ++i) {
        file << tasks[i].toCSV() << "\n";
    }
    return file.good();
}

void EMSController::logActivity(const std::string& userId,
                                const std::string& name,
                                const std::string& role,
                                const std::string& action,
                                const std::string& details) const {
    std::time_t now = std::time(nullptr);
    std::tm* localTm = std::localtime(&now);
    char timeBuf[32] = {0};
    if (localTm) {
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", localTm);
    }

    bool needHeader = false;
    {
        std::ifstream check(logsFilePath.c_str(), std::ios::ate);
        if (!check.is_open() || check.tellg() == 0) {
            needHeader = true;
        }
    }

    std::ofstream out(logsFilePath.c_str(), std::ios::app);
    if (!out.is_open()) {
        return;
    }
    if (needHeader) {
        out << "timestamp,userId,name,role,action,details\n";
    }
    out << User::escapeCSV(timeBuf) << ","
        << User::escapeCSV(userId) << ","
        << User::escapeCSV(name) << ","
        << User::escapeCSV(role) << ","
        << User::escapeCSV(action) << ","
        << User::escapeCSV(details) << "\n";
}

// ============================================================================
// Internal Lookup & String Helpers
// ============================================================================

const User* EMSController::findUserById(const std::string& id) const {
    for (size_t i = 0; i < users.size(); ++i) {
        if (users[i]->getId() == id) {
            return users[i].get();
        }
    }
    return nullptr;
}

User* EMSController::findUserByIdMutable(const std::string& id) {
    for (size_t i = 0; i < users.size(); ++i) {
        if (users[i]->getId() == id) {
            return users[i].get();
        }
    }
    return nullptr;
}

const User* EMSController::findUserByEmail(const std::string& email) const {
    std::string target = toLower(trim(email));
    for (size_t i = 0; i < users.size(); ++i) {
        if (toLower(trim(users[i]->getEmail())) == target) {
            return users[i].get();
        }
    }
    return nullptr;
}

Task* EMSController::findTaskById(const std::string& taskId) {
    for (size_t i = 0; i < tasks.size(); ++i) {
        if (tasks[i].getTaskId() == taskId) {
            return &tasks[i];
        }
    }
    return nullptr;
}

std::string EMSController::getUserNameOrId(const std::string& userId) const {
    const User* u = findUserById(userId);
    return u ? u->getName() : userId;
}

std::string EMSController::getUserRoleOrEmpty(const std::string& userId) const {
    const User* u = findUserById(userId);
    return u ? u->getRole() : "";
}

std::vector<std::string> EMSController::resolveUserNames(const std::vector<std::string>& userIds) const {
    std::vector<std::string> names;
    for (size_t i = 0; i < userIds.size(); ++i) {
        names.push_back(getUserNameOrId(userIds[i]));
    }
    return names;
}

std::string EMSController::generateNextUserId(const std::string& role) const {
    std::string prefix = "USR";
    if (role == "Head") {
        prefix = "HEAD";
    } else if (role == "Manager") {
        prefix = "MGR";
    } else if (role == "Employee") {
        prefix = "EMP";
    }

    int maxNum = 0;
    for (size_t i = 0; i < users.size(); ++i) {
        const std::string& uid = users[i]->getId();
        if (uid.compare(0, prefix.size(), prefix) == 0) {
            int num = std::atoi(uid.substr(prefix.size()).c_str());
            if (num > maxNum) {
                maxNum = num;
            }
        }
    }

    int next = maxNum + 1;
    std::ostringstream oss;
    oss << prefix;
    if (next < 10) {
        oss << "00" << next;
    } else if (next < 100) {
        oss << "0" << next;
    } else {
        oss << next;
    }
    return oss.str();
}

std::string EMSController::generateNextTaskId() const {
    int maxNum = 0;
    for (size_t i = 0; i < tasks.size(); ++i) {
        const std::string& tid = tasks[i].getTaskId();
        if (tid.compare(0, 3, "TSK") == 0) {
            int num = std::atoi(tid.substr(3).c_str());
            if (num > maxNum) {
                maxNum = num;
            }
        }
    }

    int next = maxNum + 1;
    std::ostringstream oss;
    oss << "TSK";
    if (next < 10) {
        oss << "00" << next;
    } else if (next < 100) {
        oss << "0" << next;
    } else {
        oss << next;
    }
    return oss.str();
}

void EMSController::syncParentTaskProgress(const std::string& parentTaskId) {
    if (parentTaskId.empty()) {
        return;
    }
    Task* parent = findTaskById(parentTaskId);
    if (!parent) {
        return;
    }

    int childCount = 0;
    int progressSum = 0;
    int verifiedCount = 0;
    for (size_t i = 0; i < tasks.size(); ++i) {
        if (tasks[i].getParentTaskId() == parentTaskId) {
            ++childCount;
            progressSum += tasks[i].getProgressPercent();
            if (tasks[i].getStatus() == "Verified Done") {
                ++verifiedCount;
            }
        }
    }

    if (childCount > 0) {
        parent->setProgressPercent(progressSum / childCount);
        if (verifiedCount == childCount) {
            parent->setProgressPercent(100);
            parent->setStatus("Verified Done");
        } else {
            parent->setStatus("Delegated");
        }
    }
}

std::string EMSController::toLower(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

std::string EMSController::trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::vector<std::string> EMSController::splitAndTrim(const std::string& s, char delim) {
    std::vector<std::string> parts;
    std::istringstream iss(s);
    std::string token;
    while (std::getline(iss, token, delim)) {
        std::string cleaned = trim(token);
        if (!cleaned.empty()) {
            parts.push_back(cleaned);
        }
    }
    return parts;
}

std::vector<std::string> EMSController::parseCSVLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current += c;
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                fields.push_back(current);
                current.clear();
            } else {
                current += c;
            }
        }
    }
    fields.push_back(current);
    return fields;
}

std::string EMSController::makeErrorJSON(const std::string& message) {
    return "{\"success\":false,\"error\":\"" + User::escapeJSON(message) + "\"}";
}

// ============================================================================
// Lightweight Flat JSON Object Parser
// ============================================================================

bool EMSController::parseJSON(const std::string& body, JsonRequest& out) {
    out.strings.clear();
    out.numbers.clear();
    out.bools.clear();
    out.arrays.clear();

    size_t i = 0;
    size_t n = body.size();

    auto skipWs = [&]() {
        while (i < n && std::isspace(static_cast<unsigned char>(body[i]))) {
            ++i;
        }
    };

    auto parseString = [&](std::string& result) -> bool {
        if (i >= n || body[i] != '"') {
            return false;
        }
        ++i;
        result.clear();
        while (i < n) {
            char c = body[i++];
            if (c == '"') {
                return true;
            }
            if (c == '\\') {
                if (i >= n) {
                    return false;
                }
                char esc = body[i++];
                switch (esc) {
                    case '"':  result += '"';  break;
                    case '\\': result += '\\'; break;
                    case '/':  result += '/';  break;
                    case 'b':  result += '\b'; break;
                    case 'f':  result += '\f'; break;
                    case 'n':  result += '\n'; break;
                    case 'r':  result += '\r'; break;
                    case 't':  result += '\t'; break;
                    default:   result += esc;  break;
                }
            } else {
                result += c;
            }
        }
        return false;
    };

    skipWs();
    if (i >= n || body[i] != '{') {
        return false;
    }
    ++i;
    skipWs();

    if (i < n && body[i] == '}') {
        return true;
    }

    while (i < n) {
        skipWs();
        std::string key;
        if (!parseString(key)) {
            return false;
        }
        skipWs();
        if (i >= n || body[i] != ':') {
            return false;
        }
        ++i;
        skipWs();
        if (i >= n) {
            return false;
        }

        if (body[i] == '"') {
            std::string val;
            if (!parseString(val)) {
                return false;
            }
            out.strings[key] = val;
        } else if (body[i] == '[') {
            ++i;
            skipWs();
            std::vector<std::string> arr;
            if (i < n && body[i] == ']') {
                ++i;
            } else {
                while (i < n) {
                    skipWs();
                    if (body[i] == '"') {
                        std::string elem;
                        if (!parseString(elem)) {
                            return false;
                        }
                        arr.push_back(elem);
                    } else {
                        return false;
                    }
                    skipWs();
                    if (i < n && body[i] == ',') {
                        ++i;
                        continue;
                    }
                    if (i < n && body[i] == ']') {
                        ++i;
                        break;
                    }
                    return false;
                }
            }
            out.arrays[key] = arr;
        } else if (body.compare(i, 4, "true") == 0) {
            out.bools[key] = true;
            i += 4;
        } else if (body.compare(i, 5, "false") == 0) {
            out.bools[key] = false;
            i += 5;
        } else if (body.compare(i, 4, "null") == 0) {
            out.strings[key] = "";
            i += 4;
        } else if (body[i] == '-' || std::isdigit(static_cast<unsigned char>(body[i]))) {
            size_t start = i;
            if (body[i] == '-') {
                ++i;
            }
            while (i < n && (std::isdigit(static_cast<unsigned char>(body[i])) ||
                             body[i] == '.' || body[i] == 'e' || body[i] == 'E' ||
                             body[i] == '+' || body[i] == '-')) {
                ++i;
            }
            std::string numStr = body.substr(start, i - start);
            out.numbers[key] = std::strtod(numStr.c_str(), nullptr);
        } else {
            return false;
        }

        skipWs();
        if (i < n && body[i] == ',') {
            ++i;
            continue;
        }
        if (i < n && body[i] == '}') {
            return true;
        }
        return false;
    }
    return false;
}

// ============================================================================
// REST Endpoint Handlers
// ============================================================================

ApiResult EMSController::login(const std::string& email,
                               const std::string& password,
                               const std::string& role) const {
    std::string cleanEmail = trim(email);
    std::string cleanRole = trim(role);

    if (cleanEmail.empty() || password.empty() || cleanRole.empty()) {
        return {400, makeErrorJSON("Email, password, and role are required.")};
    }

    const User* user = findUserByEmail(cleanEmail);
    if (!user || user->getPassword() != password) {
        return {401, makeErrorJSON("Invalid email or password.")};
    }

    if (user->getRole() != cleanRole) {
        return {401, makeErrorJSON("Selected role does not match your account role (" + user->getRole() + ").")};
    }

    std::vector<std::string> perms = user->getPermissions();
    std::ostringstream oss;
    oss << "{\"success\":true,"
        << "\"message\":\"Authentication successful\","
        << "\"user\":" << user->toJSON(user->canViewSalaryOf(*user)) << ","
        << "\"permissions\":[";
    for (size_t i = 0; i < perms.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << User::escapeJSON(perms[i]) << "\"";
    }
    oss << "]}";

    logActivity(user->getId(), user->getName(), user->getRole(),
                "Login", "Signed in to " + user->getRole() + " portal");

    return {200, oss.str()};
}

ApiResult EMSController::logout(const std::string& userId,
                                const std::string& name,
                                const std::string& role) const {
    std::string cleanUserId = trim(userId);
    std::string cleanName = trim(name);
    std::string cleanRole = trim(role);

    const User* user = cleanUserId.empty() ? nullptr : findUserById(cleanUserId);
    if (user) {
        cleanUserId = user->getId();
        cleanName = user->getName();
        cleanRole = user->getRole();
    }

    if (!cleanUserId.empty() || !cleanName.empty()) {
        std::string resolvedRole = cleanRole.empty() ? "User" : cleanRole;
        logActivity(cleanUserId,
                    cleanName.empty() ? cleanUserId : cleanName,
                    resolvedRole,
                    "Logout",
                    "Signed out from " + resolvedRole + " portal");
    }

    return {200, "{\"success\":true,\"message\":\"Signed out successfully.\"}"};
}

ApiResult EMSController::getLogs(const std::string& role) const {
    if (trim(role) != "Head") {
        return {403, makeErrorJSON("Permission denied: Activity Logs are restricted to Head.")};
    }

    struct LogEntry {
        std::string timestamp;
        std::string userId;
        std::string name;
        std::string role;
        std::string action;
        std::string details;
    };

    std::vector<LogEntry> entries;
    std::ifstream file(logsFilePath.c_str());
    if (file.is_open()) {
        std::string line;
        bool isHeader = true;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (trim(line).empty()) {
                continue;
            }
            if (isHeader) {
                isHeader = false;
                if (line.find("timestamp,userId,name") == 0) {
                    continue;
                }
            }
            std::vector<std::string> cols = parseCSVLine(line);
            if (cols.size() < 6) {
                continue;
            }
            entries.push_back({cols[0], cols[1], cols[2], cols[3], cols[4], cols[5]});
        }
    }

    std::ostringstream oss;
    oss << "{\"success\":true,\"logs\":[";
    for (size_t i = entries.size(); i > 0; --i) {
        const LogEntry& e = entries[i - 1];
        if (i < entries.size()) oss << ",";
        oss << "{\"timestamp\":\"" << User::escapeJSON(e.timestamp) << "\","
            << "\"userId\":\"" << User::escapeJSON(e.userId) << "\","
            << "\"name\":\"" << User::escapeJSON(e.name) << "\","
            << "\"role\":\"" << User::escapeJSON(e.role) << "\","
            << "\"action\":\"" << User::escapeJSON(e.action) << "\","
            << "\"details\":\"" << User::escapeJSON(e.details) << "\"}";
    }
    oss << "]}";

    return {200, oss.str()};
}

ApiResult EMSController::getDashboard(const std::string& role,
                                      const std::string& userId) const {
    std::string cleanRole = trim(role);
    std::string cleanUserId = trim(userId);

    if (cleanRole.empty() || cleanUserId.empty()) {
        return {400, makeErrorJSON("Query parameters 'role' and 'userId' are required.")};
    }

    const User* viewer = findUserById(cleanUserId);
    if (!viewer) {
        return {404, makeErrorJSON("User not found: " + cleanUserId)};
    }
    if (viewer->getRole() != cleanRole) {
        return {403, makeErrorJSON("Role mismatch for user " + cleanUserId)};
    }

    // 1. Permissions (Polymorphic call)
    std::vector<std::string> perms = viewer->getPermissions();

    // 2. Role-filtered Directory with Polymorphic Salary Masking
    std::vector<std::string> directoryJson;
    int managersCount = 0;
    int employeesCount = 0;

    for (size_t i = 0; i < users.size(); ++i) {
        const User& target = *users[i];
        if (viewer->canViewUser(target)) {
            bool showSalary = viewer->canViewSalaryOf(target);
            std::string jsonStr = target.toJSON(showSalary);
            if (target.getRole() == "Employee" && !jsonStr.empty() && jsonStr.back() == '}') {
                std::string mgrName = "Unassigned";
                for (size_t m = 0; m < users.size(); ++m) {
                    if (users[m]->getRole() == "Manager" &&
                        toLower(users[m]->getDepartment()) == toLower(target.getDepartment())) {
                        mgrName = users[m]->getName();
                        break;
                    }
                }
                jsonStr.pop_back();
                jsonStr += ",\"reportingManager\":\"" + User::escapeJSON(mgrName) + "\"}";
            }
            directoryJson.push_back(jsonStr);
            if (target.getRole() == "Manager") ++managersCount;
            if (target.getRole() == "Employee") ++employeesCount;
        }
    }

    // 3. Role-filtered Tasks + Notifications
    std::vector<std::string> tasksJson;
    std::vector<std::string> notificationsJson;
    int pendingCount = 0;
    int delegatedCount = 0;
    int inProgressCount = 0;
    int submittedCount = 0;
    int verifiedCount = 0;

    for (size_t i = 0; i < tasks.size(); ++i) {
        const Task& t = tasks[i];
        bool includeTask = false;

        if (viewer->getRole() == "Head") {
            includeTask = true;
        } else if (viewer->getRole() == "Manager") {
            includeTask = (t.getAssignedTo() == cleanUserId || t.getAssignedBy() == cleanUserId);
        } else if (viewer->getRole() == "Employee") {
            includeTask = (t.getAssignedTo() == cleanUserId);
        }

        if (!includeTask) {
            continue;
        }

        std::string byName = getUserNameOrId(t.getAssignedBy());
        std::string toName = getUserNameOrId(t.getAssignedTo());
        std::string toRole = getUserRoleOrEmpty(t.getAssignedTo());
        std::vector<std::string> toNames = resolveUserNames(t.getAssignedToIds());

        tasksJson.push_back(t.toJSON(byName, toName, toRole, toNames));

        const std::string& st = t.getStatus();
        if (st == "Pending") ++pendingCount;
        else if (st == "Delegated") ++delegatedCount;
        else if (st == "In Progress") ++inProgressCount;
        else if (st == "Submitted by Employee") ++submittedCount;
        else if (st == "Verified Done") ++verifiedCount;

        // Build role-appropriate notifications
        if (viewer->getRole() == "Head" && st == "Verified Done") {
            std::string byRole = getUserRoleOrEmpty(t.getAssignedBy());
            if (byRole == "Manager") {
                std::ostringstream nOss;
                nOss << "{\"taskId\":\"" << User::escapeJSON(t.getTaskId()) << "\","
                     << "\"type\":\"TASK_VERIFIED\","
                     << "\"message\":\"Manager " << User::escapeJSON(byName)
                     << " verified '" << User::escapeJSON(t.getTitle())
                     << "' completed by " << User::escapeJSON(toName) << ".\"}";
                notificationsJson.push_back(nOss.str());
            }
        } else if (viewer->getRole() == "Manager") {
            if (t.getAssignedBy() == cleanUserId && st == "Submitted by Employee") {
                std::ostringstream nOss;
                nOss << "{\"taskId\":\"" << User::escapeJSON(t.getTaskId()) << "\","
                     << "\"type\":\"AWAITING_APPROVAL\","
                     << "\"message\":\"" << User::escapeJSON(toName)
                     << " submitted '" << User::escapeJSON(t.getTitle())
                     << "' for your verification.\"}";
                notificationsJson.push_back(nOss.str());
            } else if (t.getAssignedTo() == cleanUserId && st == "Pending") {
                std::ostringstream nOss;
                nOss << "{\"taskId\":\"" << User::escapeJSON(t.getTaskId()) << "\","
                     << "\"type\":\"NEW_HEAD_TASK\","
                     << "\"message\":\"Head assigned '" << User::escapeJSON(t.getTitle())
                     << "' to you.\"}";
                notificationsJson.push_back(nOss.str());
            }
        } else if (viewer->getRole() == "Employee") {
            if (st == "Pending" || st == "In Progress") {
                std::ostringstream nOss;
                nOss << "{\"taskId\":\"" << User::escapeJSON(t.getTaskId()) << "\","
                     << "\"type\":\"ASSIGNED_TASK\","
                     << "\"message\":\"Task '" << User::escapeJSON(t.getTitle())
                     << "' (" << User::escapeJSON(st) << ", " << t.getProgressPercent() << "%).\"}";
                notificationsJson.push_back(nOss.str());
            }
        }
    }

    // 4. Assemble Response JSON
    std::ostringstream oss;
    oss << "{\"success\":true,"
        << "\"currentUser\":" << viewer->toJSON(viewer->canViewSalaryOf(*viewer)) << ","
        << "\"permissions\":[";
    for (size_t i = 0; i < perms.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << User::escapeJSON(perms[i]) << "\"";
    }
    oss << "],\"directory\":[";
    for (size_t i = 0; i < directoryJson.size(); ++i) {
        if (i > 0) oss << ",";
        oss << directoryJson[i];
    }
    oss << "],\"tasks\":[";
    for (size_t i = 0; i < tasksJson.size(); ++i) {
        if (i > 0) oss << ",";
        oss << tasksJson[i];
    }
    oss << "],\"notifications\":[";
    for (size_t i = 0; i < notificationsJson.size(); ++i) {
        if (i > 0) oss << ",";
        oss << notificationsJson[i];
    }
    oss << "],\"stats\":{"
        << "\"visibleUsers\":" << directoryJson.size() << ","
        << "\"managersCount\":" << managersCount << ","
        << "\"employeesCount\":" << employeesCount << ","
        << "\"totalTasks\":" << tasksJson.size() << ","
        << "\"pendingTasks\":" << pendingCount << ","
        << "\"delegatedTasks\":" << delegatedCount << ","
        << "\"inProgressTasks\":" << inProgressCount << ","
        << "\"submittedTasks\":" << submittedCount << ","
        << "\"verifiedTasks\":" << verifiedCount
        << "}}";

    return {200, oss.str()};
}

ApiResult EMSController::addUser(const std::string& requesterId,
                                 const std::string& requesterRole,
                                 const std::string& name,
                                 const std::string& email,
                                 const std::string& password,
                                 const std::string& targetRole,
                                 const std::string& department,
                                 const std::string& designation,
                                 double salary) {
    const User* requester = findUserById(trim(requesterId));
    if (!requester || requester->getRole() != trim(requesterRole)) {
        return {403, makeErrorJSON("Unauthorized requester credentials.")};
    }

    std::string cleanTargetRole = trim(targetRole);
    std::string cleanName = trim(name);
    std::string cleanEmail = trim(email);
    std::string cleanDept = trim(department);
    std::string cleanDesig = trim(designation);

    if (cleanName.empty() || cleanEmail.empty() || password.empty() || cleanTargetRole.empty()) {
        return {400, makeErrorJSON("Fields 'name', 'email', 'password', and 'role' are required.")};
    }

    if (salary < 0.0) {
        return {400, makeErrorJSON("Salary cannot be negative.")};
    }

    // RBAC Check
    if (requester->getRole() == "Head") {
        if (cleanTargetRole != "Manager" && cleanTargetRole != "Employee") {
            return {403, makeErrorJSON("Head can only add Manager or Employee accounts.")};
        }
    } else if (requester->getRole() == "Manager") {
        if (cleanTargetRole != "Employee") {
            return {403, makeErrorJSON("Permission denied: Managers can only add Employee accounts.")};
        }
    } else {
        return {403, makeErrorJSON("Permission denied: Employees cannot add users.")};
    }

    if (findUserByEmail(cleanEmail) != nullptr) {
        return {409, makeErrorJSON("A user with this email already exists: " + cleanEmail)};
    }

    std::string newId = generateNextUserId(cleanTargetRole);
    std::unique_ptr<User> newUser = createUserByRole(
        newId,
        cleanName,
        cleanEmail,
        password,
        cleanTargetRole,
        cleanDept.empty() ? "General" : cleanDept,
        cleanDesig.empty() ? cleanTargetRole : cleanDesig,
        salary);

    if (!newUser) {
        return {400, makeErrorJSON("Invalid role specified.")};
    }

    bool showSalary = requester->canViewSalaryOf(*newUser);
    std::string userJson = newUser->toJSON(showSalary);
    users.push_back(std::move(newUser));
    saveUsers();

    logActivity(requester->getId(), requester->getName(), requester->getRole(),
                "User Added",
                "Added " + cleanTargetRole + " '" + cleanName + "' (" + newId + ")");

    return {201, "{\"success\":true,\"message\":\"User added successfully.\",\"user\":" + userJson + "}"};
}

ApiResult EMSController::deleteUser(const std::string& requesterId,
                                    const std::string& requesterRole,
                                    const std::string& targetUserId) {
    const User* requester = findUserById(trim(requesterId));
    if (!requester || requester->getRole() != trim(requesterRole)) {
        return {403, makeErrorJSON("Unauthorized requester credentials.")};
    }

    std::string cleanTargetId = trim(targetUserId);
    if (cleanTargetId.empty()) {
        return {400, makeErrorJSON("Field 'targetUserId' is required.")};
    }
    if (cleanTargetId == requester->getId()) {
        return {403, makeErrorJSON("You cannot delete your own account.")};
    }

    size_t targetIdx = users.size();
    for (size_t i = 0; i < users.size(); ++i) {
        if (users[i]->getId() == cleanTargetId) {
            targetIdx = i;
            break;
        }
    }

    if (targetIdx == users.size()) {
        return {404, makeErrorJSON("Target user not found: " + cleanTargetId)};
    }

    std::string targetRole = users[targetIdx]->getRole();
    if (targetRole == "Head") {
        return {403, makeErrorJSON("Head account cannot be deleted.")};
    }

    if (requester->getRole() == "Manager" && targetRole != "Employee") {
        return {403, makeErrorJSON("Permission denied: Managers can only remove Employees.")};
    }
    if (requester->getRole() == "Employee") {
        return {403, makeErrorJSON("Permission denied: Employees cannot remove users.")};
    }

    std::string deletedName = users[targetIdx]->getName();
    users.erase(users.begin() + static_cast<std::ptrdiff_t>(targetIdx));
    saveUsers();

    logActivity(requester->getId(), requester->getName(), requester->getRole(),
                "User Deleted",
                "Deleted " + targetRole + " '" + deletedName + "' (" + cleanTargetId + ")");

    return {200, "{\"success\":true,\"message\":\"Removed " + User::escapeJSON(targetRole) +
                 " '" + User::escapeJSON(deletedName) + "' (" + User::escapeJSON(cleanTargetId) + ").\"}"};
}

ApiResult EMSController::assignTask(const std::string& requesterId,
                                    const std::string& requesterRole,
                                    const std::string& title,
                                    const std::string& description,
                                    const std::string& assignedTo,
                                    const std::string& parentTaskId,
                                    const std::string& deadline,
                                    const std::string& priority) {
    std::vector<std::string> targetIds = splitAndTrim(assignedTo, ',');
    return assignTask(requesterId, requesterRole, title, description,
                      targetIds, parentTaskId, deadline, priority);
}

ApiResult EMSController::assignTask(const std::string& requesterId,
                                    const std::string& requesterRole,
                                    const std::string& title,
                                    const std::string& description,
                                    const std::vector<std::string>& assignedToIds,
                                    const std::string& parentTaskId,
                                    const std::string& deadline,
                                    const std::string& priority) {
    const User* requester = findUserById(trim(requesterId));
    if (!requester || requester->getRole() != trim(requesterRole)) {
        return {403, makeErrorJSON("Unauthorized requester credentials.")};
    }

    std::string cleanTitle = trim(title);
    std::string cleanParentId = trim(parentTaskId);

    // Deduplicate and clean target assignee IDs
    std::vector<std::string> cleanTargetIds;
    for (size_t i = 0; i < assignedToIds.size(); ++i) {
        std::string cid = trim(assignedToIds[i]);
        if (!cid.empty() &&
            std::find(cleanTargetIds.begin(), cleanTargetIds.end(), cid) == cleanTargetIds.end()) {
            cleanTargetIds.push_back(cid);
        }
    }

    if (cleanTitle.empty() || cleanTargetIds.empty()) {
        return {400, makeErrorJSON("Fields 'title' and at least one assignee are required.")};
    }

    std::vector<const User*> assignees;
    for (size_t i = 0; i < cleanTargetIds.size(); ++i) {
        const User* assignee = findUserById(cleanTargetIds[i]);
        if (!assignee) {
            return {404, makeErrorJSON("Assignee not found: " + cleanTargetIds[i])};
        }
        assignees.push_back(assignee);
    }

    if (requester->getRole() == "Head") {
        for (size_t i = 0; i < assignees.size(); ++i) {
            if (assignees[i]->getRole() != "Manager") {
                return {403, makeErrorJSON("Head can only assign tasks directly to Managers.")};
            }
        }
        cleanParentId = ""; // Top-level Head -> Manager task
    } else if (requester->getRole() == "Manager") {
        for (size_t i = 0; i < assignees.size(); ++i) {
            if (assignees[i]->getRole() != "Employee") {
                return {403, makeErrorJSON("Managers can only delegate tasks to Employees.")};
            }
        }
        if (!cleanParentId.empty()) {
            Task* parent = findTaskById(cleanParentId);
            if (!parent) {
                return {404, makeErrorJSON("Parent task not found: " + cleanParentId)};
            }
            if (parent->getAssignedTo() != requester->getId()) {
                return {403, makeErrorJSON("You can only delegate parent tasks assigned to you.")};
            }
            parent->setStatus("Delegated");

            // Track all assigned employee IDs on the parent directive as well
            std::vector<std::string> mergedIds;
            for (size_t i = 0; i < tasks.size(); ++i) {
                if (tasks[i].getParentTaskId() == cleanParentId) {
                    const std::string& existingEmp = tasks[i].getAssignedTo();
                    if (std::find(mergedIds.begin(), mergedIds.end(), existingEmp) == mergedIds.end()) {
                        mergedIds.push_back(existingEmp);
                    }
                }
            }
            for (size_t i = 0; i < cleanTargetIds.size(); ++i) {
                if (std::find(mergedIds.begin(), mergedIds.end(), cleanTargetIds[i]) == mergedIds.end()) {
                    mergedIds.push_back(cleanTargetIds[i]);
                }
            }
            parent->setAssignedToIds(mergedIds);
        }
    } else {
        return {403, makeErrorJSON("Permission denied: Employees cannot assign tasks.")};
    }

    std::string cleanDesc = trim(description);
    std::string cleanDeadline = trim(deadline).empty() ? "2026-12-31" : trim(deadline);
    std::string cleanPriority = trim(priority).empty() ? "Medium" : trim(priority);
    std::vector<std::string> groupNames = resolveUserNames(cleanTargetIds);

    std::vector<std::string> createdJson;
    for (size_t i = 0; i < assignees.size(); ++i) {
        std::string newTaskId = generateNextTaskId();
        Task newTask(
            newTaskId,
            cleanTitle,
            cleanDesc,
            requester->getId(),
            assignees[i]->getId(),
            cleanParentId,
            cleanDeadline,
            cleanPriority,
            0,
            "Pending",
            cleanTargetIds);

        createdJson.push_back(newTask.toJSON(
            requester->getName(), assignees[i]->getName(), assignees[i]->getRole(), groupNames));
        tasks.push_back(newTask);
    }

    if (!cleanParentId.empty()) {
        syncParentTaskProgress(cleanParentId);
    }
    saveTasks();

    std::string joinedAssignees;
    for (size_t i = 0; i < groupNames.size(); ++i) {
        if (i > 0) joinedAssignees += ", ";
        joinedAssignees += groupNames[i];
    }
    logActivity(requester->getId(), requester->getName(), requester->getRole(),
                "Task Assigned",
                "Assigned '" + cleanTitle + "' to " + joinedAssignees);

    std::ostringstream oss;
    oss << "{\"success\":true,"
        << "\"message\":\"Task assigned to " << assignees.size() << " team member(s).\","
        << "\"task\":" << createdJson[0] << ","
        << "\"tasks\":[";
    for (size_t i = 0; i < createdJson.size(); ++i) {
        if (i > 0) oss << ",";
        oss << createdJson[i];
    }
    oss << "]}";

    return {201, oss.str()};
}

ApiResult EMSController::updateTask(const std::string& requesterId,
                                    const std::string& requesterRole,
                                    const std::string& taskId,
                                    const std::string& action,
                                    const std::string& status,
                                    int progressPercent,
                                    bool hasProgress) {
    const User* requester = findUserById(trim(requesterId));
    if (!requester || requester->getRole() != trim(requesterRole)) {
        return {403, makeErrorJSON("Unauthorized requester credentials.")};
    }

    std::string cleanTaskId = trim(taskId);
    Task* task = findTaskById(cleanTaskId);
    if (!task) {
        return {404, makeErrorJSON("Task not found: " + cleanTaskId)};
    }

    std::string cleanAction = toLower(trim(action));
    std::string cleanStatus = trim(status);
    bool headNotified = false;
    std::string notificationMsg;

    if (requester->getRole() == "Employee") {
        if (task->getAssignedTo() != requester->getId()) {
            return {403, makeErrorJSON("Permission denied: You can only update your own assigned tasks.")};
        }
        if (cleanStatus == "Verified Done" || cleanAction == "approve") {
            return {403, makeErrorJSON("Permission denied: Only a Manager can mark a task as Verified Done.")};
        }
        if (task->getStatus() == "Verified Done") {
            return {400, makeErrorJSON("This task is already verified and closed.")};
        }

        if (cleanAction == "submit" || cleanStatus == "Submitted by Employee" || cleanStatus == "Done") {
            task->setProgressPercent(100);
            task->setStatus("Submitted by Employee");
        } else {
            if (hasProgress) {
                task->setProgressPercent(progressPercent);
                if (task->getProgressPercent() == 0) {
                    task->setStatus("Pending");
                } else {
                    task->setStatus("In Progress");
                }
            }
            if (cleanStatus == "In Progress" || cleanStatus == "Pending") {
                task->setStatus(cleanStatus);
            }
        }

        if (!task->getParentTaskId().empty()) {
            syncParentTaskProgress(task->getParentTaskId());
        }
    } else if (requester->getRole() == "Manager") {
        if (cleanAction == "approve" || cleanStatus == "Verified Done") {
            std::string assigneeRole = getUserRoleOrEmpty(task->getAssignedTo());
            if (assigneeRole != "Employee") {
                return {403, makeErrorJSON("Managers can only verify tasks assigned to Employees.")};
            }
            if (task->getAssignedBy() != requester->getId()) {
                return {403, makeErrorJSON("Permission denied: You can only approve tasks you delegated.")};
            }
            if (task->getStatus() != "Submitted by Employee") {
                return {400, makeErrorJSON("Task must be 'Submitted by Employee' before approval.")};
            }

            task->setProgressPercent(100);
            task->setStatus("Verified Done");
            headNotified = true;
            notificationMsg = "Manager " + requester->getName() + " verified '" +
                              task->getTitle() + "' completed by " +
                              getUserNameOrId(task->getAssignedTo()) + " and notified the Head.";

            if (!task->getParentTaskId().empty()) {
                syncParentTaskProgress(task->getParentTaskId());
            }
        } else {
            // Manager updating progress on a task directly assigned to them
            if (task->getAssignedTo() != requester->getId()) {
                return {403, makeErrorJSON("Permission denied for this task action.")};
            }
            if (hasProgress) {
                task->setProgressPercent(progressPercent);
            }
            if (Task::isValidStatus(cleanStatus) && cleanStatus != "Verified Done") {
                task->setStatus(cleanStatus);
            }
        }
    } else {
        return {403, makeErrorJSON("Head does not directly update task execution progress.")};
    }

    saveTasks();

    if (headNotified) {
        logActivity(requester->getId(), requester->getName(), requester->getRole(),
                    "Task Verified Done",
                    "Verified '" + task->getTitle() + "' (" + task->getTaskId() + ") completed by " +
                        getUserNameOrId(task->getAssignedTo()));
    }

    std::string taskJson = task->toJSON(
        getUserNameOrId(task->getAssignedBy()),
        getUserNameOrId(task->getAssignedTo()),
        getUserRoleOrEmpty(task->getAssignedTo()));

    std::ostringstream oss;
    oss << "{\"success\":true,"
        << "\"message\":\"" << User::escapeJSON(headNotified ? notificationMsg : "Task updated successfully.") << "\","
        << "\"headNotified\":" << (headNotified ? "true" : "false") << ","
        << "\"task\":" << taskJson << "}";

    return {200, oss.str()};
}

size_t EMSController::getUserCount() const {
    return users.size();
}

size_t EMSController::getTaskCount() const {
    return tasks.size();
}
