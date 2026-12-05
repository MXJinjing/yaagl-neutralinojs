#include <vector>
#include <string>
#include <algorithm>
#include <sstream>
#include <time.h>
#include <ctype.h>
#include <cstdint>

#include "helpers.h"
#include "lib/json/json.hpp"

using namespace std;
using json = nlohmann::json;

namespace helpers {

vector<string> split(const string &s, char delim) {
    stringstream ss(s);
    string item;
    vector<string> tokens;
    while (getline(ss, item, delim)) {
        tokens.push_back(item);
    }
    return tokens;
}

string generateToken() {
    srand(time(NULL));

    string s = "";
    static const char alphanum[] =
        "-_"
        "0123456789"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz";

    for (int i = 0; i < 48; ++i) {
        s += alphanum[rand() % (sizeof(alphanum) - 1)];
    }

    return s;
}

/*
* https://stackoverflow.com/a/14530993 - mini url decoder
*/
void urldecode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if ((*src == '%') &&
            ((a = src[1]) && (b = src[2])) &&
            (isxdigit(a) && isxdigit(b))) {
            if (a >= 'a')
                a -= 'a' - 'A';
            if (a >= 'A')
                a -= ('A' - 10);
            else
                a -= '0';
            if (b >= 'a')
                b -= 'a' - 'A';
            if (b >= 'A')
                b -= ('A' - 10);
            else
                b -= '0';
            *dst++ = 16 * a + b;
            src += 3;
        }
        else if (*src == '+') {
            *dst++ = ' ';
            src++;
        }
        else {
            *dst++ = *src++;
        }
    }
    *dst++ = '\0';
}

char* cStrCopy(const string &str) {
    char *text = new char[str.size() + 1];
    copy(str.begin(), str.end(), text);
    text[str.size()] = '\0';
    // delete[] text from the initiator
    return text;
}

bool hasRequiredFields(const json &input, const vector<string> &keys) {
    for(const string &key: keys) {
        if(!helpers::hasField(input, key)) {
            return false;
        }
    }
    return true;
}

bool hasField(const json &input, const string &key) {
    return input.contains(key) && !input[key].is_null();
}

vector<string> getModes() {
    return {"window", "browser", "cloud", "chrome"};
}

string normalizePath(string &path) {
    #if defined(_WIN32)
    replace(path.begin(), path.end(), '\\', '/');
    #endif
    return path;
}

// nlohmann::json rejects strings that are not valid UTF-8 when serializing
// them. Process output on Windows is frequently GBK-encoded, and a chunk
// boundary can also split a multi-byte code point, so replace every invalid
// byte with U+FFFD instead of letting the JSON writer abort the process.
string sanitizeUtf8(const string &input) {
    string output;
    output.reserve(input.size());

    size_t i = 0;
    const size_t length = input.size();
    while(i < length) {
        unsigned char lead = static_cast<unsigned char>(input[i]);
        if(lead < 0x80) {
            output += static_cast<char>(lead);
            ++i;
            continue;
        }

        size_t sequenceLength = 0;
        uint32_t codePoint = 0;
        if((lead & 0xE0) == 0xC0) {
            sequenceLength = 2;
            codePoint = lead & 0x1F;
        }
        else if((lead & 0xF0) == 0xE0) {
            sequenceLength = 3;
            codePoint = lead & 0x0F;
        }
        else if((lead & 0xF8) == 0xF0) {
            sequenceLength = 4;
            codePoint = lead & 0x07;
        }

        bool valid = sequenceLength > 0 && i + sequenceLength <= length;
        for(size_t offset = 1; valid && offset < sequenceLength; ++offset) {
            unsigned char next = static_cast<unsigned char>(input[i + offset]);
            if((next & 0xC0) != 0x80) {
                valid = false;
                break;
            }
            codePoint = (codePoint << 6) | (next & 0x3F);
        }

        if(valid) {
            // Reject overlong encodings, UTF-16 surrogates and out-of-range
            // code points; all of them are invalid UTF-8.
            if((sequenceLength == 2 && codePoint < 0x80) ||
               (sequenceLength == 3 && codePoint < 0x800) ||
               (sequenceLength == 4 && codePoint < 0x10000) ||
               codePoint > 0x10FFFF ||
               (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
                valid = false;
            }
        }

        if(valid) {
            output.append(input, i, sequenceLength);
            i += sequenceLength;
        }
        else {
            output += "\xEF\xBF\xBD";
            ++i;
        }
    }

    return output;
}

} // namespace helpers
