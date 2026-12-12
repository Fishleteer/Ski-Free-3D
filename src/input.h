#ifndef KEY_EXTERNAL
#define KEY_EXTERNAL

#include "winsimple.hpp"
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace Input
{
    // Game-thread state
    inline std::unordered_map<ws::Keyboard::Key,bool> keyDown, keyTapped;
    inline std::unordered_map<ws::Mouse::Button,bool> mouseDown, mouseTapped;
    inline ws::Vec2i mouseMove;
    inline bool noKeyPressed = true;

    // Polls independently of the framerate so short taps aren't missed
    class Sampler
    {
        std::unordered_map<ws::Keyboard::Key,bool> keys, keyEdges;
        std::unordered_map<ws::Mouse::Button,bool> buttons, buttonEdges;
        std::mutex lock;
        std::atomic<bool> running{true};
        std::thread worker; // must stay the last member

        template<class Map>
        static void poll(Map& down, Map& edges)
        {
            for(auto& [id, wasDown] : down)
            {
                bool isDown = ws::Global::getButton(id);
                if(isDown && !wasDown)
                    edges[id] = true;
                wasDown = isDown;
            }
        }

        void run()
        {
            while(running)
            {
                {
                    std::lock_guard<std::mutex> guard(lock);
                    poll(keys, keyEdges);
                    poll(buttons, buttonEdges);
                }
                // Windows may stretch this to ~15 ms, still enough for taps
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        }

    public:
        Sampler()
        {
            for(auto k : ws::Key::getAllKeys())      keys[k] = false;
            for(auto b : ws::Mouse::getAllButtons()) buttons[b] = false;
            worker = std::thread(&Sampler::run, this);
        }

        ~Sampler()
        {
            running = false;
            worker.join();
        }

        // Call once per rendered frame
        void update(ws::Window &window)
        {
            {
                std::lock_guard<std::mutex> guard(lock);
                keyDown = keys;
                mouseDown = buttons;
                for(auto& [k, hit] : keyEdges)    { if(hit) keyTapped[k] = true;   hit = false; }
                for(auto& [b, hit] : buttonEdges) { if(hit) mouseTapped[b] = true; hit = false; }
            }

            noKeyPressed = true;
            for(auto& k : keyDown)
                if(k.second) noKeyPressed = false;

            mouseMove = ws::Global::getMousePos(window);
        }
    };

    // Call after each fixed step, so a tap is seen by exactly one step
    inline void endTick()
    {
        for(auto& k : keyTapped)   k.second = false;
        for(auto& m : mouseTapped) m.second = false;
    }

    inline bool Key(ws::Keyboard::Key input, bool tapping = false)
    {
        return tapping ? keyTapped[input] : keyDown[input];
    }

    inline bool Mouse(ws::Mouse::Button input, bool tapping = false)
    {
        return tapping ? mouseTapped[input] : mouseDown[input];
    }

    inline bool MouseAny()
    {
        for(auto& m : mouseDown)
            if(m.second) return true;
        return false;
    }

    inline ws::Vec2i getPosition()
    {
        return mouseMove;
    }
}

#endif