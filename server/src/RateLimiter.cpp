#include "RateLimiter.h"

RateLimiter::RateLimiter(const long long rate, const long long cap) : refill_rate_(rate), capacity_(cap) {}

void RateLimiter::refill(TokenBucket& bucket) {
    auto now = std::chrono::steady_clock::now();
    double seconds_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - bucket.last_refill_timestamp).
        count() / 1000.0;

    long long tokens_to_add = static_cast<long long>(refill_rate_ * seconds_elapsed);

    if (tokens_to_add > 0) {
        bucket.tokens = std::min(capacity_, bucket.tokens + tokens_to_add);
        bucket.last_refill_timestamp = now;
    }
}

bool RateLimiter::is_allowed(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx_);

    auto it = buckets_.find(key);
    if (it == buckets_.end()) {
        buckets_[key] = {capacity_, capacity_, std::chrono::steady_clock::now()};
        it = buckets_.find(key);
    }

    refill(it->second);

    if (it->second.tokens > 0) {
        it->second.tokens--;
        return true;
    }

    return false;
}
