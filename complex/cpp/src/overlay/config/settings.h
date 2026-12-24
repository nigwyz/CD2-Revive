#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace troy::config {

enum class ValueType { Bool, Int, Float, String };

// A single dynamically typed setting value (mirrors the JSON scalar types used by esp-settings.json).
struct Value {
    ValueType type = ValueType::Bool;
    bool b = false;
    int i = 0;
    float f = 0.0f;
    std::string s;

    static Value Bool(bool v);
    static Value Int(int v);
    static Value Float(float v);
    static Value String(const std::string& v);

    bool AsBool() const;
    int AsInt() const;
    float AsFloat() const;
    std::string AsString() const;
    std::string ToDisplay() const;

    bool operator==(const Value& o) const;
    bool operator!=(const Value& o) const { return !(*this == o); }
};

// Central key/value store for every user-facing option (110 keys, same names as the Python build).
class Store {
  public:
    void SetDefaults(const std::vector<std::pair<std::string, Value>>& defaults);
    // Adds defaults for keys that do not exist yet; existing keys keep their values.
    void AddDefaults(const std::vector<std::pair<std::string, Value>>& defaults);
    void ResetToDefaults();

    bool Has(const std::string& key) const;

    bool GetBool(const std::string& key, bool fallback = false) const;
    int GetInt(const std::string& key, int fallback = 0) const;
    float GetFloat(const std::string& key, float fallback = 0.0f) const;
    std::string GetString(const std::string& key, const std::string& fallback = "") const;

    bool ResetKeyToDefault(const std::string& key);
    const Value* DefaultOf(const std::string& key) const;

    bool Set(const std::string& key, const Value& value, bool mark_dirty = true);
    bool SetBool(const std::string& key, bool v, bool mark_dirty = true);
    bool SetInt(const std::string& key, int v, bool mark_dirty = true);
    bool SetFloat(const std::string& key, float v, bool mark_dirty = true);
    bool SetString(const std::string& key, const std::string& v, bool mark_dirty = true);

    const std::map<std::string, Value>& All() const { return values_; }

    bool Dirty() const { return dirty_; }
    void ClearDirty() { dirty_ = false; }
    void MarkDirty() { dirty_ = true; }

    // Serializes the entire store as {"key": value, ...}.
    std::string ToJsonString() const;
    // Applies a JSON object {"key": value, ...}; unknown keys are ignored unless allow_new is true.
    bool FromJsonString(const std::string& json, bool allow_new = false);

  private:
    std::map<std::string, Value> values_;
    std::map<std::string, Value> defaults_;
    bool dirty_ = false;
};

}  // namespace troy::config
