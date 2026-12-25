// Part B (Affan) | commit step 6B | feat(frontend): base styles, api wrapper, shared ui helpers, nav bar, login page, history chart
// ui.js - small shared helpers for every page
// All text from the API is inserted with textContent (never innerHTML), so product names can't inject HTML.

// el("a", {href: "x", class: "y"}, "text", childNode, ...)
function el(tag, attrs, ...children) {
  const node = document.createElement(tag);
  for (const key in (attrs || {})) {
    const value = attrs[key];
    if (value === undefined || value === null || value === false) continue;
    if (key === "class") node.className = value;
    else if (key.startsWith("on")) node.addEventListener(key.slice(2), value);
    else node.setAttribute(key, value === true ? "" : value);
  }
  for (const child of children) {
    if (child === null || child === undefined || child === false) continue;
    node.appendChild(typeof child === "string" || typeof child === "number" ? document.createTextNode(String(child)) : child);
  }
  return node;
}

function clear(node) { while (node.firstChild) node.removeChild(node.firstChild); return node; }

function pkr(n) { return n > 0 ? "PKR " + Number(n).toLocaleString("en-US") : "—"; }

function timeAgo(unixSeconds) {
  if (!unixSeconds) return "never checked";
  const s = Math.max(0, Math.floor(Date.now() / 1000) - unixSeconds);
  if (s < 60) return "checked just now";
  if (s < 3600) return "checked " + Math.floor(s / 60) + " min ago";
  if (s < 86400) return "checked " + Math.floor(s / 3600) + " h ago";
  return "checked " + Math.floor(s / 86400) + " days ago";
}

function param(name) { return new URLSearchParams(location.search).get(name); }

// The error / notice banner at the top of <main>
function showError(message) { banner(message, "error"); }
function showNotice(message) { banner(message, "notice"); }
function banner(message, kind) {
  let box = document.getElementById("banner");
  if (!box) {
    box = el("div", { id: "banner", role: "status" });
    document.querySelector("main").prepend(box);
  }
  box.className = "banner " + kind;
  box.textContent = message;
  box.hidden = !message;
}
function clearBanner() { const b = document.getElementById("banner"); if (b) b.hidden = true; }

// ---- slots and categories (same order as the backend's enums.h) ----
const CATEGORIES = ["CPUs", "Motherboards", "Memory (RAM)", "Graphics cards", "Storage", "Power supplies", "Cases", "CPU coolers"];
const SLOT_NAMES = ["CPU", "Motherboard", "Memory (RAM)", "Graphics card", "Power supply", "Case", "CPU cooler", "Storage", "Second drive"];
const SLOT_CATEGORY = [0, 1, 2, 3, 5, 6, 7, 4, 4];
const USE_CASES = ["Gaming", "Programming", "Study & office", "Video editing"];
const PRIORITIES = ["Best performance", "Best value for money", "Quiet and cool"];

// ---- the builder's parts live in localStorage so "Add to builder" works from any page ----
function builderParts() {
  try {
    const saved = JSON.parse(localStorage.getItem("partscoutBuilder") || "null");
    if (Array.isArray(saved) && saved.length === 9) return saved;
  } catch (e) { /* ignore broken data */ }
  return ["-", "-", "-", "-", "-", "-", "-", "-", "-"];
}
function saveBuilderParts(parts) { localStorage.setItem("partscoutBuilder", JSON.stringify(parts)); }
function addToBuilder(slug, category) {
  const parts = builderParts();
  let slot = SLOT_CATEGORY.indexOf(category);
  if (category === 4 && parts[7] !== "-" && parts[8] === "-") slot = 8;   // second drive
  parts[slot] = slug;
  saveBuilderParts(parts);
  return SLOT_NAMES[slot];
}

// ---- compatibility rules as a row of status lights ----
function rulesList(compat) {
  const list = el("ul", { class: "rules" });
  for (const r of compat.rules) {
    list.appendChild(el("li", { class: "rule rule-" + r.result.toLowerCase() },
      el("span", { class: "led", "aria-hidden": "true" }),
      el("span", { class: "rule-name" }, r.name),
      el("span", { class: "rule-result" }, r.result === "PASS" ? "OK" : r.result === "WARN" ? "Check" : "Problem"),
      el("p", { class: "rule-msg" }, r.message)));
  }
  return list;
}

function ledStrip(compat) {
  const strip = el("div", { class: "led-strip", title: "Compatibility checks" });
  for (const r of compat.rules) {
    strip.appendChild(el("span", { class: "led led-" + r.result.toLowerCase(), title: r.name + ": " + r.result }));
  }
  return strip;
}

// ---- a search-as-you-type part picker ----
// onPick(product) is called with the chosen product
function partPicker(category, placeholder, onPick) {
  const wrap = el("div", { class: "picker" });
  const input = el("input", { type: "search", placeholder: placeholder || "Search " + CATEGORIES[category].toLowerCase(), "aria-label": placeholder || "Search parts" });
  const list = el("ul", { class: "picker-list", hidden: true });
  let timer = null;
  async function run() {
    const q = input.value.trim();
    try {
      const data = await api.get("/search", { category: category, q: q, sort: "price", inStock: 0 }, { quiet401: true });
      clear(list);
      if (data.results.length === 0) list.appendChild(el("li", { class: "picker-empty" }, "No parts match “" + q + "”."));
      for (const p of data.results) {
        list.appendChild(el("li", {},
          el("button", { type: "button", onclick: function () { list.hidden = true; input.value = ""; onPick(p); } },
            el("span", {}, p.name),
            el("span", { class: "picker-price" }, p.inStock ? pkr(p.bestPrice) : "out of stock"))));
      }
      list.hidden = false;
    } catch (e) {
      clear(list);
      list.appendChild(el("li", { class: "picker-empty" }, e.status === 401 ? "Log in to search parts." : e.message));
      list.hidden = false;
    }
  }
  input.addEventListener("input", function () { clearTimeout(timer); timer = setTimeout(run, 250); });
  input.addEventListener("focus", function () { if (!list.firstChild) run(); else list.hidden = false; });
  input.addEventListener("keydown", function (e) { if (e.key === "Escape") list.hidden = true; });
  document.addEventListener("click", function (e) { if (!wrap.contains(e.target)) list.hidden = true; });
  wrap.append(input, list);
  return wrap;
}
