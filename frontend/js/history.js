// Part B (Affan) | commit step 6B | feat(frontend): base styles, api wrapper, shared ui helpers, nav bar, login page, history chart
// history.js - price history chart (SVG, one line per shop)
// Draws only real readings from the backend. Fewer than 2 points -> a short message instead of a chart.
const HISTORY_COLORS = ["#123d31", "#c99a1e", "#2f6f9f", "#8a4f9e", "#c0392b"];

function renderHistory(container, data) {
  clear(container);
  let total = 0, minP = Infinity, maxP = 0, minT = Infinity, maxT = 0;
  for (const s of data.series) {
    for (const pt of s.points) {
      total++;
      minP = Math.min(minP, pt[1]); maxP = Math.max(maxP, pt[1]);
      minT = Math.min(minT, pt[0]); maxT = Math.max(maxT, pt[0]);
    }
  }
  if (total < 2) {
    container.appendChild(el("p", { class: "muted" }, "Not enough price history yet. PartScout records a point every time a shop's price changes."));
    return;
  }
  const W = 640, H = 220, L = 74, R = 16, T = 14, B = 34;
  const pad = Math.max(500, (maxP - minP) * 0.15);
  const lo = Math.max(0, minP - pad), hi = maxP + pad;
  const t0 = minT, t1 = maxT > minT ? maxT : minT + 86400;
  const x = function (t) { return L + (t - t0) / (t1 - t0) * (W - L - R); };
  const y = function (p) { return T + (hi - p) / (hi - lo) * (H - T - B); };
  const NS = "http://www.w3.org/2000/svg";
  function s(tag, attrs, text) {
    const n = document.createElementNS(NS, tag);
    for (const k in attrs) n.setAttribute(k, attrs[k]);
    if (text !== undefined) n.textContent = text;
    return n;
  }
  const svg = s("svg", { viewBox: "0 0 " + W + " " + H, class: "history-chart", role: "img", "aria-label": "Price history" });
  for (let i = 0; i <= 3; i++) {                      // horizontal grid + PKR labels
    const p = lo + (hi - lo) * i / 3;
    svg.appendChild(s("line", { x1: L, x2: W - R, y1: y(p), y2: y(p), class: "grid" }));
    svg.appendChild(s("text", { x: L - 8, y: y(p) + 4, "text-anchor": "end", class: "axis" }, Math.round(p / 100) * 100 >= 1000 ? Math.round(p / 1000) + "k" : String(Math.round(p))));
  }
  const fmt = function (t) { const d = new Date(t * 1000); return d.getDate() + " " + d.toLocaleString("en-US", { month: "short" }); };
  svg.appendChild(s("text", { x: L, y: H - 10, class: "axis" }, fmt(t0)));
  svg.appendChild(s("text", { x: W - R, y: H - 10, "text-anchor": "end", class: "axis" }, fmt(t1)));

  const legend = el("ul", { class: "legend" });
  data.series.forEach(function (series, i) {
    const color = HISTORY_COLORS[i % HISTORY_COLORS.length];
    let d = "";
    series.points.forEach(function (pt, k) {
      // step line: a price holds until the next reading
      if (k === 0) d += "M" + x(pt[0]) + "," + y(pt[1]);
      else d += " H" + x(pt[0]) + " V" + y(pt[1]);
    });
    const last = series.points[series.points.length - 1];
    d += " H" + x(t1);
    svg.appendChild(s("path", { d: d, fill: "none", stroke: color, "stroke-width": 2.2 }));
    series.points.forEach(function (pt) {
      svg.appendChild(s("circle", { cx: x(pt[0]), cy: y(pt[1]), r: 3, fill: pt[2] ? color : "#ffffff", stroke: color, "stroke-width": 1.6 },
        undefined));
    });
    legend.appendChild(el("li", {}, el("span", { class: "swatch", style: "background:" + color }), series.retailer + ": " + pkr(last[1])));
  });
  container.append(svg, legend,
    el("p", { class: "muted small" }, "Tracking since " + new Date(data.since * 1000).toLocaleDateString("en-GB", { day: "numeric", month: "long", year: "numeric" }) +
      ". Hollow dots mean the shop listed it as out of stock."));
}
