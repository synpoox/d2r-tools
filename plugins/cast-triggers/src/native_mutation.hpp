#pragma once

#include <D2RLPlugin/api.h>

#include <array>
#include <cstdio>
#include <cstring>

namespace RuffnecKk::CastTriggers {

// DataTablesLoaded runs before gameplay. Stage all hooks and callsite writes
// together, publish their originals, then enable gameplay code.
class NativeMutation {
public:
    explicit NativeMutation(const D2RL::PluginContext* context) noexcept : context_(context) {
        if (context_->QueryService(&service_) != D2RL::ServiceQueryResult::Success
                || !D2RL::HasMutationServiceField(service_, D2RL::MutationServiceRequiredSize)
                || !service_->beginTransaction || !service_->stageBytePatch || !service_->stageInlineHook
                || !service_->commit || !service_->getInlineHookOriginal || !service_->cancelTransaction
                || service_->beginTransaction(context_, &transaction_) != Result::Success) {
            transaction_ = 0;
        }
    }

    NativeMutation(const NativeMutation&) = delete;
    NativeMutation& operator=(const NativeMutation&) = delete;

    ~NativeMutation() {
        if (transaction_ && !committed_) service_->cancelTransaction(context_, transaction_);
    }

    explicit operator bool() const noexcept { return transaction_ != 0; }

    bool PatchBytes(std::uintptr_t rva, const void* expected, std::uint32_t expectedSize,
            const void* replacement, std::uint32_t size) noexcept {
        const D2RL::Mutations::BytePatchRequest request{
            .structSize = D2RL::Mutations::BytePatchRequestSize,
            .rva = rva, .expected = expected, .expectedSize = expectedSize,
            .bytes = replacement, .size = size,
        };
        D2RL::Mutations::OperationHandle operation{};
        return service_->stageBytePatch(context_, transaction_, &request, &operation) == Result::Success;
    }

    template <typename Function>
    bool InstallInlineHook(std::uintptr_t rva, const void* expected, std::uint32_t expectedSize,
            Function target, Function* original = nullptr) noexcept {
        if (original && count_ == originals_.size()) return false;
        const D2RL::Mutations::InlineHookRequest request{
            .structSize = D2RL::Mutations::InlineHookRequestSize,
            .rva = rva, .expected = expected, .expectedSize = expectedSize,
            .target = reinterpret_cast<void*>(target),
        };
        D2RL::Mutations::OperationHandle operation{};
        if (service_->stageInlineHook(context_, transaction_, &request, &operation) != Result::Success) return false;
        if (original) originals_[count_++] = {operation, original};
        return true;
    }

    bool Commit() noexcept {
        D2RL::Mutations::CommitResult result{.structSize = D2RL::Mutations::CommitResultSize};
        if (service_->commit(context_, transaction_, &result) != Result::Success || result.result != Result::Success) {
            char message[180]{};
            std::snprintf(message, sizeof message,
                "CastTriggers: mutation commit failed (result=%u reason=%u operation=%llu).",
                static_cast<unsigned>(result.result), static_cast<unsigned>(result.failureReason),
                static_cast<unsigned long long>(result.operation));
            context_->LogError(message);
            return false;
        }
        committed_ = true;
        for (std::size_t i = 0; i < count_; ++i) {
            void* original{};
            if (service_->getInlineHookOriginal(context_, transaction_, originals_[i].operation, &original) != Result::Success
                    || !original) {
                context_->LogError("CastTriggers: D2RLoader did not return a committed hook's original.");
                return false;
            }
            std::memcpy(originals_[i].address, &original, sizeof original);
        }
        return true;
    }

private:
    using Result = D2RL::Mutations::Result;
    struct Original {
        D2RL::Mutations::OperationHandle operation{};
        void* address{};
    };
    const D2RL::PluginContext* context_;
    const D2RL::MutationService* service_{};
    D2RL::Mutations::TransactionHandle transaction_{};
    std::array<Original, 16> originals_{};
    std::size_t count_{};
    bool committed_{};
};

} // namespace RuffnecKk::CastTriggers
