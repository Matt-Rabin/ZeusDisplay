// Zeus icon library — simple stroke icons tuned for 320×240
// All icons accept size + color via props.

const Icon = ({ children, size = 16, color = "currentColor", strokeWidth = 1.5, fill = "none", style }) => (
  <svg xmlns="http://www.w3.org/2000/svg" width={size} height={size} viewBox="0 0 24 24"
       fill={fill} stroke={color} strokeWidth={strokeWidth}
       strokeLinecap="round" strokeLinejoin="round" style={{ display: "block", ...style }}>
    {children}
  </svg>
);

const IconChevLeft = (p) => <Icon {...p}><polyline points="15 18 9 12 15 6" /></Icon>;
const IconChevRight = (p) => <Icon {...p}><polyline points="9 18 15 12 9 6" /></Icon>;
const IconLock = (p) => (
  <Icon {...p}>
    <rect x="4" y="10" width="16" height="11" rx="2" />
    <path d="M8 10V7a4 4 0 0 1 8 0v3" />
  </Icon>
);
const IconUnlock = (p) => (
  <Icon {...p}>
    <rect x="4" y="10" width="16" height="11" rx="2" />
    <path d="M8 10V7a4 4 0 0 1 7.5-2" />
  </Icon>
);
const IconPower = (p) => (
  <Icon {...p}>
    <path d="M12 2v10" />
    <path d="M5.5 7.5a8 8 0 1 0 13 0" />
  </Icon>
);
// Swirl / wind for ozone
const IconOzone = (p) => (
  <Icon {...p}>
    <path d="M3 8h13a3 3 0 1 0-3-3" />
    <path d="M3 13h16a3 3 0 1 1-3 3" />
    <path d="M3 18h10" />
  </Icon>
);
const IconBolt = (p) => (
  <Icon {...p} fill={p.color || "currentColor"} strokeWidth={0}>
    <path d="M13 2 4 14h7l-1 8 9-12h-7z" />
  </Icon>
);
const IconGear = (p) => (
  <Icon {...p}>
    <circle cx="12" cy="12" r="3" />
    <path d="M19.4 15a1.7 1.7 0 0 0 .3 1.8l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-1.8-.3 1.7 1.7 0 0 0-1 1.5V21a2 2 0 1 1-4 0v-.1a1.7 1.7 0 0 0-1-1.5 1.7 1.7 0 0 0-1.8.3l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1a1.7 1.7 0 0 0 .3-1.8 1.7 1.7 0 0 0-1.5-1H3a2 2 0 1 1 0-4h.1a1.7 1.7 0 0 0 1.5-1 1.7 1.7 0 0 0-.3-1.8l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.7 1.7 0 0 0 1.8.3h.1a1.7 1.7 0 0 0 1-1.5V3a2 2 0 1 1 4 0v.1a1.7 1.7 0 0 0 1 1.5 1.7 1.7 0 0 0 1.8-.3l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.7 1.7 0 0 0-.3 1.8v.1a1.7 1.7 0 0 0 1.5 1H21a2 2 0 1 1 0 4h-.1a1.7 1.7 0 0 0-1.5 1z"/>
  </Icon>
);
const IconInfo = (p) => (
  <Icon {...p}>
    <circle cx="12" cy="12" r="10" />
    <line x1="12" y1="16" x2="12" y2="11" />
    <circle cx="12" cy="8" r="0.5" fill="currentColor" />
  </Icon>
);
const IconWrench = (p) => (
  <Icon {...p}>
    <path d="M14.7 6.3a4 4 0 0 0-5.4 5.4L3 18v3h3l6.3-6.3a4 4 0 0 0 5.4-5.4l-2.5 2.5-2.5-1-1-2.5z" />
  </Icon>
);
const IconWifi = (p) => (
  <Icon {...p}>
    <path d="M2 9a15 15 0 0 1 20 0" />
    <path d="M5 12.5a10 10 0 0 1 14 0" />
    <path d="M8.5 16a5 5 0 0 1 7 0" />
    <circle cx="12" cy="19.5" r="0.6" fill="currentColor" />
  </Icon>
);
const IconFilter = (p) => (
  <Icon {...p}>
    <path d="M3 5h18l-7 9v5l-4 2v-7z" />
  </Icon>
);
const IconFan = (p) => (
  <Icon {...p}>
    <circle cx="12" cy="12" r="1.5" fill="currentColor" />
    <path d="M12 10.5c0-3 1-7 4-7 2 0 3 2 2 4-1 1.5-3 2.5-6 2.5z" />
    <path d="M13.5 12c3 0 7 1 7 4 0 2-2 3-4 2-1.5-1-2.5-3-2.5-6z" />
    <path d="M12 13.5c0 3-1 7-4 7-2 0-3-2-2-4 1-1.5 3-2.5 6-2.5z" />
    <path d="M10.5 12c-3 0-7-1-7-4 0-2 2-3 4-2 1.5 1 2.5 3 2.5 6z" />
  </Icon>
);
const IconClock = (p) => (
  <Icon {...p}>
    <circle cx="12" cy="12" r="10" />
    <polyline points="12 6 12 12 16 14" />
  </Icon>
);
const IconCheck = (p) => <Icon {...p}><polyline points="4 13 9 18 20 6" strokeWidth="2" /></Icon>;
const IconX = (p) => <Icon {...p}><line x1="5" y1="5" x2="19" y2="19" /><line x1="19" y1="5" x2="5" y2="19" /></Icon>;
const IconAlert = (p) => (
  <Icon {...p}>
    <path d="M12 2 2 21h20z" />
    <line x1="12" y1="9" x2="12" y2="14" />
    <circle cx="12" cy="17.5" r="0.6" fill="currentColor" />
  </Icon>
);
const IconDoor = (p) => (
  <Icon {...p}>
    <rect x="5" y="3" width="14" height="18" rx="1" />
    <circle cx="15" cy="12" r="0.8" fill="currentColor" />
  </Icon>
);
const IconBag = (p) => (
  <Icon {...p}>
    <path d="M5 8h14l-1 13H6z" />
    <path d="M9 8V5a3 3 0 0 1 6 0v3" />
  </Icon>
);
const IconShoe = (p) => (
  <Icon {...p}>
    <path d="M2 16c0-2 2-3 4-3l3-4 4 3 5 1c2 0 4 1 4 3v2H2z" />
    <path d="M9 13 11 11" />
  </Icon>
);
const IconHand = (p) => (
  <Icon {...p}>
    <path d="M9 11V4a1.5 1.5 0 0 1 3 0v6" />
    <path d="M12 10V3a1.5 1.5 0 0 1 3 0v8" />
    <path d="M15 10V5a1.5 1.5 0 0 1 3 0v9c0 4-3 7-7 7s-5-2-6-4l-3-5a1.5 1.5 0 0 1 2.5-1.5L6 14V7a1.5 1.5 0 0 1 3 0v4" />
  </Icon>
);
const IconArrowDown = (p) => <Icon {...p}><line x1="12" y1="5" x2="12" y2="19"/><polyline points="6 13 12 19 18 13"/></Icon>;

const ZeusLogoSVG = ({ width = 180, color = "var(--zeus-accent)", style }) => (
  <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 362.12 217.89"
       width={width} height={width * (217.89/362.12)}
       style={{ display: "block", ...style }}>
    <path fill={color} d="M296.44,217.53l-224.22.23c-20.6.02-39.72-8.35-54.28-21.19-22.59-20.59-23.94-52.86-2.69-74.71,15.59-16.03,37.07-23.66,60.6-24.19C72.93,40.29,124.16,2.54,177.99.24c46.51-1.95,92.9,20.97,109.55,65.62,22.86-1.16,43.42,8.66,57.37,26.39,22.01,27.96,23.05,68.41,1.43,97.24-11.54,15.4-29.27,28.02-49.9,28.04ZM73.97,192.85l219.54-.06c12.81,0,24.36-7.5,31.99-17.26,15.76-20.17,15.07-49.28-1.14-68.75-8.23-9.89-19.71-16.55-32.38-15.89l-22.14,1.15-7.21-20.66c-5.01-14.37-16.13-24.93-29.24-32.84-35.28-21.29-86-17.39-115.29,12.54-10.18,11.18-18.25,24.66-17.21,39.95l2.16,31.71-30.98.23c-13.09.1-25.23,4.61-35.13,12.83-6.36,5.96-11.84,13.2-11.7,22.22.3,20.14,25.67,34.82,48.72,34.82Z"/>
  </svg>
);

Object.assign(window, { ZeusLogoSVG,
  IconOzone, IconBolt, IconGear, IconInfo, IconWrench, IconWifi, IconFilter,
  IconFan, IconClock, IconCheck, IconX, IconAlert, IconDoor, IconBag, IconShoe,
  IconHand, IconArrowDown
});
