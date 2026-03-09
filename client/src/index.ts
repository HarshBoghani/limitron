import { PackageDefinition } from "@grpc/proto-loader";
import * as grpc from '@grpc/grpc-js';
import * as protoLoader from '@grpc/proto-loader';
import express from "express";
import { Request, Response } from "express";

const PROTO_PATH = "./proto/limiter.proto"
const RATE_LIMITER_ADDRESS = 'localhost:50051'; // Address of gRPC server

// Load the .proto file
const packageDefinition: PackageDefinition = protoLoader.loadSync(PROTO_PATH, {
    keepCase: true,
    longs: String,
    enums: String,
    defaults: true,
    oneofs: true,
});

const limiter_proto = grpc.loadPackageDefinition(packageDefinition).ratelimiter as any;

const rateLimiterClient = new limiter_proto.RateLimiterService(
    RATE_LIMITER_ADDRESS,
    grpc.credentials.createInsecure()
);

const app = express();
app.set('trust-proxy', true);  //So that we can get the real client IP
export const PORT = 3004;

// An example route that we want to protect
app.post('/api/submit', (req: Request, res: Response) => {
    const userIp: string | undefined = req.ip;
    if (!userIp) {
        return res.status(400).send('Could not determine client IP address.');
    }
    console.log(`Request received from IP: ${userIp}`);

    rateLimiterClient.IsAllowed({key: userIp}, (error: grpc.ServiceError | null, response: { allowed: boolean }) => {
        if (error) {
            console.error('Error calling rate limiter:', error.message);
            return res.status(500).send('Internal Server Error');
        }

        if (response.allowed) {
            console.log(`Request from ${userIp} was ALLOWED.`);
            res.status(200).send('Your data was submitted successfully!');
        } else {
            console.log(`Request from ${userIp} was DENIED.`);
            res.status(429).send('Error: Too Many Requests. Please try again later.');
        }
    });

})


app.listen(PORT, () => {
    console.log(`Server running on http://localhost:${PORT}`);
})

