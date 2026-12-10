.pragma library
// The look rules of specs/004-look-refresh/contracts/look-rendering.md, shared by
// the kiosk and the TV (the admin has the same rules in TypeScript, in
// admin/src/lib/preview/look.ts). Pure functions: colours in, colours out.
// Colours are "#RRGGBB", "#AARRGGBB" (Qt's order), "transparent" or a QML color.

// ---------------------------------------------------------------- colours

function parse(c) {
    if (c === undefined || c === null)
        return null;
    if (typeof c === "object" && c.r !== undefined)
        return { r: c.r * 255, g: c.g * 255, b: c.b * 255, a: c.a };
    var s = String(c).trim();
    if (s === "transparent")
        return { r: 0, g: 0, b: 0, a: 0 };
    var m = /^#([0-9a-fA-F]{6})$/.exec(s);
    if (m)
        return { r: parseInt(m[1].substr(0, 2), 16), g: parseInt(m[1].substr(2, 2), 16), b: parseInt(m[1].substr(4, 2), 16), a: 1 };
    m = /^#([0-9a-fA-F]{8})$/.exec(s);
    if (m)
        return { r: parseInt(m[1].substr(2, 2), 16), g: parseInt(m[1].substr(4, 2), 16), b: parseInt(m[1].substr(6, 2), 16),
                 a: parseInt(m[1].substr(0, 2), 16) / 255 };
    return null;
}

function is_color(c) {
    return typeof c === "string" && /^#[0-9a-fA-F]{6}$/.test(c);
}

function hex2(v) {
    var s = Math.max(0, Math.min(255, Math.round(v))).toString(16).toUpperCase();
    return s.length < 2 ? "0" + s : s;
}

function format(p) {
    var rgb = hex2(p.r) + hex2(p.g) + hex2(p.b);
    return p.a >= 1 ? "#" + rgb : "#" + hex2(p.a * 255) + rgb;
}

// WCAG relative luminance, 0 (black) to 1 (white).
function luminance(c) {
    var p = parse(c);
    function lin(v) { v = v / 255; return v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4); }
    return 0.2126 * lin(p.r) + 0.7152 * lin(p.g) + 0.0722 * lin(p.b);
}

// WCAG contrast ratio, 1 to 21.
function contrast(a, b) {
    var la = luminance(a), lb = luminance(b);
    return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05);
}

// t of a and (1 - t) of b.
function mix(a, b, t) {
    var p = parse(a), q = parse(b);
    return format({ r: p.r * t + q.r * (1 - t), g: p.g * t + q.g * (1 - t), b: p.b * t + q.b * (1 - t), a: 1 });
}

function with_alpha(c, alpha) {
    var p = parse(c);
    p.a = alpha;
    return format(p);
}

// A translucent colour composited over an opaque one: what the eye sees.
function over(fg, bg) {
    var p = parse(fg), q = parse(bg);
    return format({ r: p.r * p.a + q.r * (1 - p.a), g: p.g * p.a + q.g * (1 - p.a), b: p.b * p.a + q.b * (1 - p.a), a: 1 });
}

function is_light(bg) {
    return luminance(bg) > 0.5;
}

// preferred if it reaches min contrast on bg, otherwise fallback.
function pick_text(bg, preferred, fallback, min) {
    return contrast(preferred, bg) >= (min === undefined ? 4.5 : min) ? format(parse(preferred)) : format(parse(fallback));
}

// ---------------------------------------------------------------- theme

var COLOR_KEYS = ["primary", "primary_end", "accent", "background", "background_end", "surface", "text",
                  "text_on_primary", "text_on_accent", "text_on_danger", "success", "warning", "danger"];
var GRADIENTS = ["none", "linear", "radial"];

// The effective theme (data-model.md §2) from a settings map ("theme.primary"
// → value). defaults: the contract's defaults (same keys) for missing or bad
// values; aliases: older keys to try first ("theme.accent" →
// "display.accent_color" on the TV).
function theme_from(settings, defaults, aliases) {
    settings = settings || {};
    defaults = defaults || {};
    aliases = aliases || {};
    function pick(key, ok) {
        var v = settings[key];
        if (!ok(v) && aliases[key] !== undefined)
            v = settings[aliases[key]];
        if (!ok(v))
            v = defaults[key];
        return ok(v) ? v : undefined;
    }
    var t = {};
    for (var i = 0; i < COLOR_KEYS.length; ++i) {
        var c = pick("theme." + COLOR_KEYS[i], is_color);
        t[COLOR_KEYS[i]] = c === undefined ? undefined : c.toUpperCase();
    }
    // Missing second colours repeat the first; missing text-on colours use the text.
    t.primary_end = t.primary_end || t.primary;
    t.background_end = t.background_end || t.background;
    t.surface = t.surface || t.background;
    t.text_on_primary = t.text_on_primary || t.text;
    t.text_on_accent = t.text_on_accent || t.text;
    t.text_on_danger = t.text_on_danger || t.text_on_primary;
    t.gradient = pick("theme.gradient", function (v) { return GRADIENTS.indexOf(v) >= 0; }) || "none";
    var angle = pick("theme.gradient_angle", function (v) {
        var n = Number(v);
        return v !== null && v !== "" && Math.floor(n) === n && n >= 0 && n <= 359;
    });
    t.gradient_angle = angle === undefined ? 0 : Number(angle);
    var glass = pick("theme.glass", function (v) { return v === true || v === false || v === "true" || v === "false"; });
    t.glass = glass === undefined ? true : (glass === true || glass === "true");
    t.is_light = t.background ? is_light(t.background) : false;
    return t;
}

// ---------------------------------------------------------------- glass (§2)

function glass_fill(t) {
    return with_alpha(t.surface, t.glass ? 0.62 : 1);
}

function glass_border(t) {
    return with_alpha(t.text, t.glass ? 0.16 : 0.10);
}

function glass_highlight(t) {
    return t.glass && !t.is_light ? with_alpha(t.text_on_primary, 0.10) : "transparent";
}

function shadow_color(t) {
    return with_alpha("#000000", t.is_light ? 0.12 : 0.35);
}

// ---------------------------------------------------------------- gradients (§1)

// CSS convention: 0 = towards the top, 90 = towards the right. The line goes
// through the centre; its length is |w sin| + |h cos|.
function gradient_points(angle, w, h) {
    var a = angle * Math.PI / 180;
    var dx = Math.sin(a), dy = -Math.cos(a);
    var half = (Math.abs(w * dx) + Math.abs(h * dy)) / 2;
    return { x1: w / 2 - dx * half, y1: h / 2 - dy * half, x2: w / 2 + dx * half, y2: h / 2 + dy * half };
}

// The background colours behind text: one, or both ends of the gradient.
function background_ends(t) {
    return t.gradient === "none" ? [t.background] : [t.background, t.background_end];
}

// The colours of the primary surface: one, or both ends of the gradient.
function primary_ends(t) {
    return t.gradient === "none" ? [t.primary] : [t.primary, t.primary_end];
}

// A large number's colour on a surface (look-rendering §3): the accent when it
// reaches 3:1 on every colour of the surface, otherwise fallback.
function number_color(accent, surfaces, fallback) {
    for (var i = 0; i < surfaces.length; ++i)
        if (contrast(accent, surfaces[i]) < 3)
            return format(parse(fallback));
    return format(parse(accent));
}

// ---------------------------------------------------------------- contrast (§4)

// Every text/background pair the rules produce, for the sweep test and the
// admin warnings. large: needs 3:1 instead of 4.5:1.
function contrast_pairs(t) {
    var out = [];
    var ends = background_ends(t);
    var number = number_color(t.accent, ends, t.text);
    for (var i = 0; i < ends.length; ++i) {
        var bg = ends[i];
        out.push({ name: "text / background", fg: t.text, bg: bg, large: false });
        out.push({ name: "text / glass", fg: t.text, bg: over(glass_fill(t), bg), large: false });
        out.push({ name: "danger / background", fg: t.danger, bg: bg, large: true });
        out.push({ name: "number / background", fg: number, bg: bg, large: true });
    }
    out.push({ name: "text_on_primary / primary", fg: t.text_on_primary, bg: t.primary, large: true });
    if (t.gradient !== "none")
        out.push({ name: "text_on_primary / primary_end", fg: t.text_on_primary, bg: t.primary_end, large: true });
    out.push({ name: "text_on_accent / accent", fg: t.text_on_accent, bg: t.accent, large: false });
    out.push({ name: "text_on_danger / danger", fg: t.text_on_danger, bg: t.danger, large: true });
    return out;
}
