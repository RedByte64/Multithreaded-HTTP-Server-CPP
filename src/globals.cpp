#include "common.h"

// Thread pool
queue<SOCKET> clientQueue;
mutex queueMutex;
mutex printMutex;
condition_variable cv;
const int THREAD_COUNT = 4;

// Server configuration
const size_t MAX_REQUEST_SIZE = 1024 * 1024;
const size_t MAX_STATIC_FILE_SIZE = 10 * 1024 * 1024;
atomic<bool> serverRunning(true);

// SQLite database
sqlite3* DB = nullptr;
mutex databaseMutex;

// Session management
unordered_map<string, int> sessions;
mutex sessionMutex;
