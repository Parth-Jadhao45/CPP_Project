#include "EMSController.h"
#include "httplib.h"
#include <fstream>
#include <iostream>
#include <string>

static void sendApiResult(httplib::Response& res, const ApiResult& result) {
    res.status = result.statusCode;
    res.set_content(result.jsonBody, "application/json; charset=utf-8");
}

int main() {
    EMSController controller("users.csv", "tasks.csv", "logs.csv");
    controller.initialize();

    httplib::Server svr;

    // Serve static frontend files from ./public (with fallback to ../public)
    std::string publicDir = "./public";
    {
        std::ifstream testIdx("./public/index.html");
        if (!testIdx.is_open()) {
            std::ifstream parentIdx("../public/index.html");
            if (parentIdx.is_open()) {
                publicDir = "../public";
            }
        }
    }
    svr.set_mount_point("/", publicDir);

    svr.Get("/favicon.ico", [&](const httplib::Request& /*req*/, httplib::Response& res) {
        res.status = 204;
    });

    // Health check endpoint
    svr.Get("/api/health", [&](const httplib::Request& /*req*/, httplib::Response& res) {
        res.status = 200;
        res.set_content("{\"status\":\"ok\",\"service\":\"EMS Backend C++17\"}",
                        "application/json; charset=utf-8");
    });

    // POST /api/login
    svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) {
        JsonRequest json;
        if (!EMSController::parseJSON(req.body, json)) {
            sendApiResult(res, {400, "{\"success\":false,\"error\":\"Invalid JSON payload.\"}"});
            return;
        }
        ApiResult result = controller.login(
            json.getString("email"),
            json.getString("password"),
            json.getString("role"));
        sendApiResult(res, result);
    });

    // POST /api/logout
    svr.Post("/api/logout", [&](const httplib::Request& req, httplib::Response& res) {
        JsonRequest json;
        if (!EMSController::parseJSON(req.body, json)) {
            sendApiResult(res, {400, "{\"success\":false,\"error\":\"Invalid JSON payload.\"}"});
            return;
        }
        ApiResult result = controller.logout(
            json.getString("userId"),
            json.getString("name"),
            json.getString("role"));
        sendApiResult(res, result);
    });

    // GET /api/logs?role=Head
    svr.Get("/api/logs", [&](const httplib::Request& req, httplib::Response& res) {
        std::string role = req.get_param_value("role");
        ApiResult result = controller.getLogs(role);
        sendApiResult(res, result);
    });

    // GET /api/dashboard?role=...&userId=...
    svr.Get("/api/dashboard", [&](const httplib::Request& req, httplib::Response& res) {
        std::string role = req.get_param_value("role");
        std::string userId = req.get_param_value("userId");
        ApiResult result = controller.getDashboard(role, userId);
        sendApiResult(res, result);
    });

    // POST /api/users/add
    svr.Post("/api/users/add", [&](const httplib::Request& req, httplib::Response& res) {
        JsonRequest json;
        if (!EMSController::parseJSON(req.body, json)) {
            sendApiResult(res, {400, "{\"success\":false,\"error\":\"Invalid JSON payload.\"}"});
            return;
        }
        std::string targetRole = json.hasString("targetRole")
                                     ? json.getString("targetRole")
                                     : json.getString("role");

        ApiResult result = controller.addUser(
            json.getString("requesterId"),
            json.getString("requesterRole"),
            json.getString("name"),
            json.getString("email"),
            json.getString("password"),
            targetRole,
            json.getString("department"),
            json.getString("designation"),
            json.getNumber("salary", 0.0));
        sendApiResult(res, result);
    });

    // POST /api/users/delete
    svr.Post("/api/users/delete", [&](const httplib::Request& req, httplib::Response& res) {
        JsonRequest json;
        if (!EMSController::parseJSON(req.body, json)) {
            sendApiResult(res, {400, "{\"success\":false,\"error\":\"Invalid JSON payload.\"}"});
            return;
        }
        std::string targetId = json.getString("targetUserId");
        if (targetId.empty()) targetId = json.getString("userId");
        if (targetId.empty()) targetId = json.getString("id");

        ApiResult result = controller.deleteUser(
            json.getString("requesterId"),
            json.getString("requesterRole"),
            targetId);
        sendApiResult(res, result);
    });

    // POST /api/tasks/assign
    svr.Post("/api/tasks/assign", [&](const httplib::Request& req, httplib::Response& res) {
        JsonRequest json;
        if (!EMSController::parseJSON(req.body, json)) {
            sendApiResult(res, {400, "{\"success\":false,\"error\":\"Invalid JSON payload.\"}"});
            return;
        }
        std::vector<std::string> targetIds = json.getArray("assignedToIds");
        if (targetIds.empty()) {
            targetIds = json.getArray("assignedTo");
        }
        ApiResult result = controller.assignTask(
            json.getString("requesterId"),
            json.getString("requesterRole"),
            json.getString("title"),
            json.getString("description"),
            targetIds,
            json.getString("parentTaskId"),
            json.getString("deadline"),
            json.getString("priority"));
        sendApiResult(res, result);
    });

    // POST /api/tasks/update
    svr.Post("/api/tasks/update", [&](const httplib::Request& req, httplib::Response& res) {
        JsonRequest json;
        if (!EMSController::parseJSON(req.body, json)) {
            sendApiResult(res, {400, "{\"success\":false,\"error\":\"Invalid JSON payload.\"}"});
            return;
        }

        bool hasProgress = json.hasNumber("progressPercent") || json.hasNumber("progress");
        int progress = json.hasNumber("progressPercent")
                           ? json.getInt("progressPercent", 0)
                           : json.getInt("progress", 0);

        ApiResult result = controller.updateTask(
            json.getString("requesterId"),
            json.getString("requesterRole"),
            json.getString("taskId"),
            json.getString("action"),
            json.getString("status"),
            progress,
            hasProgress);
        sendApiResult(res, result);
    });

    std::cout << "====================================================\n";
    std::cout << " Employee Management System (C++17 OOP Backend)\n";
    std::cout << " Loaded Users : " << controller.getUserCount() << "\n";
    std::cout << " Loaded Tasks : " << controller.getTaskCount() << "\n";
    std::cout << " Listening on : http://localhost:8080\n";
    std::cout << "====================================================\n";

    if (!svr.listen("0.0.0.0", 8080)) {
        std::cerr << "Error: Failed to start HTTP server on port 8080.\n";
        return 1;
    }

    return 0;
}
