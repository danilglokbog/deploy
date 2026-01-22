#ifndef JSON_H
#define JSON_H

#include <string>
#include <map>
#include <vector>
#include <sstream>

class JsonValue;
using JsonObject = std::map<std::string, JsonValue>;
using JsonArray = std::vector<JsonValue>;

class JsonValue {
public:
    enum Type { Null, Bool, Number, String, Array, Object };

private:
    Type type_;
    bool boolVal_;
    double numVal_;
    std::string strVal_;
    JsonArray arrVal_;
    JsonObject objVal_;

public:
    JsonValue();
    JsonValue(bool v);
    JsonValue(int v);
    JsonValue(long v);
    JsonValue(long long v);
    JsonValue(double v);
    JsonValue(const char* v);
    JsonValue(const std::string& v);
    JsonValue(const JsonArray& v);
    JsonValue(const JsonObject& v);

    Type getType() const;
    bool isNull() const;
    bool isBool() const;
    bool isNumber() const;
    bool isString() const;
    bool isArray() const;
    bool isObject() const;

    bool as_bool() const;
    double as_number() const;
    int as_int() const;
    const std::string& as_string() const;
    const JsonArray& as_array() const;
    const JsonObject& as_object() const;
    JsonArray& as_array_mut();
    JsonObject& as_object_mut();

    JsonValue& operator[](const std::string& key);
    JsonValue& operator[](size_t index);
    bool has(const std::string& key) const;
    const JsonValue& get(const std::string& key) const;
    void push_back(const JsonValue& v);
    size_t size() const;

    std::string to_string() const;
    std::string serialize() const;
    void serializeTo(std::ostringstream& oss) const;
};

class JsonParser {
private:
    const std::string& input;
    size_t pos;

    void skipWhitespace();
    char peek();
    char get();
    std::string parseStringValue();
    JsonValue parseValue();
    JsonValue parseNumber();
    JsonValue parseArray();
    JsonValue parseObject();

public:
    JsonParser(const std::string& s);
    JsonValue parse();
    static JsonValue parseJson(const std::string& s);
    static JsonValue parse(const std::string& s);
};

#endif
