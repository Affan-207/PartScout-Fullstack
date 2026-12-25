// Part B (Affan) | commit step 6B | feat(frontend): base styles, api wrapper, shared ui helpers, nav bar, login page, history chart
// login.js - log in or create an account
(function () {
  let mode = "login";
  const tabLogin = document.getElementById("tab-login"), tabSignup = document.getElementById("tab-signup");
  const go = document.getElementById("a-go"), hint = document.getElementById("a-hint");
  const pass = document.getElementById("a-pass");
  function setMode(m) {
    mode = m;
    tabLogin.setAttribute("aria-selected", String(m === "login"));
    tabSignup.setAttribute("aria-selected", String(m === "signup"));
    go.textContent = m === "login" ? "Log in" : "Create account";
    hint.hidden = m === "login";
    pass.setAttribute("autocomplete", m === "login" ? "current-password" : "new-password");
    clearBanner();
  }
  tabLogin.addEventListener("click", function () { setMode("login"); });
  tabSignup.addEventListener("click", function () { setMode("signup"); });

  document.getElementById("auth-form").addEventListener("submit", async function (e) {
    e.preventDefault();
    go.disabled = true;
    try {
      const data = await api.post(mode === "login" ? "/auth/login" : "/auth/signup",
        { username: document.getElementById("a-user").value.trim(), password: pass.value }, { quiet401: true });
      api.saveLogin(data);
      if (data.role === 1) {
        location.href = "admin.html";
        return;
      }
      const next = param("next");
      location.href = next && next.charAt(0) === "/" && next.charAt(1) !== "/" ? next : "index.html";
    } catch (err) {
      showError(err.message);
    } finally {
      go.disabled = false;
    }
  });
})();
