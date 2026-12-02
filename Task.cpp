#include "Task.h"
#include "User.h"
#include <sstream>

Task::Task()
    : taskId(""), title(""), description(""), assignedBy(""), assignedTo(""),
      parentTaskId(""), deadline(""), priority("Medium"),
      progressPercent(0), status("Pending") {}

Task::Task(const std::string& taskId,
           const std::string& title,
           const std::string& description,
           const std::string& assignedBy,
           const std::string& assignedTo,
           const std::string& parentTaskId,
           const std::string& deadline,
           const std::string& priority,
           int progressPercent,
           const std::string& status,
           const std::vector<std::string>& assignedToIds)
    : taskId(taskId), title(title), description(description),
      assignedBy(assignedBy), assignedTo(assignedTo),
      assignedToIds(assignedToIds),
      parentTaskId(parentTaskId), deadline(deadline),
      priority(priority.empty() ? "Medium" : priority),
      progressPercent(progressPercent < 0 ? 0 : (progressPercent > 100 ? 100 : progressPercent)),
      status(isValidStatus(status) ? status : "Pending") {
    if (this->assignedToIds.empty() && !this->assignedTo.empty()) {
        this->assignedToIds.push_back(this->assignedTo);
    }
}

std::string Task::getTaskId() const { return taskId; }
std::string Task::getTitle() const { return title; }
std::string Task::getDescription() const { return description; }
std::string Task::getAssignedBy() const { return assignedBy; }
std::string Task::getAssignedTo() const { return assignedTo; }

std::vector<std::string> Task::getAssignedToIds() const {
    if (!assignedToIds.empty()) {
        return assignedToIds;
    }
    if (!assignedTo.empty()) {
        return std::vector<std::string>(1, assignedTo);
    }
    return std::vector<std::string>();
}

std::string Task::getParentTaskId() const { return parentTaskId; }
std::string Task::getDeadline() const { return deadline; }
std::string Task::getPriority() const { return priority; }
int Task::getProgressPercent() const { return progressPercent; }
std::string Task::getStatus() const { return status; }

void Task::setTaskId(const std::string& taskId) { this->taskId = taskId; }
void Task::setTitle(const std::string& title) { this->title = title; }
void Task::setDescription(const std::string& description) { this->description = description; }
void Task::setAssignedBy(const std::string& assignedBy) { this->assignedBy = assignedBy; }
void Task::setAssignedTo(const std::string& assignedTo) { this->assignedTo = assignedTo; }
void Task::setAssignedToIds(const std::vector<std::string>& ids) { this->assignedToIds = ids; }
void Task::setParentTaskId(const std::string& parentTaskId) { this->parentTaskId = parentTaskId; }
void Task::setDeadline(const std::string& deadline) { this->deadline = deadline; }
void Task::setPriority(const std::string& priority) { this->priority = priority; }

void Task::setProgressPercent(int progress) {
    if (progress < 0) {
        progressPercent = 0;
    } else if (progress > 100) {
        progressPercent = 100;
    } else {
        progressPercent = progress;
    }
}

void Task::setStatus(const std::string& status) {
    if (isValidStatus(status)) {
        this->status = status;
    }
}

bool Task::isValidStatus(const std::string& status) {
    return (status == "Pending" ||
            status == "Delegated" ||
            status == "In Progress" ||
            status == "Submitted by Employee" ||
            status == "Verified Done");
}

std::string Task::toJSON() const {
    return toJSON("", "", "", std::vector<std::string>());
}

std::string Task::toJSON(const std::string& assignedByName,
                         const std::string& assignedToName,
                         const std::string& assignedToRole) const {
    return toJSON(assignedByName, assignedToName, assignedToRole, std::vector<std::string>());
}

std::string Task::toJSON(const std::string& assignedByName,
                         const std::string& assignedToName,
                         const std::string& assignedToRole,
                         const std::vector<std::string>& assignedToNames) const {
    std::vector<std::string> ids = getAssignedToIds();
    std::ostringstream oss;
    oss << "{"
        << "\"taskId\":\"" << User::escapeJSON(taskId) << "\","
        << "\"title\":\"" << User::escapeJSON(title) << "\","
        << "\"description\":\"" << User::escapeJSON(description) << "\","
        << "\"assignedBy\":\"" << User::escapeJSON(assignedBy) << "\","
        << "\"assignedByName\":\"" << User::escapeJSON(assignedByName) << "\","
        << "\"assignedTo\":\"" << User::escapeJSON(assignedTo) << "\","
        << "\"assignedToName\":\"" << User::escapeJSON(assignedToName) << "\","
        << "\"assignedToRole\":\"" << User::escapeJSON(assignedToRole) << "\","
        << "\"assignedToIds\":[";
    for (size_t i = 0; i < ids.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << User::escapeJSON(ids[i]) << "\"";
    }
    oss << "],\"assignedToNames\":[";
    for (size_t i = 0; i < assignedToNames.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << User::escapeJSON(assignedToNames[i]) << "\"";
    }
    oss << "],"
        << "\"parentTaskId\":\"" << User::escapeJSON(parentTaskId) << "\","
        << "\"deadline\":\"" << User::escapeJSON(deadline) << "\","
        << "\"priority\":\"" << User::escapeJSON(priority) << "\","
        << "\"progressPercent\":" << progressPercent << ","
        << "\"status\":\"" << User::escapeJSON(status) << "\""
        << "}";
    return oss.str();
}

std::string Task::toCSV() const {
    std::vector<std::string> ids = getAssignedToIds();
    std::string joinedIds;
    for (size_t i = 0; i < ids.size(); ++i) {
        if (i > 0) joinedIds += ";";
        joinedIds += ids[i];
    }

    std::ostringstream oss;
    oss << User::escapeCSV(taskId) << ","
        << User::escapeCSV(title) << ","
        << User::escapeCSV(description) << ","
        << User::escapeCSV(assignedBy) << ","
        << User::escapeCSV(assignedTo) << ","
        << User::escapeCSV(parentTaskId) << ","
        << User::escapeCSV(deadline) << ","
        << User::escapeCSV(priority) << ","
        << progressPercent << ","
        << User::escapeCSV(status) << ","
        << User::escapeCSV(joinedIds);
    return oss.str();
}
