// Zeus screens — part 3: Errors, Info/Onboarding, Maintenance, Settings

function ScreenError({ title = "Filter Missing", message = "Insert the filter cartridge before starting a cycle.", icon = <IconFilter size={28} color="var(--zeus-danger)" />, time = "7:42 PM", tone = "err", imgLabel = "ERROR" }) {
  const statusTitle = { err: "Error", warn: "Warning" }[tone] || "Alert";
  return (
    <Screen>
      <StatusBar title={statusTitle} time={time} status={tone} leftIcon={<IconAlert size={13} color="#fff" />} />
      <div style={{
        position: "absolute", left: 12, right: 12, top: 34, bottom: 30,
        display: "grid", gridTemplateColumns: "100px 1fr", gap: 10
      }}>
        <TutorialImg label={imgLabel} />
        <div style={{ display: "flex", flexDirection: "column", justifyContent: "center", gap: 8 }}>
          <div style={{
            width: 32, height: 32, borderRadius: "50%",
            background: tone === "warn" ? "rgba(233,180,107,0.15)" : "rgba(233,107,107,0.12)",
            display: "grid", placeItems: "center"
          }}>
            {icon}
          </div>
          <div style={{ fontSize: 17, fontWeight: 700, lineHeight: 1.15 }}>{title}</div>
          <div style={{ fontSize: 12, color: "var(--zeus-text-dim)", lineHeight: 1.4 }}>{message}</div>
        </div>
      </div>
      <HintBar tone={tone === "warn" ? "accent" : "danger"}>TAP TO DISMISS</HintBar>
    </Screen>
  );
}

// --- Onboarding / How-to walkthrough
const ONBOARD_STEPS = [
  { n: 1, title: "Place gear inside", body: "Open the lid and lay sports gear loosely so air can circulate.", art: "BAG + GEAR", icon: <IconBag size={28} color="var(--zeus-accent)" /> },
  { n: 2, title: "Check the filter", body: "Make sure the filter is secure on the underside of the lid.", art: "FILTER", icon: <IconFilter size={28} color="var(--zeus-accent)" /> },
  { n: 3, title: "Pick a mode", body: "Quick for freshen-ups, Standard for daily use, Deep for rank gear.", art: "MODE PICKER", icon: <IconBolt size={28} color="var(--zeus-accent)" /> },
  { n: 4, title: "Hold the button", body: "Hold 2 seconds to lock the lid and begin sanitizing.", art: "BUTTON", icon: <IconHand size={28} color="var(--zeus-accent)" /> },
];

function ScreenOnboarding({ time = "7:42 PM", step = 0, onStep, onBack }) {
  const s = ONBOARD_STEPS[step];
  return (
    <Screen>
      <StatusBar title={`How to use · ${step+1}/${ONBOARD_STEPS.length}`} time={time} status="ok" back onBack={onBack} />
      <div style={{
        position: "absolute", left: 12, right: 12, top: 34, bottom: 30,
        display: "grid", gridTemplateColumns: "100px 1fr", gap: 10
      }}>
        <TutorialImg label={`STEP ${step+1}\n${s.art}`} />
        <div style={{ display: "flex", flexDirection: "column", justifyContent: "center", gap: 6 }}>
          <div style={{ fontSize: 10, color: "var(--zeus-accent)", letterSpacing: 2, textTransform: "uppercase" }}>
            Step {step+1} of {ONBOARD_STEPS.length}
          </div>
          <div style={{ fontSize: 17, fontWeight: 700, lineHeight: 1.15 }}>{s.title}</div>
          <div style={{ fontSize: 12, color: "var(--zeus-text-dim)", lineHeight: 1.4 }}>{s.body}</div>
        </div>
      </div>
      <HintBar>◀ BACK · NEXT ▶</HintBar>
    </Screen>
  );
}

// Image placeholder component for tutorials
function TutorialImg({ label = "PHOTO", step }) {
  return (
    <div style={{
      width: "100%", height: "100%",
      background: "var(--zeus-card)",
      border: "1.5px dashed rgba(107,200,233,0.35)",
      borderRadius: 8,
      display: "flex", flexDirection: "column",
      alignItems: "center", justifyContent: "center", gap: 5
    }}>
      <div style={{
        width: 32, height: 32, borderRadius: 4,
        border: "1.5px solid rgba(107,200,233,0.4)",
        display: "grid", placeItems: "center"
      }}>
        <svg width="16" height="14" viewBox="0 0 16 14" fill="none" xmlns="http://www.w3.org/2000/svg">
          <rect x="1" y="1" width="14" height="10" rx="1.5" stroke="rgba(107,200,233,0.6)" strokeWidth="1.2"/>
          <circle cx="5.5" cy="5" r="1.5" stroke="rgba(107,200,233,0.6)" strokeWidth="1.2"/>
          <path d="M1 9.5l3.5-3 3 2.5 2.5-2 3.5 3" stroke="rgba(107,200,233,0.6)" strokeWidth="1.2" strokeLinejoin="round"/>
        </svg>
      </div>
      <div style={{ fontFamily: "JetBrains Mono, monospace", fontSize: 8, color: "rgba(107,200,233,0.5)", letterSpacing: 1.5, textAlign: "center", lineHeight: 1.4 }}>
        {label}
      </div>
    </div>
  );
}

// --- Tutorial: Filter change (sub-screen of Info)
function ScreenTutorialFilter({ time = "7:42 PM", step = 1, onBack }) {
  const steps = [
    { t: "Power off device", b: "Unplug before opening the rear access panel.", img: "POWER OFF\nSTEP 1" },
    { t: "Pull filter slot", b: "Twist filter counterclockwise and pull outwards when it feels loose.", img: "REMOVE\nFILTER" },
    { t: "Insert new filter", b: "Align tabs with grooves and twist clockwise until you hear a click.", img: "INSERT\nFILTER" },
    { t: "Reset filter hours", b: "Go to Maintenance → Reset filter life.", img: "RESET\nHOURS" },
  ];
  const s = steps[step - 1];
  return (
    <Screen>
      <StatusBar title={`Filter swap · ${step}/4`} time={time} status="ok" back onBack={onBack} />
      <div style={{
        position: "absolute", left: 12, right: 12, top: 34, bottom: 30,
        display: "grid", gridTemplateColumns: "100px 1fr", gap: 10
      }}>
        <TutorialImg label={s.img} step={step} />
        <div style={{ display: "flex", flexDirection: "column", justifyContent: "center", gap: 6 }}>
          <div style={{ fontSize: 10, color: "var(--zeus-accent)", letterSpacing: 2, textTransform: "uppercase" }}>
            Step {step} of 4
          </div>
          <div style={{ fontSize: 17, fontWeight: 700, lineHeight: 1.15 }}>{s.t}</div>
          <div style={{ fontSize: 12, color: "var(--zeus-text-dim)", lineHeight: 1.4 }}>{s.b}</div>
        </div>
      </div>
      <HintBar>◀ BACK · NEXT ▶</HintBar>
    </Screen>
  );
}

// --- Info hub
function ScreenInfoHub({ time = "7:42 PM", onBack, onPick }) {
  const items = [
    { label: "How to use", hint: "4 steps", icon: <IconInfo size={18} color="var(--zeus-accent)" /> },
    { label: "Change the filter", hint: "4 steps", icon: <IconFilter size={18} color="var(--zeus-accent)" /> },
    { label: "Start a cycle", hint: "3 steps", icon: <IconBolt size={18} color="var(--zeus-accent)" /> },
    { label: "About ozone safety", hint: "Read me", icon: <IconAlert size={18} color="var(--zeus-accent-warm)" /> },
  ];
  return (
    <Screen>
      <StatusBar title="Info" time={time} status="ok" back onBack={onBack} />
      <div className="zeus-list">
        {items.map((it, i) => (
          <div key={i} className={`row ${i === 0 ? "selected" : ""}`}>
            <span style={{ display: "flex", alignItems: "center", gap: 10 }}>
              {it.icon}
              {it.label}
            </span>
            <span className="value">{it.hint} <IconChevRight size={12} color="currentColor" style={{ display: "inline", verticalAlign: "-2px" }} /></span>
          </div>
        ))}
      </div>
    </Screen>
  );
}

// --- Maintenance
function ScreenMaintenance({ time = "7:42 PM", onBack }) {
  const items = [
    { label: "Filter life", value: "72 hrs left", ok: true },
    { label: "Fan self-test", value: "Run ▶" },
    { label: "Firmware", value: "v1.3.2" },
    { label: "Factory reset", value: "Hold 5s" },
  ];
  return (
    <Screen>
      <StatusBar title="Maintenance" time={time} status="ok" back onBack={onBack} />
      <div className="zeus-list">
        {items.map((it, i) => (
          <div key={i} className={`row ${i === 0 ? "selected" : ""}`}>
            <span>{it.label}</span>
            <span className="value" style={{ color: it.ok ? "var(--zeus-success)" : "var(--zeus-text-dim)" }}>
              {it.value}
            </span>
          </div>
        ))}
      </div>
    </Screen>
  );
}

// --- Settings with right-side scroll nav
function ScreenSettings({ time = "7:42 PM", onBack, onPickTime }) {
  const items = [
    { label: "Time", value: "7:42 PM", icon: <IconClock size={16} color="var(--zeus-accent)" /> },
    { label: "Wi-Fi", value: "home-2.4g", icon: <IconWifi size={16} color="var(--zeus-accent)" /> },
    { label: "Brightness", value: "75%", icon: <IconBolt size={16} color="var(--zeus-accent)" /> },
    { label: "Language", value: "English" },
    { label: "Default mode", value: "Standard" },
  ];
  const [page, setPage] = React.useState(0);
  const perPage = 3;
  const total = items.length;
  const totalPages = Math.ceil(total / perPage);
  const visible = items.slice(page * perPage, page * perPage + perPage);

  const ScrlBtn = ({ up, onClick, disabled }) => (
    <div onClick={disabled ? null : onClick} style={{
      width: 34, height: 82, borderRadius: 6,
      background: disabled ? "rgba(255,255,255,0.04)" : "rgba(255,255,255,0.10)",
      border: `1px solid ${disabled ? "rgba(255,255,255,0.06)" : "rgba(255,255,255,0.18)"}`,
      display: "grid", placeItems: "center",
      cursor: disabled ? "default" : "pointer",
      opacity: disabled ? 0.35 : 1,
    }}>
      <IconChevLeft size={22} color="var(--zeus-accent)" strokeWidth={2.5}
        style={{ transform: up ? "rotate(90deg)" : "rotate(-90deg)" }} />
    </div>
  );

  return (
    <Screen>
      <StatusBar title="Settings" time={time} status="ok" back onBack={onBack} />
      <div style={{ position: "absolute", left: 10, right: 46, top: 30, bottom: 0, display: "flex", flexDirection: "column", gap: 3, justifyContent: "center", padding: "4px 0" }}>
        {visible.map((it, i) => (
          <div key={i} className="row" style={{ background: "var(--zeus-card)", borderRadius: 8, padding: "9px 12px", display: "flex", alignItems: "center", justifyContent: "space-between", fontSize: 14 }}>
            <span style={{ display: "flex", alignItems: "center", gap: 10 }}>
              {it.icon}
              {it.label}
            </span>
            <span style={{ color: "var(--zeus-text-dim)", fontSize: 13, display: "flex", alignItems: "center", gap: 3 }}>
              {it.value}
              <IconChevRight size={12} color="currentColor" />
            </span>
          </div>
        ))}
      </div>
      <div style={{
        position: "absolute", right: 6, top: 0, bottom: 0,
        display: "flex", flexDirection: "column", alignItems: "center",
        justifyContent: "center", gap: 4
      }}>
        <ScrlBtn up onClick={() => setPage(p => Math.max(0, p - 1))} disabled={page === 0} />
        <div style={{ fontSize: 11, color: "var(--zeus-text-dim)", fontVariantNumeric: "tabular-nums", letterSpacing: 0.5 }}>
          {page + 1}/{totalPages}
        </div>
        <ScrlBtn onClick={() => setPage(p => Math.min(totalPages - 1, p + 1))} disabled={page >= totalPages - 1} />
      </div>
    </Screen>
  );
}

// --- Time setter
function ScreenTimeSetter({ time = "7:42 PM", onBack }) {
  const [hours, setHours] = React.useState(7);
  const [minutes, setMinutes] = React.useState(42);
  const [ampm, setAmpm] = React.useState("PM");

  const pad = n => n.toString().padStart(2, "0");
  const incH = () => setHours(h => (h % 12) + 1);
  const decH = () => setHours(h => h === 1 ? 12 : h - 1);
  const incM = () => setMinutes(m => (m + 1) % 60);
  const decM = () => setMinutes(m => (m + 59) % 60);
  const toggleAmpm = () => setAmpm(a => a === "AM" ? "PM" : "AM");

  const ChevBtn = ({ onClick, up }) => (
    <div onClick={onClick} style={{
      width: 36, height: 36, borderRadius: "50%",
      background: "rgba(255,255,255,0.08)",
      border: "1px solid rgba(255,255,255,0.15)",
      display: "grid", placeItems: "center",
      cursor: "pointer"
    }}>
      {up
        ? <IconChevLeft size={18} color="#fff" strokeWidth={2} style={{ transform: "rotate(90deg)" }} />
        : <IconChevLeft size={18} color="#fff" strokeWidth={2} style={{ transform: "rotate(-90deg)" }} />
      }
    </div>
  );

  const Column = ({ label, value, onUp, onDown }) => (
    <div style={{ display: "flex", flexDirection: "column", alignItems: "center", gap: 6 }}>
      <ChevBtn onClick={onUp} up />
      <div style={{
        width: 72, height: 52,
        background: "var(--zeus-card)",
        borderRadius: 8,
        display: "grid", placeItems: "center",
        fontSize: 32, fontWeight: 700,
        fontVariantNumeric: "tabular-nums",
        letterSpacing: -1
      }}>{value}</div>
      <ChevBtn onClick={onDown} up={false} />
      <div style={{ fontSize: 10, color: "var(--zeus-text-dim)", letterSpacing: 1.5, textTransform: "uppercase" }}>{label}</div>
    </div>
  );

  return (
    <Screen>
      <StatusBar title="Set time" time={time} status="ok" back onBack={onBack} />
      <div style={{
        position: "absolute", left: 12, right: 12, top: 32, bottom: 26,
        display: "flex", alignItems: "center", justifyContent: "center", gap: 10
      }}>
        <Column label="Hour" value={pad(hours)} onUp={incH} onDown={decH} />
        <div style={{ fontSize: 28, fontWeight: 700, marginBottom: 22, opacity: 0.6 }}>:</div>
        <Column label="Min" value={pad(minutes)} onUp={incM} onDown={decM} />
        <div style={{ display: "flex", flexDirection: "column", alignItems: "center", gap: 6, marginLeft: 4 }}>
          <div onClick={() => setAmpm("AM")} style={{
            width: 44, height: 36, borderRadius: 8,
            background: ampm === "AM" ? "var(--zeus-accent)" : "var(--zeus-card)",
            color: ampm === "AM" ? "#001018" : "var(--zeus-text-dim)",
            display: "grid", placeItems: "center",
            fontSize: 13, fontWeight: 700, cursor: "pointer"
          }}>AM</div>
          <div onClick={() => setAmpm("PM")} style={{
            width: 44, height: 36, borderRadius: 8,
            background: ampm === "PM" ? "var(--zeus-accent)" : "var(--zeus-card)",
            color: ampm === "PM" ? "#001018" : "var(--zeus-text-dim)",
            display: "grid", placeItems: "center",
            fontSize: 13, fontWeight: 700, cursor: "pointer"
          }}>PM</div>
          <div style={{ fontSize: 10, color: "var(--zeus-text-dim)", letterSpacing: 1.5, marginTop: 2 }}>AM/PM</div>
        </div>
      </div>
      <HintBar>◀ BACK WHEN DONE</HintBar>
    </Screen>
  );
}

Object.assign(window, {
  ScreenError, ScreenOnboarding, ScreenTutorialFilter, TutorialImg,
  ScreenInfoHub, ScreenMaintenance, ScreenSettings, ScreenTimeSetter, ONBOARD_STEPS
});
