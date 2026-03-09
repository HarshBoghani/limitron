#ifndef RATELIMITER_H
#define RATELIMITER_H
#include <chrono>
#include <mutex>
#include <unordered_map>
#include <string>

struct TokenBucket {
    long long capacity;
    long long tokens;
    std::chrono::steady_clock::time_point last_refill_timestamp;
};

class RateLimiter {
public:
    RateLimiter(long long rate, long long cap);

    bool is_allowed(const std::string& key);

private:

    void refill(TokenBucket& bucket);

    std::unordered_map<std::string, TokenBucket> buckets_;
    std::mutex mtx_;

    const long long refill_rate_;
    const long long capacity_;
};


#endif // RATELIMITER_H
