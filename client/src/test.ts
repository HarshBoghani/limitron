import { PORT } from "./index";
import axios from "axios";

async function main() {
    for (let i = 1; i <= 15; i++) {
        try {
            const response = await axios.post(`http://localhost:${PORT}/api/submit`);
            console.log(response.data + " " + i);
        } catch (err: any) {
            console.error("Request failed:", err.message);
        }
    }
}

main();
