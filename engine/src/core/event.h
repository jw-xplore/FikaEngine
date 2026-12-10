#pragma once
#include <functional>
#include <utility>
#include <vector>
#include <optional>
#include <variant>

namespace FikaEngine
{
    template<class Signature>
    class Event;

    template<class... Args>
    class Event<void(Args...)>
	{
        using Listener = std::function<void(Args...)>;
        using ListenerItem = std::variant<Listener, int>;

    private:
        std::vector<std::optional<ListenerItem>> listeners;

    public:
        size_t addListener(Listener listener)
        {
            // Find free position
            for (size_t i = 0; i < listeners.size(); ++i)
            {
                if (!listeners[i])
                {
                    listeners[i] = listener;
                    return i;
                }
            }

            // Push back 
            listeners.push_back(std::move(listener));
            return listeners.size() - 1;
        }

        bool removeListener(size_t id)
        {
            if (id < listeners.size())
            {
                listeners[id].reset();
                return true;
            }

            return false;
        }

        void clearListeners()
        {
            listeners.clear();
        }

        void broadcast(Args... args)
        {
            for (auto& listener : listeners) 
            {
                if (auto* callback = std::get_if<Listener>(&*listener))
                {
                    (*callback)(args...);
                }
            }
        }
	};
}