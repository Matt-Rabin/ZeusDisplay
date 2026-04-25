// Full interactive prototype — all screens wired
const { useState: uSF, useEffect: uEF, useRef: uRF } = React;

function FullPrototype() {
  const [screen, setScreen] = uSF("boot");
  const [modeIdx, setModeIdx] = uSF(1);
  const [onbStep, setOnbStep] = uSF(0);
  const [tutStep, setTutStep] = uSF(1);
  const [holdProgress, setHoldProgress] = uSF(0);
  const [cycleProgress, setCycleProgress] = uSF(0);
  const [abortSec, setAbortSec] = uSF(300);
  const holdRef = uRF(null);
  const cycleRef = uRF(null);
  const abortRef = uRF(null);

  const mode = MODES[modeIdx];
  const time = Clock({ format12: true });

  // Boot auto-advance
  uEF(() => {
    if (screen === "boot") {
      const id = setTimeout(() => setScreen("menu"), 1600);
      return () => clearTimeout(id);
    }
  }, [screen]);

  // Cycle progress (~25s demo)
  uEF(() => {
    if (screen === "inCycle") {
      const t0 = Date.now();
      cycleRef.current = setInterval(() => {
        const p = Math.min(1, (Date.now() - t0) / 25000);
        setCycleProgress(p);
        if (p >= 1) { clearInterval(cycleRef.current); setScreen("complete"); }
      }, 200);
      return () => clearInterval(cycleRef.current);
    }
  }, [screen]);

  // Abort countdown
  uEF(() => {
    if (screen === "abort") {
      setAbortSec(300);
      const t0 = Date.now();
      abortRef.current = setInterval(() => {
        const left = Math.max(0, 300 - Math.floor((Date.now() - t0) / 1000));
        setAbortSec(left);
        if (left <= 0) { clearInterval(abortRef.current); setScreen("selector"); }
      }, 250);
      return () => clearInterval(abortRef.current);
    }
  }, [screen]);

  const startHold = () => {
    if (holdRef.current) return;
    setHoldProgress(0);
    const t0 = Date.now();
    holdRef.current = setInterval(() => {
      const p = Math.min(1, (Date.now() - t0) / 2000);
      setHoldProgress(p);
      if (p >= 1) {
        clearInterval(holdRef.current); holdRef.current = null;
        setCycleProgress(0); setScreen("inCycle");
      }
    }, 50);
  };
  const releaseHold = () => {
    if (holdRef.current) { clearInterval(holdRef.current); holdRef.current = null; setHoldProgress(0); }
  };

  const go = (s) => () => setScreen(s);

  const formatRemain = (p, totalMin) => {
    const rem = Math.round(totalMin * (1 - p));
    return `${Math.floor(rem/60)}:${(rem%60).toString().padStart(2,"0")}`;
  };
  const etaStr = (totalMin, p) => {
    const d = new Date(Date.now() + totalMin*(1-p)*60000);
    let h = d.getHours(); const m = d.getMinutes().toString().padStart(2,"0");
    const am = h<12; h = h%12||12; return `${h}:${m} ${am?"AM":"PM"}`;
  };
  const phase = cycleProgress < 0.05 ? "priming" : cycleProgress < 0.92 ? "sanitizing" : "purging";

  if (screen === "boot") return <ScreenBoot />;

  if (screen === "menu") return (
    <ScreenMainMenu time={time} onPick={id => {
      if (id === "clean") setScreen("selector");
      if (id === "info")  setScreen("info");
      if (id === "maint") setScreen("maintenance");
      if (id === "set")   setScreen("settings");
    }} />
  );

  if (screen === "selector") return (
    <div style={{ position: "relative" }}>
      <ScreenModeSelector time={time} index={modeIdx} onIndex={setModeIdx}
        onBack={go("menu")} />
      <div
        onMouseDown={e => { e.stopPropagation(); startHold(); }}
        onMouseUp={releaseHold} onMouseLeave={releaseHold}
        onTouchStart={e => { e.stopPropagation(); startHold(); }}
        onTouchEnd={releaseHold}
        style={{ position: "absolute", inset: "auto 0 0 0", height: 26, cursor: "pointer" }}
      />
      {holdProgress > 0 && (
        <div style={{ position: "absolute", inset: 0, pointerEvents: "none" }}>
          <ScreenHoldToStart time={time} mode={mode} holdProgress={holdProgress}
            seconds={Math.max(0, Math.ceil(2*(1-holdProgress)))} />
        </div>
      )}
    </div>
  );

  if (screen === "inCycle") return (
    <div onClick={go("abortConfirm")}>
      <ScreenInCycle time={time} mode={mode}
        remaining={formatRemain(cycleProgress, mode.cycleMin)}
        eta={etaStr(mode.cycleMin, cycleProgress)}
        progress={cycleProgress} phase={phase} />
    </div>
  );

  if (screen === "abortConfirm") return (
    <ScreenAbortConfirm time={time} mode={mode} purgeMinutes={5}
      onConfirm={go("abort")} onCancel={go("inCycle")} />
  );

  if (screen === "abort") return <ScreenAbort time={time} secondsLeft={abortSec} total={300} />;

  if (screen === "complete") return (
    <ScreenComplete time={time} mode={mode} onBack={go("menu")} />
  );

  if (screen === "info") return (
    <div style={{ position: "relative" }}>
      <ScreenInfoHub time={time} onBack={go("menu")} />
      <div onClick={() => { setOnbStep(0); setScreen("onboarding"); }}
        style={{ position: "absolute", top: 56, left: 0, right: 0, height: 38, cursor: "pointer" }} />
      <div onClick={() => { setTutStep(1); setScreen("tutorialFilter"); }}
        style={{ position: "absolute", top: 94, left: 0, right: 0, height: 38, cursor: "pointer" }} />
    </div>
  );

  if (screen === "onboarding") return (
    <div style={{ position: "relative" }}>
      <ScreenOnboarding time={time} step={onbStep}
        onBack={onbStep > 0 ? () => setOnbStep(s => s-1) : go("info")} />
      <div onClick={onbStep > 0 ? () => setOnbStep(s=>s-1) : go("info")}
        style={{ position: "absolute", inset: "auto 0 0 0", height: 26, width: "50%", cursor: "pointer" }} />
      <div onClick={onbStep < ONBOARD_STEPS.length-1 ? () => setOnbStep(s=>s+1) : go("info")}
        style={{ position: "absolute", inset: "auto 0 0 auto", height: 26, width: "50%", cursor: "pointer" }} />
    </div>
  );

  if (screen === "tutorialFilter") return (
    <div style={{ position: "relative" }}>
      <ScreenTutorialFilter time={time} step={tutStep}
        onBack={tutStep > 1 ? () => setTutStep(s => s-1) : go("info")} />
      <div onClick={tutStep > 1 ? () => setTutStep(s=>s-1) : go("info")}
        style={{ position: "absolute", inset: "auto 0 0 0", height: 26, width: "50%", cursor: "pointer" }} />
      <div onClick={tutStep < 4 ? () => setTutStep(s=>s+1) : go("info")}
        style={{ position: "absolute", inset: "auto 0 0 auto", height: 26, width: "50%", cursor: "pointer" }} />
    </div>
  );

  if (screen === "settings") return (
    <div style={{ position: "relative" }}>
      <ScreenSettings time={time} onBack={go("menu")} />
      <div onClick={go("timeSetter")}
        style={{ position: "absolute", top: 30, left: 0, right: 46, height: 42, cursor: "pointer" }} />
    </div>
  );

  if (screen === "timeSetter") return (
    <ScreenTimeSetter time={time} onBack={go("settings")} />
  );

  if (screen === "maintenance") return (
    <ScreenMaintenance time={time} onBack={go("menu")} />
  );

  return <ScreenBoot />;
}

Object.assign(window, { FullPrototype });
