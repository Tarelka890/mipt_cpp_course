#include "os_source.h"

#include <print>

namespace nano_edr {

    OsSource::OsSource(OsHandle handle) : handle_(std::move(handle)) {}

    void OsSource::Trampoline(const os_event* ev, void* ctx) noexcept{
        try{

            IEventHandler* handler = static_cast<IEventHandler*>(ctx);

            if (ctx == nullptr || ev == nullptr) return;

            EventParts parts;
            parts.ts = std::to_string(ev->ts);
            parts.type = ev->type;

            if (ev->pid != 0){
                parts.pid = std::to_string(ev->pid);
            }
            
            for (size_t i=0;i<ev->field_count;i++){
                parts.fields.push_back(Field(ev->fields[i].key, ev->fields[i].value));
            }

            Event event(std::move(parts));
            handler->HandleEvent(event);
        }
        catch(const std::exception& e){
            IEventHandler* handler = static_cast<IEventHandler*>(ctx);
            handler->OnBroken();
            
            std::print(stderr, "ooops something broke inside ossource::trampoline {}\n", e.what());
        }
    }

    void OsSource::Run(IEventHandler* handler){
        auto sub = handle_.Subscribe(&OsSource::Trampoline, handler);
        if (!sub){
            throw std::runtime_error(sub.error().Message());
        }

        auto start = handle_.Start();
        if (!start){
            throw std::runtime_error(start.error().Message());
        }

        std::expected<WaitOutcome, OsError> wait;
        do{
            handler->OnTick();
            wait = handle_.Wait(100); 
            if (!wait){
                throw std::runtime_error(wait.error().Message());
            }
        } while (*wait == WaitOutcome::kTimeout);

        if (!wait) {
            throw std::runtime_error(wait.error().Message());
        }
    }


}