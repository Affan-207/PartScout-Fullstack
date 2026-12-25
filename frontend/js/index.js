// Part A (Muhammad) | commit step 7A | feat(frontend): home, browse, product, builder and generator pages
// index.js - home page: the category menu (preorder list with depth + postorder counts)
(async function () {
  const list = document.getElementById("cat-tree");
  try {
    const nodes = await api.get("/categories");
    clear(list);
    for (const n of nodes) {
      if (n.depth === 0) continue;                     // the root "All components" is the whole page
      list.appendChild(el("li", { class: "depth-" + n.depth },
        el("a", { href: "browse.html?" + n.filter }, n.label),
        el("span", { class: "count" }, String(n.count))));
    }
    if (!list.firstChild) list.appendChild(el("li", { class: "muted" }, "No parts in the catalogue yet."));
  } catch (e) {
    clear(list);
    list.appendChild(el("li", {}, e.message));
  }
})();
