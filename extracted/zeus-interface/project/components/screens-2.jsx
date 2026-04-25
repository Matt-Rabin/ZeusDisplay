// Zeus screens — part 2: Hold-to-Start, In-Cycle, Abort w/ Countdown, Complete
const { useState: useState2, useEffect: useEffect2, useRef: useRef2 } = React;

// --- Hold to Start (button held, ring progressing)
function ScreenHoldToStart({ time = "7:42 PM", mode = MODES[1], holdProgress = 0.3, seconds = 2 }) {
  return (
    <Screen>
      <StatusBar title="Starting..." time={time} status="ok" />
      <div style={{
        position: "absolute", left: 16, right: 16, top: 34, bottom: 32,
        borderRadius: 12, background: "var(--zeus-panel)",
        display: "flex", flexDirection: "column", alignItems: "center", justifyContent: "center", gap: 6
      }}>
        <RingProgress size={116} stroke={10} progress={holdProgress} color={mode.accent}>
          <div>
            <div style={{ fontSize: 28, fontWeight: 700 }}>{seconds}s</div>
            <div style={{ fontSize: 10, color: "var(--zeus-text-dim)", letterSpacing: 1 }}>HOLD</div>
          </div>
        </RingProgress>
        <div style={{ fontSize: 13, color: "var(--zeus-text-dim)" }}>{mode.name} · {mode.duration}</div>
      </div>
      <HoldBar progress={holdProgress} label="HOLD BUTTON TO START" />
    </Screen>);

}

// --- In Cycle (ring with remaining time)
function ScreenInCycle({ time = "7:42 PM", mode = MODES[1], remaining = "2:15", eta = "9:57 PM", progress = 0.42, phase = "sanitizing" }) {
  const phases = [
  { id: "priming", label: "Priming" },
  { id: "sanitizing", label: "Sanitizing" },
  { id: "purging", label: "Purging" }];

  const phaseIdx = phases.findIndex((p) => p.id === phase);
  return (
    <Screen>
      <StatusBar title="Locked" time={time} status="warn" leftIcon={<IconLock size={13} color="#fff" />} />
      <div className="zeus-cycle-card">
        <div className="mode-label">{mode.name}</div>
        <div className="stage">
          <RingProgress size={150} stroke={10} progress={progress} color={mode.accent}>
            <div>
              <div style={{ fontSize: 36, fontWeight: 700, fontVariantNumeric: "tabular-nums", letterSpacing: -1 }}>{remaining}</div>
              <div style={{ fontSize: 11, color: "var(--zeus-text-dim)", marginTop: 2 }}>ETA {eta}</div>
            </div>
          </RingProgress>
        </div>
        <div className="phase">
          <span style={{ textTransform: "uppercase", letterSpacing: 1 }}>{phases[phaseIdx]?.label}</span>
          <span className="dot-seq">
            {phases.map((_, i) => <i key={i} className={i <= phaseIdx ? "on" : ""} />)}
          </span>
        </div>
      </div>
    </Screen>);

}

// --- Abort w/ ozone purge countdown
function ScreenAbort({ time = "7:42 PM", secondsLeft = 287, total = 300 }) {
  const mm = Math.floor(secondsLeft / 60);
  const ss = (secondsLeft % 60).toString().padStart(2, "0");
  const progress = 1 - secondsLeft / total;
  return (
    <Screen>
      <StatusBar title="Aborting" time={time} status="err" leftIcon={<IconLock size={13} color="#fff" />} />
      <div style={{
        position: "absolute", left: 16, right: 16, top: 34, bottom: 32,
        borderRadius: 12,
        background: "rgba(60,14,14,0.85)",
        display: "flex", flexDirection: "column", alignItems: "center", justifyContent: "center", gap: 4
      }}>
        <div style={{ fontSize: 10, letterSpacing: 2, color: "var(--zeus-danger)", textTransform: "uppercase" }}>
          Purging ozone
        </div>
        <RingProgress size={120} stroke={8} progress={progress} color="var(--zeus-danger)">
          <div>
            <div style={{ fontSize: 30, fontWeight: 700, fontVariantNumeric: "tabular-nums" }}>
              {mm}:{ss}
            </div>
            <div style={{ fontSize: 10, color: "var(--zeus-text-dim)", marginTop: 2, letterSpacing: 1 }}>UNTIL SAFE</div>
          </div>
        </RingProgress>
        <div style={{ fontSize: 11, color: "var(--zeus-text-dim)", textAlign: "center", maxWidth: 260, lineHeight: 1.35 }}>Do not open the device. Filters are scrubbing residual ozone.

        </div>
      </div>
      <HintBar tone="danger">
        <span className="pulse"></span>
        DO NOT OPEN
      </HintBar>
    </Screen>);

}

// --- Abort confirm (modal warning before the countdown starts)
function ScreenAbortConfirm({ time = "7:42 PM", mode = MODES[1], purgeMinutes = 5, onConfirm, onCancel }) {
  return (
    <Screen>
      {/* Dimmed background of in-cycle */}
      <div style={{ position: "absolute", inset: 0, background: "#000", opacity: 0.5 }} />
      <div style={{
        position: "absolute", left: 20, right: 20, top: 20, bottom: 20,
        borderRadius: 12,
        background: "var(--zeus-panel)",
        border: "1px solid rgba(233,107,107,0.55)",
        boxShadow: "0 8px 24px rgba(0,0,0,0.6)",
        padding: "14px 16px",
        display: "flex", flexDirection: "column", alignItems: "center", justifyContent: "space-between"
      }}>
        <div style={{ display: "flex", flexDirection: "column", alignItems: "center", gap: 6, marginTop: 2 }}>
          <div style={{
            width: 36, height: 36, borderRadius: "50%",
            background: "rgba(233,107,107,0.15)",
            display: "grid", placeItems: "center"
          }}>
            <IconAlert size={20} color="var(--zeus-danger)" />
          </div>
          <div style={{ fontSize: 17, fontWeight: 700 }}>Cancel this cycle?</div>
          <div style={{ fontSize: 12, color: "var(--zeus-text-dim)", textAlign: "center", lineHeight: 1.4, maxWidth: 250 }}>
            The lid will stay locked for <span style={{ color: "var(--zeus-danger)", fontWeight: 700 }}>~{purgeMinutes} min</span> while ozone is purged.
          </div>
        </div>
        <div style={{ display: "flex", gap: 8, width: "100%" }}>
          <div onClick={onCancel} style={{
            flex: 1, textAlign: "center", padding: "8px 0", borderRadius: 8,
            background: "var(--zeus-card)", fontSize: 13, fontWeight: 500
          }}>Keep running</div>
          <div onClick={onConfirm} style={{
            flex: 1, textAlign: "center", padding: "8px 0", borderRadius: 8,
            background: "var(--zeus-danger)", color: "#fff", fontSize: 13, fontWeight: 700
          }}>Abort</div>
        </div>
      </div>
    </Screen>);

}
function ScreenComplete({ time = "7:42 PM", mode = MODES[1], onBack }) {
  return (
    <Screen>
      <StatusBar title="Done" time={time} status="ok" back onBack={onBack} />
      <div className="zeus-cycle-card">
        <div className="mode-label">{mode.name}</div>
        <div className="stage">
          <RingProgress size={150} stroke={10} progress={1} color="var(--zeus-success)" trackColor="rgba(107,233,143,0.12)">
            <div style={{ textAlign: "center" }}>
              <div style={{ fontSize: 20, color: "var(--zeus-success)", fontWeight: 700 }}>Complete</div>
              <div style={{ fontSize: 13, color: "var(--zeus-success)", opacity: 0.7, marginTop: 4 }}>Safe to open</div>
            </div>
          </RingProgress>
        </div>
        <div className="phase">
          <span style={{ textTransform: "uppercase", letterSpacing: 1, color: "var(--zeus-success)" }}>
</span>
          <span className="dot-seq"><i className="on" /><i className="on" /><i className="on" /></span>
        </div>
      </div>
      <HintBar tone="accent">
        <span className="pulse"></span>
        REMOVE GEAR
      </HintBar>
    </Screen>);
}

Object.assign(window, { ScreenHoldToStart, ScreenInCycle, ScreenAbort, ScreenAbortConfirm, ScreenComplete });