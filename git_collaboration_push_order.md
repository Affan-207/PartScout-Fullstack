# PartScout — Git Collaboration Push Order

This guide uses the actual files and folders in this Codespace. Abdullah owns the
repository setup and main application areas; Affan owns the data, core backend,
deployment, and documentation areas.

## Member Roles

### Member 1 — Abdullah

**Repository owner**

- Reviews and merges every Pull Request
- Creates and manages the GitHub repository
- Pushes and maintains:
  - `backend`
  - `client-server`
  - `frontend`

### Member 2 — Affan

**Collaborator**

- Pushes and maintains:
  - `data`
  - `backend-core`
  - `deployment`
  - `docs`

---

## Ground Rules

1. Use branches for every change. Do not push feature work directly to `main`.
2. One branch contains only the files assigned to that branch.
3. Every branch uses a Pull Request (PR) to merge into `main`.
4. Abdullah reviews and merges the PRs.
5. Before starting a new branch, always update `main`:
   ```powershell
   git checkout main
   git pull origin main
   ```
6. Configure Git identity on each computer:
   ```powershell
   git config --global user.name "Your Name"
   git config --global user.email "your-github-email@example.com"
   ```

---

## Branch and File Map

| Order | Branch | Member | Files and folders in this Codespace |
| --- | --- | --- | --- |
| 0 | `main` | Abdullah | `.gitignore` |
| 1 | `data` | Affan | `data\users.bin`, `data\products.bin`, `data\offers.bin`, `data\prices.bin`, `data\builds.bin`, `data\shares.bin`, `data\config.bin`, `data\leaked_passwords.txt` |
| 2 | `backend-core` | Affan | `src\auth.cpp`, `src\admin.cpp`, `src\ds.h`, `src\compatibility.cpp`, `src\bin_utils.h` |
| 3 | `backend` | Abdullah | `src\models.h`, `src\catalogue.cpp`, `src\builds.cpp`, `src\planner.cpp`, `src\worker.cpp` |
| 4 | `client-server` | Abdullah | `src\main.cpp`, `src\http_server.cpp` |
| 5 | `frontend` | Abdullah | `frontend\` (HTML, JavaScript, CSS, and `favicon.svg`) |
| 6 | `deployment` | Affan | `Dockerfile`, `entrypoint.sh`, `.dockerignore` |
| 7 | `docs` | Affan | `README.md`, `PartScout_Final_Guide.md`, `partscout_test_report.md`, `partscout_realistic_seed_data_specification_for_llm_agent.md` |

---

# Push Sequence

Run all commands from the repository root.

## Phase 0 — Initialize `main` — Abdullah

If the repository is empty:

```powershell
git clone <REPO_URL>
cd <REPO_FOLDER>
git add .gitignore
git commit -m "chore: initialize repository"
git push -u origin main
```

If the repository already contains the existing CodeSpace files, skip this phase.

---

## Phase 1 — Push Seed Data — Affan

Create the branch:

```powershell
git checkout main
git pull origin main
git checkout -b data
```

Stage the assigned files:

```powershell
git add data\users.bin data\products.bin data\offers.bin data\prices.bin data\builds.bin data\shares.bin data\config.bin data\leaked_passwords.txt
git status
git commit -m "feat(data): add PartScout seed data"
git push -u origin data
```

Open a PR from `data` to `main`, then wait for Abdullah to review and merge it.

**Important:** `.gitignore` currently excludes `data\users.bin`,
`data\builds.bin`, and `data\shares.bin`. Do not remove those exclusions unless
the team intentionally decides to commit private/user data.

---

## Phase 2 — Push Core Backend — Affan

```powershell
git checkout main
git pull origin main
git checkout -b backend-core
git add src\auth.cpp src\admin.cpp src\ds.h src\compatibility.cpp src\bin_utils.h
git status
git commit -m "feat(backend-core): add authentication, admin, data structures, compatibility, and binary utilities"
git push -u origin backend-core
```

Open a PR from `backend-core` to `main`, then wait for Abdullah to merge it.

---

## Phase 3 — Push Domain Backend — Abdullah

```powershell
git checkout main
git pull origin main
git checkout -b backend
git add src\models.h src\catalogue.cpp src\builds.cpp src\planner.cpp src\worker.cpp
git status
git commit -m "feat(backend): add models, catalogue, builds, planner, and worker modules"
git push -u origin backend
```

Open a PR from `backend` to `main`, review it, and merge it.

---

## Phase 4 — Push Server Entry Point — Abdullah

```powershell
git checkout main
git pull origin main
git checkout -b client-server
git add src\main.cpp src\http_server.cpp
git status
git commit -m "feat(client-server): add server entry point and HTTP server"
git push -u origin client-server
```

Open a PR from `client-server` to `main`, review it, and merge it.

---

## Phase 5 — Push Frontend — Abdullah

Create the branch and stage the complete frontend folder:

```powershell
git checkout main
git pull origin main
git checkout -b frontend
git add frontend\
git status
git commit -m "feat(frontend): add PartScout HTML, CSS, and JavaScript"
git push -u origin frontend
```

Open a PR from `frontend` to `main`, review it, and merge it.

The frontend branch includes these existing areas:

- Root pages: `frontend\*.html`
- JavaScript: `frontend\js\*.js`
- Styles: `frontend\style.css` and `frontend\css\style.css`
- Other assets: `frontend\app.js` and `frontend\favicon.svg`

---

## Phase 6 — Push Deployment Files — Affan

```powershell
git checkout main
git pull origin main
git checkout -b deployment
git add Dockerfile entrypoint.sh .dockerignore
git status
git commit -m "chore(deployment): add Docker build and startup configuration"
git push -u origin deployment
```

Open a PR from `deployment` to `main`, then wait for Abdullah to merge it.

---

## Phase 7 — Push Documentation — Affan

```powershell
git checkout main
git pull origin main
git checkout -b docs
git add README.md PartScout_Final_Guide.md partscout_test_report.md partscout_realistic_seed_data_specification_for_llm_agent.md
git status
git commit -m "docs: add PartScout guides, test report, and seed specification"
git push -u origin docs
```

Open a PR from `docs` to `main`, then wait for Abdullah to merge it.

---

# Final Sync and Submission

After every PR is merged:

```powershell
git checkout main
git pull origin main
git status
```

Abdullah creates the release tag:

```powershell
git tag -a v1.0-eval -m "PartScout final evaluation release"
git push origin v1.0-eval
```

## Final GitHub Checklist

- [ ] `main` is the default branch.
- [ ] `data`, `backend-core`, `backend`, `client-server`, `frontend`,
      `deployment`, and `docs` were merged through PRs.
- [ ] Abdullah and Affan both have commits visible under
      **Insights → Contributors**.
- [ ] `README.md` documents build and run instructions.
- [ ] Docker deployment is documented in `README.md`.
- [ ] Private data rules are understood: ignored `users.bin`, `builds.bin`,
      and `shares.bin` must not be added unless the team approves it.
- [ ] The final `main` branch and `v1.0-eval` tag both contain the submitted
      Codespace code.
