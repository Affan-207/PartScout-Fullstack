// Part B (Affan) | commit step 6B | feat(frontend): base styles, api wrapper, shared ui helpers, nav bar, login page, history chart
// nav.js - the top bar on every page
(function () {
  const header = document.getElementById("nav");
  if (!header) return;
  const here = location.pathname.split("/").pop() || "index.html";
  const isAdmin = Boolean(api.token()) && api.role() === 1;
  if (isAdmin && here !== "admin.html") {
    location.replace("admin.html");
    return;
  }
  function link(href, text) {
    return el("a", { href: href, class: here === href ? "active" : null, "aria-current": here === href ? "page" : null }, text);
  }
  const links = isAdmin
    ? el("nav", { class: "nav-links", "aria-label": "Main" },
        link("admin.html", "Admin"))
    : el("nav", { class: "nav-links", "aria-label": "Main" },
        link("browse.html", "Browse"),
        link("builder.html", "Builder"),
        link("generate.html", "Build for my budget"),
        api.token() ? link("builds.html", "My builds") : null,
        api.token() ? link("shared.html", "Shared with me") : null);

  const account = el("div", { class: "nav-account" });
  if (api.token()) {
    account.append(el("span", { class: "nav-user" }, api.user()),
      el("button", { type: "button", class: "btn-quiet", onclick: async function () {
        try { await api.post("/auth/logout", {}, { quiet401: true }); } catch (e) { /* logged out anyway */ }
        api.clearLogin();
        location.href = "index.html";
      } }, "Log out"));
  } else {
    account.append(el("a", { href: "login.html", class: "btn-gold" }, "Log in"));
  }
  header.append(el("div", { class: "nav-inner" },
    el("a", { href: isAdmin ? "admin.html" : "index.html", class: "brand" }, el("span", { class: "brand-chip", "aria-hidden": "true" }), "PartScout"),
    links, account));
})();
