# Multi-Threaded Chat Application

A concurrent, multi-client chat application implemented in C using UDP sockets and POSIX threads Developed for the ELEC50014 Software Systems module at Imperial College London

The application demonstrates network programming, multithreading, synchronisation, dynamic memory management and efficient data structures within a modular client-server architecture

## 1. Implemented Features

### Core Functionality

- Bidirectional client-server communication using UDP sockets
- Concurrent communication between multiple clients
- Independent client sender and listener threads
- Dedicated server listener thread with detached request-servicing workers
- Dynamic linked-list registry of connected clients
- Public broadcasts and private messaging
- Client-specific muting and unmuting
- Username modification and client disconnection
- Administrator-controlled client removal
- Thread-safe circular buffer retaining the 15 most recent broadcast messages
- Indexed min-heap for efficient inactivity monitoring
- Dedicated monitoring thread for detecting and removing inactive clients
- Independent terminal-based command input and live chat display

### Extensions and Additional Features

- Administrator-controlled admission of new clients
- Separate waiting-client registry for pending connection requests
- Username reservation across connected and waiting clients
- Prevention of duplicate connection requests
- Automatic admission of waiting clients when administrator approval is disabled or the administrator disconnects
- Manual inactivity acknowledgements to assess user presence (rather than application responsiveness)
- Port-specific chat display files, allowing multiple clients to run independently from the same working directory
- Modular separation of networking, request dispatch, command handling, client management, history and activity monitoring
- Standalone unit tests for the circular buffer and activity heap
- Automated compilation and testing script with server-side AddressSanitizer instrumentation

## 2. Building and Running

### Requirements

- Linux or a compatible POSIX environment, such as WSL
- GCC
- POSIX threads
- Bash
- Standard Linux terminal utilities

### Clone the Repository

```bash
git clone https://githubcom/chizaraprecious-jpg/multi-threaded-chatgit
cd multi-threaded-chat
```

### Automated Build

```bash
bash doit.sh
```

The script:

1 Removes previously generated chat display files
2 Compiles and executes the history unit tests
3 Compiles and executes the activity heap unit tests
4 Compiles the server with AddressSanitizer enabled
5 Compiles the client
6 Starts the server as a background process and displays its process ID

### Manual Build

Alternatively, compile the server and client independently:

```bash
gcc -Wall -Wextra -Wshadow -g -pthread \
    chat_serverc workerc chat_functionsc \
    monitorc activityc historyc clientsc udpc \
    -o chat_server
```

```bash
gcc -Wall -Wextra -g -pthread \
    chat_clientc udpc -o chat_client
```

Start the server:

```bash
./chat_server
```

The server listens on UDP port `12000`

### Starting Clients

Each client must be assigned an available local port

```bash
./chat_client 10000
```

Additional clients can be started in separate terminals:

```bash
./chat_client 10001
./chat_client 10002
```

The administrator client uses the reserved port `6666`:

```bash
./chat_client 6666
```

Clients communicate with the server at `127001:12000` by default. The server destination can be modified in `chat_clientc` for communication between different machines

### Viewing Incoming Messages

Each client generates a separate chat display file based on its port number

For example, the client running on port `10000` generates:

```text
iChat_10000.txt
```

Open a second terminal and execute:

```bash
tail -n +1 -f iChat_10000txt
```

This displays existing messages and continuously follows incoming messages while the original terminal remains available for command input

### Stopping the Application

Use `disconn$` to leave the chat before terminating a client

Use `Ctrl+D` to terminate the client input stream

If the server was started in the background, terminate it using its displayed process ID:

```bash
kill <server_pid>
```

## 3. Supported Commands

Commands follow the format:

```text
command$ content
```

The first `$` character separates the command identifier from its content

### Standard Commands

| Command | Example | Description |
|---|---|---|
| `conn$` | `conn$ Alice` | Join the chat using a username |
| `say$` | `say$ Hello everyone!` | Broadcast a message |
| `sayto$` | `sayto$ Bob Hello!` | Send a private message |
| `mute$` | `mute$ Bob` | Suppress messages from a specified client |
| `unmute$` | `unmute$ Bob` | Restore messages from a muted client |
| `rename$` | `rename$ Alice123` | Change the current username |
| `disconn$` | `disconn$` | Leave the chat or cancel a pending connection request |
| `ret-ping$` | `ret-ping$` | Acknowledge an inactivity warning |

### Administrator Commands

These commands require a connected administrator client using port `6666`

| Command | Example | Description |
|---|---|---|
| `kick$` | `kick$ Bob` | Remove a connected client |
| `adminon$` | `adminon$` | Enable administrator approval for new connections |
| `adminoff$` | `adminoff$` | Disable approval and admit waiting clients |
| `add$` | `add$ Alice` | Approve a pending connection request |

Usernames are case-sensitive and restricted to alphanumeric characters and underscores Usernames must be unique across both connected and waiting clients

## 4. System Architecture

The application uses a centralised server with multiple independent client processes communicating through UDP

```mermaid
flowchart TD
    C1[Client 1] <-->|UDP| L
    C2[Client 2] <-->|UDP| L
    C3[Administrator] <-->|UDP| L

    subgraph Server
        L[Listener thread]
        W[Request-servicing workers]
        M[Monitoring thread]
        R[Client registry]
        P[Waiting-client registry]
        H[Circular history buffer]
        A[Indexed activity min-heap]

        L --> W
        W --> R
        W --> P
        W --> H
        W --> A
        M --> A
        M --> R
    end
```

### Client Architecture

Each client creates two independent threads:

- **Sender thread:** Reads commands from standard input and transmits them to the server
- **Listener thread:** Receives server responses and directs incoming chat messages to the client's display file

Both threads share the same UDP socket descriptor This enables asynchronous bidirectional communication without requiring separate sockets for transmission and reception

The listener verifies the source IP address and port of incoming datagrams against the configured server endpoint

### Server Architecture

The server creates:

- A listener thread that continuously receives incoming UDP requests
- Detached worker threads that independently parse and service requests
- A dedicated monitoring thread that checks client inactivity deadlines

Each incoming request is copied into an independently allocated request context before being passed to a worker This prevents subsequent socket reads from overwriting requests that are still being processed

Worker threads release their request contexts upon completion

## 5. Data Structures

### Connected-Client Registry

Connected clients are stored in a dynamically allocated singly linked list

Each client record contains:

- Socket address, including IP address and port
- Username
- Linked list of muted clients
- Last activity timestamp
- Next monitoring deadline
- Activity state
- Current activity heap index

Clients are identified by their IP address and port combination rather than their username alone

This allows usernames to be modified without changing the underlying client identity

### Muted-Client Registry

Each connected client maintains an independent linked list of muted socket addresses

Using socket addresses rather than usernames ensures that muting remains effective when a muted client changes their name

When a client leaves, their mute list is released and references to their address are removed from the remaining clients' mute lists

### Waiting-Client Registry

Pending connection requests are stored in a separate linked list

Waiting clients are not treated as connected participants and cannot send chat messages or receive connection history until admitted

Usernames are reserved when connection requests are registered, preventing ambiguity during administrator approval

### Circular History Buffer

The server maintains a fixed-capacity circular buffer containing the 15 most recent public broadcasts

The buffer maintains:

- An array of stored messages
- The next insertion index
- The number of valid stored messages

When capacity is reached, each new broadcast overwrites the oldest retained message

The oldest retained message is located using:

```c
oldest = (next + capacity - count) % capacity;
```

History is copied into an independent snapshot in chronological order before transmission to a newly admitted client

Private messages and administrative notifications are excluded from shared broadcast history

### Indexed Activity Min-Heap

Client inactivity is managed using a dynamically allocated binary min-heap containing pointers to connected-client records

The heap is ordered by each client's next monitoring deadline

For an active client:

```text
deadline = last_active + inactivity_threshold
```

For a client awaiting a ping acknowledgement:

```text
deadline = ping_time + ping_timeout
```

This allows both inactivity detection and ping response timeouts to be managed using a single priority queue

Each client stores its current heap index, enabling direct access to its heap entry without a linear search

Heap swaps update the indices of both affected clients The heap property is maintained using upward and downward reordering operations

The heap array grows dynamically by doubling its capacity when required

#### Complexity

| Operation | Complexity |
|---|---|
| Retrieve earliest deadline | O(1) |
| Insert heap entry | O(log n), amortised |
| Update known client's deadline | O(log n) |
| Remove known heap entry | O(log n) |
| Connected-client lookup | O(n) |
| Circular buffer insertion | O(1) in message count |
| Retrieve retained history | O(h), where h ≤ 15 |

The indexed heap improves deadline management independently of the linked-list lookup required to identify clients

## 6. Concurrency and Synchronisation

### Reader-Writer Lock

A POSIX reader-writer lock, `clients_lock`, protects shared client state, including:

- Connected-client registry
- Waiting-client registry
- Client-specific mute lists
- Administrator approval state
- Activity min-heap

Read locks permit concurrent operations that inspect client state, including broadcasts and private message delivery

Write locks provide exclusive access for operations that modify shared state, including registration, removal, renaming, muting, administrator approval and activity updates

### Shared Object Lifetime

The client registry and activity heap reference the same dynamically allocated client objects

Using a common lock for both structures simplifies object lifetime management and prevents concurrent heap operations from accessing client objects that have already been freed

The implementation maintains the following invariants:

- Every connected client has one corresponding activity heap entry
- Waiting clients are excluded from the activity heap
- Each client's heap index identifies its current heap position
- Heap entries are removed before their associated client objects are freed

Heap registration and removal are integrated directly into the client management functions, ensuring consistent behaviour across connection, disconnection, administrator removal and inactivity removal

### History Mutex

The circular history buffer is protected by a dedicated POSIX mutex

The mutex protects message storage, insertion indices and message counts

History retrieval copies messages into a local snapshot, allowing the history mutex to be released before network transmission

### Lock Ordering

Where both locks are required, the client registry lock is acquired before the history mutex

Maintaining a consistent acquisition order avoids circular-wait deadlocks between these shared resources

## 7. Inactivity Monitoring

The monitoring thread periodically examines the earliest deadline in the activity heap

Timing uses `CLOCK_MONOTONIC`, avoiding discontinuous wall-clock adjustments when calculating elapsed time

The default configuration is:

| Parameter | Value |
|---|---|
| Inactivity threshold | 5 minutes |
| Ping response timeout | 60 seconds |
| Monitoring interval | 1 second |

These values are configurable in `activityh`

When a client exceeds the inactivity threshold, the server sends a `ping$` message and updates the client's state to `CLIENT_AWAITING_PING`

The client displays an inactivity warning requesting a manual `ret-ping$` acknowledgement

Manual acknowledgement was selected to monitor user presence rather than solely application responsiveness. An automatic response would allow an unattended client application to remain connected indefinitely

Incoming requests from connected clients refresh their activity timestamp and return them to the active state

If the response deadline expires without further activity, the monitoring thread removes the client, releases associated resources and notifies the remaining participants

```mermaid
stateDiagram-v2
    [*] --> Active: Client admitted
    Active --> Active: Incoming request
    Active --> AwaitingPing: Inactivity threshold exceeded
    AwaitingPing --> Active: Incoming request or ret-ping$
    AwaitingPing --> Removed: Response deadline expires
    Active --> Removed: Disconnect or kick
    Removed --> [*]
```

## 8. Administrator Approval Extension

Administrator approval provides an additional admission-control mechanism beyond the standard administrator kick command

Approval mode is disabled by default

### Example Workflow

Start the administrator client:

```bash
/chat_client 6666
```

Register and enable approval:

```text
conn$ Admin
adminon$
```

A new client requests admission:

```text
conn$ Alice
```

The request is registered in the waiting-client list, and the administrator receives an approval notification

The administrator admits the client using:

```text
add$ Alice
```

The client is then transferred into the connected-client registry, registered in the activity heap and provided with recent chat history

### Additional Behaviour

- Duplicate usernames and pending requests are rejected
- Waiting clients may cancel their requests using `disconn$`
- Connected clients cannot rename themselves to reserved pending usernames
- Disabling approval admits pending clients automatically
- Administrator disconnection or inactivity removal disables approval and admits pending clients
- Allocation failures are handled without intentionally leaving partially registered client objects

## 9. Repository Structure

```text
multi-threaded-chat/
├── chat_serverc       Server entry point and listener
├── chat_serverh       Server declarations
├── chat_clientc       Client threads and user interface
├── udpc               UDP socket implementation
├── udph               UDP socket interface
├── workerc            Request parsing and dispatch
├── workerh            Worker declarations
├── chat_functionsc    Command handling and chat operations
├── chat_functionsh    Chat function declarations
├── clientsc           Client and waiting-list management
├── clientsh           Client structures and declarations
├── historyc           Thread-safe circular buffer
├── historyh           History interface
├── activityc          Indexed min-heap and timestamps
├── activityh          Activity interface and configuration
├── monitorc           Inactivity monitoring thread
├── monitorh           Monitor declarations
├── tests/
│   ├── test_historyc  Circular buffer unit tests
│   └── test_activityc Activity heap unit tests
├── doitsh             Automated build and test script
├── gitignore
└── READMEmd
```

## 10. Testing

### Automated Unit Tests

The repository includes standalone unit tests for the history and activity modules

Run the history tests independently:

```bash
gcc -Wall -Wextra -g -pthread -I \
    tests/test_historyc historyc \
    -o tests/test_history

/tests/test_history
```

Run the activity heap tests independently:

```bash
gcc -Wall -Wextra -g -pthread -I \
    tests/test_activityc activityc \
    -o tests/test_activity

/tests/test_activity
```

Both test suites are also executed automatically by `doitsh`

### Integration Testing

The following scenarios provide coverage of the principal application behaviours:

| Feature | Test scenario |
|---|---|
| Registration | Connect multiple clients with distinct usernames and ports |
| Duplicate registration | Attempt to reuse a connected or reserved username |
| Broadcasting | Verify delivery to connected, non-muted clients |
| Private messaging | Verify delivery only to the intended, non-muting recipient |
| Muting | Mute, rename and unmute a client |
| Disconnection | Disconnect and reconnect using the previous username |
| Administrator removal | Remove a client using `kick$` |
| Approval mode | Request, approve and cancel pending connections |
| History | Broadcast more than 15 messages and connect a new client |
| Inactivity | Leave a client idle until it receives a ping |
| Acknowledgement | Respond using `ret-ping$` and verify continued membership |
| Timeout | Ignore an inactivity warning and verify removal |
| Administrator timeout | Verify approval mode is disabled when the administrator is removed |
| User interface | Verify independent input and live output across multiple clients |

### Memory Safety

The automated build script enables AddressSanitizer for the server

This supports detection of memory errors such as:

- Heap use-after-free
- Invalid memory accesses
- Buffer overflows
- Double-free errors

Particular attention is given to client removal, mute-list cleanup, heap updates and independently allocated worker contexts

## 11. Design Trade-offs and Limitations

- **UDP reliability:** Datagram delivery and ordering are not guaranteed The application does not currently implement acknowledgements, retransmissions or sequence numbers for general chat traffic
- **Client lookup:** Linked-list searches remain linear, although activity heap operations are logarithmic
- **Thread scalability:** Creating a worker per request simplifies concurrency but may introduce overhead under high request volumes
- **Lock contention:** Activity updates require exclusive access to shared client state Some network transmissions also occur within critical sections
- **Monitoring granularity:** Periodic polling is used instead of condition-variable-based deadline scheduling
- **Administrator authentication:** Administrator privileges are determined by the reserved client port, as specified in the assignment This is not a production-grade authentication mechanism
- **Persistence:** Client identities, mute settings and server history are maintained in memory rather than persistent storage
- **Pending requests:** Waiting clients are not subject to connected-client inactivity monitoring
- **Request ordering:** Independently scheduled workers may process concurrent requests in a different order from their arrival

## 12. Potential Future Enhancements

- Hash-based client lookup to complement the indexed min-heap
- Bounded worker thread pool and synchronised request queue
- Condition-variable-based monitoring driven by the earliest deadline
- Reliable communication using acknowledgements and retransmissions
- Persistent client identities and reconnection state
- Multiple independent chat rooms
- Authenticated administrator privileges
- Single-terminal interface using ncurses
- Graceful server shutdown with coordinated thread and resource cleanup

## 13. Technologies

- C
- POSIX threads
- UDP and IPv4 sockets
- Reader-writer locks and mutexes
- Dynamic memory allocation
- Linked lists
- Circular buffers
- Indexed binary min-heaps
- Monotonic clocks
- GCC and AddressSanitizer
- Bash and Linux terminal utilities
- Git

## Reference

[ELEC50014 — Assignment 2: Multithreaded Chat Application](https://sarimbaig01githubio/elec50014/Docs/Assignment2html)