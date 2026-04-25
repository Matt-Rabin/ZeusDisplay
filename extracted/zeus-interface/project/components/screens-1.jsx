// Zeus screens — part 1: Boot, Main Menu, Mode Selector
const MODES = [
  {
    id: "quick",
    name: "Quick",
    duration: "45 min",
    desc: "Rapid freshen-up for light use",
    cycleMin: 45,
    accent: "var(--zeus-accent)",
  },
  {
    id: "standard",
    name: "Standard",
    duration: "3 hours",
    desc: "Balanced clean for most gear",
    cycleMin: 180,
    accent: "var(--zeus-accent)",
  },
  {
    id: "deep",
    name: "Deep",
    duration: "8 hours",
    desc: "Heavy saturation for rank gear",
    cycleMin: 480,
    accent: "var(--zeus-accent-warm)",
  },
];

// --- Boot screen
function ScreenBoot() {
  return (
    <Screen>
      <div className="zeus-boot">
        <ZeusLogoSVG width={190} color="var(--zeus-accent)" />
      </div>
    </Screen>
  );
}

// --- Main Menu (grid)
function ScreenMainMenu({ time = "7:42 PM", onPick, selected = 0 }) {
  const tiles = [
    { id: "clean", label: "Clean", icon: <ZeusLogoSVG width={54} color="#001018" />, primary: true, badge: null },
    { id: "info",  label: "Info",  icon: <IconInfo size={30} color="#fff" /> },
    { id: "maint", label: "Maintenance", icon: <IconWrench size={30} color="#fff" /> },
    { id: "set",   label: "Settings", icon: <IconGear size={30} color="#fff" /> },
  ];
  return (
    <Screen>
      <StatusBar title="Ready" time={time} status="ok" />
      <div className="zeus-grid">
        {tiles.map((t, i) => (
          <div key={t.id}
               className={`tile ${t.primary ? "primary" : ""}`}
               onClick={() => onPick && onPick(t.id)}>
            <div className="icon">{t.icon}</div>
            <div>{t.label}</div>
          </div>
        ))}
      </div>
    </Screen>
  );
}

// --- Mode card (carousel interior)
function ModeCard({ mode, big = true }) {
  return (
    <div className="zeus-card selected" style={{
      width: 218, height: 158, padding: 14,
      background: "var(--zeus-panel)",
      display: "flex", flexDirection: "column", alignItems: "center", justifyContent: "center", gap: 6
    }}>
      <div style={{ fontSize: 11, color: "var(--zeus-text-dim)", letterSpacing: 2, textTransform: "uppercase" }}>
        Cleaning Mode
      </div>
      <div style={{ fontSize: 28, fontWeight: 700, letterSpacing: -0.5 }}>{mode.name}</div>
      <div style={{ fontSize: 13, color: "var(--zeus-text-dim)", textAlign: "center", maxWidth: 180 }}>
        {mode.desc}
      </div>
      <div style={{
        marginTop: 6, display: "inline-flex", alignItems: "center", gap: 5,
        padding: "3px 10px", borderRadius: 999,
        background: "rgba(107,200,233,0.15)",
        color: "var(--zeus-accent)",
        fontSize: 12, fontWeight: 500,
        whiteSpace: "nowrap", flexShrink: 0
      }}>
        <IconClock size={11} color="currentColor" />
        <span style={{ whiteSpace: "nowrap" }}>{mode.duration}</span>
      </div>
    </div>
  );
}

// --- Mode Selector (Selection frame, clean)
function ScreenModeSelector({ time = "7:42 PM", index = 1, onIndex, hint = "Press and hold button to start", onBack }) {
  return (
    <Screen>
      <StatusBar title="Ready" time={time} status="ok" back onBack={onBack} />
      <Carousel
        items={MODES.map(m => ({ render: () => <ModeCard mode={m} /> }))}
        index={index}
        onIndex={onIndex}
      />
      <HintBar>{hint}</HintBar>
    </Screen>
  );
}

Object.assign(window, { MODES, ScreenBoot, ScreenMainMenu, ModeCard, ScreenModeSelector });
