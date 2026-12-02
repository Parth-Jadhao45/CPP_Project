#ifndef HTTPLIB_H
#define HTTPLIB_H

/*
 * Lightweight, Cross-Platform Single-Header HTTP/1.1 Server Library
 * Compatible with C++17 on Windows (MinGW GCC 6.3+ / MinGW-w64) and POSIX (Linux / macOS).
 * Zero external dependencies beyond OS sockets (-lws2_32 on Windows, -lpthread on Linux/macOS).
 */

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #include <process.h>
  typedef SOCKET socket_t;
  #define INVALID_SOCK INVALID_SOCKET
#else
  #include <arpa/inet.h>
  #include <netdb.h>
  #include <netinet/in.h>
  #include <pthread.h>
  #include <signal.h>
  #include <sys/socket.h>
  #include <sys/types.h>
  #include <unistd.h>
  typedef int socket_t;
  #define INVALID_SOCK (-1)
#endif

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace httplib {

struct Request {
    std::string method;
    std::string path;
    std::string body;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> params;

    bool has_param(const std::string& key) const {
        return params.find(key) != params.end();
    }

    std::string get_param_value(const std::string& key) const {
        std::map<std::string, std::string>::const_iterator it = params.find(key);
        return (it != params.end()) ? it->second : "";
    }

    std::string get_header_value(const std::string& key) const {
        std::string lowerKey = key;
        for (size_t i = 0; i < lowerKey.size(); ++i) {
            lowerKey[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(lowerKey[i])));
        }
        std::map<std::string, std::string>::const_iterator it = headers.find(lowerKey);
        return (it != headers.end()) ? it->second : "";
    }
};

struct Response {
    int status;
    std::string body;
    std::map<std::string, std::string> headers;

    Response() : status(200) {}

    void set_header(const std::string& key, const std::string& value) {
        headers[key] = value;
    }

    void set_content(const std::string& content, const std::string& content_type) {
        body = content;
        headers["Content-Type"] = content_type;
    }
};

class Server {
public:
    typedef std::function<void(const Request&, Response&)> Handler;

private:
    struct MountPoint {
        std::string mount;
        std::string dir;
    };

    std::map<std::string, Handler> getHandlers;
    std::map<std::string, Handler> postHandlers;
    std::map<std::string, Handler> optionsHandlers;
    std::vector<MountPoint> mountPoints;

    socket_t listenSocket;
    volatile bool running;

#ifdef _WIN32
    CRITICAL_SECTION dispatchMutex;
#else
    pthread_mutex_t dispatchMutex;
#endif

    struct ClientTask {
        Server* server;
        socket_t clientSock;
    };

    void lockDispatch() {
#ifdef _WIN32
        EnterCriticalSection(&dispatchMutex);
#else
        pthread_mutex_lock(&dispatchMutex);
#endif
    }

    void unlockDispatch() {
#ifdef _WIN32
        LeaveCriticalSection(&dispatchMutex);
#else
        pthread_mutex_unlock(&dispatchMutex);
#endif
    }

    static void closeSocket(socket_t sock) {
        if (sock == INVALID_SOCK) return;
#ifdef _WIN32
        closesocket(sock);
#else
        close(sock);
#endif
    }

    static std::string toLower(const std::string& s) {
        std::string out = s;
        for (size_t i = 0; i < out.size(); ++i) {
            out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
        }
        return out;
    }

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
        size_t b = s.size();
        while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
        return s.substr(a, b - a);
    }

    static std::string urlDecode(const std::string& src) {
        std::string out;
        out.reserve(src.size());
        for (size_t i = 0; i < src.size(); ++i) {
            if (src[i] == '%' && i + 2 < src.size()) {
                int hexVal = 0;
                std::istringstream iss(src.substr(i + 1, 2));
                if (iss >> std::hex >> hexVal) {
                    out += static_cast<char>(hexVal);
                    i += 2;
                    continue;
                }
            } else if (src[i] == '+') {
                out += ' ';
                continue;
            }
            out += src[i];
        }
        return out;
    }

    static void parseQueryParams(const std::string& query, std::map<std::string, std::string>& out) {
        size_t start = 0;
        while (start < query.size()) {
            size_t amp = query.find('&', start);
            if (amp == std::string::npos) amp = query.size();
            std::string pair = query.substr(start, amp - start);
            if (!pair.empty()) {
                size_t eq = pair.find('=');
                if (eq != std::string::npos) {
                    out[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
                } else {
                    out[urlDecode(pair)] = "";
                }
            }
            start = amp + 1;
        }
    }

    static std::string getMimeType(const std::string& path) {
        size_t dot = path.rfind('.');
        std::string ext = (dot != std::string::npos) ? toLower(path.substr(dot)) : "";
        if (ext == ".html" || ext == ".htm") return "text/html; charset=utf-8";
        if (ext == ".css")  return "text/css; charset=utf-8";
        if (ext == ".js")   return "application/javascript; charset=utf-8";
        if (ext == ".json") return "application/json; charset=utf-8";
        if (ext == ".svg")  return "image/svg+xml";
        if (ext == ".png")  return "image/png";
        if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
        if (ext == ".ico")  return "image/x-icon";
        if (ext == ".txt")  return "text/plain; charset=utf-8";
        return "application/octet-stream";
    }

    static std::string statusText(int code) {
        switch (code) {
            case 200: return "OK";
            case 201: return "Created";
            case 204: return "No Content";
            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 409: return "Conflict";
            case 500: return "Internal Server Error";
            default:  return "OK";
        }
    }

    bool tryServeStaticFile(const Request& req, Response& res) const {
        if (req.method != "GET" && req.method != "HEAD") {
            return false;
        }
        if (req.path.find("..") != std::string::npos) {
            res.status = 403;
            res.set_content("{\"error\":\"Forbidden path\"}", "application/json");
            return true;
        }

        for (size_t i = 0; i < mountPoints.size(); ++i) {
            const std::string& mount = mountPoints[i].mount;
            const std::string& dir = mountPoints[i].dir;

            if (req.path.compare(0, mount.size(), mount) != 0) {
                continue;
            }

            std::string relPath = req.path.substr(mount.size());
            if (relPath.empty() || relPath == "/") {
                relPath = "/index.html";
            } else if (relPath[0] != '/') {
                relPath = "/" + relPath;
            }

            std::string fullPath = dir;
            if (!fullPath.empty() && fullPath.back() == '/') {
                fullPath.pop_back();
            }
            fullPath += relPath;

            std::ifstream ifs(fullPath.c_str(), std::ios::binary);
            if (!ifs.is_open()) {
                continue;
            }

            std::ostringstream buffer;
            buffer << ifs.rdbuf();
            res.status = 200;
            res.set_header("Cache-Control", "no-store");
            res.set_content(buffer.str(), getMimeType(fullPath));
            return true;
        }
        return false;
    }

    static bool sendAll(socket_t sock, const char* data, size_t len) {
        size_t sentTotal = 0;
        while (sentTotal < len) {
            int n = send(sock, data + sentTotal, static_cast<int>(len - sentTotal), 0);
            if (n <= 0) {
                return false;
            }
            sentTotal += static_cast<size_t>(n);
        }
        return true;
    }

    void handleClient(socket_t clientSock) {
        std::string raw;
        char buf[4096];
        size_t headerEnd = std::string::npos;

        // 1. Read until HTTP header terminator \r\n\r\n
        while (raw.size() < 65536) {
            int n = recv(clientSock, buf, sizeof(buf), 0);
            if (n <= 0) {
                closeSocket(clientSock);
                return;
            }
            raw.append(buf, static_cast<size_t>(n));
            headerEnd = raw.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                break;
            }
        }

        if (headerEnd == std::string::npos) {
            closeSocket(clientSock);
            return;
        }

        // 2. Parse Request Line and Headers
        Request req;
        std::string headerBlock = raw.substr(0, headerEnd);
        std::istringstream hStream(headerBlock);
        std::string requestLine;
        std::getline(hStream, requestLine);
        if (!requestLine.empty() && requestLine.back() == '\r') {
            requestLine.pop_back();
        }

        std::istringstream rlStream(requestLine);
        std::string rawTarget;
        std::string httpVersion;
        rlStream >> req.method >> rawTarget >> httpVersion;

        if (req.method.empty() || rawTarget.empty()) {
            closeSocket(clientSock);
            return;
        }

        size_t qPos = rawTarget.find('?');
        if (qPos != std::string::npos) {
            req.path = urlDecode(rawTarget.substr(0, qPos));
            parseQueryParams(rawTarget.substr(qPos + 1), req.params);
        } else {
            req.path = urlDecode(rawTarget);
        }

        std::string line;
        while (std::getline(hStream, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string k = toLower(trim(line.substr(0, colon)));
                std::string v = trim(line.substr(colon + 1));
                req.headers[k] = v;
            }
        }

        // 3. Read remaining body if Content-Length is specified
        size_t bodyStart = headerEnd + 4;
        size_t contentLength = 0;
        std::string clStr = req.get_header_value("content-length");
        if (!clStr.empty()) {
            long long parsed = std::atoll(clStr.c_str());
            if (parsed > 0 && parsed <= 16 * 1024 * 1024) {
                contentLength = static_cast<size_t>(parsed);
            }
        }

        if (raw.size() > bodyStart) {
            req.body = raw.substr(bodyStart);
        }
        while (req.body.size() < contentLength) {
            int n = recv(clientSock, buf, sizeof(buf), 0);
            if (n <= 0) {
                break;
            }
            req.body.append(buf, static_cast<size_t>(n));
        }
        if (req.body.size() > contentLength && contentLength > 0) {
            req.body.resize(contentLength);
        }

        // 4. Route Dispatch (synchronized for controller safety)
        Response res;
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        bool handled = false;
        if (req.method == "OPTIONS") {
            std::map<std::string, Handler>::iterator it = optionsHandlers.find(req.path);
            if (it != optionsHandlers.end()) {
                lockDispatch();
                it->second(req, res);
                unlockDispatch();
            } else {
                res.status = 204;
            }
            handled = true;
        } else if (req.method == "GET") {
            std::map<std::string, Handler>::iterator it = getHandlers.find(req.path);
            if (it != getHandlers.end()) {
                lockDispatch();
                it->second(req, res);
                unlockDispatch();
                handled = true;
            }
        } else if (req.method == "POST") {
            std::map<std::string, Handler>::iterator it = postHandlers.find(req.path);
            if (it != postHandlers.end()) {
                lockDispatch();
                it->second(req, res);
                unlockDispatch();
                handled = true;
            }
        }

        if (!handled) {
            handled = tryServeStaticFile(req, res);
        }

        if (!handled) {
            res.status = 404;
            res.set_content("{\"success\":false,\"error\":\"Endpoint or file not found\"}", "application/json");
        }

        // 5. Serialize and send HTTP Response
        std::ostringstream respHead;
        respHead << "HTTP/1.1 " << res.status << " " << statusText(res.status) << "\r\n"
                 << "Content-Length: " << res.body.size() << "\r\n"
                 << "Connection: close\r\n";

        if (res.headers.find("Content-Type") == res.headers.end() && !res.body.empty()) {
            respHead << "Content-Type: text/plain; charset=utf-8\r\n";
        }
        for (std::map<std::string, std::string>::const_iterator hit = res.headers.begin();
             hit != res.headers.end(); ++hit) {
            respHead << hit->first << ": " << hit->second << "\r\n";
        }
        respHead << "\r\n";

        std::string headStr = respHead.str();
        sendAll(clientSock, headStr.data(), headStr.size());
        if (!res.body.empty() && req.method != "HEAD") {
            sendAll(clientSock, res.body.data(), res.body.size());
        }

        closeSocket(clientSock);
    }

#ifdef _WIN32
    static unsigned __stdcall clientThreadProc(void* arg) {
        ClientTask* task = static_cast<ClientTask*>(arg);
        task->server->handleClient(task->clientSock);
        delete task;
        return 0;
    }
#else
    static void* clientThreadProc(void* arg) {
        ClientTask* task = static_cast<ClientTask*>(arg);
        task->server->handleClient(task->clientSock);
        delete task;
        return nullptr;
    }
#endif

public:
    Server() : listenSocket(INVALID_SOCK), running(false) {
#ifdef _WIN32
        WSADATA wsaData;
        WSAStartup(MAKEWORD(2, 2), &wsaData);
        InitializeCriticalSection(&dispatchMutex);
#else
        signal(SIGPIPE, SIG_IGN);
        pthread_mutex_init(&dispatchMutex, nullptr);
#endif
    }

    ~Server() {
        stop();
#ifdef _WIN32
        DeleteCriticalSection(&dispatchMutex);
        WSACleanup();
#else
        pthread_mutex_destroy(&dispatchMutex);
#endif
    }

    Server& Get(const std::string& pattern, Handler handler) {
        getHandlers[pattern] = handler;
        return *this;
    }

    Server& Post(const std::string& pattern, Handler handler) {
        postHandlers[pattern] = handler;
        return *this;
    }

    Server& Options(const std::string& pattern, Handler handler) {
        optionsHandlers[pattern] = handler;
        return *this;
    }

    bool set_mount_point(const std::string& mount_point, const std::string& dir) {
        MountPoint mp;
        mp.mount = mount_point;
        if (mp.mount.size() > 1 && mp.mount.back() == '/') {
            mp.mount.pop_back();
        }
        mp.dir = dir;
        mountPoints.push_back(mp);
        return true;
    }

    bool listen(const std::string& host, int port) {
        listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listenSocket == INVALID_SOCK) {
            return false;
        }

        int opt = 1;
        setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR,
                   reinterpret_cast<const char*>(&opt), sizeof(opt));

        struct sockaddr_in addr;
        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<unsigned short>(port));

        if (host.empty() || host == "0.0.0.0") {
            addr.sin_addr.s_addr = htonl(INADDR_ANY);
        } else if (host == "localhost" || host == "127.0.0.1") {
            addr.sin_addr.s_addr = inet_addr("127.0.0.1");
        } else {
            unsigned long ip = inet_addr(host.c_str());
            if (ip != INADDR_NONE) {
                addr.sin_addr.s_addr = ip;
            } else {
                struct hostent* he = gethostbyname(host.c_str());
                if (!he || !he->h_addr_list || !he->h_addr_list[0]) {
                    closeSocket(listenSocket);
                    listenSocket = INVALID_SOCK;
                    return false;
                }
                std::memcpy(&addr.sin_addr, he->h_addr_list[0], sizeof(addr.sin_addr));
            }
        }

        if (bind(listenSocket, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
            closeSocket(listenSocket);
            listenSocket = INVALID_SOCK;
            return false;
        }

        if (::listen(listenSocket, 64) != 0) {
            closeSocket(listenSocket);
            listenSocket = INVALID_SOCK;
            return false;
        }

        running = true;
        while (running) {
            struct sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            socket_t clientSock = accept(
                listenSocket, reinterpret_cast<struct sockaddr*>(&clientAddr), &clientLen);

            if (clientSock == INVALID_SOCK) {
                if (!running) break;
                continue;
            }

            ClientTask* task = new ClientTask();
            task->server = this;
            task->clientSock = clientSock;

#ifdef _WIN32
            uintptr_t th = _beginthreadex(nullptr, 0, clientThreadProc, task, 0, nullptr);
            if (th != 0) {
                CloseHandle(reinterpret_cast<HANDLE>(th));
            } else {
                handleClient(clientSock);
                delete task;
            }
#else
            pthread_t th;
            if (pthread_create(&th, nullptr, clientThreadProc, task) == 0) {
                pthread_detach(th);
            } else {
                handleClient(clientSock);
                delete task;
            }
#endif
        }

        return true;
    }

    void stop() {
        running = false;
        if (listenSocket != INVALID_SOCK) {
            closeSocket(listenSocket);
            listenSocket = INVALID_SOCK;
        }
    }
};

} // namespace httplib

#endif // HTTPLIB_H
