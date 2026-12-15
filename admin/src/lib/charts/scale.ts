// Axis helpers for the hand-written charts (research R15).

/**
 * A round upper bound and evenly spaced ticks from 0 for values up to `max`, counted in
 * `unit`s (60 = whole minutes for durations in seconds). Ticks are whole units.
 */
export function nice_ticks(max: number, count = 4, unit = 1): number[] {
  if (unit !== 1) return nice_ticks(max / unit, count).map((v) => v * unit);
  if (!(max > 0) || !Number.isFinite(max)) return [0, 1];
  const raw = max / count;
  const mag = 10 ** Math.max(0, Math.floor(Math.log10(raw)));
  const step = [1, 2, 5, 10].map((m) => m * mag).find((s) => s >= raw)!;
  const ticks: number[] = [];
  for (let v = 0; v < max + step / 2; v += step) ticks.push(Math.round(v * 1e6) / 1e6);
  if (ticks.at(-1)! < max) ticks.push(ticks.at(-1)! + step);
  return ticks;
}

/** Indexes of at most `max` labels spread over `n` points, first and last included. */
export function label_indexes(n: number, max: number): number[] {
  if (n <= 0) return [];
  if (n <= max) return [...Array(n).keys()];
  const every = Math.ceil((n - 1) / (max - 1));
  const out: number[] = [];
  for (let i = 0; i < n; i += every) out.push(i);
  if (out.at(-1) !== n - 1) {
    if (n - 1 - out.at(-1)! < every / 2) out.pop();
    out.push(n - 1);
  }
  return out;
}

/** Runs of consecutive non-null values: a null breaks the line instead of drawing a zero. */
export function segments<T>(values: readonly (T | null)[]): { start: number; values: T[] }[] {
  const out: { start: number; values: T[] }[] = [];
  let cur: { start: number; values: T[] } | null = null;
  values.forEach((v, i) => {
    if (v === null) cur = null;
    else {
      if (!cur) out.push((cur = { start: i, values: [] }));
      cur.values.push(v);
    }
  });
  return out;
}

/** Index of the point nearest to `px` when `n` points spread over `width` from `left`; null without points. */
export function nearest_index(px: number, n: number, left: number, width: number, rtl: boolean): number | null {
  if (n <= 0) return null;
  if (n === 1 || width <= 0) return 0;
  const from_start = rtl ? left + width - px : px - left;
  return Math.max(0, Math.min(n - 1, Math.round((from_start / width) * (n - 1))));
}

export interface chart_series {
  label: string;
  points: readonly { t: string; value: number | null }[];
}

/** Every series' value at a time (the tooltip and the table); null where a series has none. */
export function values_at(series: readonly chart_series[], t: string): { label: string; value: number | null }[] {
  return series.map((s) => ({ label: s.label, value: s.points.find((p) => p.t === t)?.value ?? null }));
}

export interface donut_part {
  /** null for the parts folded together */
  key: string | null;
  label: string;
  value: number;
  share: number;
}

/** The `max` biggest parts, biggest first, the rest folded into one called `other`. */
export function donut_parts(rows: readonly { key: string; label: string; value: number }[], max: number, other: string): donut_part[] {
  const sorted = rows.filter((r) => r.value > 0).toSorted((a, b) => b.value - a.value);
  const total = sorted.reduce((s, r) => s + r.value, 0);
  const part = (key: string | null, label: string, value: number): donut_part => ({ key, label, value, share: value / total });
  const out = sorted.slice(0, max).map((r) => part(r.key, r.label, r.value));
  const rest = sorted.slice(max).reduce((s, r) => s + r.value, 0);
  if (rest > 0) out.push(part(null, other, rest));
  return out;
}

/** SVG path of a ring segment from `from` to `to` (shares of a full turn, clockwise from the top). */
export function arc_path(cx: number, cy: number, outer: number, inner: number, from: number, to: number): string {
  // An arc cannot end where it starts: a whole ring is drawn as two halves.
  if (to - from >= 1) return `${arc_path(cx, cy, outer, inner, 0, 0.5)} ${arc_path(cx, cy, outer, inner, 0.5, 0.99999)}`;
  const at = (r: number, share: number) => {
    const a = share * 2 * Math.PI;
    return `${(cx + r * Math.sin(a)).toFixed(3)},${(cy - r * Math.cos(a)).toFixed(3)}`;
  };
  const large = to - from > 0.5 ? 1 : 0;
  return `M${at(outer, from)} A${outer},${outer} 0 ${large} 1 ${at(outer, to)} L${at(inner, to)} A${inner},${inner} 0 ${large} 0 ${at(inner, from)}Z`;
}
