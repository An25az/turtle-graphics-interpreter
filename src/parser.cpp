#include "parser.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace turtle {

using namespace std;

namespace {

struct Token {
    string_view text;
    size_t line;
    size_t column;

    runtime_error error(const string& message) const {
        return runtime_error("Line " + to_string(line) + ", column "+ to_string(column) + ": " + message);
    }
};

class Parser {
public:
    explicit Parser(string_view text) : remaining(text) {
        if (remaining.substr(0, 3) == "\xef\xbb\xbf") {
            remaining.remove_prefix(3);
        }
    }

    Program block(unsigned depth) {
        Program program;

        while (true) {
            const auto token = next();

            if (token.text.empty() || token.text == "}") {
                if (depth > 0 && token.text.empty()) { // so that means the file ended while we were still inside a repeat.
                    throw token.error("Expected '}' to close REPEAT.");
                }

                if (depth == 0 && token.text == "}") {
                    throw token.error("Unexpected '}'.");
                }

                return program;
            }

            program.push_back(command(token, depth)); // so adding  this command to the current list.
        }
    }

private:
    string_view remaining;
    size_t line = 1;
    size_t column = 1;

    Token next() {
        while (!remaining.empty()) {
            const char ch = remaining.front();

            if (ch == '#') { // so will Skip the rest of the line when a comment starts.
                const auto end = remaining.find_first_of("\r\n");
                const auto length = min(end, remaining.size());

                remaining.remove_prefix(length);
                column += length;
            } else if (ch == '\r' || ch == '\n') {
                const bool pair = ch == '\r' && remaining.substr(0, 2) == "\r\n";

                remaining.remove_prefix(pair ? 2 : 1); //to count the windows line break as one line.
                ++line;
                column = 1;
            } else if (ch == ' ' || ch == '\t' || ch == '\f' || ch == '\v') {
                remaining.remove_prefix(1);
                ++column;
            } else {
                size_t length = 1;

                if (ch != '{' && ch != '}') { // need to Keep braces separate so something like 4{ still works.
                    length = min(remaining.find_first_of(" \t\r\n\f\v{}#"),remaining.size());
                }

                const Token token{remaining.substr(0, length), line, column}; 
                remaining.remove_prefix(length);
                column += length;

                return token;
            }
        }

        return {{}, line, column};
    }

    double number(const char* quantity) {
        const auto token = next();
        auto text = token.text;

        if (!text.empty() && text.front() == '+') {
            text.remove_prefix(1);
        }

        double value{};

        if (!text.empty() && text.front() != '-') {
            const auto end = text.data() + text.size();
            const auto result = from_chars(text.data(), end, value);

            if (result.ec == errc{} && result.ptr == end && isfinite(value)) { 
                return value;
            }
        }

        throw token.error(string("Expected a finite, nonnegative ") + quantity + ".");
    }

    unsigned repeatCount() {
        const auto token = next();
        unsigned value{};

        if (!token.text.empty()) {
            const auto end = token.text.data() + token.text.size();
            const auto result = from_chars(token.text.data(), end, value);

            if (result.ec == errc{} && result.ptr == end && value <= 2147483647u) {
                return value;
            }
        }

        throw token.error("Expected an integer REPEAT count from 0 to 2147483647.");
    }

    unique_ptr<const Command> command(const Token& token, unsigned depth) {
        string name(token.text);

        transform(name.begin(), name.end(), name.begin(), [](char ch) {
            return ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
        }); // so it will allow forward and FORWARD work the same way.

        if (name == "FORWARD") {
            return make_unique<Move>(token.line, number("distance"));
        }

        if (name == "BACKWARD") {
            return make_unique<Move>(token.line, -number("distance")); 
        }

        if (name == "LEFT") {
            return make_unique<Turn>(token.line, number("angle"));
        }

        if (name == "RIGHT") {
            return make_unique<Turn>(token.line, -number("angle")); 
        }

        if (name == "PENUP") {
            return make_unique<Pen>(token.line, false);
        }

        if (name == "PENDOWN") {
            return make_unique<Pen>(token.line, true);
        }

        if (name == "REPEAT") {
            if (depth == 64) {
                throw token.error("REPEAT nesting exceeds 64 levels.");
            }

            const auto count = repeatCount();
            const auto brace = next();

            if (brace.text != "{") {
                throw brace.error("Expected '{' after REPEAT count.");
            }

            return make_unique<Repeat>(token.line, count, block(depth + 1)); 
        }

        throw token.error("Unknown command '" + string(token.text) + "'.");
    }
};

} 

Program parse(string_view text) {
    return Parser(text).block(0);
}

Program parseFile(const filesystem::path& file) {
    ifstream input(file, ios::binary);

    if (!input) {
        throw runtime_error("Could not open " + file.string());
    }

    ostringstream contents;
    contents << input.rdbuf();

    if (input.bad() || contents.bad()) {
        throw runtime_error("Could not read " + file.string());
    }

    return parse(contents.str()); 
}

} 