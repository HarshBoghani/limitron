--[[
    KEYS[1] - userIp : "ratelimiter:192.168.1.0"

    ARGV[1] - bucket_capacity
    ARGV[2] - refill_rate
    ARGV[3] - current_time
    ARGV[4] - requested_token (usually 1)
--]]


local key = KEYS[1]
local bucket_capacity = tonumber(ARGV[1])
local refill_rate = tonumber(ARGV[2])
local current_time = tonumber(ARGV[3])
local requested_tokens = tonumber(ARGV[4])

local bucket_data = redis.call('HGETALL', key)
local last_token
local last_refill_timestamp

if #bucket_data == 0 then
    last_token = bucket_capacity
    last_refill_timestamp = current_time
else
    --HGETALL returns a list like {"tokens", "5", "timestamp", "167..."},
    last_token = tonumber(bucket_data[2])
    last_refill_timestamp = tonumber(bucket_data[4])
end

local time_elapsed = current_time - last_refill_timestamp
local tokens_to_add = math.floor(time_elapsed * refill_rate)

local new_tokens = math.min(bucket_capacity, last_token + tokens_to_add)

local allowed = 0
if new_tokens >= requested_tokens then
    -- If there are enough tokens, the request is allowed.
    new_tokens = new_tokens - requested_tokens
    allowed = 1
end

-- Update the bucket's state in the Redis Hash.
redis.call('HSET', key, 'tokens', new_tokens, 'timestamp', current_time)

local expiry_seconds = math.ceil((bucket_capacity / refill_rate) * 10)
redis.call('EXPIRE', key, expiry_seconds)

return allowed