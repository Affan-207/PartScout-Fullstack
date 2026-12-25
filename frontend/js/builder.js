// Part A (Muhammad) | commit step 7A | feat(frontend): home, browse, product, builder and generator pages
// builder.js - pick a part for each of the 9 slots; checks update after every change
(function () {
  const slotsBox = document.getElementById("slots");
  const summary = document.getElementById("summary");
  let parts = builderParts();
  let lastParts = null;       // product info from the last /compat answer

  function drawSlots() {
    clear(slotsBox);
    SLOT_NAMES.forEach(function (name, slot) {
      const info = lastParts && lastParts[slot];
      const current = parts[slot] === "-"
        ? el("div", { class: "slot-empty" }, "Nothing chosen")
        : el("div", { class: "slot-part" },
            el("a", { href: "product.html?p=" + encodeURIComponent(parts[slot]) }, info ? info.name : parts[slot]),
            info ? el("span", { class: "muted" }, "  " + (info.inStock ? pkr(info.bestPrice) : "out of stock")) : null);
      const picker = partPicker(SLOT_CATEGORY[slot], parts[slot] === "-" ? "Choose a " + name.toLowerCase() : "Change", function (p) {
        parts[slot] = p.slug;
        saveBuilderParts(parts);
        refresh();
      });
      const clearBtn = parts[slot] === "-" ? el("span") : el("button", { type: "button", "aria-label": "Remove " + name, onclick: function () {
        parts[slot] = "-";
        saveBuilderParts(parts);
        refresh();
      } }, "Remove");
      slotsBox.appendChild(el("div", { class: "slot-row" },
        el("div", { class: "slot-label" }, name),
        el("div", {}, current, picker),
        clearBtn));
    });
  }

  async function refresh() {
    clearBanner();
    try {
      const data = await api.post("/compat", { parts: parts.join(",") });
      lastParts = data.parts;
      drawSlots();
      drawSummary(data);
    } catch (e) {
      drawSlots();
      showError(e.message);
    }
  }

  function drawSummary(data) {
    clear(summary);
    const chosen = parts.filter(function (p) { return p !== "-"; }).length;
    summary.append(
      el("h2", {}, "Checks"),
      chosen === 0 ? el("p", { class: "muted" }, "Choose a few parts to see the checks.") : rulesList(data),
      el("p", {}, "Estimated power draw: ", el("strong", {}, data.estimatedW + " W"),
        el("br"), "Recommended power supply: ", el("strong", {}, data.recommendedPsuW + " W or more")),
      el("div", { class: "summary-total" }, pkr(data.totalRs)),
      el("p", { class: "small muted" }, "Total of the cheapest in-stock offer for each part."));

    if (api.token()) {
      const name = el("input", { type: "text", maxlength: "63", value: "My build", "aria-label": "Build name" });
      summary.append(el("div", { class: "form-row" },
        el("div", {}, name),
        el("button", { type: "button", class: "btn-gold", onclick: async function () {
          try {
            const r = await api.post("/build/create", { name: name.value, parts: parts.join(",") });
            location.href = "builds.html?id=" + r.id;
          } catch (e) { showError(e.message); }
        } }, "Save build")));
    } else {
      summary.append(el("p", {}, el("a", { href: "login.html?next=builder.html" }, "Log in"), " to save this build and share it."));
    }
    summary.append(el("button", { type: "button", class: "btn-danger", onclick: function () {
      parts = ["-", "-", "-", "-", "-", "-", "-", "-", "-"];
      saveBuilderParts(parts);
      refresh();
    } }, "Start over"));
  }

  drawSlots();
  refresh();
})();
