#include "common.h"

int main() {

    signal(SIGINT, shutdownHandler);


    // Initialize Winsock.

    WSADATA wsadata;

    if (WSAStartup(MAKEWORD(2, 2), &wsadata) != 0) {

        cout << "Winsock initialization failed\n";

        return 1;
    }


    // Initialize SQLite database.

    if (!initializeDatabase()) {

        cout << "Database initialization failed\n";

        WSACleanup();

        return 1;
    }


    // Create server socket.

    SOCKET serversocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serversocket == INVALID_SOCKET) {

        cout << "Socket creation failed\n";

        sqlite3_close(DB);
        DB = nullptr;

        WSACleanup();

        return 1;
    }


    // Configure server address.

    sockaddr_in serveraddress{};

    serveraddress.sin_family = AF_INET;

    serveraddress.sin_port = htons(8080);

    serveraddress.sin_addr.s_addr = INADDR_ANY;


    // Bind socket.

    if (bind(
        serversocket,
        (sockaddr*)&serveraddress,
        sizeof(serveraddress)
    ) == SOCKET_ERROR) {

        cout << "Bind failed\n";

        closesocket(serversocket);

        sqlite3_close(DB);
        DB = nullptr;

        WSACleanup();

        return 1;
    }


    // Listen for clients.

    if (listen(serversocket, SOMAXCONN) == SOCKET_ERROR) {

        cout << "Listen failed\n";

        closesocket(serversocket);

        sqlite3_close(DB);
        DB = nullptr;

        WSACleanup();

        return 1;
    }


    cout << "Server running at http://localhost:8080\n";


    // Create thread pool.

    vector<thread> workers(THREAD_COUNT);

    for (int i = 0; i < THREAD_COUNT; i++) {

        workers[i] = thread(workerThread, i + 1);
    }

    cout << THREAD_COUNT << " worker threads created!\n";


    // Accept clients while server is running.

    while (serverRunning) {

        fd_set readSet;

        FD_ZERO(&readSet);

        FD_SET(serversocket, &readSet);

        timeval timeout{};

        timeout.tv_sec = 1;

        timeout.tv_usec = 0;

        int ready = select(
            0,
            &readSet,
            nullptr,
            nullptr,
            &timeout
        );

        if (ready == SOCKET_ERROR) {

            if (!serverRunning) {
                break;
            }

            cout << "Select failed\n";

            break;
        }

        if (ready == 0) {
            continue;
        }

        SOCKET clientsocket = accept(
            serversocket,
            nullptr,
            nullptr
        );

        if (clientsocket == INVALID_SOCKET) {

            if (!serverRunning) {
                break;
            }

            cout << "Accept failed\n";

            continue;
        }


        // Add client to queue.

        {
            unique_lock<mutex> lock(queueMutex);

            clientQueue.push(clientsocket);
        }

        cv.notify_one();
    }


    // ========================================
    // GRACEFUL SERVER SHUTDOWN
    // ========================================

    cout << "\nShutting down server...\n";

    closesocket(serversocket);

    cv.notify_all();


    // Wait for workers to finish.

    for (int i = 0; i < THREAD_COUNT; i++) {

        if (workers[i].joinable()) {
            workers[i].join();
        }
    }


    // Close SQLite database after workers finish.

    if (DB != nullptr) {

        sqlite3_close(DB);

        DB = nullptr;
    }


    WSACleanup();

    cout << "Server stopped successfully.\n";

    return 0;
}
