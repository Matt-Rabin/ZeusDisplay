// Shared chrome: StatusBar, HintBar, Carousel, RingProgress, HoldBar, Screen wrapper
const { useState, useEffect, useRef, useMemo } = React;

function Screen({ children, className = "", style }) {
  return <div className={`zeus-screen ${className}`} style={style}>{children}</div>;
}

function StatusBar({ title, time = "7:42 PM", status = "ok", leftIcon = null, right = null, wifi = true, back = false, onBack }) {
  return (
    <div className="zeus-statusbar">
      <div className="title">
        {back && (
          <span onClick={onBack}
            style={{ marginRight: 2, opacity: 0.7, display: "flex", alignItems: "center", cursor: onBack ? "pointer" : "default" }}>
            <IconChevLeft size={16} color="#fff" strokeWidth={2} />
          </span>
        )}
        {!back && leftIcon}
        {!back && <span className={`dot ${status}`}></span>}
        <span>{title}</span>
      </div>
      <div className="meta">
        {right}
        {wifi
          ? <IconWifi size={13} color="rgba(255,255,255,0.55)" />
          : <svg xmlns="http://www.w3.org/2000/svg" width="13" height="13" viewBox="0 0 24 24" fill="none" stroke="rgba(255,255,255,0.4)" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round" style={{display:"block"}}>
              <path d="M2 9a15 15 0 0 1 20 0"/><path d="M5 12.5a10 10 0 0 1 14 0"/>
              <path d="M8.5 16a5 5 0 0 1 7 0"/><circle cx="12" cy="19.5" r=".6" fill="currentColor"/>
              <line x1="2" y1="2" x2="22" y2="22" stroke="var(--zeus-danger)" strokeWidth="1.5"/>
            </svg>
        }
        <span>{time}</span>
      </div>
    </div>
  );
}

function HintBar({ children, tone }) {
  return <div className={`zeus-hint ${tone || ""}`}>{children}</div>;
}

function RingProgress({ size = 130, stroke = 10, progress = 0.45, color = "var(--zeus-accent)", trackColor = "rgba(255,255,255,0.12)", children }) {
  const r = (size - stroke) / 2;
  const c = 2 * Math.PI * r;
  return (
    <div className="zeus-ring" style={{ width: size, height: size }}>
      <svg width={size} height={size}>
        <circle cx={size/2} cy={size/2} r={r} fill="none" stroke={trackColor} strokeWidth={stroke} />
        <circle cx={size/2} cy={size/2} r={r} fill="none" stroke={color} strokeWidth={stroke}
          strokeDasharray={c} strokeDashoffset={c * (1 - progress)} strokeLinecap="round"
          transform={`rotate(-90 ${size/2} ${size/2})`} />
      </svg>
      <div style={{ position: "absolute", inset: 0, display: "grid", placeItems: "center", textAlign: "center" }}>
        {children}
      </div>
    </div>
  );
}

function Carousel({ items, index, onIndex, cardW = 218, cardH = 158 }) {
  const total = items.length;
  const prev = (index - 1 + total) % total;
  const next = (index + 1) % total;
  return (
    <>
      <div className="zeus-carousel">
        <div className="peek left"></div>
        <div className="peek right"></div>
        <div style={{
          position: "relative",
          width: cardW, height: cardH,
          display: "flex", alignItems: "center", justifyContent: "center"
        }}>
          {items[index].render(true)}
        </div>
        <div className="chev left" onClick={() => onIndex && onIndex(prev)}>
          <IconChevLeft size={20} color="#fff" strokeWidth={2} />
        </div>
        <div className="chev right" onClick={() => onIndex && onIndex(next)}>
          <IconChevRight size={20} color="#fff" strokeWidth={2} />
        </div>
      </div>
      <div className="zeus-dots">
        {items.map((_, i) => <span key={i} className={`dot ${i === index ? "on" : ""}`}></span>)}
      </div>
    </>
  );
}

// Hold-to-start bar. progress 0..1
function HoldBar({ progress = 0, label = "HOLD BUTTON TO START" }) {
  return (
    <div className="zeus-holdbar">
      <div className="fill" style={{ transform: `scaleX(${progress})` }}></div>
      <div className="label">{label}</div>
    </div>
  );
}

function ButtonHint({ children = "PRESS BUTTON TO CONFIRM" }) {
  return (
    <div className="zeus-btn-hint">
      <span className="ring"></span>
      <span>{children}</span>
    </div>
  );
}

function Clock({ format12 = true }) {
  const [t, setT] = useState(() => new Date());
  useEffect(() => {
    const id = setInterval(() => setT(new Date()), 15000);
    return () => clearInterval(id);
  }, []);
  const h = t.getHours();
  const m = t.getMinutes().toString().padStart(2, "0");
  if (format12) {
    const am = h < 12;
    const h12 = h % 12 || 12;
    return `${h12}:${m} ${am ? "AM" : "PM"}`;
  }
  return `${h.toString().padStart(2, "0")}:${m}`;
}

Object.assign(window, {
  Screen, StatusBar, HintBar, RingProgress, Carousel, HoldBar, ButtonHint, Clock
});
