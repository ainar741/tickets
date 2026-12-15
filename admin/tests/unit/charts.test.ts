// 004 US5: what the area chart's tooltip shows, and the parts of the donut.
import { describe, expect, it } from 'vitest';
import { arc_path, donut_parts, nearest_index, values_at } from '../../src/lib/charts/scale';

describe('chart tooltip', () => {
  it('snaps to the nearest point, mirrored in Arabic', () => {
    // 5 points over 400 px starting at 50: 50, 150, 250, 350, 450.
    expect(nearest_index(50, 5, 50, 400, false)).toBe(0);
    expect(nearest_index(199, 5, 50, 400, false)).toBe(1);
    expect(nearest_index(201, 5, 50, 400, false)).toBe(2);
    expect(nearest_index(450, 5, 50, 400, true)).toBe(0);
    expect(nearest_index(50, 5, 50, 400, true)).toBe(4);
  });

  it('stays on the ends outside the plot, and has no point without data', () => {
    expect(nearest_index(0, 5, 50, 400, false)).toBe(0);
    expect(nearest_index(9999, 5, 50, 400, false)).toBe(4);
    expect(nearest_index(200, 1, 50, 400, false)).toBe(0);
    expect(nearest_index(200, 0, 50, 400, false)).toBeNull();
  });

  it('reads every series at a time, by time and not by position', () => {
    const issued = [{ t: 'a', value: 5 }, { t: 'b', value: 8 }];
    const served = [{ t: 'b', value: null }, { t: 'a', value: 4 }];
    const series = [{ label: 'Issued', points: issued }, { label: 'Served', points: served }];
    expect(values_at(series, 'a')).toEqual([{ label: 'Issued', value: 5 }, { label: 'Served', value: 4 }]);
    expect(values_at(series, 'b')).toEqual([{ label: 'Issued', value: 8 }, { label: 'Served', value: null }]);
    expect(values_at(series, 'c')).toEqual([{ label: 'Issued', value: null }, { label: 'Served', value: null }]);
  });
});

describe('donut', () => {
  const rows = (values: number[]) => values.map((value, i) => ({ key: String(i), label: `S${i}`, value }));

  it('keeps the biggest shares and folds the rest into "other"', () => {
    const parts = donut_parts(rows([10, 40, 20, 5, 15, 10]), 4, 'Other');
    expect(parts.map((p) => [p.label, p.value])).toEqual([['S1', 40], ['S2', 20], ['S4', 15], ['S0', 10], ['Other', 15]]);
    expect(parts.reduce((s, p) => s + p.share, 0)).toBeCloseTo(1);
    expect(parts.at(-1)!.key).toBeNull();
  });

  it('needs no "other" when everything fits, and leaves empty services out', () => {
    expect(donut_parts(rows([3, 0, 1]), 4, 'Other').map((p) => p.label)).toEqual(['S0', 'S2']);
    expect(donut_parts(rows([0, 0]), 4, 'Other')).toEqual([]);
  });

  it('draws a whole ring for a single part', () => {
    expect(arc_path(50, 50, 40, 25, 0, 1)).not.toContain('NaN');
    expect(arc_path(50, 50, 40, 25, 0, 1).match(/A/g)).toHaveLength(4);
    expect(arc_path(50, 50, 40, 25, 0, 0.25).match(/A/g)).toHaveLength(2);
  });
});
