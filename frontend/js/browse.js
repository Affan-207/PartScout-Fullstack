// Part A (Muhammad) | commit step 7A | feat(frontend): home, browse, product, builder and generator pages
// browse.js - search with filters
// Name = prefix search on a std::set, price = range on a std::set, sorting = std::stable_sort (server side).
(function () {
  const form = document.getElementById("filters");
  const catSelect = document.getElementById("f-cat");
  catSelect.appendChild(el("option", { value: "" }, "All categories"));
  CATEGORIES.forEach(function (c, i) { catSelect.appendChild(el("option", { value: String(i) }, c)); });

  // fill the form from the URL (links from the category menu carry category/specIdx/specVal)
  const q = new URLSearchParams(location.search);
  document.getElementById("f-q").value = q.get("q") || "";
  catSelect.value = q.get("category") || "";
  document.getElementById("f-min").value = q.get("min") || "";
  document.getElementById("f-max").value = q.get("max") || "";
  document.getElementById("f-sort").value = q.get("sort") || "price";
  document.getElementById("f-stock").checked = q.get("inStock") === "1";
  const specIdx = q.get("specIdx"), specVal = q.get("specVal");
  if (specIdx !== null) document.getElementById("sub-filter").textContent = "Showing one sub-group from the category menu.";

  let dealsRequest = 0;
  catSelect.addEventListener("change", function () {
    loadDeals(catSelect.value);
  });

  form.addEventListener("submit", function (e) {
    e.preventDefault();
    const p = new URLSearchParams();
    for (const [k, v] of new FormData(form).entries()) if (v !== "") p.set(k, v);
    if (specIdx !== null && catSelect.value === q.get("category")) { p.set("specIdx", specIdx); p.set("specVal", specVal); }
    history.replaceState(null, "", "browse.html?" + p.toString());
    search(p);
    loadDeals(catSelect.value);
  });

  async function loadDeals(category) {
    const title = document.getElementById("deals-title");
    const list = document.getElementById("deals-list");
    const message = document.getElementById("deals-message");
    const requestId = ++dealsRequest;
    title.textContent = category === ""
      ? "Cheapest Parts right now"
      : "Cheapest " + CATEGORIES[Number(category)] + " right now";
    clear(list);
    message.hidden = true;
    try {
      const deals = await api.get("/deals", { category: category, k: 5 });
      if (requestId !== dealsRequest) return;
      for (const deal of deals) {
        list.appendChild(el("li", {},
          el("a", { href: "product.html?p=" + encodeURIComponent(deal.slug) }, deal.name),
          " — " + pkr(deal.bestPrice) + (deal.bestRetailer ? " at " + deal.bestRetailer : ""),
          el("div", { class: "muted" },
            "Last updated: " + (deal.lastUpdated || "Not available"))));
      }
      if (deals.length === 0) {
        message.textContent = "No in-stock parts are available in this category right now.";
        message.hidden = false;
      }
    } catch (error) {
      if (requestId !== dealsRequest) return;
      message.textContent = "Could not load current deals: " + error.message;
      message.hidden = false;
    }
  }

  async function search(p) {
    clearBanner();
    const params = {};
    for (const [k, v] of p.entries()) params[k] = v;
    const table = document.getElementById("results");
    const count = document.getElementById("result-count");
    try {
      const data = await api.get("/search", params);
      const body = clear(table.querySelector("tbody"));
      for (const r of data.results) {
        body.appendChild(el("tr", {},
          el("td", {}, el("a", { href: "product.html?p=" + encodeURIComponent(r.slug) }, r.name),
            r.perfScore > 0 ? el("div", { class: "small muted" }, "Performance score " + r.perfScore) : null),
          el("td", {}, CATEGORIES[r.category]),
          el("td", { class: "num" }, r.inStock ? pkr(r.bestPrice) : el("span", { class: "badge out" }, "Out of stock")),
          el("td", {}, r.inStock ? r.bestRetailer : (r.lastKnownPrice ? "last seen " + pkr(r.lastKnownPrice) : "")),
          el("td", {}, r.lastUpdated || "Not available"),
          el("td", { class: "num" }, el("button", { type: "button", onclick: function (ev) {
            const slot = addToBuilder(r.slug, r.category);
            ev.target.textContent = "Added as " + slot;
            ev.target.disabled = true;
          } }, "Add to builder"))));
      }
      table.hidden = data.results.length === 0;
      count.textContent = data.total === 0 ? "No parts match these filters. Try a wider price range or a shorter name."
        : data.total + (data.total === 1 ? " part" : " parts") + (data.truncated ? ", showing the first " + data.results.length : "");
    } catch (e) {
      table.hidden = true;
      count.textContent = "";
      showError(e.message);
    }
  }
  loadDeals(catSelect.value);
  search(q);
})();
