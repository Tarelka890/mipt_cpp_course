#include <cstdio>
#include <fstream>
#include <print>
#include <string>
#include <vector>
#include <map>

#include "parse.h"
#include "event.h"
#include "fields.h"
#include "os_handle.h"
#include "event_source.h"

#include "file_source.h"
#include "os_source.h"
#include "agent_rules.h"
#include "agent.h"
#include "edr_handle.h"
#include "field_traits.h"
#include "copy_stats.h"

struct Config {
    std::string log_path;
    std::string out;
    bool quiet = false;
    bool run_os = true;
    bool copy_stats = false;
    bool dry_run = false;
};

bool ParseArguments(int argc, char** argv, Config& config){
    if (argc < 2) {
        std::print(stderr, "использование: nano-edr <журнал.log>\n");
        return false;
    }

    bool path_set = false;
    bool out_set = false;

    for (int i=1;i<argc;i++){
        if (std::string_view(argv[i]) == "--quiet"){
            config.quiet = true;
        }
        else if (std::string_view(argv[i]) == "--file"){
            if (i+1 < argc){
                if (path_set) return false;
                path_set = true;
                config.log_path = argv[i+1];
                config.run_os = false;
                ++i;
            }
            else{
                return false;
            }
        }
        else if (std::string_view(argv[i]) == "--out"){
            if (i+1 < argc){
                if (out_set) return false;
                out_set = true;
                config.out = argv[i+1];
                ++i;
            }
            else{
                return false;
            }
        }
        else if (std::string_view(argv[i]) == "--copies"){
            config.copy_stats = true;
        }
        else if (std::string_view(argv[i]) == "--dry-run"){
            config.dry_run = true;
        }
        else if (std::string_view(argv[i])[0] != '-'){
            if (path_set) return false;
            path_set = true;
            config.log_path = argv[i];
        }
        else{
            return false;
        }
    }

    if (config.log_path.empty()) {
        std::print(stderr, "использование: nano-edr <журнал.log>\n");
        return false;
    }

    return true;
}


int main(int argc, char** argv) {
    try{

        Config config;

        if (!ParseArguments(argc, argv, config)){
            return 2;
        }

        nano_edr::EdrHandle edr(config.log_path);
        const std::string text = edr.Config("dedup_period_ms", "10000");
        uint64_t dedup_period_ms = 0;
        if (!nano_edr::FieldTraits<uint64_t>::Parse(text, &dedup_period_ms)) {
            std::print(stderr, "[WARN] dedup_period_ms не разбирается: {}\n", text);
            dedup_period_ms = 10000;
        }

        std::unique_ptr<nano_edr::IEventSource> source;

        if (config.run_os){
            auto handle = nano_edr::OsHandle::Open(config.log_path);
            if (!handle){
                std::print(stderr, "Прогон прерван из-за ошибки формата: {}\n", handle.error().Message());
                return 1;
            }
            source = std::make_unique<nano_edr::OsSource>(std::move(*handle));
        }
        else{
            source = std::make_unique<nano_edr::FileSource>(config.log_path);
        }

        nano_edr::FanOutSink targets;
        targets.Add(nano_edr::ConsoleSink());
        targets.Add(nano_edr::EdrSink(&edr));
        if (!config.out.empty()) {
            targets.Add(nano_edr::FileSink(config.out));
        }

        nano_edr::Agent agent(config.quiet, dedup_period_ms);

        agent.Subscribe(std::move(targets));

        agent.EnableResponse(source->os(), config.dry_run, edr.Config("quarantine_dir", "C:\\quarantine"));

        source->Run(&agent);
        if (edr.Flush() != EDR_OK) {
            std::print(stderr, "[WARN] детекты не отправлены\n");
        }
        agent.PrintSummary();

        if (config.copy_stats){
            std::print("[COPY] строк события скопировано {}, перемещено {}\n", nano_edr::copy_stats().event_strings_copied, nano_edr::copy_stats().event_strings_moved);
            std::print("[COPY] записей WindowEntry скопировано {}, перемещено {}\n", nano_edr::copy_stats().window_copied, nano_edr::copy_stats().window_moved);
            std::print("[COPY] событий скопировано в детекты {}\n", nano_edr::copy_stats().evidence_copied);
            std::print("[COPY] копий всего {}\n", nano_edr::copy_stats().total());
        }
      
        return 0;
    }
    catch (const std::exception& error){
        std::print(stderr, "Прогон прерван из-за ошибки формата: {}\n", error.what());
        return 1;
    }

}
