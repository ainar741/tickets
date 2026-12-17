.pragma library
// Helpers for the texts of the TV screen. The texts are data: tv.texts (contracts/strings.json
// with the bank's wording) and the names the server sends.

var eastern_map = ["٠", "١", "٢", "٣", "٤", "٥", "٦", "٧", "٨", "٩"];

// Eastern Arabic digits, used only inside Arabic text (never for ticket numbers).
function digits(text, lang, eastern) {
    if (!eastern || lang !== "ar" || text === undefined || text === null)
        return text;
    return String(text).replace(/[0-9]/g, function (d) { return eastern_map[+d]; });
}

// Text of an i18n map for one language, falling back to fr, en, then any.
function pick(map, lang) {
    if (!map)
        return "";
    if (typeof map === "string")
        return map;
    return map[lang] || map.fr || map.en || map.ar || "";
}

// Two i18n maps as one, language by language: "Waiting · Estimated time".
function join(a, b) {
    var out = {};
    for (var lang in a)
        out[lang] = a[lang] + " · " + pick(b, lang);
    return out;
}

// An exchange rate with 2 to 4 decimals: 145.2 → 145.20, 0.9513 → 0.9513.
function price(value) {
    return Number(value).toFixed(4).replace(/0{1,2}$/, "");
}

function is_rtl(lang) {
    return lang === "ar";
}
