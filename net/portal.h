// Captive portal HTML, served as a single page from the SoftAP root.
// The {{NETWORKS}} and {{ERROR}} markers are substituted at request time.
#pragma once

namespace zeus::net {

constexpr const char* PORTAL_HTML = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>Zeus &middot; Setup</title>
<style>
  :root {
    --bg:#000;
    --panel:#161E20;
    --card:#1F1F1F;
    --text:#fff;
    --dim:#9aa1a3;
    --faint:#4d4d4d;
    --accent:#6BC8E9;
    --danger:#E96B6B;
  }
  * { box-sizing:border-box; }
  html,body { margin:0; padding:0; background:var(--bg); color:var(--text);
    font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif; min-height:100vh; }
  body { padding:24px 18px 36px; }
  .wrap { max-width:420px; margin:0 auto; }
  header { text-align:center; padding:18px 0 22px; }
  .logo { width:118px; height:auto; display:block; margin:0 auto 8px; color:var(--accent); }
  .logo path { fill:currentColor; stroke:none; }
  .tag  { color:var(--dim); font-size:12px; letter-spacing:3px; text-transform:uppercase; margin-top:6px; }
  .pw-row { display:flex; align-items:center; gap:8px; margin-top:8px; color:var(--dim); font-size:12px; }
  .pw-row input[type=checkbox] { width:auto; }
  h1 { font-size:18px; font-weight:600; margin:18px 0 10px; }
  p.lead { color:var(--dim); font-size:13px; margin:0 0 20px; line-height:1.5; }
  .card { background:var(--panel); border-radius:14px; padding:16px; margin-bottom:14px; }
  label { display:block; color:var(--dim); font-size:11px; letter-spacing:2px;
    text-transform:uppercase; margin-bottom:6px; }
  input, select {
    width:100%; background:var(--card); color:var(--text);
    border:1px solid var(--faint); border-radius:8px;
    padding:12px; font-size:15px; outline:none;
    -webkit-appearance:none; appearance:none;
  }
  input:focus, select:focus { border-color:var(--accent); }
  .row { display:flex; gap:8px; }
  .row > * { flex:1; }
  button {
    width:100%; background:var(--accent); color:#001821;
    border:none; border-radius:10px; padding:14px;
    font-size:15px; font-weight:600; letter-spacing:1px;
    text-transform:uppercase; cursor:pointer; margin-top:6px;
  }
  button:disabled { opacity:.55; }
  .err {
    background:rgba(233,107,107,.12); border:1px solid var(--danger);
    color:var(--danger); border-radius:10px; padding:10px 12px;
    font-size:13px; margin-bottom:14px;
  }
  .hidden { display:none; }
  footer { color:var(--faint); font-size:11px; text-align:center; margin-top:18px; letter-spacing:2px; }
  .hint { color:var(--dim); font-size:11px; margin-top:6px; }
</style>
</head>
<body>
<div class="wrap">
  <header>
    <svg class="logo" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 362.12 217.89" aria-label="Zeus">
      <path d="M296.44,217.53l-224.22.23c-20.6.02-39.72-8.35-54.28-21.19-22.59-20.59-23.94-52.86-2.69-74.71,15.59-16.03,37.07-23.66,60.6-24.19C72.93,40.29,124.16,2.54,177.99.24c46.51-1.95,92.9,20.97,109.55,65.62,22.86-1.16,43.42,8.66,57.37,26.39,22.01,27.96,23.05,68.41,1.43,97.24-11.54,15.4-29.27,28.02-49.9,28.04ZM73.97,192.85l219.54-.06c12.81,0,24.36-7.5,31.99-17.26,15.76-20.17,15.07-49.28-1.14-68.75-8.23-9.89-19.71-16.55-32.38-15.89l-22.14,1.15-7.21-20.66c-5.01-14.37-16.13-24.93-29.24-32.84-35.28-21.29-86-17.39-115.29,12.54-10.18,11.18-18.25,24.66-17.21,39.95l2.16,31.71-30.98.23c-13.09.1-25.23,4.61-35.13,12.83-6.36,5.96-11.84,13.2-11.7,22.22.3,20.14,25.67,34.82,48.72,34.82Z"/>
    </svg>
    <div class="tag">Zeus Setup</div>
  </header>

  <p class="lead">Connect Zeus to your home Wi-Fi and add a phone number for cycle-complete texts.</p>

  {{ERROR}}

  <form id="f" method="POST" action="/save">
    <div class="card">
      <label for="ssid">Wi-Fi network</label>
      <select id="ssid_select" onchange="onSelect()">
        {{NETWORKS}}
        <option value="__custom__">Other (enter manually)</option>
      </select>
      <input id="ssid" name="ssid" type="text" class="hidden" placeholder="SSID" autocomplete="off">

      <div style="height:10px;"></div>

      <label for="pass">Password</label>
      <input id="pass" name="pass" type="password" placeholder="Network password" autocomplete="off">
      <div class="pw-row">
        <input id="show_pw" type="checkbox" onclick="togglePw()">
        <label for="show_pw">Show password</label>
      </div>
      <div class="hint">Leave blank for open networks.</div>
    </div>

    <div class="card">
      <label for="phone">Phone number</label>
      <input id="phone" name="phone" type="tel" placeholder="+15555550123" required>
      <div class="hint">SMS will fire when a cycle finishes. Use E.164 format.</div>
    </div>

    <button id="go" type="submit">Connect</button>
  </form>

  <footer>STINKBOX &middot; v1.3</footer>
</div>
<script>
  function togglePw() {
    var p = document.getElementById('pass');
    var c = document.getElementById('show_pw');
    p.type = c.checked ? 'text' : 'password';
  }
  function onSelect() {
    var s = document.getElementById('ssid_select');
    var i = document.getElementById('ssid');
    if (s.value === '__custom__') {
      i.classList.remove('hidden');
      i.required = true;
      i.value = '';
      i.focus();
    } else {
      i.classList.add('hidden');
      i.required = false;
      i.value = s.value;
    }
  }
  // initialize hidden ssid input from select
  (function(){
    var s = document.getElementById('ssid_select');
    var i = document.getElementById('ssid');
    if (s && s.value && s.value !== '__custom__') i.value = s.value;
  })();
  document.getElementById('f').addEventListener('submit', function(){
    var b = document.getElementById('go');
    b.disabled = true;
    b.textContent = 'Connecting...';
  });
</script>
</body>
</html>
)HTML";

} // namespace zeus::net
