// Keyboard firmware settings: config/dori-settings.json <-> per-target Kconfig fragments.
// One file is the truth (dori-settings.json); the fragments are generated from it and ZMK picks
// them up by name: config/<shield>.conf is appended for every shield in a build, after the
// board and shield defaults (zmk app/boards/post_boards_shields.cmake).
//   halcyon_lily58_left.conf    left half (underglow, pairing light, e-paper)
//   halcyon_lily58_right.conf   right half (underglow only; used once build.yaml builds it)
//   halcyon_lily58_dongle.conf  dongle (mirrors what the central needs: light keys are turned
//                               into absolute values on the dongle, from the dongle's state)
// Only values that differ from today's firmware are written, so the defaults build exactly the
// firmware Lucio has now. The same file runs in the browser, in the server and in the firmware
// repo (tools/dori_settings.mjs); keep it free of imports.

export const SETTINGS_PATH = "config/dori-settings.json";
export const FRAGMENTS = {
  left: "config/halcyon_lily58_left.conf",
  right: "config/halcyon_lily58_right.conf",
  dongle: "config/halcyon_lily58_dongle.conf",
};
export const EFFECTS = ["solid", "breathe", "spectrum", "swirl"];
export const ART = ["sitting", "hanging", "wings up", "two snuggled"];

/** Today's firmware, as settings. */
export function defaultSettings() {
  return {
    version: 1,
    lights: {
      onAtStart: false,       // ZMK_RGB_UNDERGLOW_ON_START (halves: n)
      autoOffUsb: true,       // AUTO_OFF_USB: on only while that half has USB power
      autoOffIdle: false,     // AUTO_OFF_IDLE
      idleSeconds: 30,        // ZMK_IDLE_TIMEOUT (halves)
      effect: "swirl",        // EFF_START 3
      hue: 0,                 // HUE_START 0..359
      saturation: 100,        // SAT_START
      brightness: 50,         // BRT_START, between min and max
      minBrightness: 0,       // BRT_MIN
      maxBrightness: 50,      // BRT_MAX (halves)
      speed: 3,               // SPD_START 1..5
      hueStep: 10,
      saturationStep: 10,
      brightnessStep: 10,
      applyStamp: 0,          // DORI_LIGHTS_STAMP: a new value applies the start values once
    },
    pairLight: { enabled: true, pairing: "#000030", connected: "#003000" },
    display: { rightBattery: true, mode: true, batteryPercent: true, invert: false, layerArt: [0, 3, 2, 3] },
  };
}

/** What each target is built with today when its fragment is empty. */
const HALF = { ON_START: false, AUTO_OFF_USB: true, AUTO_OFF_IDLE: false, IDLE: 30000, EFF: 3, HUE: 0, SAT: 100, BRT: 50, MIN: 0, MAX: 50, SPD: 3, HUE_STEP: 10, SAT_STEP: 10, BRT_STEP: 10 };
const DONGLE = { ON_START: false, EFF: 0, HUE: 0, SAT: 100, BRT: 20, MIN: 0, MAX: 20, SPD: 3, HUE_STEP: 10, SAT_STEP: 10, BRT_STEP: 10 };

const isObj = (v) => !!v && typeof v === "object" && !Array.isArray(v);
const clampInt = (v, lo, hi, d) => (Number.isFinite(Number(v)) ? Math.min(hi, Math.max(lo, Math.round(Number(v)))) : d);
const bool = (v, d) => (typeof v === "boolean" ? v : d);
const HEX = /^#[0-9a-f]{6}$/;
const color = (v, d) => (typeof v === "string" && HEX.test(v.toLowerCase()) ? v.toLowerCase() : d);

/** Fill gaps with defaults and bring every value into range. Never throws. */
export function normalize(input) {
  const d = defaultSettings();
  const i = isObj(input) ? input : {};
  const l = isObj(i.lights) ? i.lights : {}, p = isObj(i.pairLight) ? i.pairLight : {}, s = isObj(i.display) ? i.display : {};
  const minB = clampInt(l.minBrightness, 0, 100, d.lights.minBrightness);
  const maxB = clampInt(l.maxBrightness, minB, 100, Math.max(minB, d.lights.maxBrightness));
  const art = Array.isArray(s.layerArt) ? s.layerArt : [];
  return {
    version: 1,
    lights: {
      onAtStart: bool(l.onAtStart, d.lights.onAtStart),
      autoOffUsb: bool(l.autoOffUsb, d.lights.autoOffUsb),
      autoOffIdle: bool(l.autoOffIdle, d.lights.autoOffIdle),
      idleSeconds: clampInt(l.idleSeconds, 5, 3600, d.lights.idleSeconds),
      effect: EFFECTS.includes(l.effect) ? l.effect : d.lights.effect,
      hue: clampInt(l.hue, 0, 359, d.lights.hue),
      saturation: clampInt(l.saturation, 0, 100, d.lights.saturation),
      brightness: clampInt(l.brightness, minB, maxB, Math.min(maxB, Math.max(minB, d.lights.brightness))),
      minBrightness: minB,
      maxBrightness: maxB,
      speed: clampInt(l.speed, 1, 5, d.lights.speed),
      hueStep: clampInt(l.hueStep, 1, 180, d.lights.hueStep),
      saturationStep: clampInt(l.saturationStep, 1, 100, d.lights.saturationStep),
      brightnessStep: clampInt(l.brightnessStep, 1, 100, d.lights.brightnessStep),
      applyStamp: clampInt(l.applyStamp, 0, 2147483647, 0),
    },
    pairLight: {
      enabled: bool(p.enabled, d.pairLight.enabled),
      pairing: color(p.pairing, d.pairLight.pairing),
      connected: color(p.connected, d.pairLight.connected),
    },
    display: {
      rightBattery: bool(s.rightBattery, d.display.rightBattery),
      mode: bool(s.mode, d.display.mode),
      batteryPercent: bool(s.batteryPercent, d.display.batteryPercent),
      invert: bool(s.invert, d.display.invert),
      layerArt: [0, 1, 2, 3].map((k) => clampInt(art[k], 0, 3, d.display.layerArt[k])),
    },
  };
}

const yn = (b) => (b ? "y" : "n");
const hex6 = (c) => "0x" + c.slice(1);

function header(target) {
  return [
    `# ${target}: generated from ${SETTINGS_PATH} by the keyboard app (keyboard.dori5.com)`,
    `# or tools/dori_settings.mjs. Edit the JSON, not this file. Only values that differ from`,
    `# today's firmware are listed; an empty list builds the firmware as it was.`,
  ];
}

/** Lines for the underglow values shared by the halves and mirrored to the dongle. */
function lightLines(l, base, isDongle) {
  const d = defaultSettings().lights, out = [];
  const put = (k, v) => out.push(`CONFIG_ZMK_RGB_UNDERGLOW_${k}=${v}`);
  // the dongle only gets a value when it was changed from today's halves value
  const want = (cur, def, b) => (isDongle ? cur !== def : cur !== b);
  if (want(l.onAtStart, d.onAtStart, base.ON_START)) put("ON_START", yn(l.onAtStart));
  const eff = EFFECTS.indexOf(l.effect);
  if (want(eff, EFFECTS.indexOf(d.effect), base.EFF)) put("EFF_START", eff);
  if (want(l.hue, d.hue, base.HUE)) put("HUE_START", l.hue);
  if (want(l.saturation, d.saturation, base.SAT)) put("SAT_START", l.saturation);
  if (want(l.speed, d.speed, base.SPD)) put("SPD_START", l.speed);
  if (want(l.hueStep, d.hueStep, base.HUE_STEP)) put("HUE_STEP", l.hueStep);
  if (want(l.saturationStep, d.saturationStep, base.SAT_STEP)) put("SAT_STEP", l.saturationStep);
  if (want(l.brightnessStep, d.brightnessStep, base.BRT_STEP)) put("BRT_STEP", l.brightnessStep);
  // brightness: the start value must sit between min and max (Kconfig ranges), so as soon as
  // any of the three changed, all three are written (on the dongle too)
  const brtChanged = l.brightness !== d.brightness || l.minBrightness !== d.minBrightness || l.maxBrightness !== d.maxBrightness;
  if (brtChanged) { put("BRT_MIN", l.minBrightness); put("BRT_MAX", l.maxBrightness); put("BRT_START", l.brightness); }
  return out;
}

/** The three fragments for these settings: {left, right, dongle} as file text. */
export function fragments(input) {
  const s = normalize(input), l = s.lights, p = s.pairLight, v = s.display, dd = defaultSettings();
  const half = (name, withShields) => {
    const out = [...header(name), "", "# Lights (underglow)"];
    out.push(...lightLines(l, HALF, false));
    if (l.autoOffUsb !== HALF.AUTO_OFF_USB) out.push(`CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB=${yn(l.autoOffUsb)}`);
    if (l.autoOffIdle !== HALF.AUTO_OFF_IDLE) out.push(`CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_IDLE=${yn(l.autoOffIdle)}`);
    if (l.idleSeconds * 1000 !== HALF.IDLE) out.push(`CONFIG_ZMK_IDLE_TIMEOUT=${l.idleSeconds * 1000}`);
    if (withShields) {
      if (l.applyStamp) out.push(`CONFIG_DORI_LIGHTS_STAMP=${l.applyStamp}`);
      out.push("", "# Pairing light (pixel 0)");
      if (p.enabled !== dd.pairLight.enabled) out.push(`CONFIG_HALCYON_PAIR_LIGHT=${yn(p.enabled)}`);
      if (p.enabled && p.pairing !== dd.pairLight.pairing) out.push(`CONFIG_HALCYON_PAIR_LIGHT_PAIRING_COLOR=${hex6(p.pairing)}`);
      if (p.enabled && p.connected !== dd.pairLight.connected) out.push(`CONFIG_HALCYON_PAIR_LIGHT_CONNECTED_COLOR=${hex6(p.connected)}`);
      out.push("", "# E-paper screen");
      if (v.rightBattery !== dd.display.rightBattery) out.push(`CONFIG_HALCYON_PARROT_SHOW_RIGHT_BATTERY=${yn(v.rightBattery)}`);
      if (v.mode !== dd.display.mode) out.push(`CONFIG_HALCYON_PARROT_SHOW_MODE=${yn(v.mode)}`);
      if (v.batteryPercent !== dd.display.batteryPercent) out.push(`CONFIG_HALCYON_PARROT_BATTERY_PERCENT=${yn(v.batteryPercent)}`);
      if (v.invert !== dd.display.invert) out.push(`CONFIG_HALCYON_PARROT_INVERT=${yn(v.invert)}`);
      v.layerArt.forEach((a, k) => { if (a !== dd.display.layerArt[k]) out.push(`CONFIG_HALCYON_PARROT_LAYER${k}_ART=${a}`); });
    }
    return out.join("\n") + "\n";
  };
  const dongle = [...header("halcyon_lily58_dongle"), "", "# Lights: what the light keys start from (the dongle turns them into absolute values)"];
  dongle.push(...lightLines(l, DONGLE, true));
  if (l.applyStamp) dongle.push(`CONFIG_DORI_LIGHTS_STAMP=${l.applyStamp}`);
  return {
    left: half("halcyon_lily58_left", true),
    // the right half has no dori_settings or parrot_screen shield, so only stock ZMK options
    right: half("halcyon_lily58_right", false),
    dongle: dongle.join("\n") + "\n",
  };
}

/** Every file a save writes, repo-relative. */
export function files(input) {
  const s = normalize(input), f = fragments(s);
  return [
    { path: SETTINGS_PATH, content: JSON.stringify(s, null, 2) + "\n" },
    { path: FRAGMENTS.left, content: f.left },
    { path: FRAGMENTS.right, content: f.right },
    { path: FRAGMENTS.dongle, content: f.dongle },
  ];
}

/** Read the settings back from a left-half fragment (for repos with fragments but no JSON). */
export function fromFragment(text) {
  const s = defaultSettings(), kv = {};
  for (const line of String(text || "").split("\n")) {
    const m = /^CONFIG_([A-Z0-9_]+)=(.*)$/.exec(line.trim());
    if (m) kv[m[1]] = m[2];
  }
  const n = (k, d) => (kv[k] !== undefined ? Number(kv[k]) : d), b = (k, d) => (kv[k] !== undefined ? kv[k] === "y" : d);
  const U = "ZMK_RGB_UNDERGLOW_";
  const l = s.lights;
  l.onAtStart = b(U + "ON_START", HALF.ON_START);
  l.autoOffUsb = b(U + "AUTO_OFF_USB", HALF.AUTO_OFF_USB);
  l.autoOffIdle = b(U + "AUTO_OFF_IDLE", HALF.AUTO_OFF_IDLE);
  l.idleSeconds = Math.round(n("ZMK_IDLE_TIMEOUT", HALF.IDLE) / 1000);
  l.effect = EFFECTS[n(U + "EFF_START", HALF.EFF)] || l.effect;
  l.hue = n(U + "HUE_START", HALF.HUE);
  l.saturation = n(U + "SAT_START", HALF.SAT);
  l.minBrightness = n(U + "BRT_MIN", HALF.MIN);
  l.maxBrightness = n(U + "BRT_MAX", HALF.MAX);
  l.brightness = n(U + "BRT_START", HALF.BRT);
  l.speed = n(U + "SPD_START", HALF.SPD);
  l.hueStep = n(U + "HUE_STEP", HALF.HUE_STEP);
  l.saturationStep = n(U + "SAT_STEP", HALF.SAT_STEP);
  l.brightnessStep = n(U + "BRT_STEP", HALF.BRT_STEP);
  l.applyStamp = n("DORI_LIGHTS_STAMP", 0);
  s.pairLight.enabled = b("HALCYON_PAIR_LIGHT", true);
  const col = (k, d) => (kv[k] ? "#" + kv[k].replace(/^0x/i, "").padStart(6, "0").toLowerCase() : d);
  s.pairLight.pairing = col("HALCYON_PAIR_LIGHT_PAIRING_COLOR", s.pairLight.pairing);
  s.pairLight.connected = col("HALCYON_PAIR_LIGHT_CONNECTED_COLOR", s.pairLight.connected);
  const v = s.display;
  v.rightBattery = b("HALCYON_PARROT_SHOW_RIGHT_BATTERY", true);
  v.mode = b("HALCYON_PARROT_SHOW_MODE", true);
  v.batteryPercent = b("HALCYON_PARROT_BATTERY_PERCENT", true);
  v.invert = b("HALCYON_PARROT_INVERT", false);
  v.layerArt = v.layerArt.map((a, k) => n(`HALCYON_PARROT_LAYER${k}_ART`, a));
  return normalize(s);
}

/** Human list of what differs between two settings, for the Save preview. */
export function diff(a, b) {
  const x = normalize(a), y = normalize(b), out = [];
  for (const sec of ["lights", "pairLight", "display"]) {
    for (const k of Object.keys(y[sec])) {
      const p = JSON.stringify(x[sec][k]), q = JSON.stringify(y[sec][k]);
      if (p !== q) out.push({ key: `${sec}.${k}`, from: x[sec][k], to: y[sec][k] });
    }
  }
  return out;
}

// CLI: `node tools/dori_settings.mjs` rewrites the three fragments from config/dori-settings.json
// (run from the repo root). Only runs when executed directly.
if (typeof process !== "undefined" && process.argv[1] && process.argv[1].endsWith("dori_settings.mjs")) {
  const fs = await import("node:fs");
  const raw = fs.existsSync(SETTINGS_PATH) ? JSON.parse(fs.readFileSync(SETTINGS_PATH, "utf8")) : defaultSettings();
  for (const f of files(raw)) fs.writeFileSync(f.path, f.content);
  console.log("wrote", files(raw).map((f) => f.path).join(", "));
}
