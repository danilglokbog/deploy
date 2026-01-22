#include "json.h"
#include "utils.h"
#include <stdexcept>
using namespace std;
JsonValue::JsonValue() : type_(Null), boolVal_(false), numVal_(0) {}
JsonValue::JsonValue(bool v) : type_(Bool), boolVal_(v), numVal_(0) {}
JsonValue::JsonValue(int v) : type_(Number), boolVal_(false), numVal_(v) {}
JsonValue::JsonValue(long v) : type_(Number), boolVal_(false), numVal_(v) {}
JsonValue::JsonValue(long long v) : type_(Number), boolVal_(false), numVal_(static_cast<double>(v)) {}
JsonValue::JsonValue(double v) : type_(Number), boolVal_(false), numVal_(v) {}
JsonValue::JsonValue(const char* v) : type_(String), boolVal_(false), numVal_(0), strVal_(v) {}
JsonValue::JsonValue(const string& v) : type_(String), boolVal_(false), numVal_(0), strVal_(v) {}
JsonValue::JsonValue(const JsonArray& v) : type_(Array), boolVal_(false), numVal_(0), arrVal_(v) {}
JsonValue::JsonValue(const JsonObject& v) : type_(Object), boolVal_(false), numVal_(0), objVal_(v) {}

JsonValue::Type JsonValue::getType() const { return type_; }
bool JsonValue::isNull() const { return type_ == Null; }
bool JsonValue::isBool() const { return type_ == Bool; }
bool JsonValue::isNumber() const { return type_ == Number; }
bool JsonValue::isString() const { return type_ == String; }
bool JsonValue::isArray() const { return type_ == Array; }
bool JsonValue::isObject() const { return type_ == Object; }

bool JsonValue::as_bool() const { return boolVal_; }
double JsonValue::as_number() const { return numVal_; }
int JsonValue::as_int() const { return static_cast<int>(numVal_); }
const string& JsonValue::as_string() const { return strVal_; }
const JsonArray& JsonValue::as_array() const { return arrVal_; }
const JsonObject& JsonValue::as_object() const { return objVal_; }
JsonArray& JsonValue::as_array_mut() { return arrVal_; }
JsonObject& JsonValue::as_object_mut() { return objVal_; }

JsonValue& JsonValue::operator[](const string& key) {
    if (type_ != Object) { type_ = Object; objVal_.clear(); }
    return objVal_[key];
}

JsonValue& JsonValue::operator[](size_t index) {
    if (type_ != Array) { type_ = Array; arrVal_.clear(); }
    if (index >= arrVal_.size()) arrVal_.resize(index + 1);
    return arrVal_[index];
}

bool JsonValue::has(const string& key) const {
    return type_ == Object && objVal_.find(key) != objVal_.end();
}

const JsonValue& JsonValue::get(const string& key) const {
    static JsonValue nullValue;
    if (type_ != Object) return nullValue;
    auto it = objVal_.find(key);
    return it != objVal_.end() ? it->second : nullValue;
}

void JsonValue::push_back(const JsonValue& v) {
    if (type_ != Array) { type_ = Array; arrVal_.clear(); }
    arrVal_.push_back(v);
}

size_t JsonValue::size() const {
    if (type_ == Array) return arrVal_.size();
    if (type_ == Object) return objVal_.size();
    return 0;
}

string JsonValue::to_string() const {
    ostringstream oss;
    serializeTo(oss);
    return oss.str();
}

string JsonValue::serialize() const {
    return to_string();
}

void JsonValue::serializeTo(ostringstream& oss) const {
    switch (type_) {
        case Null: oss << "null"; break;
        case Bool: oss << (boolVal_ ? "true" : "false"); break;
        case Number:
            if (numVal_ == static_cast<long long>(numVal_))
                oss << static_cast<long long>(numVal_);
            else
                oss << numVal_;
            break;
        case String:
            oss << "\"" << escapeJsonString(strVal_) << "\"";
            break;
        case Array:
            oss << "[";
            for (size_t i = 0; i < arrVal_.size(); ++i) {
                if (i > 0) oss << ",";
                arrVal_[i].serializeTo(oss);
            }
            oss << "]";
            break;
        case Object:
            oss << "{";
            bool first = true;
            for (const auto& kv : objVal_) {
                if (!first) oss << ",";
                first = false;
                oss << "\"" << escapeJsonString(kv.first) << "\":";
                kv.second.serializeTo(oss);
            }
            oss << "}";
            break;
    }
}

JsonParser::JsonParser(const string& s) : input(s), pos(0) {}

void JsonParser::skipWhitespace() {
    while (pos < input.size() && (input[pos] == ' ' || input[pos] == '\t' || input[pos] == '\n' || input[pos] == '\r'))
        ++pos;
}

char JsonParser::peek() { skipWhitespace(); return pos < input.size() ? input[pos] : '\0'; }
char JsonParser::get() { skipWhitespace(); return pos < input.size() ? input[pos++] : '\0'; }

string JsonParser::parseStringValue() {
    if (get() != '"') throw runtime_error("Expected '\"'");
    string result;
    while (pos < input.size()) {
        char c = input[pos++];
        if (c == '"') return result;
        if (c == '\\' && pos < input.size()) {
            c = input[pos++];
            switch (c) {
                case '"': case '\\': case '/': result += c; break;
                case 'b': result += '\b'; break;
                case 'f': result += '\f'; break;
                case 'n': result += '\n'; break;
                case 'r': result += '\r'; break;
                case 't': result += '\t'; break;
                case 'u':
                    if (pos + 4 <= input.size()) {
                        int code = stoi(input.substr(pos, 4), nullptr, 16);
                        result += static_cast<char>(code);
                        pos += 4;
                    }
                    break;
                default: result += c;
            }
        } else {
            result += c;
        }
    }
    throw runtime_error("Unterminated string");
}

JsonValue JsonParser::parseValue() {
    char c = peek();
    if (c == '"') return JsonValue(parseStringValue());
    if (c == '{') return parseObject();
    if (c == '[') return parseArray();
    if (c == 't') { pos += 4; return JsonValue(true); }
    if (c == 'f') { pos += 5; return JsonValue(false); }
    if (c == 'n') { pos += 4; return JsonValue(); }
    if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
    throw runtime_error("Unexpected character");
}

JsonValue JsonParser::parseNumber() {
    skipWhitespace();
    size_t start = pos;
    if (input[pos] == '-') ++pos;
    while (pos < input.size() && input[pos] >= '0' && input[pos] <= '9') ++pos;
    if (pos < input.size() && input[pos] == '.') {
        ++pos;
        while (pos < input.size() && input[pos] >= '0' && input[pos] <= '9') ++pos;
    }
    if (pos < input.size() && (input[pos] == 'e' || input[pos] == 'E')) {
        ++pos;
        if (pos < input.size() && (input[pos] == '+' || input[pos] == '-')) ++pos;
        while (pos < input.size() && input[pos] >= '0' && input[pos] <= '9') ++pos;
    }
    return JsonValue(stod(input.substr(start, pos - start)));
}

JsonValue JsonParser::parseArray() {
    get();
    JsonArray arr;
    if (peek() == ']') { get(); return JsonValue(arr); }
    while (true) {
        arr.push_back(parseValue());
        char c = get();
        if (c == ']') return JsonValue(arr);
        if (c != ',') throw runtime_error("Expected ',' or ']'");
    }
}

JsonValue JsonParser::parseObject() {
    get();
    JsonObject obj;
    if (peek() == '}') { get(); return JsonValue(obj); }
    while (true) {
        string key = parseStringValue();
        if (get() != ':') throw runtime_error("Expected ':'");
        obj[key] = parseValue();
        char c = get();
        if (c == '}') return JsonValue(obj);
        if (c != ',') throw runtime_error("Expected ',' or '}'");
    }
}

JsonValue JsonParser::parse() {
    JsonValue result = parseValue();
    skipWhitespace();
    return result;
}

JsonValue JsonParser::parseJson(const string& s) {
    JsonParser parser(s);
    return parser.parse();
}

JsonValue JsonParser::parse(const string& s) {
    JsonParser parser(s);
    return parser.parse();
}
