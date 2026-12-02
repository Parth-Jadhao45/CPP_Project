#ifndef TASK_H
#define TASK_H

#include <string>
#include <vector>

/**
 * Class: Task
 * Represents a unit of work in the hierarchical delegation workflow:
 * Head -> Manager (parentTaskId = "") -> Employee(s) (parentTaskId = parent taskId)
 * Valid statuses: "Pending", "Delegated", "In Progress",
 *                 "Submitted by Employee", "Verified Done"
 */
class Task {
private:
    std::string taskId;
    std::string title;
    std::string description;
    std::string assignedBy;
    std::string assignedTo;
    std::vector<std::string> assignedToIds;
    std::string parentTaskId;
    std::string deadline;
    std::string priority;      // "Low", "Medium", "High", "Critical"
    int progressPercent;       // 0 to 100
    std::string status;

public:
    Task();
    Task(const std::string& taskId,
         const std::string& title,
         const std::string& description,
         const std::string& assignedBy,
         const std::string& assignedTo,
         const std::string& parentTaskId,
         const std::string& deadline,
         const std::string& priority,
         int progressPercent,
         const std::string& status,
         const std::vector<std::string>& assignedToIds = std::vector<std::string>());

    // Getters
    std::string getTaskId() const;
    std::string getTitle() const;
    std::string getDescription() const;
    std::string getAssignedBy() const;
    std::string getAssignedTo() const;
    std::vector<std::string> getAssignedToIds() const;
    std::string getParentTaskId() const;
    std::string getDeadline() const;
    std::string getPriority() const;
    int getProgressPercent() const;
    std::string getStatus() const;

    // Setters
    void setTaskId(const std::string& taskId);
    void setTitle(const std::string& title);
    void setDescription(const std::string& description);
    void setAssignedBy(const std::string& assignedBy);
    void setAssignedTo(const std::string& assignedTo);
    void setAssignedToIds(const std::vector<std::string>& ids);
    void setParentTaskId(const std::string& parentTaskId);
    void setDeadline(const std::string& deadline);
    void setPriority(const std::string& priority);
    void setProgressPercent(int progress);
    void setStatus(const std::string& status);

    // Serialization
    std::string toJSON() const;
    std::string toJSON(const std::string& assignedByName,
                       const std::string& assignedToName,
                       const std::string& assignedToRole) const;
    std::string toJSON(const std::string& assignedByName,
                       const std::string& assignedToName,
                       const std::string& assignedToRole,
                       const std::vector<std::string>& assignedToNames) const;
    std::string toCSV() const;

    static bool isValidStatus(const std::string& status);
};

#endif // TASK_H
