// Part B (Affan) | commit step 7B | feat(frontend): my builds, shared with me, admin pages
// shared.js - builds other users shared with me
(async function () {
  const root = document.getElementById("shared-root");
  if (!api.token()) { location.href = "login.html?next=shared.html"; return; }
  try {
    const list = await api.get("/shared");
    clear(root);
    if (list.length === 0) {
      root.appendChild(el("p", { class: "panel" }, "Nothing has been shared with you yet. Ask a friend to open one of their builds and share it with your username, " + api.user() + "."));
      return;
    }
    const body = el("tbody");
    for (const b of list) {
      body.appendChild(el("tr", {},
        el("td", {}, el("a", { href: "builds.html?id=" + b.id }, b.name)),
        el("td", {}, b.from),
        el("td", { class: "num" }, pkr(b.totalRs)),
        el("td", { class: "num" }, el("button", { type: "button", onclick: async function () {
          try {
            const r = await api.post("/build/copy", { id: b.id });
            location.href = "builds.html?id=" + r.id;
          } catch (e) { showError(e.message); }
        } }, "Copy to my builds"))));
    }
    root.appendChild(el("table", { class: "panel" },
      el("thead", {}, el("tr", {}, el("th", {}, "Build"), el("th", {}, "Shared by"), el("th", { class: "num" }, "Total"), el("th", {}))), body));
  } catch (e) { clear(root); showError(e.message); }
})();
