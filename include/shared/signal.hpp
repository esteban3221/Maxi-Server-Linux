#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

class SignalConnection
{
public:
    SignalConnection() = default;

    explicit SignalConnection(std::function<void()> disconnect_fn)
        : disconnect_fn_(std::move(disconnect_fn))
    {
    }

    void disconnect()
    {
        if (disconnect_fn_)
        {
            auto fn = std::move(disconnect_fn_);
            fn();
        }
    }

    bool connected() const noexcept
    {
        return static_cast<bool>(disconnect_fn_);
    }

private:
    std::function<void()> disconnect_fn_;
};

template <typename... Args>
class Signal
{
public:
    using Slot = std::function<void(Args...)>;

    Signal() : state_(std::make_shared<State>()) {}
    ~Signal() = default;

    Signal(const Signal &) = delete;
    Signal &operator=(const Signal &) = delete;

    SignalConnection connect(Slot slot)
    {
        uint64_t id = 0;
        {
            std::lock_guard<std::mutex> lock(state_->mtx);
            id = ++state_->next_id;
            state_->slots.push_back(Entry{id, std::move(slot)});
        }

        std::weak_ptr<State> weak_state = state_;
        return SignalConnection([weak_state, id]()
        {
            if (auto st = weak_state.lock())
            {
                std::lock_guard<std::mutex> lock(st->mtx);
                st->slots.erase(
                    std::remove_if(st->slots.begin(), st->slots.end(),
                                   [id](const Entry &e) { return e.id == id; }),
                    st->slots.end());
            }
        });
    }

    void emit(Args... args) const
    {
        std::vector<Slot> snapshot;
        {
            std::lock_guard<std::mutex> lock(state_->mtx);
            snapshot.reserve(state_->slots.size());
            for (const auto &entry : state_->slots)
            {
                snapshot.push_back(entry.slot);
            }
        }

        for (const auto &slot : snapshot)
        {
            if (slot)
                slot(args...);
        }
    }

    void operator()(Args... args) const
    {
        emit(std::forward<Args>(args)...);
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(state_->mtx);
        state_->slots.clear();
    }

private:
    struct Entry
    {
        uint64_t id;
        Slot slot;
    };

    struct State
    {
        std::mutex mtx;
        uint64_t next_id = 0;
        std::vector<Entry> slots;
    };

    std::shared_ptr<State> state_;
};