# PartScout Pre-Deployment QA Report

**Status:** In progress
**Audit date:** 2026-12-25
**Execution mode:** Isolated copy of `data\` and `frontend\`; the live data files are not test targets.

## Baseline and Safety

- Original accounts present: `admin`, `affan`, `affan2`.
- Original saved builds/shares: 0 / 0.
- Original configuration: `SEARCH_LIMIT_X=10`, `WINDOW_Y_MINUTES=5`, `MAX_RETAILER_SOURCES=5`, `MAX_RESULTS_PER_SEARCH=40`, `MAX_SAVED_BUILDS=20`, `PRICE_REFRESH_MINUTES=30`, `RETAILER_FETCHES_PER_MIN=10`, `MAX_PENDING_JOBS=300`, `PRICE_HISTORY_DAYS=180`, `APP_LOCKED=false`.
- Destructive checks will run only against the isolated copy. Its config will be restored before restart checks; test accounts, offers, builds, and shares will be discarded with the copy.
- Passwords and session tokens are intentionally excluded from this report.

## Test Results

### Section 1: Authentication & Session Management

#### T01 — Valid Login (User A)
- **Feature / Flow Tested:** User authentication and user-panel access.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Submitted the supplied username/password through the browser login form.
- **Expected Result:** Login succeeds, a session is created, and the user is directed to the normal user area.
- **Actual Result:** Login succeeded (HTTP 200); redirected to `index.html`. The session identified `affan` with role `0`, and user navigation was available.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T02 — Valid Login (User B)
- **Feature / Flow Tested:** Independent authentication for a second user.
- **Account Used:** User B (`affan2`).
- **Steps / Input:** Submitted `affan2` / `[redacted]` through the login form.
- **Expected Result:** Login succeeds with an independent user session.
- **Actual Result:** The supplied login attempt returned HTTP 401 with `Invalid username or password.`; no session token was issued.
- **Status:** BLOCKED
- **Notes / Defects Found:** User confirmed the supplied password was incorrect. This is not treated as an application defect; at the user's request, no retest was performed.

#### T03 — Invalid Credentials Rejection
- **Feature / Flow Tested:** Rejection and user-facing feedback for invalid and nonexistent accounts.
- **Account Used:** User A username with wrong password; nonexistent username.
- **Steps / Input:** Tried `affan` / wrong password and a nonexistent username / wrong password.
- **Expected Result:** Both attempts are rejected with a clear error and no session.
- **Actual Result:** Both returned HTTP 401 with `{"ok":false,"error":"Invalid username or password."}`. The browser displayed the same message and stored no session token.
- **Status:** PASS
- **Notes / Defects Found:** Browser console logged the expected HTTP 401 responses; no JavaScript exception was observed.

#### T04 — Admin Gate: Unauthorized Access
- **Feature / Flow Tested:** Admin API and page authorization while logged out and as a regular user.
- **Account Used:** Logged out; User A (`affan`).
- **Steps / Input:** Requested `/api/admin/config` without a token and with User A's token; opened `/admin.html` while logged out.
- **Expected Result:** Admin API access is denied; non-admin users cannot see admin features.
- **Actual Result:** Admin API returned HTTP 403 logged out and HTTP 403 for User A. The logged-out admin page rendered `This page is for admins only.`
- **Status:** PASS
- **Notes / Defects Found:** The static admin page itself is served (HTTP 200), but its frontend gate hides admin content; protected API access is denied.

#### T05 — Admin Gate: Wrong Credentials
- **Feature / Flow Tested:** Rejection of invalid admin credentials.
- **Account Used:** Admin username with wrong password.
- **Steps / Input:** Submitted `admin` / wrong password through login.
- **Expected Result:** Login is rejected and no admin session is issued.
- **Actual Result:** HTTP 401 with `{"ok":false,"error":"Invalid username or password."}`; browser displayed the error and stored no token.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T06 — Admin Gate: Valid Login
- **Feature / Flow Tested:** Admin authentication, role-specific routing, and admin configuration access.
- **Account Used:** Admin (`admin`).
- **Steps / Input:** Logged in with the supplied admin credentials and opened the Admin Console.
- **Expected Result:** Admin login succeeds and exposes admin-only features rather than the regular user view.
- **Actual Result:** Login succeeded (HTTP 200) with role `1`; `/api/admin/config` returned HTTP 200 with all 10 settings. The Admin page, admin navigation, and configuration controls were shown.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T07 — Logout & Session Invalidation
- **Feature / Flow Tested:** Logout and invalidation of protected user actions.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Logged out, then requested `/api/builds` using the logged-out session state.
- **Expected Result:** Logout succeeds and the protected request is rejected.
- **Actual Result:** Logout returned HTTP 200; `/api/builds` returned HTTP 401 afterward.
- **Status:** PASS
- **Notes / Defects Found:** None.

### Section 2: User Panel — Browse, Search, Sort & Metadata

#### T08 — Category Browsing
- **Feature / Flow Tested:** Category filters against the product catalogue.
- **Account Used:** Logged out (public catalogue).
- **Steps / Input:** Loaded Browse and submitted All, CPU, Motherboard, RAM, GPU, PSU, and Case filters.
- **Expected Result:** Each response contains only products in the selected category.
- **Actual Result:** All requests returned HTTP 200. All returned 57 total products; CPU 9, Motherboard 17, RAM 15, GPU 1, PSU 11, and Case 4. Every filtered result row matched its selected category.
- **Status:** PASS
- **Notes / Defects Found:** Browse displays the first 40 All results per the current `MAX_RESULTS_PER_SEARCH=40`; it reports 57 total.

#### T09 — Search & Filtering
- **Feature / Flow Tested:** Exact part name, partial name, brand, and zero-match search.
- **Account Used:** Logged out (public catalogue).
- **Steps / Input:** Searched exact name `PF600X 600W 80+ Bronze`, partial `PF600X`, brand `DeepCool`, and nonexistent term `NoSuchPartZZZ`.
- **Expected Result:** Accurate matches for name, brand, and partial keyword; clear empty state for no matches.
- **Actual Result:** Exact and partial name searches each returned one result; the nonexistent term returned zero with the clear message `No parts match these filters. Try a wider price range or a shorter name.` The brand query returned zero.
- **Status:** FAIL
- **Notes / Defects Found:** Brand search is not implemented: the UI submits the brand through the name query, while `/api/search` matches only `product.name`. API status was HTTP 200 for each query; `DeepCool` produced total `0` despite being the brand of the matching product.

#### T10 — Dynamic “Cheapest <Category> right now”
- **Feature / Flow Tested:** Category-specific cheapest deals and All-catalogue deal behavior.
- **Account Used:** Logged out (public catalogue).
- **Steps / Input:** Changed Browse category to All, CPU, and GPU and checked the heading and returned list.
- **Expected Result:** Heading and lowest-priced in-stock results update for each category; All displays overall cheapest parts.
- **Actual Result:** All showed `Cheapest Parts right now` with five overall deals starting at PKR 12,500. CPU showed `Cheapest CPUs right now` and five CPU-only deals starting at PKR 30,500. GPU showed `Cheapest Graphics cards right now` and its one matching deal at PKR 98,000. API requests returned HTTP 200 and ascending best prices.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T11 — Multi-Retailer Offer Comparison & Sorting
- **Feature / Flow Tested:** Product offer comparison, sort order, stock/retailer/URL fields, and base price.
- **Account Used:** Logged out (public catalogue).
- **Steps / Input:** Opened CPU2, CPU3, and CPU4 detail API responses and compared each product’s offers and Base price.
- **Expected Result:** Multi-retailer offers are lowest-to-highest, URLs and stock status are present, and Base price equals the lowest in-stock offer.
- **Actual Result:** All three detail calls returned HTTP 200. CPU2 offers were PKR 33,000 then 35,999; CPU3 32,999 then 33,400; CPU4 52,400 then 54,500. Both offers per product were in stock and had retailer names and HTTPS URLs. Each displayed Base price matched its lowest in-stock offer.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T12 — “Last Updated” Metadata
- **Feature / Flow Tested:** Product and offer update dates.
- **Account Used:** Logged out (public catalogue).
- **Steps / Input:** Checked CPU2 product API and rendered detail page.
- **Expected Result:** Product shows its most recent offer date; every retailer row shows its own `lastChecked` date.
- **Actual Result:** API returned product `lastUpdated=2026-12-25`; the page displayed `Last updated: 2026-12-25`. Both retailer rows displayed `Last updated: 2026-12-25`, matching their `lastCheckedDate` values. The exact outbound HTTPS URLs were rendered as links.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T13 — On-Demand Price History (No Browse Clutter)
- **Feature / Flow Tested:** Browse clutter absence and per-product history retrieval.
- **Account Used:** Logged out (public catalogue).
- **Steps / Input:** Checked Browse and CPU2 detail before clicking; then clicked `View Price History` and inspected the API response.
- **Expected Result:** No always-visible Browse history; history is fetched only on explicit request and returned for the selected product.
- **Actual Result:** Browse contained no Price History panel. On CPU2 detail the history panel was hidden and no `/api/history` request occurred before the click. Clicking exposed the panel and triggered HTTP 200; the API returned one recorded price snapshot for CPU2 (PKR 33,000).
- **Status:** PASS
- **Notes / Defects Found:** The UI correctly reports that one snapshot is not enough to draw a history chart; the snapshot remains present in the backend response.

### Section 3: User Panel — Build Planner & Compatibility Engine

#### T14 — Valid Compatible Build Creation (User A)
- **Feature / Flow Tested:** Compatibility checks, saved-build creation, and total price.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Built CPU1 + MOBO1 + RAM1 + GPU1 + PSU1 + CASE1 and saved `QA Audit Primary Build`.
- **Expected Result:** Compatible build saves; total equals the sum of the lowest in-stock offer for each selected component.
- **Actual Result:** `/api/compat` returned HTTP 200 with all five rules PASS and total PKR 197,300. Save returned HTTP 201; detail/list returned HTTP 200 and the build rendered with all six parts and total PKR 197,300.
- **Status:** PASS
- **Notes / Defects Found:** Build ID retained in isolated copy for sharing tests; it will be removed during QA cleanup.

#### T15 — Incompatible Socket Rejection or Warning
- **Feature / Flow Tested:** AM5 CPU paired with AM4 motherboard.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Submitted CPU3 (AM5) + MOBO1 (AM4) with otherwise compatible components to `/api/compat`.
- **Expected Result:** Backend blocks or explicitly flags the socket mismatch.
- **Actual Result:** Compatibility endpoint returned HTTP 200 and marked `CPU and motherboard socket` as FAIL with `CPU socket does not match motherboard socket`.
- **Status:** PASS
- **Notes / Defects Found:** The planner flags the mismatch rather than rejecting the compatibility-query request.

#### T16 — Incompatible RAM Generation Rejection or Warning
- **Feature / Flow Tested:** DDR5 RAM with DDR4 motherboard, and DDR4 RAM with DDR5 motherboard.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Tested RAM6 + MOBO1 and RAM1 + MOBO5 using `/api/compat`.
- **Expected Result:** Both generation mismatches are blocked or explicitly flagged.
- **Actual Result:** Both requests returned HTTP 200 and marked `RAM generation` as FAIL with `RAM generation does not match motherboard RAM generation`.
- **Status:** PASS
- **Notes / Defects Found:** Both directions were exercised.

#### T17 — Form Factor / GPU Clearance / PSU Check
- **Feature / Flow Tested:** ATX motherboard in mATX case, GPU clearance, and PSU capacity.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Tested MOBO11 (ATX) + CASE3 (mATX); tested GPU1 in CASE3; tested maximum catalog CPU9 + GPU1 with minimum catalog PSU1.
- **Expected Result:** Each applicable incompatibility is flagged.
- **Actual Result:** ATX + mATX returned HTTP 200 with `Motherboard and case fit` FAIL and the expected mismatch message. GPU1 length is 189 mm while the smallest case clearance is 358 mm, so no catalog GPU/case mismatch can be formed. The maximum catalog CPU+GPU requirement is 370 W (including the 100 W margin), below the minimum PSU rating of 600 W; PSU insufficiency is likewise not reproducible with seeded products.
- **Status:** PARTIAL
- **Notes / Defects Found:** Form-factor check verified; GPU-clearance and PSU-failure edge cases are untestable with the current catalogue without altering seeded product records.

#### T18 — Undo / Edit / Delete Build
- **Feature / Flow Tested:** Build edits, undo, rename, delete, and persistence after refresh.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Changed CPU1 to CPU2, refreshed, undid the edit, renamed and restored the primary build name; created and deleted a separate QA build.
- **Expected Result:** Changes persist, undo restores the prior build, and deletion removes only the selected build.
- **Actual Result:** Edit returned HTTP 200; after refresh CPU2 and PKR 199,800 were rendered. Undo returned HTTP 200 and restored CPU1 and PKR 197,300. Rename/restore and delete returned HTTP 200; one primary build remained.
- **Status:** PASS
- **Notes / Defects Found:** The retained primary build remains only in the isolated QA copy for sharing tests.

#### T19 — Saved Build Limit Enforcement
- **Feature / Flow Tested:** `MAX_SAVED_BUILDS` enforcement.
- **Account Used:** Admin and two disposable users in the isolated retest copy.
- **Steps / Input:** Set isolated config to 1; each of two test users created one build. Attempted another save for User A and a copy of a shared build for User B; restored the original value.
- **Expected Result:** Creation beyond the configured limit is rejected; original config is restored.
- **Actual Result:** Each user's first build returned HTTP 201. The second save and shared-build copy each returned HTTP 409 with `failed: You have reached the maximum number of saved builds.` Each user's build count remained 1. `MAX_SAVED_BUILDS` was restored and verified as 20.
- **Status:** PASS
- **Notes / Defects Found:** Retested after the fix in a clean isolated copy; the limit is enforced per owner for both new builds and copies. No live data was changed.

### Section 4: User Panel — Build Sharing & Multi-User Isolation

#### T20 — Share Build (`affan` → `affan2`)
- **Feature / Flow Tested:** Share a saved build and persist the share record.
- **Account Used:** User A (`affan`), recipient User B (`affan2`).
- **Steps / Input:** Shared `QA Audit Primary Build` with `affan2` from the build page.
- **Expected Result:** Share succeeds and a valid record is written to `shares.bin`.
- **Actual Result:** API returned HTTP 200; UI displayed `Shared with affan2. It now appears in their 'Shared with me'.` The isolated `shares.bin` count was 1 (file length 67 bytes).
- **Status:** PASS
- **Notes / Defects Found:** Share record is confined to the QA copy and will be discarded during cleanup.

#### T21 — View Shared Build (User B)
- **Feature / Flow Tested:** Recipient login and viewing the shared build.
- **Account Used:** User B (`affan2`).
- **Steps / Input:** Attempted the supplied User B login after the share was created.
- **Expected Result:** User B can log in and see the sender and shared build details.
- **Actual Result:** Login returned HTTP 401 with `Invalid username or password.`; no User B session was issued, so `/api/shared` and the shared-build UI could not be tested as the recipient.
- **Status:** BLOCKED
- **Notes / Defects Found:** Blocked by T02 credential failure; no account password was modified.

#### T22 — Invalid Recipient Handling
- **Feature / Flow Tested:** Sharing to a nonexistent username.
- **Account Used:** User A (`affan`).
- **Steps / Input:** Attempted to share the primary build with `noSuchUserQA`.
- **Expected Result:** Request is rejected with a clear error and no share record is added.
- **Actual Result:** API returned HTTP 400 with `{"ok":false,"error":"failed: Recipient does not exist"}`; the UI displayed `failed: Recipient does not exist`. The share record count remained 1.
- **Status:** PASS
- **Notes / Defects Found:** Error is clear, though status 400 is used for a missing recipient.

#### T23 — Account Isolation
- **Feature / Flow Tested:** Whether User B can edit/delete User A's private build.
- **Account Used:** User B (`affan2`) and User A (`affan`).
- **Steps / Input:** Would require an authenticated User B session to attempt cross-account build mutations.
- **Expected Result:** User B cannot edit or delete User A's private build.
- **Actual Result:** Not testable because the supplied User B credentials were rejected (HTTP 401); no valid second-user session was available.
- **Status:** BLOCKED
- **Notes / Defects Found:** Blocked by T02. No cross-account mutation was attempted.

### Section 5: Admin Panel — Live Config, Manual Offers & System Controls

#### T24 — Live `config.bin` Inspection & Update
- **Feature / Flow Tested:** Admin config read/update and immediate application of result limits.
- **Account Used:** Admin (`admin`).
- **Steps / Input:** Read all settings; changed `MAX_RESULTS_PER_SEARCH` from 40 to 41, checked a search, then restored 40.
- **Expected Result:** All 10 keys are editable, the new value applies without restart, and the original value is restored.
- **Actual Result:** Admin config returned HTTP 200 with all 10 settings. The Admin UI rendered all 10 inputs. Updating to 41 returned HTTP 200 and a search returned 41 of 57 results; restoring 40 returned HTTP 200 and the search returned 40. The UI showed the save notice.
- **Status:** PASS
- **Notes / Defects Found:** `MAX_RESULTS_PER_SEARCH` verified at 40 after the test.

#### T25 — Rate Limiting Enforcement
- **Feature / Flow Tested:** Per-user search rate limit.
- **Account Used:** Admin (`admin`) for temporary config; User A (`affan`) for searches.
- **Steps / Input:** Set isolated `SEARCH_LIMIT_X=3` and `WINDOW_Y_MINUTES=1`; issued four rapid CPU searches; restored both original values.
- **Expected Result:** First three searches succeed, the fourth is rejected cleanly, and defaults are restored.
- **Actual Result:** Config update returned HTTP 200. Searches 1–3 returned HTTP 200; search 4 returned HTTP 429 with `Rate limit reached`. Restore returned HTTP 200; values were verified as 10 and 5.
- **Status:** PASS
- **Notes / Defects Found:** None.

#### T26 — App Lock (`APP_LOCKED`)
- **Feature / Flow Tested:** Lock/unlock behavior for user actions and admin access.
- **Account Used:** Admin (`admin`) and User A (`affan`).
- **Steps / Input:** Enabled `APP_LOCKED`, requested categories/search, attempted a build edit, checked admin config access, then immediately unlocked.
- **Expected Result:** Non-admin actions are blocked with a lock message; admin retains access; lock is restored to false.
- **Actual Result:** Lock/unlock returned HTTP 200. While locked, categories, search, and build edit returned HTTP 423 with `App is currently locked by admin`; admin config remained HTTP 200. `/api/compat` still returned HTTP 200. Final `APP_LOCKED` was verified as 0.
- **Status:** PARTIAL
- **Notes / Defects Found:** The compatibility-check endpoint remains callable during lock. It does not mutate data, but broad lock expectations may require covering this route as well.

#### T27 — Manual-Price Offer Form
- **Feature / Flow Tested:** Add and display a manual offer.
- **Account Used:** Admin (`admin`).
- **Steps / Input:** Added an out-of-stock `Retailer 4` offer for PSU1 at PKR 12,499 with `https://example.com/qa-manual-price`.
- **Expected Result:** Offer persists, appears in product comparison, and has appropriate update metadata.
- **Actual Result:** UI submission/API returned HTTP 201 and displayed `Manual-price offer saved.` Product and search APIs returned HTTP 200; the offer appeared with its URL and out-of-stock status. Search retained the in-stock best price PKR 12,500 and reported last-known price PKR 12,499.
- **Status:** PARTIAL
- **Notes / Defects Found:** The new offer has `lastChecked=0` and an empty `lastCheckedDate`; product `lastUpdated` remained `2026-12-24`. The offer is isolated to the QA copy and will be discarded.

#### T28 — Background Price Refresh / Job Queue
- **Feature / Flow Tested:** Admin queue visibility and refresh capability.
- **Account Used:** Admin (`admin`).
- **Steps / Input:** Inspected the Admin UI queue and queried `/api/admin/queue`.
- **Expected Result:** Queue status is readable; available work can be monitored without corrupting data.
- **Actual Result:** API returned HTTP 200 with size 0, limit 300, and capacity 300; UI showed `0 waiting of a limit of 300 (ring capacity 300)`.
- **Status:** PASS
- **Notes / Defects Found:** No job was available to process. The Admin UI explicitly states automatic refresh is not implemented, so no refresh job could be enqueued.

### Section 6: Persistence, Data Integrity & Edge Cases

#### T29 — Restart / Reload Persistence
- **Feature / Flow Tested:** Persistence of saved builds, shares, config, and manual offers across browser reload and server restart.
- **Account Used:** User A (`affan`) and Admin (`admin`).
- **Steps / Input:** Refreshed the saved-build page; restarted only the isolated server twice. Before the second restart, temporarily set `MAX_RESULTS_PER_SEARCH=41`; after restart, queried config and search results, then restored 40.
- **Expected Result:** Test data and saved config values survive reload/restart; original limits are restored.
- **Actual Result:** After restart, `/api/builds` returned the saved build (HTTP 200) and the UI rendered its name and PKR 197,300 total. `builds.bin` and `shares.bin` each retained count 1. The manual offer remained in PSU1 detail (HTTP 200). After the second restart, config read showed 41 and search returned 41 results; config was restored and verified at 40.
- **Status:** PASS
- **Notes / Defects Found:** User sessions are in-memory and had to be re-authenticated after restart. QA build/share/offer remain only in the isolated copy pending cleanup.

#### T30 — Console & Network Cleanliness
- **Feature / Flow Tested:** Browser console, page errors, failed requests, and HTTP errors across normal user/admin pages.
- **Account Used:** User A (`affan`) and Admin (`admin`).
- **Steps / Input:** Navigated Browse, CPU2 detail, Builder, saved-build detail, and Admin while collecting console, page-error, failed-request, and HTTP ≥400 events.
- **Expected Result:** No uncaught JS errors, failed requests, or unexpected 404/500 responses.
- **Actual Result:** Zero console errors, page errors, failed requests, or HTTP ≥400 responses during these normal flows.
- **Status:** PASS
- **Notes / Defects Found:** Earlier HTTP 401/400/423/429 events came from the intentionally exercised invalid-login, invalid-recipient, lock, and rate-limit cases; they were not present in the clean-flow run.

#### T31 — UI/UX Sanity Check
- **Feature / Flow Tested:** Rendered user/admin pages for placeholders, malformed values, tables, dates, and horizontal overflow.
- **Account Used:** Logged out (Browse/product), User A (Builder/build), Admin (Admin).
- **Steps / Input:** Inspected visible DOM text and tables on Browse, CPU2 detail, Builder, saved-build detail, and Admin.
- **Expected Result:** No placeholder/undefined values, raw timestamps, broken tables, or overlapping/overflowing layout.
- **Actual Result:** No `undefined`, `NaN`, `TODO`, or raw Unix timestamps were present. Browse showed 40 rows; product detail showed two offer rows and seven spec rows with formatted dates; the history panel stayed hidden until requested. No horizontal overflow was detected on any inspected page.
- **Status:** PASS
- **Notes / Defects Found:** Admin screenshot showed the settings columns without visible overlap at the tested viewport. The manual-offer missing date is captured separately under T27.

## Summary Dashboard

| Metric | Count |
|---|---:|
| Total planned | 31 |
| Passed | 24 |
| Failed | 1 |
| Blocked | 3 |
| Partial | 3 |
| Not yet run | 0 |

## Pre-Deployment Defect List

1. **Medium — Brand search returns no results:** Searching `DeepCool` yields HTTP 200 with zero results even though the catalogue contains a DeepCool product. Extend the backend search predicate to include brand values (or clearly limit the supported search UX).
2. **Medium — App lock leaves compatibility checks available:** `/api/compat` returned HTTP 200 while `APP_LOCKED=true`, although search and build-edit routes returned HTTP 423.
3. **Medium — Manual offers have no update date:** Newly added offers are persisted with empty `lastChecked`, so their row shows `Not available` and the product's latest-update date does not include the manual offer.
