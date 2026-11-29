# C Verification System (POSIX TCP Socket)

A lightweight, multi-threaded C client-server identity verification system. The server handles concurrent client connections over TCP, authenticates credentials against a local database, and verifies identity using randomized security questions.

---

## 1. Environment Tweaks & Configuration

### Scenario A: Running Client & Server on the **Same Machine** (Local Simulation)
* **`server.c`**: Binds to `INADDR_ANY` (default) or `127.0.0.1`.
* **`client.c`**: Set `#define SERVER_IP "127.0.0.1"`

### Scenario B: Running Client & Server on **Different Devices** (LAN)
1. **Find Server IP**: Run `ifconfig` / `ip a` (Linux/macOS) or `ipconfig` (Windows) on the server machine to get its local IPv4 address (e.g., `192.168.1.15`).
2. **`server.c`**: Must bind to `INADDR_ANY` (listening on `0.0.0.0`).
3. **`client.c`**: Update line 9 with the server's IP address:
   ```c
   #define SERVER_IP "192.168.1.15" // Replace with actual server local IP
   ```
4. **Firewall**: Ensure port `8080/tcp` is allowed on the server host:
   ```bash
   sudo ufw allow 8080/tcp
   ```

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
./client
```

---

## 3. Pre-configured Test Accounts

| Username | Password | Question 1 Answer | Question 2 Answer | Question 3 Answer |
| :--- | :--- | :--- | :--- | :--- |
| `iean` | `secret123` | `rex` | `madrid` | `c` |
| `alice` | `wonderland456` | `toyota` | `hobbit` | `eagles` |
| `bob` | `builder789` | `pizza` | `main` | `matrix` |
