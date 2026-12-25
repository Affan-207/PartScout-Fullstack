// Part B (Affan) | commit step 7B | feat(frontend): my builds, shared with me, admin pages
// builds.js - my builds list, and one build: change parts, undo, alternatives, share, copy
(function () {
  const root = document.getElementById("builds-root");
  const id = param("id");
  if (!api.token()) { location.href = "login.html?next=" + encodeURIComponent(location.pathname + location.search); return; }
  if (id === null) showList(); else showBuild(id);

  async function showList() {
    try {
      const builds = await api.get("/builds");
      clear(root);
      root.appendChild(el("h1", {}, "My builds"));
      if (builds.length === 0) {
        root.appendChild(el("div", { class: "panel" }, el("p", {}, "You haven't saved a build yet."),
          el("div", { class: "build-actions" }, el("a", { href: "generate.html", class: "btn-gold" }, "Build for my budget"),
            el("a", { href: "builder.html", class: "btn" }, "Pick parts myself"))));
        return;
      }
      const body = el("tbody");
      for (const b of builds) {
        body.appendChild(el("tr", {},
          el("td", {}, el("a", { href: "builds.html?id=" + b.id }, b.name)),
          el("td", {}, b.ok ? el("span", { class: "badge ok" }, "All checks pass") : el("span", { class: "badge out" }, "Has problems")),
          el("td", { class: "num" }, pkr(b.totalRs)),
          el("td", { class: "small muted" }, b.updatedAt > 0
            ? new Date(b.updatedAt * 1000).toLocaleDateString("en-GB")
            : "—")));
      }
      root.appendChild(el("table", { class: "panel" },
        el("thead", {}, el("tr", {}, el("th", {}, "Build"), el("th", {}, "Checks"), el("th", { class: "num" }, "Total"), el("th", {}, "Last changed"))), body));
    } catch (e) { clear(root); showError(e.message); }
  }

  async function act(path, params) {
    clearBanner();
    try { return await api.post(path, params); } catch (e) { showError(e.message); return null; }
  }

  async function showBuild(buildId) {
    let b;
    try { b = await api.get("/build", { id: buildId }); } catch (e) { clear(root); showError(e.message); return; }
    clear(root);
    document.title = b.name + " | PartScout";
    const owner = b.isOwner;

    // title (+ rename for the owner)
    const title = el("h1", {}, b.name);
    root.appendChild(el("p", { style: "margin:0" }, el("a", { href: owner ? "builds.html" : "shared.html" }, owner ? "My builds" : "Shared with me")));
    root.appendChild(title);
    if (!owner) root.appendChild(el("p", { class: "muted" }, "Shared by " + b.owner + ". Copy it to change anything."));

    const cheaperOnly = el("input", { type: "checkbox", id: "cheaper", checked: true });
    const slots = el("section", { class: "panel" });
    SLOT_NAMES.forEach(function (name, slot) {
      const p = b.parts[slot];
      const altBox = el("div");
      const row = el("div", { class: "slot-row" },
        el("div", { class: "slot-label" }, name),
        el("div", {},
          p ? el("div", { class: "slot-part" }, el("a", { href: "product.html?p=" + encodeURIComponent(p.slug) }, p.name),
                el("span", { class: "muted" }, "  " + (p.inStock ? pkr(p.bestPrice) : "out of stock")))
            : el("div", { class: "slot-empty" }, "Nothing chosen"),
          owner ? partPicker(SLOT_CATEGORY[slot], p ? "Change" : "Choose a " + name.toLowerCase(), async function (np) {
            if (await act("/build/set", { id: b.id, slot: slot, p: np.slug })) showBuild(b.id);
          }) : null,
          altBox),
        el("div", { class: "build-actions", style: "margin:0" },
          p ? el("button", { type: "button", onclick: async function () {
            clear(altBox).appendChild(el("p", { class: "small muted" }, "Looking for similar parts..."));
            try {
              const alts = await api.get("/alternatives", { id: b.id, slot: slot, cheaper: cheaperOnly.checked ? 1 : 0 });
              clear(altBox);
              if (alts.length === 0) { altBox.appendChild(el("p", { class: "small muted" }, "No compatible in-stock alternatives found.")); return; }
              const list = el("ul", { class: "alt-list" });
              for (const a of alts) {
                list.appendChild(el("li", {},
                  el("span", {}, el("a", { href: "product.html?p=" + encodeURIComponent(a.slug) }, a.name),
                    el("span", { class: "small muted" }, a.level === 1 ? "  closest match" : "  " + a.level + " steps away")),
                  el("span", {}, pkr(a.bestPrice), " ",
                    owner ? el("button", { type: "button", onclick: async function () {
                      if (await act("/build/set", { id: b.id, slot: slot, p: a.slug })) showBuild(b.id);
                    } }, "Use this") : null)));
              }
              altBox.appendChild(list);
            } catch (e) { clear(altBox).appendChild(el("p", { class: "small" }, e.message)); }
          } }, "Alternatives") : null,
          owner && p ? el("button", { type: "button", "aria-label": "Remove " + name, onclick: async function () {
            if (await act("/build/set", { id: b.id, slot: slot, p: "-" })) showBuild(b.id);
          } }, "Remove") : null));
      slots.appendChild(row);
    });

    // actions
    const actions = el("div", { class: "build-actions" });
    if (owner) {
      actions.appendChild(el("button", { type: "button", disabled: !b.canUndo, onclick: async function () {
        if (await act("/build/undo", { id: b.id })) showBuild(b.id);
      } }, "Undo last change"));
      const shareTo = el("input", { type: "text", placeholder: "Username", "aria-label": "Share with username", style: "width:180px" });
      actions.append(shareTo, el("button", { type: "button", onclick: async function () {
        const r = await act("/build/share", { id: b.id, to: shareTo.value.trim() });
        if (r) showNotice("Shared with " + r.sharedWith + ". It now appears in their 'Shared with me'.");
      } }, "Share"));
      const rename = el("input", { type: "text", value: b.name, maxlength: "63", "aria-label": "New name", style: "width:200px" });
      actions.append(rename, el("button", { type: "button", onclick: async function () {
        if (await act("/build/rename", { id: b.id, name: rename.value })) showBuild(b.id);
      } }, "Rename"));
      const del = el("button", { type: "button", class: "btn-danger", onclick: async function () {
        if (del.dataset.armed !== "1") { del.dataset.armed = "1"; del.textContent = "Click again to delete"; return; }
        if (await act("/build/delete", { id: b.id })) location.href = "builds.html";
      } }, "Delete build");
      actions.appendChild(del);
    } else {
      actions.appendChild(el("button", { type: "button", class: "btn-gold", onclick: async function () {
        const r = await act("/build/copy", { id: b.id });
        if (r) location.href = "builds.html?id=" + r.id;
      } }, "Copy to my builds"));
    }

    root.appendChild(el("div", { class: "builder-grid" },
      el("div", {}, slots, el("label", { class: "inline-check" }, cheaperOnly, "Alternatives: cheaper parts only"), actions),
      el("aside", { class: "panel sticky" },
        el("h2", {}, "Checks"), rulesList(b.compat),
        el("p", {}, "Estimated power draw: ", el("strong", {}, b.compat.estimatedW + " W"), el("br"),
          "Recommended power supply: ", el("strong", {}, b.compat.recommendedPsuW + " W or more")),
        el("div", { class: "summary-total" }, pkr(b.totalRs)),
        b.budgetRs > 0 ? el("p", { class: "small muted" }, "Budget when generated: " + pkr(b.budgetRs)) : null)));
  }
})();
