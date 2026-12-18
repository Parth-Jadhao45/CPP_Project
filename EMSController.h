#ifndef EMS_CONTROLLER_H
#define EMS_CONTROLLER_H

#include "User.h"
#include "Task.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * Simple HTTP/API result wrapper returned by EMSController methods.
 */
struct ApiResult {
    int statusCode;
    std::string jsonBody;
};

/**
 * Lightweight JSON key-value map for parsing flat JSON request bodies.
 */
struct JsonRequest {
    std::map<std::string, std::string> strings;
    std::map<std::string, double> numbers;
    std::map<std::string, bool> bools;
    std::map<std::string, std::vector<std::string>> arrays;

    bool hasString(const std::string& key) const;
    bool hasNumber(const std::string& key) const;
    bool hasArray(const std::string& key) const;
    std::string getString(const std::string& key, const std::string& fallback = "") const;
    double getNumber(const std::string& key, double fallback = 0.0) const;
    int getInt(const std::string& key, int fallback = 0) const;
    std::vector<std::string> getArray(const std::string& key) const;
};

/**
 * System Controller Class: EMSController
 * Owns collections of User (polymorphic pointers) and Task objects,
 * enforces Role-Based Access Control (RBAC), and handles CSV persistence via <fstream>.
 */
class EMSController {
private:
    std::vector<std::unique_ptr<User>> users;
    std::vector<Task> tasks;
    std::string usersFilePath;
    std::string tasksFilePath;
    std::string logsFilePath;

    // Factory & lookup helpers
    std::unique_ptr<User> createUserByRole(const std::string& id,
                                           const std::string& name,
                                           const std::string& email,
                                           const std::string& password,
                                           const std::string& role,
                                           const std::string& department,
                                           const std::string& designation,
                                           double salary) const;

    const User* findUserById(const std::string& id) const;
    User* findUserByIdMutable(const std::string& id);
    const User* findUserByEmail(const std::string& email) const;
    Task* findTaskById(const std::string& taskId);
    std::string getUserNameOrId(const std::string& userId) const;
    std::string getUserRoleOrEmpty(const std::string& userId) const;
    std::vector<std::string> resolveUserNames(const std::vector<std::string>& userIds) const;

    std::string generateNextUserId(const std::string& role) const;
    std::string generateNextTaskId() const;

    // Persistence helpers
    void seedDefaultUsers();
    void seedDefaultTasks();
    bool loadUsers();
    bool saveUsers() const;
    bool loadTasks();
    bool saveTasks() const;
    void logActivity(const std::string& userId,
                     const std::string& name,
                     const std::string& role,
                     const std::string& action,
                     const std::string& details) const;

    // Parent task progress synchronization
    void syncParentTaskProgress(const std::string& parentTaskId);

    // String & CSV utilities
    static std::string toLower(const std::string& s);
    static std::string trim(const std::string& s);
    static std::vector<std::string> splitAndTrim(const std::string& s, char delim);
    static std::vector<std::string> parseCSVLine(const std::string& line);
    static std::string makeErrorJSON(const std::string& message);

public:
    EMSController(const std::string& usersFile = "users.csv",
                  const std::string& tasksFile = "tasks.csv",
                  const std::string& logsFile = "logs.csv");

    // Initialize storage (loads existing CSVs or creates seed data on first run)
    void initialize();

    // Parse flat JSON object body into JsonRequest
    static bool parseJSON(const std::string& body, JsonRequest& out);

    // Core REST Endpoint Handlers
    ApiResult login(const std::string& email,
                    const std::string& password,
                    const std::string& role) const;

    ApiResult logout(const std::string& userId,
                     const std::string& name,
                     const std::string& role) const;

    ApiResult getLogs(const std::string& role) const;

    ApiResult getDashboard(const std::string& role,
                           const std::string& userId) const;

    ApiResult addUser(const std::string& requesterId,
                      const std::string& requesterRole,
                      const std::string& name,
                      const std::string& email,
                      const std::string& password,
                      const std::string& targetRole,
                      const std::string& department,
                      const std::string& designation,
                      double salary);

    ApiResult deleteUser(const std::string& requesterId,
                         const std::string& requesterRole,
                         const std::string& targetUserId);

    ApiResult assignTask(const std::string& requesterId,
                         const std::string& requesterRole,
                         const std::string& title,
                         const std::string& description,
                         const std::string& assignedTo,
                         const std::string& parentTaskId,
                         const std::string& deadline,
                         const std::string& priority);

    ApiResult assignTask(const std::string& requesterId,
                         const std::string& requesterRole,
                         const std::string& title,
                         const std::string& description,
                         const std::vector<std::string>& assignedToIds,
                         const std::string& parentTaskId,
                         const std::string& deadline,
                         const std::string& priority);

    ApiResult updateTask(const std::string& requesterId,
                         const std::string& requesterRole,
                         const std::string& taskId,
                         const std::string& action,
                         const std::string& status,
                         int progressPercent,
                         bool hasProgress);

    // Diagnostic helpers
    size_t getUserCount() const;
    size_t getTaskCount() const;
};

#endif // EMS_CONTROLLER_H
