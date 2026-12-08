#include "rule.h"
#include <algorithm>

namespace nano_edr {
    RuleBase::RuleBase(const std::string& id, Severity severity) : id_(id), severity_(severity) {}

    void RuleBase::AddAction(const std::string& action){
        actions_.push_back(action);
    }

    MatchRule::MatchRule(const std::string& id, Severity severity) : RuleBase(id, severity) {}

    void MatchRule::AddCondition(std::unique_ptr<ICondition> condition){
        conditions_.push_back(std::move(condition));
    }

    bool MatchRule::Check(const Event& event){
        if (std::ranges::all_of(conditions_.begin(), conditions_.end(), [&event](const auto& condition){
            return (*condition)(event);
        })){
            CountHit();
            return true;
        }
        return false;
    }

    SequenceRule::SequenceRule(const std::string& id, Severity severity, uint64_t window_ms) : RuleBase(id, severity), window_ms_(window_ms) {}
    
    void SequenceRule::SetFirst(std::unique_ptr<ICondition> ptr){
        first_ = std::move(ptr);
    }

    void SequenceRule::SetSecond(std::unique_ptr<ICondition> ptr){
        second_ = std::move(ptr);
    }
    
    bool SequenceRule::Check(const Event& event){
        if (first_ == nullptr || second_ == nullptr) return false;

        std::erase_if(pending_, [this, &event](const auto& obj){
            return (event.ts().ms - obj.ts_ms > window_ms_);
        });

        if (second_->Matches(event)){
            auto it = std::ranges::find_if(pending_.begin(), pending_.end(), [this, &event](const auto& obj){
                return Linked(obj, event);
            });

            if (it != pending_.end()){
                pending_.erase(it);
                CountHit();
                return true;
            }
        }  

        if (first_->Matches(event)){
            pending_.push_back(Pending(event.ts().ms, event.pid()));
        }
        return false;
    }

    bool SequenceRule::Linked(const Pending& first, const Event& second) const{
        if (child_of_prev_){
            if (const auto* proc = model_ ? model_->FindProcess(second.pid()) : nullptr; proc && proc->ppid == first.pid) {
                return true;
            }
            return false;
        }

        if (same_pid_){
            return first.pid == second.pid();
        }
        return true;
    }

    LambdaRule::LambdaRule(const std::string& id, Severity severity, Predicate predicate) : RuleBase(id, severity), predicate_(std::move(predicate)){}
    
    bool LambdaRule::Check(const Event& event) {
        if (!predicate_){
            return false;
        }
        auto result = predicate_(event);
        if (result){
            CountHit();
            return true;
        }
        return false;
    }

}