#include "common.h"

void shutdownHandler(int signalNumber) {
    serverRunning = false;
}

void handleClient(SOCKET clientsocket) {

    DWORD timeout = 10000;

    setsockopt(
        clientsocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (const char*)&timeout,
        sizeof(timeout)
    );

    string request;

    int errorCode = 400;

    bool received = receiveRequest(
        clientsocket,
        request,
        errorCode
    );

    if (!received) {

        sendResponse(
            clientsocket,
            errorCode,
            "<h1>" + to_string(errorCode) +
            " " + getStatusMessage(errorCode) + "</h1>"
        );

        closesocket(clientsocket);

        return;
    }

    // Log only the request line.
    // Never print the complete request because it contains passwords.

    {
        unique_lock<mutex> lock(printMutex);

        size_t lineEnd = request.find("\r\n");

        cout << "\nHTTP request received:\n";

        cout << request.substr(0, lineEnd) << endl;
    }

    routeRequest(clientsocket, request);

    closesocket(clientsocket);
}

void workerThread(int workerID) {

    while (true) {

        SOCKET clientsocket = INVALID_SOCKET;

        {
            unique_lock<mutex> lock(queueMutex);

            cv.wait(lock, [] {

                return !clientQueue.empty() || !serverRunning;

            });

            if (clientQueue.empty() && !serverRunning) {
                return;
            }

            clientsocket = clientQueue.front();

            clientQueue.pop();
        }

        {
            unique_lock<mutex> lock(printMutex);

            cout << "\nWorker " << workerID
                 << " is handling a client.\n";
        }

        handleClient(clientsocket);
    }
}
