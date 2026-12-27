#pragma once

// Shared declarations for the C++ HTTP server.
#include <winsock2.h>
#include <windows.h>
#include <bcrypt.h>
#include <ws2tcpip.h>
#include <sqlite3.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <csignal>
#include <condition_variable>
#include <cstddef>
#include <climits>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <mutex>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

// Configuration
extern const int THREAD_COUNT;
extern const size_t MAX_REQUEST_SIZE;
extern const size_t MAX_STATIC_FILE_SIZE;

// Shared thread-pool state
extern queue<SOCKET> clientQueue;
extern mutex queueMutex;
extern mutex printMutex;
extern condition_variable cv;
extern atomic<bool> serverRunning;

// Database state
extern sqlite3* DB;
extern mutex databaseMutex;

// Session state
extern unordered_map<string, int> sessions;
extern mutex sessionMutex;

enum class RegistrationResult {
    SUCCESS,
    DUPLICATE_EMAIL,
    DATABASE_ERROR
};

// Utility functions
string trim(string value);
string toLowerCase(string value);
string escapeHTML(string value);
string getStatusMessage(int statusCode);

// Database functions
bool initializeDatabase();
RegistrationResult registerUser(const string& username, const string& email, const string& password);
bool authenticateUser(const string& identifier, const string& password, int& userID);

// Session functions
bool generateSessionID(string& sessionID);
bool createSession(int userID, string& sessionID);
string getCookieValue(const string& request, const string& cookieName);
bool isSessionValid(const string& sessionID, int& userID);

// HTTP functions
bool readHTML(string filename, string& html);
bool parseHeaders(string headers, size_t& contentLength, int& errorCode);
bool receiveRequest(SOCKET clientsocket, string& request, int& errorCode);
string getBody(string request);
bool decodeFormValue(const string& encoded, string& decoded);
string getFormValue(string body, string key);
bool sendResponse(SOCKET clientsocket, int statusCode, string body,
                  string extraHeaders = "", string contentType = "text/html; charset=utf-8");

// Static-file functions
bool decodeURL(string url, string& decoded);
string getContentType(string filename);
bool isInsidePublicFolder(const fs::path& root, const fs::path& file);
bool readStaticFile(string url, string& fileContent, string& contentType, int& statusCode);

// Routing and server functions
void routeRequest(SOCKET clientsocket, string request);
void shutdownHandler(int signalNumber);
void handleClient(SOCKET clientsocket);
void workerThread(int workerID);
