# C Verification System (POSIX TCP Socket)

A lightweight, multi-threaded C client-server identity verification system. The server handles concurrent client connections over TCP, authenticates credentials against a local database, and verifies identity using randomized security questions.

---

## 1. Environment Tweaks & Configuration

### Scenario A: Running Client & Server on the **Same Machine** (Local Simulation)
* **`server.c`**: Binds to `INADDR_ANY` (default) or `127.0.0.1`.
* **Client**: Run `./client` (defaults to `127.0.0.1`).

### Scenario B: Running Client & Server on **Different Devices** (LAN)
1. **Find Server IP**: Run `ifconfig` / `ip a` (Linux/macOS) or `ipconfig` (Windows) on the server machine to get its local IPv4 address (e.g., `192.168.1.15`).
2. **`server.c`**: Must bind to `INADDR_ANY` (listening on `0.0.0.0`).
3. **Client**: Run the client with the server machine's local IPv4 address:
   ```bash
   ./client 192.168.1.15
   ```
   Replace the example address with the server's actual local IPv4. The default
   `./client` target (`127.0.0.1`) only works when the client and server run on
   the same computer.
5. **Firewall**: Ensure port `8080/tcp` is allowed on the server host:
   ```bash
   sudo ufw allow 8080/tcp
   ```
   If the client is on a different network, a private LAN address will not be
   reachable from there. You will need a public endpoint and TCP port forwarding
   on the server's router; some ISPs use CGNAT, which prevents inbound connections.

---

## 2. Compilation & Execution Commands

### Step 1: Compile
Run in terminal on respective machines:

```bash
# Compile Server (requires POSIX threads library -lpthread)
gcc -o server server.c -lpthread

# Compile Client
gcc -o client client.c
```

### Step 2: Run Server
In the server terminal window:
```bash
./server
```

### Step 3: Run Client(s)
In separate client terminal windows (or remote devices):
```bash
./client 192.168.1.15
```
Use `./client` without an address only for a same-computer test.

---

## 3. Pre-configured Test Accounts

| Username | Password | Question 1 Answer | Question 2 Answer | Question 3 Answer |
| :--- | :--- | :--- | :--- | :--- |
| `bran` | `secret123` | `rex` | `madrid` | `c` |
| `alice` | `wonderland456` | `toyota` | `hobbit` | `eagles` |
| `bob` | `builder789` | `pizza` | `main` | `matrix` |
