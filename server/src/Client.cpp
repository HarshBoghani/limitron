#include <iostream>
#include <memory>
#include <string>
#include <thread>

#include <grpcpp/grpcpp.h>
#include "limiter.grpc.pb.h"

class RateLimiterClient {
public:
    RateLimiterClient(std::shared_ptr<grpc::Channel> channel) : stub_(
        ratelimiter::RateLimiterService::NewStub(channel)) {}

    bool IsAllowed(const std::string& key) {
        ratelimiter::Request request;
        request.set_key(key);

        ratelimiter::Response response;
        grpc::ClientContext context;

        grpc::Status status = stub_->IsAllowed(&context, request, &response);

        if (status.ok()) {
            return response.allowed();
        } else {
            std::cerr << "RPC Failed : " << status.error_code() << ": " << status.error_message() << std::endl;
            return false;
        }
    }
private:
    std::unique_ptr<ratelimiter::RateLimiterService::Stub> stub_;
};

void print_status(bool allowed) {
    if (allowed) {
        std::cout << "Request -> ALLOWED" << std::endl;
    } else {
        std::cout << "Request -> DENIED" << std::endl;
    }
}

int main(int argc, char** argv) {
    std::string server_address("localhost:50051");
    RateLimiterClient client(
        grpc::CreateChannel(server_address, grpc::InsecureChannelCredentials())
    );

    std::string user_ip = "192.168.1.100";
    std::cout << "--- Client connecting to server at " << server_address << " ---\n" << std::endl;

    // The server is configured for 10 tokens/sec, capacity of 10.
    std::cout << "--- Burst Test (consuming all 10 tokens) ---" << std::endl;
    for (int i = 0; i < 11; ++i) {
        std::cout << "Request " << i + 1 << ": ";
        print_status(client.IsAllowed(user_ip));
    }

    std::cout << "\n--- Waiting for 1 second to refill... ---" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::cout << "\n--- Test after 1 second (should have refilled 10 tokens) ---" << std::endl;
    for (int i = 0; i < 11; ++i) {
        std::cout << "Request " << i + 1 << ": ";
        print_status(client.IsAllowed(user_ip));
    }

    return 0;
};
