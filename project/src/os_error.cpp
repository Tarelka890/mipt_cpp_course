#include <os_error.h>
#include <format>

namespace nano_edr {
    OsErrorKind OsErrorKindOf(os_status status){
        switch(status){
            case OS_NO_SUCH_PROCESS:
                return OsErrorKind::kNoSuchProcess;
            case OS_NO_SUCH_FILE:
                return OsErrorKind::kNoSuchFile;
            case OS_PID_REUSED:
                return OsErrorKind::kPidReused;
            case OS_ACCESS_DENIED:
                return OsErrorKind::kAccessDenied;
            case OS_BUSY:
                return OsErrorKind::kBusy;
            case OS_INVALID_ARG:
                return OsErrorKind::kInvalidArg;
            case OS_CONFIG_ERROR:
                return OsErrorKind::kConfigError;
            case OS_UNSUPPORTED:
                return OsErrorKind::kUnsupported;
            case OS_NOT_STARTED:
            case OS_ALREADY_STARTED:
            case OS_STOPPED:
                return OsErrorKind::kBadCall;
            case OS_IO_ERROR:
            case OS_BUFFER_TOO_SMALL:
                return OsErrorKind::kIoError;
            default:
                return OsErrorKind::kUnknown;
        }
    }

    OsError MakeOsError(os_status status, std::string context){
        OsError obj;
        obj.kind = OsErrorKindOf(status);
        obj.text = os_status_str(status);
        obj.context = context;
        return obj;
    }

    std::string OsError::Message() const{
        std::string_view new_str(text);
        if (context.empty()) return std::string(new_str.begin(), new_str.end());
        return std::format("{}: {}", context, text);
    }

    const char* OutcomeText(const std::expected<void, OsError>& result){
        if (result) return "OS_OK";
        const OsError& error = result.error();
        return error.text;
    }
}