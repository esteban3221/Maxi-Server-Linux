#pragma once

#if __has_include(<cJSON.h>)
    #include <cJSON.h>
#elif __has_include(<cjson/cJSON.h>)
    #include <cjson/cJSON.h>
#else
    #error "No se encontro cJSON.h (instala cjson en Linux o habilita el componente json en ESP-IDF)"
#endif

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Json
{
public:
    Json() = default;

    ~Json()
    {
        reset();
    }

    Json(const Json &) = delete;
    Json &operator=(const Json &) = delete;

    Json(Json &&other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr))
        , owned_(std::exchange(other.owned_, false))
    {
    }

    Json &operator=(Json &&other) noexcept
    {
        if (this != &other)
        {
            reset();
            ptr_ = std::exchange(other.ptr_, nullptr);
            owned_ = std::exchange(other.owned_, false);
        }
        return *this;
    }

    // --- Constructores de fábrica ---
    static Json object() { return Json(cJSON_CreateObject(), true); }
    static Json array()  { return Json(cJSON_CreateArray(), true); }

    static Json parse(std::string_view text)
    {
        if (text.empty())
            return {};
        cJSON *parsed = cJSON_ParseWithLength(text.data(), text.size());
        return Json(parsed, parsed != nullptr);
    }

    // --- Estado y tipo ---
    bool is_valid() const noexcept  { return ptr_ != nullptr; }
    explicit operator bool() const noexcept { return is_valid(); }

    bool is_object() const noexcept { return ptr_ && cJSON_IsObject(ptr_); }
    bool is_array()  const noexcept { return ptr_ && cJSON_IsArray(ptr_); }
    bool is_string() const noexcept { return ptr_ && cJSON_IsString(ptr_); }
    bool is_number() const noexcept { return ptr_ && cJSON_IsNumber(ptr_); }
    bool is_bool()   const noexcept { return ptr_ && cJSON_IsBool(ptr_); }
    bool is_null()   const noexcept { return !ptr_ || cJSON_IsNull(ptr_); }

    bool has(const char *key) const noexcept
    {
        return is_object() && cJSON_GetObjectItemCaseSensitive(ptr_, key) != nullptr;
    }

    size_t size() const noexcept
    {
        if (!ptr_ || (!cJSON_IsArray(ptr_) && !cJSON_IsObject(ptr_)))
            return 0;
        return static_cast<size_t>(cJSON_GetArraySize(ptr_));
    }

    // --- Acceso de lectura (vistas no propietarias) ---
    Json operator[](const char *key) const noexcept
    {
        if (!is_object())
            return {};
        return Json(cJSON_GetObjectItemCaseSensitive(ptr_, key), false);
    }

    template <std::integral T> requires (!std::same_as<T, bool>) Json operator[](T index) const noexcept
    {
        if (!is_array() || std::cmp_less(index, 0))
            return {};
        return Json(cJSON_GetArrayItem(ptr_, static_cast<int>(index)), false);
    }

    std::string as_string(const std::string &fallback = "") const
    {
        return (is_string() && ptr_->valuestring) ? std::string(ptr_->valuestring) : fallback;
    }

    int64_t as_int(int64_t fallback = 0) const noexcept
    {
        return is_number() ? static_cast<int64_t>(ptr_->valuedouble) : fallback;
    }

    double as_double(double fallback = 0.0) const noexcept
    {
        return is_number() ? ptr_->valuedouble : fallback;
    }

    bool as_bool(bool fallback = false) const noexcept
    {
        return is_bool() ? (cJSON_IsTrue(ptr_) != 0) : fallback;
    }

    // Atajos directos para objetos: j.get_string("id")
    std::string get_string(const char *key, const std::string &fallback = "") const
    {
        return (*this)[key].as_string(fallback);
    }

    int64_t get_int(const char *key, int64_t fallback = 0) const noexcept
    {
        return (*this)[key].as_int(fallback);
    }

    double get_double(const char *key, double fallback = 0.0) const noexcept
    {
        return (*this)[key].as_double(fallback);
    }

    bool get_bool(const char *key, bool fallback = false) const noexcept
    {
        return (*this)[key].as_bool(fallback);
    }

    // --- Escritura en objetos ---
    Json &set(const char *key, bool val)
    {
        set_item(key, cJSON_CreateBool(val));
        return *this;
    }

    template <std::integral T>
        requires (!std::same_as<T, bool>)
    Json &set(const char *key, T val)
    {
        set_item(key, cJSON_CreateNumber(static_cast<double>(val)));
        return *this;
    }

    Json &set(const char *key, double val)
    {
        set_item(key, cJSON_CreateNumber(val));
        return *this;
    }

    Json &set(const char *key, const char *val)
    {
        set_item(key, val ? cJSON_CreateString(val) : cJSON_CreateNull());
        return *this;
    }

    Json &set(const char *key, const std::string &val)
    {
        set_item(key, cJSON_CreateString(val.c_str()));
        return *this;
    }

    Json &set(const char *key, Json &&val)
    {
        set_item(key, val.detach_or_clone());
        return *this;
    }

    Json &set_null(const char *key)
    {
        set_item(key, cJSON_CreateNull());
        return *this;
    }

    // --- Escritura en arreglos ---
    Json &push_back(bool val)
    {
        push_item(cJSON_CreateBool(val));
        return *this;
    }

    template <std::integral T>
        requires (!std::same_as<T, bool>)
    Json &push_back(T val)
    {
        push_item(cJSON_CreateNumber(static_cast<double>(val)));
        return *this;
    }

    Json &push_back(double val)
    {
        push_item(cJSON_CreateNumber(val));
        return *this;
    }

    Json &push_back(const char *val)
    {
        push_item(val ? cJSON_CreateString(val) : cJSON_CreateNull());
        return *this;
    }

    Json &push_back(const std::string &val)
    {
        push_item(cJSON_CreateString(val.c_str()));
        return *this;
    }

    Json &push_back(Json &&val)
    {
        push_item(val.detach_or_clone());
        return *this;
    }

    // --- Serialización ---
    std::string dump(bool pretty = false) const
    {
        if (!ptr_)
            return "null";

        char *raw = pretty ? cJSON_Print(ptr_) : cJSON_PrintUnformatted(ptr_);
        if (!raw)
            return "{}";

        std::string out(raw);
        cJSON_free(raw);
        return out;
    }

    Json operator[](const std::string &key) const noexcept
    {
        return (*this)[key.c_str()];
    }

    std::vector<std::string> keys() const
    {
        std::vector<std::string> out;
        if (!is_object())
            return out;
        for (const cJSON *child = ptr_->child; child != nullptr; child = child->next)
        {
            if (child->string)
                out.emplace_back(child->string);
        }
        return out;
    }

private:
    Json(cJSON *ptr, bool owned) noexcept
        : ptr_(ptr), owned_(owned)
    {
    }

    void reset() noexcept
    {
        if (owned_ && ptr_)
            cJSON_Delete(ptr_);
        ptr_ = nullptr;
        owned_ = false;
    }

    cJSON *detach_or_clone()
    {
        if (!ptr_)
            return cJSON_CreateNull();
        if (owned_)
        {
            owned_ = false;
            return std::exchange(ptr_, nullptr);
        }
        return cJSON_Duplicate(ptr_, true);
    }

    void set_item(const char *key, cJSON *item)
    {
        if (!is_object() || !item)
        {
            cJSON_Delete(item);
            return;
        }
        if (cJSON_GetObjectItemCaseSensitive(ptr_, key))
            cJSON_ReplaceItemInObjectCaseSensitive(ptr_, key, item);
        else
            cJSON_AddItemToObject(ptr_, key, item);
    }

    void push_item(cJSON *item)
    {
        if (!is_array() || !item)
        {
            cJSON_Delete(item);
            return;
        }
        cJSON_AddItemToArray(ptr_, item);
    }

    cJSON *ptr_ = nullptr;
    bool owned_ = false;
};