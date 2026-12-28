// Json: a small reader for JSON text, enough for the level files and the saved progress.
#pragma once
#include <map>
#include <string>
#include <vector>

namespace lc {

class Json {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    // Reads JSON text. Throws std::runtime_error with a short reason if the text is not valid JSON.
    static Json parse(const std::string& text);
    // Reads a JSON file. Throws std::runtime_error if the file is missing or not valid JSON.
    static Json parseFile(const std::string& path);

    Type type() const { return type_; }
    bool isObject() const { return type_ == Type::Object; }
    bool isArray() const { return type_ == Type::Array; }
    bool isString() const { return type_ == Type::String; }
    bool isNumber() const { return type_ == Type::Number; }

    double number() const { return number_; }
    const std::string& string() const { return string_; }
    const std::vector<Json>& items() const { return items_; }                 // of an array
    const std::map<std::string, Json>& members() const { return members_; }   // of an object, sorted by name

    bool has(const std::string& name) const { return members_.count(name) > 0; }
    // The member with this name, or a null value if there is none.
    const Json& operator[](const std::string& name) const;

    // Writes text as a JSON string, with quotes and escapes.
    static std::string quote(const std::string& text);

private:
    friend class JsonReader;
    Type type_ = Type::Null;
    double number_ = 0;
    std::string string_;
    std::vector<Json> items_;
    std::map<std::string, Json> members_;
};

}  // namespace lc
