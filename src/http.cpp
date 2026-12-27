#include "common.h"

bool readHTML(string filename, string& html) {

    ifstream file(filename, ios::binary);

    if (!file.is_open()) {
        return false;
    }

    stringstream tempBuffer;

    tempBuffer << file.rdbuf();

    html = tempBuffer.str();

    return !file.bad();
}

bool parseHeaders(
    string headers,
    size_t& contentLength,
    int& errorCode
) {

    contentLength = 0;

    size_t lineEnd = headers.find("\r\n");

    if (lineEnd == string::npos) {
        errorCode = 400;
        return false;
    }

    size_t position = lineEnd + 2;

    bool contentLengthFound = false;

    while (position < headers.size()) {

        size_t end = headers.find("\r\n", position);

        if (end == string::npos) {
            end = headers.size();
        }

        string line = headers.substr(
            position,
            end - position
        );

        position = end + 2;

        if (line.empty()) {
            break;
        }

        size_t colon = line.find(':');

        if (colon == string::npos) {
            errorCode = 400;
            return false;
        }

        string headerName = toLowerCase(
            trim(line.substr(0, colon))
        );

        string headerValue = trim(
            line.substr(colon + 1)
        );

        if (headerName == "transfer-encoding") {
            errorCode = 501;
            return false;
        }

        if (headerName == "content-length") {

            if (contentLengthFound) {
                errorCode = 400;
                return false;
            }

            contentLengthFound = true;

            if (headerValue.empty()) {
                errorCode = 400;
                return false;
            }

            for (char c : headerValue) {

                if (!isdigit((unsigned char)c)) {
                    errorCode = 400;
                    return false;
                }
            }

            try {

                size_t parsedCharacters = 0;

                unsigned long long value = stoull(
                    headerValue,
                    &parsedCharacters
                );

                if (parsedCharacters != headerValue.size()) {
                    errorCode = 400;
                    return false;
                }

                if (value > MAX_REQUEST_SIZE) {
                    errorCode = 413;
                    return false;
                }

                contentLength = (size_t)value;
            }
            catch (...) {

                errorCode = 400;
                return false;
            }
        }
    }

    return true;
}

bool receiveRequest(
    SOCKET clientsocket,
    string& request,
    int& errorCode
) {

    char buffer[4096];

    size_t contentLength = 0;
    size_t expectedSize = 0;

    bool headersReceived = false;

    errorCode = 400;

    while (true) {

        int byteReceived = recv(
            clientsocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (byteReceived <= 0) {

            int socketError = WSAGetLastError();

            if (socketError == WSAETIMEDOUT ||
                socketError == WSAEWOULDBLOCK) {

                errorCode = 408;
            }

            return false;
        }

        request.append(buffer, byteReceived);

        if (request.size() > MAX_REQUEST_SIZE) {
            errorCode = 413;
            return false;
        }

        size_t headerEnd = request.find("\r\n\r\n");

        if (headerEnd == string::npos) {
            continue;
        }

        if (!headersReceived) {

            string headers = request.substr(0, headerEnd);

            if (!parseHeaders(
                headers,
                contentLength,
                errorCode
            )) {
                return false;
            }

            expectedSize = headerEnd + 4 + contentLength;

            if (expectedSize > MAX_REQUEST_SIZE) {
                errorCode = 413;
                return false;
            }

            headersReceived = true;
        }

        size_t bodyStart = headerEnd + 4;

        size_t receivedBody = request.size() - bodyStart;

        if (receivedBody >= contentLength) {

            request.resize(expectedSize);

            return true;
        }
    }
}

string getBody(string request) {

    size_t position = request.find("\r\n\r\n");

    if (position == string::npos) {
        return "";
    }

    return request.substr(position + 4);
}

bool decodeFormValue(
    const string& encoded,
    string& decoded
) {

    decoded.clear();

    auto hexValue = [](char c) -> int {

        if (c >= '0' && c <= '9') return c - '0';

        if (c >= 'a' && c <= 'f') return c - 'a' + 10;

        if (c >= 'A' && c <= 'F') return c - 'A' + 10;

        return -1;
    };

    for (size_t i = 0; i < encoded.size(); i++) {

        if (encoded[i] == '+') {

            decoded += ' ';
        }
        else if (encoded[i] == '%') {

            if (i + 2 >= encoded.size()) {
                return false;
            }

            int high = hexValue(encoded[i + 1]);
            int low = hexValue(encoded[i + 2]);

            if (high == -1 || low == -1) {
                return false;
            }

            char value = (high * 16) + low;

            if (value == '\0') {
                return false;
            }

            decoded += value;

            i += 2;
        }
        else {

            decoded += encoded[i];
        }
    }

    return true;
}

string getFormValue(string body, string key) {

    string searchKey = key + "=";

    size_t start = 0;

    while (start <= body.size()) {

        size_t end = body.find('&', start);

        if (end == string::npos) {
            end = body.size();
        }

        string parameter = body.substr(
            start,
            end - start
        );

        if (parameter.compare(
            0,
            searchKey.size(),
            searchKey
        ) == 0) {

            string encodedValue =
                parameter.substr(searchKey.size());

            string decodedValue;

            if (!decodeFormValue(encodedValue, decodedValue)) {
                return "";
            }

            return decodedValue;
        }

        if (end == body.size()) {
            break;
        }

        start = end + 1;
    }

    return "";
}

bool sendResponse(
    SOCKET clientsocket,
    int statusCode,
    string body,
    string extraHeaders = "",
    string contentType = "text/html; charset=utf-8"
) {

    string response =
        "HTTP/1.1 " +
        to_string(statusCode) + " " +
        getStatusMessage(statusCode) + "\r\n" +

        "Content-Type: " + contentType + "\r\n" +

        "Content-Length: " +
        to_string(body.size()) + "\r\n" +

        "Connection: close\r\n" +

        extraHeaders +

        "\r\n" +

        body;

    size_t totalSent = 0;

    while (totalSent < response.size()) {

        int remaining = (int)min(
            response.size() - totalSent,
            (size_t)INT_MAX
        );

        int bytesSent = send(
            clientsocket,
            response.data() + totalSent,
            remaining,
            0
        );

        if (bytesSent <= 0) {
            return false;
        }

        totalSent += bytesSent;
    }

    return true;
}
