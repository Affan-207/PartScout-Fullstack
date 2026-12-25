// Part A (Muhammad) | commit step 7A | feat(frontend): home, browse, product, builder and generator pages
// generate.js - budget build generator (DFS on the server, best 3 kept in a heap)
(function () {
  const use = document.getElementById("g-use");
  const pri = document.getElementById("g-pri");
  USE_CASES.forEach(function (u, i) { use.appendChild(el("option", { value: String(i) }, u)); });
  PRIORITIES.forEach(function (p, i) { pri.appendChild(el("option", { value: String(i) }, p)); });

  // owned parts: pick a category, then search inside it
  const owned = [];               // {slug, name}
  const ownCat = document.getElementById("g-own-cat");
  CATEGORIES.forEach(function (c, i) { ownCat.appendChild(el("option", { value: String(i) }, c)); });
  const pickerBox = document.getElementById("g-own-picker");
  function drawPicker() {
    clear(pickerBox).appendChild(partPicker(parseInt(ownCat.value, 10), "Search a part you already own", function (p) {
      if (!owned.some(function (o) { return o.slug === p.slug; })) owned.push({ slug: p.slug, name: p.name });
      drawChips();
    }));
  }
  ownCat.addEventListener("change", drawPicker);
  drawPicker();
  function drawChips() {
    const box = clear(document.getElementById("g-owned"));
    owned.forEach(function (o, i) {
      box.appendChild(el("span", { class: "chip" }, o.name,
        el("button", { type: "button", "aria-label": "Remove " + o.name, onclick: function () { owned.splice(i, 1); drawChips(); } }, "×")));
    });
  }

  document.getElementById("gen-form").addEventListener("submit", async function (e) {
    e.preventDefault();
    clearBanner();
    const go = document.getElementById("g-go");
    const out = clear(document.getElementById("gen-results"));
    go.disabled = true;
    go.textContent = "Searching...";
    try {
      const data = await api.post("/generate", {
        budget: document.getElementById("g-budget").value,
        useCase: use.value, priority: pri.value,
        owned: owned.map(function (o) { return o.slug; }).join(","),
      });
      out.appendChild(el("p", { class: "muted" }, "Checked " + data.nodesVisited.toLocaleString("en-US") +
        " partial builds" + (data.capped ? " (search limit reached, showing the best found)" : "") + "."));
      const cards = el("div", { class: "result-cards" });
      data.builds.forEach(function (b, i) { cards.appendChild(card(b, i)); });
      out.appendChild(cards);
    } catch (err) {
      showError(err.message);
    } finally {
      go.disabled = false;
      go.textContent = "Find my builds";
    }
  });

  function card(b, i) {
    const list = el("ul", { class: "parts-list" });
    b.parts.forEach(function (p, slot) {
      if (!p) {
        if (slot === 3) list.appendChild(el("li", {}, el("span", { class: "slot-label" }, "Graphics card"), el("span", { class: "muted" }, "None: uses the CPU's built-in graphics"), el("span")));
        if (slot === 6) list.appendChild(el("li", {}, el("span", { class: "slot-label" }, "CPU cooler"), el("span", { class: "muted" }, "None: uses the cooler in the CPU box"), el("span")));
        return;
      }
      list.appendChild(el("li", {},
        el("span", { class: "slot-label" }, SLOT_NAMES[slot]),
        el("a", { href: "product.html?p=" + encodeURIComponent(p.slug) }, p.name),
        b.owned[slot] ? el("span", { class: "owned" }, "You own this") : el("span", {}, pkr(p.bestPrice))));
    });
    const name = el("input", { type: "text", maxlength: "63", value: "Budget build " + (i + 1), "aria-label": "Build name" });
    return el("article", { class: "result-card" + (i === 0 ? " best" : "") },
      el("div", { class: "card-head" },
        el("h2", {}, i === 0 ? "Best match" : "Option " + (i + 1)),
        el("div", {}, el("strong", {}, "You pay " + pkr(b.toPayRs)), el("span", { class: "muted" }, "  (" + pkr(b.leftoverRs) + " left over)"))),
      ledStrip(b.compat),
      list,
      el("details", {}, el("summary", {}, "Why these parts work together"), rulesList(b.compat),
        el("p", { class: "small muted" }, "Estimated power draw " + b.compat.estimatedW + " W, recommended power supply " + b.compat.recommendedPsuW + " W.")),
      el("div", { class: "build-actions" },
        el("button", { type: "button", onclick: function () {
          saveBuilderParts(b.partSlugs.split(","));
          location.href = "builder.html";
        } }, "Open in builder"),
        name,
        el("button", { type: "button", class: "btn-gold", onclick: async function (ev) {
          try {
            const r = await api.post("/build/create", { name: name.value, parts: b.partSlugs, budget: document.getElementById("g-budget").value, useCase: use.value, priority: pri.value });
            location.href = "builds.html?id=" + r.id;
          } catch (err) { showError(err.message); }
        } }, "Save this build")));
  }
})();
