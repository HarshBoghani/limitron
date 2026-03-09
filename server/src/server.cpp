#include <iostream>
#include <memory>
#include <string>

#include <grpcpp/grpcpp.h>
#include <grpcpp/health_check_service_interface.h>
#include <grpcpp/ext/proto_server_reflection_plugin.h>

// This header is generated after the build
#include <fstream>
#include <sstream>
#include <vector>

#include "limiter.grpc.pb.h"
#include <sw/redis++/redis.h>

#include "RateLimiter.h"

std::string read_lua_script(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open lua script file " + path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

class RateLimiterServiceImpl final : public ratelimiter::RateLimiterService::Service {
private:
    // if want to use local map instead of redis the uncomment this...
    // RateLimiter limiter_{10, 10};

    sw::redis::Redis redis_;
    std::string script_sha_;

    const long long BUCKET_CAPACITY = 10;
    const long long REFILL_RATE = 1; // 1 tokens per second

public:
    RateLimiterServiceImpl(const std::string& redis_uri) : redis_(redis_uri) {
        std::cout << "Loading Redis Lua script..." << std::endl;
        std::string script_content = read_lua_script("lua/token_bucket.lua");
        script_sha_ = redis_.script_load(script_content);
        std::cout << "Lua script loaded with SHA: " << script_sha_ << std::endl;
    }


    grpc::Status IsAllowed(
        grpc::ServerContext* context,
        const ratelimiter::Request* request,
        ratelimiter::Response* response) override {
        // For local map
        // const std::string& key = request->key();
        // bool allowed = limiter_.is_allowed(key);
        // response->set_allowed(allowed);
        // return grpc::Status::OK;

        try {
            auto now = std::chrono::system_clock::now();
            auto epoch = now.time_since_epoch();
            double seconds_since_epoch = std::chrono::duration<double>(epoch).count();

            std::vector<std::string> keys = {"ratelimit:" + request->key()};
            std::vector<std::string> argv = {
                std::to_string(BUCKET_CAPACITY),
                std::to_string(REFILL_RATE),
                std::to_string(seconds_since_epoch),
                "1" // We are requesting 1 token
            };

            std::cout << keys[0] << std::endl;

            long long result = redis_.evalsha<long long>(script_sha_, keys.begin(), keys.end(), argv.begin(),
                                                         argv.end());

            response->set_allowed(result == 1);
        } catch (const sw::redis::Error& e) {
            std::cerr << "Redis error: " << e.what() << std::endl;
            response->set_allowed(false);
            return grpc::Status(grpc::StatusCode::INTERNAL, "Redis error");
        }

        return grpc::Status::OK;
    }
};

void RunServer() {
    std::string server_address("0.0.0.0:50051");
    RateLimiterServiceImpl service("tcp://my-redis:6379");

    grpc::EnableDefaultHealthCheckService(true);
    grpc::reflection::InitProtoReflectionServerBuilderPlugin();

    grpc::ServerBuilder builder;

    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());

    builder.RegisterService(&service);

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    std::cout << "✅ Server listening on " << server_address << std::endl;

    server->Wait();
}

int main(int argc, char** argv) {
    RunServer();
    return 0;
}
