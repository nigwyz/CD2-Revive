#include "overlay/config/settings.h"

#include "common/protocol.h"
#include "nlohmann/json.hpp"

#include <cstdio>
#include <cstdlib>

namespace troy::config {

Value Value::Bool(bool v) { Value r; r.type = ValueType::Bool; r.b = v; return r; }
Value Value::Int(int v) { Value r; r.type = ValueType::Int; r.i = v; return r; }
Value Value::Float(float v) { Value r; r.type = ValueType::Float; r.f = v; return r; }
Value Value::String(const std::string& v) { Value r; r.type = ValueType::String; r.s = v; return r; }

bool Value::AsBool() const {
    switch (type) {
        case ValueType::Bool: return b;
        case ValueType::Int: return i != 0;
        case ValueType::Float: return f != 0.0f;
        case ValueType::String: return !s.empty();
    }
    return false;
}

int Value::AsInt() const {
    switch (type) {
        case ValueType::Bool: return b ? 1 : 0;
        case ValueType::Int: return i;
        case ValueType::Float: return static_cast<int>(f);
        case ValueType::String: return std::atoi(s.c_str());
    }
    return 0;
}

float Value::AsFloat() const {
    switch (type) {
        case ValueType::Bool: return b ? 1.0f : 0.0f;
        case ValueType::Int: return static_cast<float>(i);
        case ValueType::Float: return f;
        case ValueType::String: return static_cast<float>(std::atof(s.c_str()));
    }
    return 0.0f;
}

std::string Value::AsString() const {
    switch (type) {
        case ValueType::Bool: return b ? "true" : "false";
        case ValueType::Int: { char buf[32]; std::snprintf(buf, sizeof(buf), "%d", i); return buf; }
        case ValueType::Float: {
            char buf[40];
            std::snprintf(buf, sizeof(buf), "%g", static_cast<double>(f));
            return buf;
        }
        case ValueType::String: return s;
    }
    return "";
}

std::string Value::ToDisplay() const {
    if (type == ValueType::Bool) return b ? "ON" : "off";
    return AsString();
}

bool Value::operator==(const Value& o) const {
    if (type != o.type) return false;
    switch (type) {
        case ValueType::Bool: return b == o.b;
        case ValueType::Int: return i == o.i;
        case ValueType::Float: return f == o.f;
        case ValueType::String: return s == o.s;
    }
    return false;
}

void Store::AddDefaults(const std::vector<std::pair<std::string, Value>>& defaults) {
    for (const auto& kv : defaults) {
        if (values_.find(kv.first) != values_.end()) continue;
        defaults_[kv.first] = kv.second;
        values_[kv.first] = kv.second;
    }
}

void Store::SetDefaults(const std::vector<std::pair<std::string, Value>>& defaults) {
    values_.clear();
    defaults_.clear();
    for (const auto& kv : defaults) {
        defaults_[kv.first] = kv.second;
        values_[kv.first] = kv.second;
    }
    dirty_ = false;
}

void Store::ResetToDefaults() {
    values_ = defaults_;
    dirty_ = true;
}

bool Store::Has(const std::string& key) const { return values_.find(key) != values_.end(); }

bool Store::GetBool(const std::string& key, bool fallback) const {
    const auto it = values_.find(key);
    return it == values_.end() ? fallback : it->second.AsBool();
}

int Store::GetInt(const std::string& key, int fallback) const {
    const auto it = values_.find(key);
    return it == values_.end() ? fallback : it->second.AsInt();
}

float Store::GetFloat(const std::string& key, float fallback) const {
    const auto it = values_.find(key);
    return it == values_.end() ? fallback : it->second.AsFloat();
}

std::string Store::GetString(const std::string& key, const std::string& fallback) const {
    const auto it = values_.find(key);
    return it == values_.end() ? fallback : it->second.AsString();
}

bool Store::ResetKeyToDefault(const std::string& key) {
    const auto dit = defaults_.find(key);
    const auto vit = values_.find(key);
    if (dit == defaults_.end() || vit == values_.end()) return false;
    if (vit->second != dit->second) {
        vit->second = dit->second;
        dirty_ = true;
    }
    return true;
}

const Value* Store::DefaultOf(const std::string& key) const {
    const auto it = defaults_.find(key);
    return it == defaults_.end() ? nullptr : &it->second;
}

bool Store::Set(const std::string& key, const Value& value, bool mark_dirty) {
    const auto it = values_.find(key);
    if (it == values_.end()) return false;
    Value coerced = value;
    // keep the declared type of the default (e.g. a float setting receiving a JSON integer)
    if (it->second.type != coerced.type) {
        switch (it->second.type) {
            case ValueType::Bool: coerced = Value::Bool(coerced.AsBool()); break;
            case ValueType::Int: coerced = Value::Int(coerced.AsInt()); break;
            case ValueType::Float: coerced = Value::Float(coerced.AsFloat()); break;
            case ValueType::String: coerced = Value::String(coerced.AsString()); break;
        }
    }
    if (it->second == coerced) return true;
    it->second = coerced;
    if (mark_dirty) dirty_ = true;
    return true;
}

bool Store::SetBool(const std::string& key, bool v, bool mark_dirty) {
    return Set(key, Value::Bool(v), mark_dirty);
}
bool Store::SetInt(const std::string& key, int v, bool mark_dirty) {
    return Set(key, Value::Int(v), mark_dirty);
}
bool Store::SetFloat(const std::string& key, float v, bool mark_dirty) {
    return Set(key, Value::Float(v), mark_dirty);
}
bool Store::SetString(const std::string& key, const std::string& v, bool mark_dirty) {
    return Set(key, Value::String(v), mark_dirty);
}

std::string Store::ToJsonString() const {
    nlohmann::json j = nlohmann::json::object();
    for (const auto& kv : values_) {
        const Value& v = kv.second;
        switch (v.type) {
            case ValueType::Bool: j[kv.first] = v.b; break;
            case ValueType::Int: j[kv.first] = v.i; break;
            case ValueType::Float: j[kv.first] = v.f; break;
            case ValueType::String: j[kv.first] = v.s; break;
        }
    }
    return j.dump();
}

bool Store::FromJsonString(const std::string& json_text, bool allow_new) {
    try {
        const nlohmann::json j = nlohmann::json::parse(json_text);
        if (!j.is_object()) return false;
        for (auto it = j.begin(); it != j.end(); ++it) {
            const std::string key = it.key();
            if (!Has(key)) {
                if (!allow_new) continue;
                Value v;
                if (it.value().is_boolean()) v = Value::Bool(it.value().get<bool>());
                else if (it.value().is_number_integer()) v = Value::Int(it.value().get<int>());
                else if (it.value().is_number_float()) v = Value::Float(it.value().get<float>());
                else if (it.value().is_string()) v = Value::String(it.value().get<std::string>());
                else continue;
                values_[key] = v;
                continue;
            }
            const auto cur = values_.find(key);
            Value v;
            if (it.value().is_boolean()) v = Value::Bool(it.value().get<bool>());
            else if (it.value().is_number_integer() && cur->second.type != ValueType::Float) v = Value::Int(it.value().get<int>());
            else if (it.value().is_number()) v = Value::Float(it.value().get<float>());
            else if (it.value().is_string()) v = Value::String(it.value().get<std::string>());
            else continue;
            if (cur->second != v) {
                cur->second = (cur->second.type == v.type) ? v : ([&]() {
                    switch (cur->second.type) {
                        case ValueType::Bool: return Value::Bool(v.AsBool());
                        case ValueType::Int: return Value::Int(v.AsInt());
                        case ValueType::Float: return Value::Float(v.AsFloat());
                        case ValueType::String: return Value::String(v.AsString());
                    }
                    return v;
                })();
                dirty_ = true;
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace troy::config
