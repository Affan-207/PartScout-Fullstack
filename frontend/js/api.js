// Part B (Affan) | commit step 6B | feat(frontend): base styles, api wrapper, shared ui helpers, nav bar, login page, history chart
// api.js - every call to the backend goes through here
// Adds the login token, turns errors into a readable message, and sends you to login on 401.
const api = {
  token() { return localStorage.getItem("partscoutToken") || ""; },
  user() { return localStorage.getItem("partscoutUser") || ""; },
  role() { return parseInt(localStorage.getItem("partscoutRole") || "0", 10); },
  saveLogin(data) {
    localStorage.setItem("partscoutToken", data.token);
    localStorage.setItem("partscoutUser", data.username);
    localStorage.setItem("partscoutRole", String(data.role));
  },
  clearLogin() {
    localStorage.removeItem("partscoutToken");
    localStorage.removeItem("partscoutUser");
    localStorage.removeItem("partscoutRole");
  },

  // options.quiet401: don't redirect to login (used by pickers on public pages)
  async request(method, path, params, options) {
    options = options || {};
    let url = "/api" + path;
    const init = { method: method, headers: {} };
    const body = new URLSearchParams();
    for (const key in (params || {})) {
      if (params[key] !== undefined && params[key] !== null) body.append(key, params[key]);
    }
    if (method === "GET") {
      const qs = body.toString();
      if (qs) url += "?" + qs;
    } else {
      init.headers["Content-Type"] = "application/x-www-form-urlencoded";
      init.body = body.toString();
    }
    if (api.token()) init.headers["Authorization"] = "Bearer " + api.token();

    let response;
    try {
      response = await fetch(url, init);
    } catch (e) {
      throw new ApiError(0, "Can't reach PartScout. Check your connection and try again.");
    }
    let json = null;
    try { json = await response.json(); } catch (e) { json = null; }
    if (!options.quiet401 &&
        (response.status === 401 ||
         (response.status === 403 && api.role() === 1))) {
      api.clearLogin();
      location.href = "login.html?next=" + encodeURIComponent(location.pathname + location.search);
      throw new ApiError(response.status, response.status === 403
        ? "Your admin session is no longer valid. Please log in again."
        : "Please log in first.");
    }
    if (!json || !json.ok) {
      throw new ApiError(response.status, json && json.error ? json.error : "Something went wrong (HTTP " + response.status + ").");
    }
    return json.data;
  },
  get(path, params, options) { return api.request("GET", path, params, options); },
  post(path, params, options) { return api.request("POST", path, params, options); },
};

class ApiError extends Error {
  constructor(status, message) { super(message); this.status = status; }
}
