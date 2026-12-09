#include "os.h"
#include "os_handle.h"

#include <stdexcept>
#include <format>
#include <utility>

namespace nano_edr {

    std::expected<OsHandle, OsError> OsHandle::Open(const std::string& config_path){
        os_handle* raw = nullptr;
        os_status status = os_init(config_path.c_str(), &raw);

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, config_path));
        }

        return OsHandle(raw);
    }

    OsHandle::OsHandle(OsHandle&& other) noexcept : OsHandle(std::exchange(other.handle_, nullptr)) {}

    OsHandle& OsHandle::operator=(OsHandle&& other) noexcept{
        if (this != &other){
            if (handle_ != nullptr){
                os_free(handle_);
            }
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    OsHandle::~OsHandle(){
        os_free(handle_);
    }

    std::expected<void, OsError> OsHandle::Subscribe(os_event_cb callback, void* context){
        os_status status = os_event_subscribe(handle_, callback, context);

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, "os_event_subscribe"));
        }

        return {};
    }

    std::expected<void, OsError> OsHandle::Start(){
        os_status status = os_start(handle_);

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, "os_start"));
        }

        return {};
    }

    std::expected<void, OsError> OsHandle::Kill(uint32_t pid, uint64_t expected_start_time){
        os_status status = os_process_kill(handle_, pid, expected_start_time);

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, std::format("{}", pid)));
        }

        return {};
    }

    std::expected<void, OsError> OsHandle::MoveFile(const std::string& from, const std::string& to){
        os_status status = os_file_move(handle_, from.c_str(), to.c_str());

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, from));
        }

        return {};
    }

    std::expected<void, OsError> OsHandle::DeleteFile(const std::string& path){
        os_status status = os_file_delete(handle_, path.c_str());

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, path));
        }

        return {};
    }

    std::expected<WaitOutcome, OsError> OsHandle::Wait(uint32_t timeout_ms){
        os_status status = os_wait(handle_, timeout_ms);

        if (status == OS_TIMEOUT){
            return WaitOutcome::kTimeout;
        }
        if (status == OS_OK || status == OS_STOPPED){
            return WaitOutcome::kFinished;
        }

        return std::unexpected(MakeOsError(status, "os_wait"));
    }

    std::expected<ProcessInfo, OsError> OsHandle::QueryProcess(uint32_t pid){
        os_process_info out{};
        os_status status = os_process_get_info(handle_, pid, &out);

        if (status != OS_OK){
            return std::unexpected(MakeOsError(status, std::format("{}", pid)));
        }

        ProcessInfo obj;
        obj.cmdline = out.cmdline;
        obj.image = out.image;
        obj.pid = out.pid;
        obj.ppid = out.ppid;
        obj.start_time = out.start_time;
        obj.user = out.user;
        return obj;
    }

    void OsHandle::Stop(){
        os_stop(handle_);
    }

};
