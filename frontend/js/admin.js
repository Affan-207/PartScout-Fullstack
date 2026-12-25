// Part B (Affan) | commit step 7B | feat(frontend): my builds, shared with me, admin pages
// admin.js - configuration, application lock, worker queue, and manual offers
(async function () {
  const root = document.getElementById("admin-root");
  if (api.role() !== 1) { clear(root).appendChild(el("p", {}, "This page is for admins only.")); return; }

  const HELP = {
    SEARCH_LIMIT_X: "Searches + generations each user may make per window",
    WINDOW_Y_MINUTES: "Length of that window, in minutes",
    MAX_RETAILER_SOURCES: "How many shops (in order) to use for prices",
    MAX_RESULTS_PER_SEARCH: "Most results one search returns",
    MAX_SAVED_BUILDS: "Most builds one user can save",
    PRICE_REFRESH_MINUTES: "When a part is viewed, its prices are re-checked if older than this",
    RETAILER_FETCHES_PER_MIN: "Page downloads per minute, per shop",
    MAX_PENDING_JOBS: "Requests that may wait in the queue before new ones get 'busy'",
    PRICE_HISTORY_DAYS: "How far back the price history goes",
    APP_LOCKED: "1 = searches and build edits are paused",
  };

  clear(root);
  const settingsForm = el("form", { class: "panel" }, el("h2", {}, "Settings (apply to the next request)"));
  const grid = el("div", { class: "settings-grid" });
  settingsForm.append(grid, el("p"), el("button", { type: "submit", class: "btn-gold" }, "Save settings"));
  const lockBtn = el("button", { type: "button" });
  const queueText = el("p", { class: "muted" }), queueBar = el("div", { class: "queue-bar" }, el("span"));
  root.append(
    el("div", { class: "two-col" },
      settingsForm,
      el("div", {},
        el("section", { class: "panel" }, el("h2", {}, "Request queue"), queueBar, queueText),
        el("section", { class: "panel" }, el("h2", {}, "Actions"),
          el("div", { class: "build-actions" }, lockBtn)))),
    el("section", { class: "panel" },
      el("h2", {}, "Available admin features"),
      el("p", { class: "muted" }, "Edit all application limits, lock or unlock PartScout, inspect the worker queue, and add offers with a manual price. Automatic price refresh, broken-link tracking, and product editing are not available in this backend.")),
    offerForm());

  function drawSettings(cfg) {
    clear(grid);
    for (const s of cfg) {
      grid.appendChild(el("div", {},
        el("label", { for: "s-" + s.name }, s.name),
        el("input", { id: "s-" + s.name, name: s.name, type: "number", min: s.min, max: s.max, value: s.value }),
        el("div", { class: "small muted" }, HELP[s.name] + " (" + s.min + "–" + s.max + ")")));
      if (s.name === "APP_LOCKED") {
        lockBtn.textContent = s.value === 1 ? "Unlock PartScout" : "Lock PartScout";
        lockBtn.className = s.value === 1 ? "btn-gold" : "btn-danger";
        lockBtn.onclick = async function () {
          try { await api.post("/admin/lock", { locked: s.value === 1 ? 0 : 1 }); loadSettings(); } catch (e) { showError(e.message); }
        };
      }
    }
  }
  async function loadSettings() {
    try { drawSettings(await api.get("/admin/config")); } catch (e) { showError(e.message); }
  }
  settingsForm.addEventListener("submit", async function (e) {
    e.preventDefault();
    const params = {};
    for (const [k, v] of new FormData(settingsForm).entries()) params[k] = v;
    try { drawSettings(await api.post("/admin/config", params)); showNotice("Settings saved. They apply from the next request."); }
    catch (err) { showError(err.message); }
  });

  async function pollQueue() {
    try {
      const q = await api.get("/admin/queue");
      queueBar.firstChild.style.width = Math.min(100, 100 * q.size / q.limit) + "%";
      queueText.textContent = q.size + " waiting of a limit of " + q.limit + " (ring capacity " + q.capacity + ")" +
        (q.pending.length ? ": " + q.pending.join(", ") : ".");
    } catch (e) { queueText.textContent = e.message; }
  }

  function offerForm() {
    const f = el("form", { class: "panel" }, el("h2", {}, "Add a manual-price offer"),
      el("p", { class: "small muted" }, "Adds a new offer for an existing part. Enter its price manually; automatic price fetching and editing existing offers are not available."));
    f.append(el("div", { class: "form-row" },
      el("div", {}, el("label", {}, "Part slug"), el("input", { name: "p", required: true })),
      el("div", {}, el("label", {}, "Shop number (0, 1, 2...)"), el("input", { name: "retailer", type: "number", min: 0, max: 4, value: 0 })),
      el("div", { style: "flex: 3 1 320px" }, el("label", {}, "Product page URL"), el("input", { name: "url", type: "url", required: true, placeholder: "https://" }))),
    el("div", { class: "form-row" },
      el("div", {}, el("label", {}, "Price in PKR"), el("input", { name: "price", type: "number", min: 500, max: 5000000, required: true })),
      el("div", {}, el("label", {}, "In stock?"), el("select", { name: "inStock" }, el("option", { value: "1" }, "Yes"), el("option", { value: "0" }, "No")))),
      el("button", { type: "submit", class: "btn-gold" }, "Save link"));
    f.addEventListener("submit", async function (e) {
      e.preventDefault();
      const params = {};
      for (const [k, v] of new FormData(f).entries()) params[k] = v;
      try {
        await api.post("/admin/offer", params);
        showNotice("Manual-price offer saved.");
        f.reset();
      } catch (err) { showError(err.message); }
    });
    return f;
  }

  loadSettings();
  pollQueue();
  setInterval(pollQueue, 2000);
})();
