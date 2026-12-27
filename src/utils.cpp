#include "common.h"

string trim(string value) {

    size_t start = value.find_first_not_of(" \t\r\n");

    if (start == string::npos) {
        return "";
    }

    size_t end = value.find_last_not_of(" \t\r\n");

    return value.substr(start, end - start + 1);
}

string toLowerCase(string value) {

    transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c) {
            return tolower(c);
        }
    );

    return value;
}

string escapeHTML(string value) {

    string result;

    for (char c : value) {

        switch (c) {

            case '&':
                result += "&amp;";
                break;

            case '<':
                result += "&lt;";
                break;

            case '>':
                result += "&gt;";
                break;

            case '"':
                result += "&quot;";
                break;

            case '\'':
                result += "&#39;";
                break;

            default:
                result += c;
        }
    }

    return result;
}

string getStatusMessage(int statusCode) {

    switch (statusCode) {

        case 200: return "OK";
        case 201: return "Created";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 413: return "Content Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";

        default: return "Unknown";
    }
}
