// Interactive prototypes — two flows + playable cycle
const { useState: uS, useEffect: uE, useRef: uR, useMemo: uM } = React;

// ---- Flow state machine ----
// states: boot → (menu|selector) → holdToStart → inCycle → complete
// abort path: inCycle → abort → ready

function useZeusFlow({ startState = "boot", bootFlow = "menu-first" }) {
  const [state, setState] = uS(startState);
  const [modeIdx, setModeIdx] = uS(1);
  const [holdProgress, setHoldProgress] = uS(0);
  const [cycleProgress, setCycleProgress] = uS(0);
  const [abortSec, setAbortSec] = uS(300);
  const holdRef = uR(null);
  const cycleRef = uR(null);
  const abortRef = uR(null);

  // Boot auto-advance
  uE(() => {
    if (state === "boot") {
      const id = setTimeout(() => {
        setState(bootFlow === "selector-first" ? "selector" : "menu");
      }, 1400);
      return () => clearTimeout(id);
    }
  }, [state, bootFlow]);

  // Hold-to-start progress
  const startHold = () => {
    if (holdRef.current) return;
    setHoldProgress(0);
    const t0 = Date.now();
    holdRef.current = setInterval(() => {
      const p = Math.min(1, (Date.now() - t0) / 2000);
      setHoldProgress(p);
      if (p >= 1) {
        clearInterval(holdRef.current);
        holdRef.current = null;
        setState("inCycle");
        setCycleProgress(0);
      }
    }, 50);
  };
  const releaseHold = () => {
    if (holdRef.current) {
      clearInterval(holdRef.current);
      holdRef.current = null;
      setHoldProgress(0);
    }
  };

  // Cycle progress (speed up ~ 25s total for demo)
  uE(() => {
    if (state === "inCycle") {
      const t0 = Date.now();
      cycleRef.current = setInterval(() => {
        const p = Math.min(1, (Date.now() - t0) / 25000);
        setCycleProgress(p);
        if (p >= 1) {
          clearInterval(cycleRef.current);
          cycleRef.current = null;
          setState("complete");
        }
      }, 200);
      return () => clearInterval(cycleRef.current);
    }
  }, [state]);

  // Abort countdown
  uE(() => {
    if (state === "abort") {
      setAbortSec(300);
      const t0 = Date.now();
      abortRef.current = setInterval(() => {
        const left = Math.max(0, 300 - Math.floor((Date.now() - t0) / 1000));
        setAbortSec(left);
        if (left <= 0) {
          clearInterval(abortRef.current);
          abortRef.current = null;
          setState(bootFlow === "selector-first" ? "selector" : "menu");
        }
      }, 250);
      return () => clearInterval(abortRef.current);
    }
  }, [state, bootFlow]);

  const abort = () => setState("abortConfirm");
  const confirmAbort = () => setState("abort");
  const cancelAbort = () => setState("inCycle");
  const reset = () => setState("boot");
  const goClean = () => setState("selector");
  const done = () => setState(bootFlow === "selector-first" ? "selector" : "menu");

  return { state, setState, modeIdx, setModeIdx, holdProgress, cycleProgress, abortSec,
           startHold, releaseHold, abort, confirmAbort, cancelAbort, reset, goClean, done };
}

function formatRemain(progress, totalMin) {
  const remainMin = Math.round(totalMin * (1 - progress));
  const h = Math.floor(remainMin / 60);
  const m = remainMin % 60;
  return `${h}:${m.toString().padStart(2, "0")}`;
}

function etaFromNow(totalMin, progress) {
  const left = totalMin * (1 - progress);
  const d = new Date(Date.now() + left * 60000);
  let h = d.getHours();
  const m = d.getMinutes().toString().padStart(2, "0");
  const am = h < 12;
  h = h % 12 || 12;
  return `${h}:${m} ${am ? "AM" : "PM"}`;
}

// Single prototype shell — renders whichever state you're in
function Prototype({ flow = "menu-first", startState = "boot" }) {
  const f = useZeusFlow({ startState, bootFlow: flow });
  const mode = MODES[f.modeIdx];
  const time = Clock({ format12: true });

  const ClickWrap = ({ children, onClick, style }) => (
    <div onClick={onClick} style={{ cursor: "pointer", ...style }}>{children}</div>
  );

  if (f.state === "boot") return <ScreenBoot />;

  if (f.state === "menu") return (
    <div onClick={f.goClean}>
      <ScreenMainMenu time={time} onPick={(id) => id === "clean" ? f.goClean() : null} />
    </div>
  );

  if (f.state === "selector") return (
    <div>
      <ScreenModeSelector
        time={time}
        index={f.modeIdx}
        onIndex={f.setModeIdx}
        hint="Press and hold button to start"
      />
      {/* Hidden hit-area for "hold button" */}
      <div
        onMouseDown={(e) => { e.stopPropagation(); f.startHold(); }}
        onMouseUp={f.releaseHold}
        onMouseLeave={f.releaseHold}
        onTouchStart={(e) => { e.stopPropagation(); f.startHold(); }}
        onTouchEnd={f.releaseHold}
        style={{ position: "absolute", inset: "auto 0 0 0", height: 26, cursor: "pointer" }}
      />
      {f.holdProgress > 0 && (
        <div style={{ position: "absolute", inset: 0, pointerEvents: "none" }}>
          <ScreenHoldToStart time={time} mode={mode}
            holdProgress={f.holdProgress}
            seconds={Math.max(0, Math.ceil(2 * (1 - f.holdProgress)))} />
        </div>
      )}
    </div>
  );

  if (f.state === "inCycle") {
    const p = f.cycleProgress;
    const remaining = formatRemain(p, mode.cycleMin);
    const eta = etaFromNow(mode.cycleMin, p);
    const phase = p < 0.05 ? "priming" : p < 0.92 ? "sanitizing" : "purging";
    return (
      <div onClick={f.abort}>
        <ScreenInCycle time={time} mode={mode}
          remaining={remaining} eta={eta}
          progress={p} phase={phase} />
      </div>
    );
  }

  if (f.state === "abortConfirm") {
    return <ScreenAbortConfirm time={time} mode={mode} purgeMinutes={5}
      onConfirm={f.confirmAbort} onCancel={f.cancelAbort} />;
  }

  if (f.state === "abort") {
    return <ScreenAbort time={time} secondsLeft={f.abortSec} total={300} />;
  }

  if (f.state === "complete") {
    return (
      <div onClick={f.done}>
        <ScreenComplete time={time} mode={mode} />
      </div>
    );
  }
  return <ScreenBoot />;
}

Object.assign(window, { Prototype, useZeusFlow });
