// Part A (Muhammad) | commit step 7A | feat(frontend): home, browse, product, builder and generator pages
// product.js - one part: specs, offers at each shop, price history, cheapest deals
(async function () {
  const root = document.getElementById("product");
  const slug = param("p");
  if (!slug) { clear(root).appendChild(el("p", {}, "No part chosen. ", el("a", { href: "browse.html" }, "Browse parts"))); return; }
  try {
    const p = await api.get("/product", { p: slug });
    document.title = p.name + " | PartScout";
    clear(root);

    const addBtn = el("button", { type: "button", class: "btn-gold", onclick: function () {
      addBtn.textContent = "Added to builder as " + addToBuilder(p.slug, p.category);
      addBtn.disabled = true;
    } }, "Add to builder");
    root.appendChild(el("div", { class: "product-head" },
      el("div", {},
        el("p", { class: "muted", style: "margin:0" }, el("a", { href: "browse.html?category=" + p.category }, p.categoryName), " by " + p.brand),
        el("h1", { style: "margin:0" }, p.name),
        el("div", { class: "small muted" }, "Last updated: " + (p.lastUpdated || "Not available"))),
      el("div", {},
        el("div", { class: "price-big" }, p.inStock ? pkr(p.bestPrice) : "Out of stock"),
        p.inStock ? el("div", { class: "muted small" }, "cheapest at " + p.bestRetailer) : null)));
    root.appendChild(el("div", { class: "build-actions" }, addBtn, el("a", { href: "builder.html", class: "btn" }, "Open builder")));

    // offers
    const offers = el("tbody");
    for (const o of p.offers) {
      const usable = o.inStock && o.priceRs > 0 && o.linkStatus !== 1;
      offers.appendChild(el("tr", { class: usable ? "" : "offer-out" },
        el("td", {}, o.retailer),
        el("td", { class: "num" }, o.priceRs > 0 ? pkr(o.priceRs) : "not checked yet",
          o.discountPct > 0 ? el("div", { class: "small", style: "color:var(--ok)" }, o.discountPct + "% lower than before") : null),
        el("td", {}, o.linkStatus === 1 ? el("span", { class: "badge out" }, "Link broken")
          : o.inStock ? el("span", { class: "badge ok" }, "In stock") : el("span", { class: "badge out" }, "Out of stock"),
          el("div", { class: "small muted" }, "Last updated: " + (o.lastCheckedDate || "Not available"))),
        el("td", { class: "num" }, o.linkStatus === 1 ? "" :
          el("a", { href: o.url, target: "_blank", rel: "noopener noreferrer", class: "btn go-store" }, "Go to store ↗"))));
    }
    const offerTable = p.offers.length
      ? el("table", {}, el("thead", {}, el("tr", {}, el("th", {}, "Shop"), el("th", { class: "num" }, "Price"), el("th", {}, "Status"), el("th", {}))), offers)
      : el("p", { class: "muted" }, "No shop listings for this part yet.");

    const specs = el("tbody");
    for (const s of p.specs) specs.appendChild(el("tr", {}, el("th", { scope: "row" }, s.label), el("td", {}, s.value)));

    const historyButton = el("button", { type: "button", class: "btn" }, "View Price History");
    const historyContent = el("div", {});
    const historyBox = el("section", { class: "panel", hidden: true },
      el("h2", {}, "Price history"),
      historyContent);
    let historyLoaded = false;
    let historyLoading = false;
    historyButton.addEventListener("click", async function () {
      if (!historyBox.hidden) {
        historyBox.hidden = true;
        historyButton.textContent = "View Price History";
        return;
      }
      historyBox.hidden = false;
      historyButton.textContent = "Hide Price History";
      if (historyLoaded || historyLoading) return;
      historyLoading = true;
      historyContent.textContent = "Loading price history...";
      try {
        const history = await api.get("/history", { p: slug });
        clear(historyContent);
        renderHistory(historyContent, history);
        historyLoaded = true;
      } catch (error) {
        historyContent.textContent = "Could not load price history: " + error.message;
      } finally {
        historyLoading = false;
      }
    });
    const dealsBox = el("ol", { class: "small" });
    root.appendChild(el("div", { class: "two-col" },
      el("div", {},
        el("section", { class: "panel" }, el("h2", {}, "Where to buy"), offerTable),
        historyButton,
        historyBox),
      el("div", {},
        el("section", { class: "panel" }, el("h2", {}, "Specifications"), el("table", {}, specs)),
        el("section", { class: "panel" }, el("h2", {}, "Cheapest " + p.categoryName + " right now"), dealsBox))));

    api.get("/deals", { category: p.category, k: 5 }).then(function (deals) {
      for (const d of deals) {
        dealsBox.appendChild(el("li", {},
          el("a", { href: "product.html?p=" + encodeURIComponent(d.slug) }, d.name),
          " — " + pkr(d.bestPrice),
          el("div", { class: "muted" }, "Last updated: " + (d.lastUpdated || "Not available"))));
      }
      if (deals.length === 0) dealsBox.appendChild(el("li", { class: "muted" }, "No in-stock parts in this category."));
    }).catch(function (error) {
      dealsBox.appendChild(el("li", { class: "muted" }, "Could not load deals: " + error.message));
    });
  } catch (e) {
    clear(root).appendChild(el("p", {}, e.message + " ", el("a", { href: "browse.html" }, "Browse parts")));
  }
})();
