# PartScout

PartScout is a hardware price-tracking and PC build web application. Users can
browse parts, compare prices, check build compatibility, plan and share builds,
and sign in to an admin console.

It uses a C++17 backend, binary files for persistence, and an HTML/CSS/JavaScript
frontend. The browser displays the interface and sends requests; application
rules and data handling stay in the C++ backend.

## Project Layout

| Folder or file | Purpose |
| --- | --- |
| `src/` | C++ server and application logic |
| `frontend/` | Website pages, styles, and scripts |
| `data/` | Binary application data |
| `Dockerfile`, `entrypoint.sh` | Build and start the Docker deployment |

The server hosts the frontend and handles its requests on the same host and
port. This keeps the client/server integration simple: one application, with
the browser as the UI and C++ as the source of business logic.

## Team Ownership

Changes are organized into branches and merged into `main` through Pull
Requests.

| Branch | Owner | Files |
| --- | --- | --- |
| `main` | Abdullah (Member 1 — Repo Owner) | Repository setup and `.gitignore` |
| `data` | Affan (Member 2 — Collaborator) | `data/users.bin`, `data/products.bin`, `data/offers.bin`, `data/prices.bin`, `data/builds.bin`, `data/shares.bin`, `data/config.bin` |
| `backend-core` | Affan | `src/auth.cpp`, `src/admin.cpp`, `src/ds.h`, `src/compatibility.cpp`, `src/bin_utils.h` |
| `backend` | Abdullah | `src/models.h`, `src/catalogue.cpp`, `src/builds.cpp`, `src/planner.cpp`, `src/worker.cpp` |
| `client-server` | Abdullah | `src/main.cpp`, `src/http_server.cpp` |
| `frontend` | Abdullah | `frontend/` |
| `deployment` | Affan | `Dockerfile`, `entrypoint.sh`, `.dockerignore` |
| `docs` | Affan | Project guides, test report, and this README |

## Data and Core Concepts

The application stores users, products, offers, price history, builds, shares,
and configuration in `users.bin`, `products.bin`, `offers.bin`, `prices.bin`,
`builds.bin`, `shares.bin`, and `config.bin`. C++ code reads and writes these
files using binary serialization.

The Docker startup script copies seed files into `/app/data/` only when those
files are missing. Existing files are left unchanged. Passwords are salted by
appending `PartScoutSalt` before hashing.

The backend uses a chaining `HashTable`, Merge Sort, Min-Heap, AVL Tree,
build-history Stack, Circular Queue, and Bloom Filter. Compatibility checks,
build planning, and alternative-part search are handled by the backend.

## Run on Windows

Install MinGW-w64/MSYS2 UCRT64 and make sure `g++` is available in PowerShell.
From the project root, build and start the server:

```powershell
g++ -std=c++17 -pthread src\http_server.cpp src\auth.cpp src\admin.cpp src\builds.cpp src\catalogue.cpp src\compatibility.cpp src\planner.cpp src\worker.cpp -lws2_32 -o PartScoutServer.exe
.\PartScoutServer.exe
```

Open <http://127.0.0.1:8080/>. Run the executable from the project root so it
can find `data\` and `frontend\`. The server binds to `0.0.0.0` and uses the
`PORT` environment variable when set; the default is `8080`.

## Docker Deployment

With Docker available on Windows, build and run the image from the project root:

```powershell
docker build -t partscout:eval .
docker run --rm -p 8080:8080 -e PORT=8080 partscout:eval
```

Open <http://127.0.0.1:8080/>. The health check is `GET /health`.

Deployed URL: `https://<your-deployed-url>` (replace with the final URL).

Free-tier hosting may spin down inactive services, causing wake delays, or
reset container files during restarts and redeployments. A reset may restore
the pre-seeded `.bin` data. Persistent storage is needed to retain changes
across container resets.

`data/users.bin` is excluded from Git. A remote Docker build must receive it
privately in the build context if the deployment needs its seeded user
accounts. Keep the resulting image private because it contains user data.

## Evaluation Account and Smoke Test

| Role | Username | Password |
| --- | --- | --- |
| Administrator | `admin` | `admin@PartScout123` |

Check before submission:

- [ ] The Windows server starts and the home page loads.
- [ ] Hardware browsing, search, and offer comparison work.
- [ ] Build compatibility checks and build planning work.
- [ ] Admin login opens the admin console.
- [ ] `GET /health` succeeds.
- [ ] For Docker deployment, the image builds and the container starts.
