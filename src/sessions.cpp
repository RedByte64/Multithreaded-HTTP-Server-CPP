#include "common.h"

bool generateSessionID(string& sessionID) {

    unsigned char randomBytes[32];

    NTSTATUS status = BCryptGenRandom(
        NULL,
        randomBytes,
        sizeof(randomBytes),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    );

    if (status < 0) {
        return false;
    }

    stringstream ss;

    ss << hex << setfill('0');

    for (unsigned char byte : randomBytes) {

        ss << setw(2) << (int)byte;
    }

    sessionID = ss.str();

    return true;
}

bool createSession(int userID, string& sessionID) {

    while (true) {

        if (!generateSessionID(sessionID)) {
            return false;
        }

        unique_lock<mutex> lock(sessionMutex);

        if (sessions.find(sessionID) == sessions.end()) {

            sessions.emplace(sessionID, userID);

            return true;
        }
    }
}

string getCookieValue(
    const string& request,
    const string& cookieName
) {

    size_t headerEnd = request.find("\r\n\r\n");

    if (headerEnd == string::npos) {
        return "";
    }

    size_t position = 0;

    while (position < headerEnd) {

        size_t lineEnd = request.find("\r\n", position);

        if (lineEnd == string::npos || lineEnd > headerEnd) {
            lineEnd = headerEnd;
        }

        string line = request.substr(
            position,
            lineEnd - position
        );

        size_t colon = line.find(':');

        if (colon != string::npos) {

            string headerName = toLowerCase(
                trim(line.substr(0, colon))
            );

            if (headerName == "cookie") {

                string cookies = line.substr(colon + 1);

                size_t start = 0;

                while (start < cookies.size()) {

                    size_t end = cookies.find(';', start);

                    if (end == string::npos) {
                        end = cookies.size();
                    }

                    string cookie = trim(
                        cookies.substr(start, end - start)
                    );

                    size_t equalPosition = cookie.find('=');

                    if (equalPosition != string::npos) {

                        string name = trim(
                            cookie.substr(0, equalPosition)
                        );

                        string value = trim(
                            cookie.substr(equalPosition + 1)
                        );

                        if (name == cookieName) {
                            return value;
                        }
                    }

                    start = end + 1;
                }
            }
        }

        position = lineEnd + 2;
    }

    return "";
}

bool isSessionValid(
    const string& sessionID,
    int& userID
) {

    if (sessionID.empty()) {
        return false;
    }

    unique_lock<mutex> lock(sessionMutex);

    auto it = sessions.find(sessionID);

    if (it == sessions.end()) {
        return false;
    }

    userID = it->second;

    return true;
}
