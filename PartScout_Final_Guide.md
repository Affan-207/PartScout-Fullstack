# PartScout: Simple & Achievable Development Workflow (C++ with `.bin` Files)

This guide keeps everything **simple and achievable**—you can use `string` and `vector` (dynamic array), and work in three clearly segregated phases:

* **Phase 1 (Core Logics & Backend):** Auth, catalogue, compatibility, build planner, alternatives, saved builds, undo/share, and `.bin` persistence. No rate limiting, background scraping, or live admin locks yet.
* **Phase 2 (Admin, Multi-User, Queue & Rate Limiting):** Complete second phase built *after* Phase 1 works—adding live `config.bin` admin controls, app locking, circular job queue, single-worker serialization, per-account rate limits, and per-retailer background price refreshes.
* **Phase 3 (Minimal HTML/CSS/JS Frontend Integration):** Thin browser UI over the C++ backend with zero business logic in JavaScript and credential-gated admin controls.

It strictly follows three rules:
1. **`.bin` files only** (`ios::binary`) using a tiny `bin_utils.h` helper for `string`.
2. **Only your project's data structures** (no `unordered_map` or `map`—you will use your own Chaining Hash Table, Merge Sort, Min-Heap, Linked List, Category Tree, BST, AVL Tree, Stack, Circular Queue, BFS, DFS, and Bloom Filter).
3. **`using namespace std;`** everywhere (no `std::` prefixes).

## System Architecture & Synchronisation Contract

To keep both human developers and LLMs aligned across all three phases, every module obeys the same contracts:

```
[Browser UI (Phase 3)]  --fetch()-->  [C++ HTTP Bridge]
                                             |
       +-------------------------------------+-------------------------------------+
       v                                     v                                     v
[Auth & Bloom Filter]              [Catalogue & Planner]               [Worker & Admin (Phase 2)]
  - HashTable<string>                - Vector, Tree, BST, AVL            - Circular Queue (FIFO)
  - users.bin                        - Merge Sort, Min-Heap, List        - Single Worker (mutex/loop)
                                     - DFS Build, BFS Alternatives     - Rate Limit HashTables
                                     - products/offers/prices.bin        - config.bin (live reload)
                                             |
                                             v
                                 [Builds, Undo & Share]
                                   - Stack<Build> (undo)
                                   - builds.bin, shares.bin
```

* **Synchronisation rule 1 (Single source of truth for structs):** `models.h` defines all record structs (`User`, `Product`, `Offer`, `PriceEvent`, `Build`, `Share`, and Phase 2's `AppConfig`, `Job`).
* **Synchronisation rule 2 (Index consistency):** Whenever `allProducts` or `allOffers` changes, rebuild or update the corresponding `HashTable`, `BST`, and `AVL` indexes so lookups never point to stale indices.
* **Synchronisation rule 3 (Write serialization):** Phase 1 writes `.bin` files directly from the single console loop; Phase 2 routes all mutations and refreshes through the `Circular Queue` single worker.
* **Synchronisation rule 4 (Thin client boundary):** Phase 3 never duplicates compatibility checks, sorting, hashing, or quota math in JavaScript.

## Phase Segregation Overview

| Phase | Focus | Deliverables & Files | Exit Criteria |
| ----- | ----- | ----- | ----- |
| **Phase 1: Core Logics & Backend** | Domain rules, data structures, local `.bin` persistence, console menu | `bin_utils.h`, `models.h`, `ds.h` (Phase 1 set), `auth.cpp`, `catalogue.cpp`, `compatibility.cpp`, `planner.cpp`, `builds.cpp`, `main.cpp` | Users can sign up/log in, browse/search/filter/compare, generate builds, check compatibility, find alternatives, save/edit/undo/share builds, and reload from `.bin` files. |
| **Phase 2: Admin, Multi-User, Queue & Rate Limiting** | Concurrency safety, live runtime controls, quotas, scheduled refreshes | `data/config.bin`, `admin.cpp`, `worker.cpp`, Circular Queue & rate-limit tables in `ds.h`, menu wiring in `main.cpp` | Admin changes `config.bin` live without restart; `APP_LOCKED` pauses writes/searches while keeping saved builds readable; write/refresh jobs serialize via Circular Queue; per-account & per-retailer limits enforce cleanly. |
| **Phase 3: Minimal HTML/CSS/JS Frontend** | Thin browser client talking to C++ endpoints | `frontend/index.html`, `frontend/style.css`, `frontend/app.js`, lightweight HTTP wrapper in C++ | All actions call C++ endpoints; zero business logic in JS; Admin settings stay hidden until backend verifies admin login credentials. |

## Suggested Folder Structure

```text
PartScout/
├── data/                # Binary files only (.bin)
│   ├── users.bin        # [Phase 1] Saves usernames & hashed passwords
│   ├── products.bin     # [Phase 1] All PC parts (CPU, GPU, RAM, etc.)
│   ├── offers.bin       # [Phase 1] Retailer prices for each part
│   ├── prices.bin       # [Phase 1] Price history events
│   ├── builds.bin       # [Phase 1] Saved user builds
│   ├── shares.bin       # [Phase 1] Builds shared between users
│   └── config.bin       # [Phase 2] Admin live settings
├── frontend/            # [Phase 3] Thin UI only (no business logic)
│   ├── index.html       # Tabs: Auth, Catalogue, Planner, Builds, Admin
│   ├── style.css        # Minimal styling
│   └── app.js           # fetch() calls + DOM rendering + admin login gate
└── src/
    ├── bin_utils.h      # [Phase 1] Tiny helper to read/write string to .bin files
    ├── models.h         # [Phase 1] Simple C++ structs (+ AppConfig & Job in Phase 2)
    ├── ds.h             # [Phase 1] Core DS (+ Circular Queue & limit tables in Phase 2)
    ├── auth.cpp         # [Phase 1] Sign up, login, Bloom Filter weak password check
    ├── catalogue.cpp    # [Phase 1] Browse (Tree), Search (BST), Filter (AVL), Offers, History
    ├── compatibility.cpp# [Phase 1] Simple if/else hardware compatibility rules
    ├── planner.cpp      # [Phase 1] Build generator (DFS) & alternatives finder (BFS)
    ├── builds.cpp       # [Phase 1] Save, edit, Undo (Stack), and share builds
    ├── admin.cpp        # [Phase 2] Live config.bin panel, app lock, queue monitor
    ├── worker.cpp       # [Phase 2] Circular queue, single worker, rate limiters, refresh
    └── main.cpp         # [Phase 1 -> Phase 2 -> Phase 3] Entry point tying phases together
```

---

# Phase 1: Actual Development of Logics & Backend

Complete all steps in Phase 1 and verify end-to-end console behavior before starting Phase 2.

## Step 0: Binary String Helper (`bin_utils.h`)

### Why You Need This
You can't do `file.write((char*)&myStruct, sizeof(myStruct))` when a struct contains `string`. Write the string's **length** first, then its **characters**.

### Logic Visualization
```text
writeString("affan")  -->  [ size_t(5) ][ 'a' ][ 'f' ][ 'f' ][ 'a' ][ 'n' ]
readString(in)      -->  read len=5  -->  allocate string(5)  -->  read 5 bytes
```

### Example Scenario
Saving `username = "affan"` writes 8 bytes (or 4 bytes depending on architecture) for length `5` followed by `affan`. On reload, `readString` reads `5` first so it never over-reads into the next field (`passwordHash`).

```cpp
#pragma once
#include <fstream>
#include <string>
using namespace std;

inline void writeString(ofstream& out, const string& s) {
    size_t len = s.size();
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    out.write(s.data(), len);
}

inline string readString(ifstream& in) {
    size_t len = 0;
    in.read(reinterpret_cast<char*>(&len), sizeof(len));
    string s(len, '\0');
    in.read(&s[0], len);
    return s;
}

template <typename T>
inline void writeVal(ofstream& out, const T& val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(val));
}

template <typename T>
inline T readVal(ifstream& in) {
    T val{};
    in.read(reinterpret_cast<char*>(&val), sizeof(val));
    return val;
}
```

## Step 1: Data Models (`models.h`)

Normal C++ structs using `string`, `int`, and `bool`:

### Example Scenario
A `Product` row for `"Ryzen 5 5600"` carries both hardware specs (`socket = "AM4"`, `wattage = 65`) and ranking metadata (`tier = 2`, `basePrice = 32500`) so `compatibility.cpp` and `planner.cpp` share the exact same record without extra joins.

```cpp
#pragma once
#include <string>
using namespace std;

struct User {
    string username;
    string passwordHash;
};

struct Product {
    string id;          // e.g. "CPU1"
    string category;    // e.g. "CPU", "Motherboard", "RAM", "GPU", "PSU", "Case"
    string brand;       // e.g. "AMD", "Intel", "NVIDIA"
    string name;        // e.g. "Ryzen 5 5600"
    string socket;      // e.g. "AM4", "LGA1700" ("NONE" if not CPU/Mobo)
    string ramGen;      // e.g. "DDR4", "DDR5"
    string formFactor;  // e.g. "ATX", "mATX"
    int wattage;        // Power draw for CPU/GPU, or capacity for PSU
    int lengthMM;       // GPU length or Case max GPU length
    int tier;           // 1 = budget, 2 = mid-range, 3 = high-end
    int basePrice;      // Best current PKR price
};

struct Offer {
    string productID;
    string retailer;    // e.g. "CZone", "PakByte", "ZahComputers"
    string url;         // Product URL for Phase 2 background price refresh
    int pricePKR;
    bool inStock;
    string lastChecked; // e.g. "2026-12-23"
};

struct PriceEvent {
    string productID;
    int pricePKR;
    string date;
};

struct Build {
    string buildID;
    string ownerUsername;
    string buildName;
    string cpuID, moboID, ramID, gpuID, psuID, caseID;
};

struct Share {
    string buildID;
    string sender;
    string recipient;
};
```

## Step 2: Project Data Structures Cheat Sheet (`ds.h`)

Keep every data structure in one simple header file (with `using namespace std;`), strictly matching your project list:

| # | Project Data Structure | Phase | Simple C++ Implementation | Where It Is Used |
| ----- | ----- | ----- | ----- | ----- |
| 1 | **Dynamic array** | Phase 1 | `vector<Product>` | Stores product catalogue & offers |
| 2 | **Stack** | Phase 1 | `stack<Build>` | Undo last edit to a build |
| 3 | **Circular queue** | Phase 2 | Fixed-size array with `front`, `rear`, `count` | FIFO job queue for multi-user writes & refreshes |
| 4 | **Merge sort (own)** | Phase 1 | Simple recursive `mergeSort()` on `vector<Offer>` | Sort offers by `pricePKR` |
| 5 | **Min-heap** | Phase 1 | `priority_queue` (min-heap comparator) | Cheapest K offers for a part |
| 6 | **Linked list** | Phase 1 | `list<PriceEvent>` or simple `Node*` list | Per-product price history |
| 7 | **Tree traversal** | Phase 1 | Simple `CategoryNode` tree (preorder / postorder) | Browse menu & count products |
| 8 | **BST** | Phase 1 | Simple `BSTNode` ordered by `Product.name` | Search by model name & alphabetical list |
| 9 | **AVL tree** | Phase 1 | Simple `AVLNode` ordered by `Offer.pricePKR` | Price range queries (e.g., PKR 60k–90k) |
| 10 | **Hash table (own chaining)** | Phase 1 (+ Phase 2 buckets) | `vector<list<pair<string, T>>>` | Replace `unordered_map` for `username -> user`, `productID -> index`, and (in Phase 2) rate-limit buckets |
| 11 | **BFS** | Phase 1 | `queue<string>` on adjacency list | Find nearest compatible alternatives |
| 12 | **DFS** | Phase 1 | Recursive backtracking function | Generate compatible builds within budget |
| 13 | **Bloom filter** | Phase 1 | `vector<bool>` + 2–3 hash functions | Warn about weak passwords on sign-up |

> **Tip:** Your own chaining Hash Table (`HashTable<T>`) is only ~30 lines of C++ and completely replaces `unordered_map` everywhere.

## Step 3: Login & Sign Up (`auth.cpp`)

### Overview
Handles creating accounts and logging in using your own **Chaining Hash Table** and a **Bloom Filter** for weak password checks.

### Binary File Used
* `data/users.bin` (`ios::binary`)

### Logic Visualization
```text
Sign Up("affan", "123456")
  --> BloomFilter("123456") == true  --> Warn: "Weak password"
  --> Hash("123456" + salt) -> bucket = key % size
  --> Store in HashTable + append to users.bin

Login("affan", "affanpassword123")
  --> Lookup "affan" in HashTable -> compare salted hash -> issue sessionId
```

### Example Scenario
User `affan` signs up with `affanpassword123`. It passes the Bloom Filter check, gets hashed with `"PartScoutSalt"`, and is written to `users.bin`. On next launch, `auth.cpp` reloads `users.bin` into `userTable` so `affan` can log in again.

### Step-by-Step Guide
1. **Load Users on Startup**: Open `data/users.bin` (`ios::binary`), read `count`, read each `username` and `passwordHash` with `readString()`, and insert into `HashTable<string> userTable`.
2. **Weak Password Check (Bloom Filter)**: Seed common weak passwords (`"123456"`, `"password"`, `"qwerty"`, `"admin"`) into a `vector<bool>` bitset with 2–3 hashes and warn on match.
3. **Sign Up & Save**: Reject duplicates via `userTable.contains(username)`, hash `password + "PartScoutSalt"`, update `allUsers` + `userTable`, and rewrite `data/users.bin`.
4. **Log In**: Hash the entered password with `"PartScoutSalt"` and compare with `userTable.get(username)`.

## Step 4: Catalogue, Search & Offers (`catalogue.cpp`)

### Overview
Loads PC parts, shop offers, and price history from `.bin` files and indexes them into your project's data structures.

### Binary Files Used
* `data/products.bin`
* `data/offers.bin`
* `data/prices.bin`

### Logic Visualization
```text
products.bin --> vector<Product> --+--> HashTable<int> (id -> index)
                                   +--> BST (ordered by Product.name)
                                   +--> Category Tree (preorder menu, postorder count)

offers.bin   --> vector<Offer>   --+--> AVL Tree (pricePKR range queries)
                                   +--> Merge Sort / Min-Heap (cheapest K offers)

prices.bin   --> Linked List per productID (chronological PriceEvent nodes)
```

### Example Scenario
A buyer filters GPUs between `60000` and `90000` PKR using the **AVL Tree**, compares `RX 6600` offers from CZone (`64500`) and PakByte (`67000`) using **Merge Sort**, and opens the **Linked List** history to confirm prices dropped from `68000` earlier in the month.

### Step-by-Step Guide
1. **Load Data into Project Structures**: Populate `allProducts`, `allOffers`, and `allHistory`; index `productID -> index` in `HashTable<int>`; insert into **BST**, **AVL Tree**, and per-product **Linked List**.
2. **Browse by Category (Tree Traversal)**: Preorder builds the menu; postorder counts items per branch.
3. **Search by Name (BST)**: Match model name or prefix.
4. **Filter by Price Range (AVL Tree)**: Return offers where `minPKR <= pricePKR <= maxPKR`.
5. **Compare Offers (Merge Sort & Min-Heap)**: Sort with your own Merge Sort; extract cheapest `K` offers with a Min-Heap.
6. **View Price History (Linked List)**: Walk the product's linked list in order.

## Step 5: Compatibility Checker (`compatibility.cpp`)

### Overview
`vector<string> checkCompatibility(const Build& b)` returns plain-English error messages (empty vector = 100% compatible).

### Logic Visualization
```text
Build b --> [Socket match?] --> [RAM gen match?] --> [Case fits Mobo?] --> [GPU fits Case?] --> [PSU >= CPU+GPU+100W?]
                 | NO                | NO                  | NO                  | NO                   | NO
                 v                   v                     v                     v                      v
           Push clear text reason into errors vector and return all mismatches.
```

### Example Scenario
Pairing an `AM4` CPU with an `LGA1700` motherboard and a `320mm` GPU inside a `290mm` case returns two clear messages so the user fixes both before buying.

### Rules to Check
1. **CPU & Motherboard Socket**: `cpu.socket != mobo.socket`
2. **RAM & Motherboard Generation**: `ram.ramGen != mobo.ramGen`
3. **Motherboard & Case Form Factor**: `mobo.formFactor == "ATX" && pcCase.formFactor == "mATX"`
4. **GPU & Case Clearance**: `gpu.lengthMM > pcCase.lengthMM`
5. **PSU Wattage**: `psu.wattage < cpu.wattage + gpu.wattage + 100`

## Step 6: Build Generator & Alternatives (`planner.cpp`)

### Logic Visualization
```text
DFS: CPU -> Mobo -> RAM -> GPU -> PSU -> Case
       |-- cost > budget?  --> PRUNE (backtrack)
       |-- incompatible?  --> PRUNE (backtrack)
       |-- complete?      --> Score by useCase & keep best

BFS: startPartID --> queue neighbors (same category, |tier diff| <= 1) --> top 3 substitutes
```

### Example Scenario
A user with `200000` PKR, `useCase = "gaming"`, and an already-owned `PSU1` (`cost = 0`) runs DFS to find the highest-tier compatible GPU within budget. If `GPU_X` is out of stock, BFS returns the closest compatible GPU within `tier ± 1`.

### Step-by-Step Guide
1. **Generate a Build (DFS / Backtracking)**: Partition `allProducts` by category, treat owned parts as cost `0`, prune on budget/compatibility failure, and score candidates by `useCase`.
2. **Find Nearest Alternatives (BFS)**: Build an adjacency list for same-category parts with `abs(a.tier - b.tier) <= 1` and run BFS from `productID`.

## Step 7: Save, Edit, Undo & Share Builds (`builds.cpp`)

### Binary Files Used
* `data/builds.bin`
* `data/shares.bin`

### Logic Visualization
```text
Before Edit: undoStack.push(currentBuild)  -->  [Build v1] (top)
Edit:        currentBuild.gpuID = "GPU2"
Undo:        currentBuild = undoStack.top(); undoStack.pop();  --> back to Build v1
Share:       verify recipient in userTable --> append Share{buildID, sender, recipient} -> shares.bin
```

### Example Scenario
`affan` swaps `GPU1` for `GPU2` on build `B1`, clicks Undo to restore `GPU1`, and shares `B1` with `ali` so `ali` can view or copy it.

### Step-by-Step Guide
1. **Save Build**: Assign `ownerUsername = currentUser`, append to `allBuilds`, and rewrite `data/builds.bin`.
2. **Edit & Undo (Stack)**: Push snapshot before mutating; pop to revert.
3. **Share Build**: Confirm recipient exists in `userTable`, append `Share`, and save `data/shares.bin`.
4. **View / Copy Shared Builds**: Filter `allShares` by `recipient == currentUser` and optionally clone under `currentUser`.

## Step 8: Phase 1 Main Menu (`main.cpp`)

```text
=== Welcome to PartScout (Pakistan) - Phase 1 ===
1. Sign Up / Log In
2. Browse (Tree) & Search Parts (BST)
3. Filter by Price (AVL) / Compare Offers (Merge Sort & Min-Heap) / Price History (Linked List)
4. Generate a PC Build for My Budget (DFS)
5. Check Compatibility of a Custom Build
6. Find Nearest Alternatives for a Part (BFS)
7. My Saved Builds (Edit / Undo Stack / Share)
0. Exit
```

---

# Phase 2: Admin, Multi-User, Queue & Rate Limiting

Start Phase 2 **only after** Phase 1 compiles, persists `.bin` files cleanly, and passes all core flows above. Do not mix Phase 2 gates into Phase 1 logic until the worker/config layer is ready.

## Step 9: Admin Control Panel & Live Settings (`admin.cpp` + `data/config.bin`)

### Overview
Stores all configurable limits in `data/config.bin` so the admin can change rules live without restarting the program. Every new request reads from the in-memory `AppConfig` struct, so changes apply immediately from the very next request.

### Binary File Used
* `data/config.bin` (`ios::binary`)

### Logic Visualization
```text
Admin edits setting --> update AppConfig in memory --> writeVal(config.bin)
Next request        --> reads live AppConfig.APP_LOCKED / SEARCH_LIMIT_X immediately
```

### Example Scenario
During a flash sale, the admin toggles `APP_LOCKED = true` and lowers `SEARCH_LIMIT_X` to `10`. Searches and edits immediately return `"App is currently locked by admin"`, while users can still open their saved builds.

### `AppConfig` Struct (add to `models.h` in Phase 2)
```cpp
struct AppConfig {
    int SEARCH_LIMIT_X = 20;
    int WINDOW_Y_MINUTES = 10;
    int MAX_RETAILER_SOURCES = 5;
    int MAX_RESULTS_PER_SEARCH = 40;
    int MAX_SAVED_BUILDS = 20;
    int PRICE_REFRESH_MINUTES = 30;
    int RETAILER_FETCHES_PER_MIN = 10;
    int MAX_PENDING_JOBS = 300;
    int PRICE_HISTORY_DAYS = 180;
    bool APP_LOCKED = false;
};
```

### Step-by-Step Guide
1. **Load / Save `config.bin`**: Seed defaults if missing; otherwise load `AppConfig` at startup.
2. **Admin Menu Options**: Update limits live, toggle `APP_LOCKED` (keeping saved builds readable), enqueue `REFRESH_PRICES`, and inspect pending jobs in the circular queue.

## Step 10: Multi-User Design & Circular Request Queue (`worker.cpp`)

### Overview
To safely support **30+ concurrent users** without two users writing to the same `.bin` file at the same time, every request that writes to disk (saving/editing/sharing builds, refreshing prices) goes into a **Circular Queue**, and a **single worker** processes jobs strictly one by one in FIFO order.

### Logic Visualization
```text
User A (SAVE_BUILD)  --+
User B (SHARE_BUILD) --+--> [Circular Queue: front .. rear, count <= MAX_PENDING_JOBS]
User C (REFRESH)     --+                     |
                                             v (1 worker only)
                                  Execute & write .bin safely
```

### Example Scenario
Thirty users submit build saves and shares at once. Enqueue wraps around `buffer[rear]` modulo `maxSize`; if `count == MAX_PENDING_JOBS`, extra jobs are rejected cleanly instead of crashing or corrupting `builds.bin`.

### Access Rules
* **Public data**: Products, offers, and price history can be read by everyone.
* **Private data**: Account details and saved builds can only be viewed/edited by their `ownerUsername` (unless explicitly shared in `shares.bin` with a recipient's username).

### Define a `Job` Struct (add to `models.h` in Phase 2)
```cpp
struct Job {
    string type;      // "SAVE_BUILD", "EDIT_BUILD", "SHARE_BUILD", "SEARCH", "REFRESH_PRICES"
    string username;
    string payload;   // e.g. buildID or search query
};
```

### Step-by-Step Guide
1. **Implement the Circular Queue (`ds.h`)**: Fixed-size buffer with `front`, `rear`, `count`; reject when `count >= config.MAX_PENDING_JOBS`.
2. **Single Worker Loop**: Dequeue and execute jobs sequentially (wrap `enqueue`/`dequeue` with a `mutex` if multi-threaded).

## Step 11: Per-Account Request Limit (`worker.cpp`)

### Overview
Prevents any single user from spamming searches or build generations. Default rule: **`X = 20` requests per `Y = 10` minutes** (editable live in `config.bin`).

### Logic Visualization
```text
allowRequest("affan")
  --> prune timestamps older than (now - Y * 60)
  --> size >= X ?  YES --> return false ("Rate limit reached")
                   NO  --> push(now) -> return true
```

### Example Scenario
`affan` fires 20 build generations in 4 minutes; the 21st is blocked until the oldest timestamp expires outside the 10-minute window.

### Step-by-Step Guide
1. Maintain `HashTable<vector<time_t>> userRequestTimes`.
2. Prune expired timestamps before checking `timestamps.size() >= config.SEARCH_LIMIT_X`.

## Step 12: Background Price Refresh (Rate-Limited per Retailer)

### Overview
Periodically checks stored `Offer.url` values (every `config.PRICE_REFRESH_MINUTES`, default `30`), updates `offers.bin`, and appends new price changes to `prices.bin` without overwhelming any retailer's website.

### Logic Visualization
```text
REFRESH_PRICES job --> for each Offer:
                         check retailerFetchTimes[offer.retailer] (< RETAILER_FETCHES_PER_MIN/min)
                         fetch URL (or mock price in prototype)
                         if price changed --> update offers.bin + append Linked List & prices.bin + update AVL
```

### Example Scenario
`CZone` already had 10 fetches in the last 60 seconds, so `CZone` offers are deferred while `PakByte` offers still refresh and append a new `PriceEvent` to `prices.bin`.

### Step-by-Step Guide
1. Enqueue `"REFRESH_PRICES"` automatically or from the Admin panel.
2. Enforce `RETAILER_FETCHES_PER_MIN` using `HashTable<vector<time_t>> retailerFetchTimes`.
3. Update `offers.bin`, append `prices.bin` & Linked List, sync AVL, and optionally prune entries older than `PRICE_HISTORY_DAYS`.

## Step 13: Phase 2 Main Menu Integration (`main.cpp`)

```text
=== Welcome to PartScout (Pakistan) - Phase 2 ===
1. Sign Up / Log In
2. Browse (Tree) & Search Parts (BST)          [Locked if APP_LOCKED, rate-limited]
3. Filter by Price (AVL) / Compare Offers / Price History
4. Generate a PC Build for My Budget (DFS)     [Locked if APP_LOCKED, rate-limited]
5. Check Compatibility of a Custom Build
6. Find Nearest Alternatives for a Part (BFS)
7. My Saved Builds (Edit / Undo Stack / Share) [Edits/shares queued via worker]
8. Admin Control Panel (config.bin / Lock / Queue / Refresh)
9. Run Pending Worker Queue Now
0. Exit
```

---

# Phase 3: Simple, Minimal HTML/CSS/JS Frontend Integration

This section gives a complete, unambiguous specification so any developer or LLM can build an exact 1:1 clone of partscout_demo.html wired to the C++ backend.

1. Core Architectural Rule (Thin Client Only)

The frontend must not contain any business logic:

No compatibility checks in JS.

No sorting, filtering, DFS build generation, or BFS alternatives in JS.

No password hashing, Bloom Filter checks, or rate-limit math in JS.

No hardcoded admin credentials or local-only admin unlock in JS.

app.js only reads form inputs, sends fetch() requests to the C++ HTTP server, and renders the returned JSON/text (including backend errors such as "App is currently locked by admin" or "Rate limit reached").

2. Visual Design Tokens & Global Styling (frontend/style.css)

Reproduce these exact CSS variables and layout rules for a 1:1 visual match:

:root {
  --bg: #f6f7f9;
  --card: #ffffff;
  --text: #111827;
  --muted: #6b7280;
  --border: #e5e7eb;
  --accent: #0f766e;
  --accent-hover: #0d5e58;
  --danger: #b91c1c;
}


Typography: system-ui, -apple-system, sans-serif, box-sizing: border-box.

Header: White bar (--card) with 1px solid var(--border) bottom border, padding: 14px 20px, flex space-between, wrapping on small screens.

Left: .brand text "PartScout" (font-weight: 700; font-size: 1.15rem; color: var(--accent)).

Right: .badge pill "UI Demo Only — All logic executes on C++ Backend" (or "Connected to C++ Backend" in production).

Navigation Bar (<nav>): Horizontal flex row (gap: 8px, padding: 12px 20px, overflow-x: auto), white background, bottom border.

Tab buttons: outlined (1px solid var(--border)), border-radius: 8px, padding: 7px 14px, font-size: 0.9rem, white-space: nowrap.

Active tab (.active): background: var(--accent); color: #fff; border-color: var(--accent).

Main Container (<main>): max-width: 960px; margin: 24px auto; padding: 0 16px.

Cards (.card): White surface, 1px solid var(--border), border-radius: 12px, padding: 20px, margin-bottom: 16px.

Section headings (h2): margin: 0 0 8px; font-size: 1.15rem.

Hint text (p.hint): margin: 0 0 16px; font-size: 0.85rem; color: var(--muted).

Forms: .grid uses display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; margin-bottom: 14px. Labels are 0.8rem muted above full-width rounded inputs/selects (padding: 8px 10px).

Buttons: Primary .btn uses --accent fill and --accent-hover; secondary .btn-secondary uses --bg fill with --border.

Data Table: Full-width, collapsed borders, th muted 0.8rem, td padded 10px, bottom border per row. Stock status classes: .status-ok (--accent, bold) and .status-warn (--danger, bold).

Output Box (.output): background: var(--bg), 1px solid var(--border), border-radius: 8px, padding: 12px, white-space: pre-wrap, hidden by default with .hidden { display: none; }.

3. Exact Tab-by-Tab Component & API Specification

The app has 4 tabs inside <nav>. Only one <section class="card"> is visible at a time; inactive tabs have the .hidden class.

Tab 1: Catalogue (#tab-catalogue) — Active by Default

Heading: Browse & Compare Parts

Hint: Sends query to GET /api/products (BST search, AVL price range, Merge Sort offers).

Form Inputs (3-column .grid):

Search Model Name (<input type="text" placeholder="e.g. Ryzen 5 5600" />)

Min Price (PKR) (<input type="number" placeholder="20000" />)

Max Price (PKR) (<input type="number" placeholder="90000" />)

Action Button: Search Catalogue -> GET /api/products?q={name}&min={min}&max={max}

Results Table Columns: Part | Category | Retailer | Price (PKR) | Status

Example rows rendered from backend:

AMD Ryzen 5 5600 | CPU | CZone | 32,500 | In Stock (.status-ok)

B450M Pro-VDH | Motherboard | ZahComputers | 24,000 | In Stock (.status-ok)

RX 6600 8GB | GPU | PakByte | 64,500 | Low Stock (.status-warn)

Output Box: #catalogue-out (displays errors or summary messages from backend).

Tab 2: Build Planner (#tab-planner)

Heading: Generate PC Build

Hint: Sends inputs to POST /api/planner/generate (DFS backtracking + compatibility checker on backend).

Form Inputs (3-column .grid):

Budget (PKR) (<input type="number" value="200000" />)

Use Case (<select>: Gaming, Programming, Study, Video Editing)

Priority (<select>: Performance, Value, Quiet)

Action Button: Generate Build -> POST /api/planner/generate with JSON { budget, useCase, priority }

Output Box: #planner-out (renders backend's selected parts list, total PKR price, and plain-English compatibility rule explanations).

Tab 3: My Builds (#tab-builds)

Heading: My Saved Builds

Hint: Reads from builds.bin. Edits/shares go through POST /api/builds/* into the backend Circular Queue.

Form Inputs (2-column .grid):

Build Name (<input type="text" value="Dev + Light Gaming Rig" />)

Share With Username (<input type="text" placeholder="e.g. ali_dev" />)

Action Buttons (flex row, gap: 8px, wrapping):

Save Build (.btn) -> POST /api/builds/save

Undo Last Edit (.btn .btn-secondary) -> POST /api/builds/undo

Share (.btn .btn-secondary) -> POST /api/builds/share

Output Box: #builds-out (renders worker queue status or undo/share result).

Tab 4: Admin Panel (#tab-admin) — Protected by Credentials

This tab must require a valid admin username and password before showing or allowing any admin controls.

State A: Locked / Logged-Out View (#admin-login-view, visible by default)

Heading: Admin Login Required

Hint: Enter admin credentials to unlock live config.bin controls.

Form Inputs (2-column .grid):

Admin Username (<input type="text" id="admin-user" />)

Admin Password (<input type="password" id="admin-pass" />)

Action Button: Log In (.btn) -> POST /api/admin/login with JSON { username, password }

Error Output Box: #admin-login-out (shows "Invalid admin credentials" if backend rejects the login).

State B: Unlocked / Authenticated View (#admin-controls-view, hidden until login succeeds)

Only revealed when POST /api/admin/login returns { ok: true, token: "..." }.

Heading: Admin Control Panel

Hint: Updates config.bin live via POST /api/admin/config (no restart required).

Form Inputs (4-field .grid):

SEARCH_LIMIT_X (<input type="number" value="20" />)

WINDOW_Y_MINUTES (<input type="number" value="10" />)

MAX_PENDING_JOBS (<input type="number" value="300" />)

APP_LOCKED (<select>: false, true)

Action Buttons (flex row, gap: 8px, wrapping):

Save Settings (.btn) -> POST /api/admin/config (must send Authorization: Bearer <token>)

Trigger Price Refresh (.btn .btn-secondary) -> POST /api/admin/refresh (must send Authorization: Bearer <token>)

Log Out (.btn .btn-secondary) -> clears token in memory, hides #admin-controls-view, shows #admin-login-view.

Output Box: #admin-out (shows save/refresh confirmation or backend errors).

Backend Security Requirement

Never validate admin credentials in JavaScript.

Every protected endpoint (GET/POST /api/admin/config, POST /api/admin/refresh) must verify the admin session token on the C++ backend and return 401 Unauthorized if missing or invalid.

4. Minimal Tab-Switching & Fetch Logic (frontend/app.js)

let adminToken = null;

function showTab(name, btn) {
  document.querySelectorAll('main section').forEach(s => s.classList.add('hidden'));
  document.getElementById('tab-' + name).classList.remove('hidden');
  document.querySelectorAll('nav button').forEach(b => b.classList.remove('active'));
  btn.classList.add('active');
}

function showMessage(targetId, message) {
  const el = document.getElementById(targetId);
  el.textContent = message;
  el.classList.remove('hidden');
}

async function adminLogin() {
  const username = document.getElementById('admin-user').value.trim();
  const password = document.getElementById('admin-pass').value;
  const res = await fetch('/api/admin/login', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ username, password })
  });
  const data = await res.json();
  if (data.ok && data.token) {
    adminToken = data.token;
    document.getElementById('admin-login-view').classList.add('hidden');
    document.getElementById('admin-controls-view').classList.remove('hidden');
    document.getElementById('admin-login-out').classList.add('hidden');
  } else {
    showMessage('admin-login-out', data.error || 'Invalid admin credentials');
  }
}

function adminLogout() {
  adminToken = null;
  document.getElementById('admin-controls-view').classList.add('hidden');
  document.getElementById('admin-login-view').classList.remove('hidden');
  document.getElementById('admin-pass').value = '';
}


## Step 14: Frontend Folder Layout

Add a minimal `frontend/` folder alongside `src/` and `data/`:

```text
PartScout/
└── frontend/
    ├── index.html   # Minimal pages/tabs (Auth, Catalogue, Planner, Builds, Admin)
    ├── style.css    # Clean, simple layout styling
    └── app.js       # Thin fetch() layer only — no business logic
```

## Step 15: Connect Frontend to C++ Backend

Wrap your existing Phase 1 & Phase 2 C++ functions behind a lightweight HTTP layer (e.g., `cpp-httplib` single header) so the browser can call them directly.

| Frontend Action | Backend Endpoint | C++ Module Called |
| ----- | ----- | ----- |
| Sign up / Log in | `POST /api/auth/signup`, `POST /api/auth/login` | `auth.cpp` (Bloom Filter + Hash Table) |
| Browse / Search / Price range | `GET /api/products` | `catalogue.cpp` (Tree, BST, AVL) |
| Compare offers / Price history | `GET /api/offers`, `GET /api/history` | `catalogue.cpp` (Merge Sort, Min-Heap, Linked List) |
| Generate build | `POST /api/planner/generate` | `planner.cpp` (DFS) + `compatibility.cpp` |
| Nearest alternatives | `GET /api/planner/alternatives` | `planner.cpp` (BFS) |
| Save / Edit / Undo / Share builds | `POST /api/builds/*` | `builds.cpp` (Stack) via `worker.cpp` queue |
| Admin login | `POST /api/admin/login` | `admin.cpp` (verifies credentials on backend) |
| Admin settings / Lock / Refresh | `GET /api/admin/config`, `POST /api/admin/config`, `POST /api/admin/refresh` | `admin.cpp` + `data/config.bin` |

## Step 16: Strict Backend-Only Rule for `app.js`

* `app.js` **only** does three things:
  1. Read input values from HTML forms.
  2. Call `fetch(...)` to the C++ backend endpoint.
  3. Render the response text/JSON onto the page (including backend errors like `"Rate limit reached"` or `"App is currently locked by admin"`).
* **Never** validate compatibility rules, sort offers, check password strength, or store limits in JS.

### Example Scenario
The user enters `200000` PKR and clicks **Generate Build**. `app.js` posts the JSON payload to `POST /api/planner/generate` and renders the backend's build + compatibility explanation directly—with zero DFS or socket math in the browser.

## Step 17: Admin Panel Login Gate

The Admin Panel tab must stay **hidden by default** until valid admin credentials are verified by the C++ backend.

1. When the user opens the **Admin** tab, show **only** an admin login form (`username` + `password` + `Log In` button).
2. On submit, `app.js` sends `POST /api/admin/login` to the C++ backend.
3. The backend checks the credentials against the stored admin hash (in `users.bin` / `admin.cpp`):
   * **If credentials match:** Backend returns `{ ok: true, token: "..." }`. Only then does the frontend hide the login form and reveal the **Admin Settings** panel (`SEARCH_LIMIT_X`, `WINDOW_Y_MINUTES`, `MAX_PENDING_JOBS`, `APP_LOCKED`, Trigger Price Refresh, View Queue).
   * **If credentials do not match:** Backend returns `{ ok: false, error: "Invalid admin credentials" }`. The Admin Settings remain completely hidden, and only the error message is shown.
4. Every subsequent admin endpoint (`GET/POST /api/admin/config`, `POST /api/admin/refresh`) must also check the admin session token on the **C++ backend** so no one can bypass the UI.

### Example Scenario
Someone opens the Admin tab and submits wrong credentials: the backend returns `401`/`ok: false`, so the settings form stays hidden. A valid admin logs in, receives a token, and can toggle `APP_LOCKED` live.

---

# Conclusion: End-to-End Project Summary & Examples

1. **Binary Helpers (`bin_utils.h`)**
   * **What it does:** Reads and writes `string` lengths + bytes and raw values using `ios::binary`.
   * **Example:** Writing `"affan"` saves `5` (as `size_t`) followed by `a,f,f,a,n`; reading it back reconstructs the exact `string` without fixed `char[]` limits.
2. **Authentication (`auth.cpp` -> `users.bin`)**
   * **What it does:** Checks weak passwords with a Bloom Filter, hashes `password + salt` (or bucket index `key % m % size` in your chaining table), and stores `User{username, passwordHash}` records.
   * **Example:** Sign-up with `affan` / `affanpassword123` hashes `"affanpassword123PartScoutSalt"` -> saved as `[len=5]affan[len=...]hash` in `users.bin`; login generates a `sessionId` and looks up `affan` in the Hash Table in `O(1)` average time.
3. **Catalogue, Search & Offers (`catalogue.cpp` -> `products.bin`, `offers.bin`, `prices.bin`)**
   * **What it does:** Loads parts into a `vector`, indexes IDs in a Hash Table, orders names in a **BST**, indexes prices in an **AVL Tree**, sorts offers with **Merge Sort**, pulls cheapest `K` with a **Min-Heap**, and appends price changes to a **Linked List**.
   * **Example:** Filtering GPUs from `60000` to `90000` PKR walks the AVL range; comparing `RX 6600` across CZone/PakByte outputs cheapest first; opening history prints `2026-12-01: 68000` -> `2026-12-23: 64500`.
4. **Compatibility Checker (`compatibility.cpp`)**
   * **What it does:** Runs plain `if/else` checks on socket, RAM generation, form factor, GPU clearance, and PSU wattage.
   * **Example:** Pairing `AM4` CPU with `LGA1700` board or a `320mm` GPU with a `290mm` case returns clear text errors instead of letting the user buy incompatible parts.
5. **Build Planner & Alternatives (`planner.cpp`)**
   * **What it does:** Uses **DFS backtracking** to pick compatible parts inside a budget and **BFS** on a tier/category graph to find nearest substitutes.
   * **Example:** Budget `200000` PKR + `gaming` + owned `PSU1` (`cost = 0`) prunes over-budget branches and returns a full build; if `GPU_X` is out of stock, BFS returns the closest `tier ± 1` GPU.
6. **Builds, Undo & Sharing (`builds.cpp` -> `builds.bin`, `shares.bin`)**
   * **What it does:** Saves user builds, pushes snapshots to a **Stack** before edits for undo, and records shares between usernames.
   * **Example:** Changing `gpuID` from `GPU1` to `GPU2` pushes the old `Build` onto `undoStack`; clicking Undo restores `GPU1`; sharing `B1` from `affan` to `ali` writes `Share{"B1","affan","ali"}` to `shares.bin`.
7. **Admin, Multi-User Queue & Rate Limits (`admin.cpp`, `worker.cpp` -> `config.bin`)**
   * **What it does:** Persists live settings in `config.bin`, gates writes behind a **Circular Queue** + single worker, and tracks per-account/per-retailer timestamps in Hash Tables.
   * **Example:** Setting `APP_LOCKED = true` blocks new searches while keeping saved builds readable; 20 searches in 10 minutes triggers `"Rate limit reached"`; `SAVE_BUILD` jobs from 30 users run one by one without `.bin` corruption.
8. **Frontend Integration (`frontend/` -> C++ HTTP API)**
   * **What it does:** Renders forms/tables and calls `fetch()` endpoints with zero business logic in JS; Admin settings stay hidden until `POST /api/admin/login` returns a valid token.
   * **Example:** Wrong admin password keeps the settings panel hidden and shows an error; valid admin login unlocks `SEARCH_LIMIT_X`, `APP_LOCKED`, queue status, and refresh triggers.