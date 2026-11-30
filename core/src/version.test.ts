import { describe, expect, it } from 'vitest';
import { isNewer, parseAppVersion } from './version';

describe('parseAppVersion', () => {
  it('reads release tags and dev builds', () => {
    expect(parseAppVersion('v0.3.5')).toEqual({ major: 0, minor: 3, patch: 5, dev: false });
    expect(parseAppVersion('v0.3.4-2-gd171fd1')).toEqual({ major: 0, minor: 3, patch: 4, dev: true });
    expect(parseAppVersion('v10.0.12')).toEqual({ major: 10, minor: 0, patch: 12, dev: false });
  });

  it('refuses anything else', () => {
    for (const value of [null, undefined, '', '0.3.5', 'v0.3', 'v0.3.5.1', 'legacy', 'v0.3.5 ', 'v0.3.x']) {
      expect(parseAppVersion(value)).toBeNull();
    }
  });
});

describe('isNewer', () => {
  it('compares each part as a number', () => {
    expect(isNewer('v0.3.6', 'v0.3.5')).toBe(true);
    expect(isNewer('v0.4.0', 'v0.3.9')).toBe(true);
    expect(isNewer('v1.0.0', 'v0.99.99')).toBe(true);
    expect(isNewer('v0.10.0', 'v0.9.9')).toBe(true);
    expect(isNewer('v0.3.5', 'v0.3.5')).toBe(false);
    expect(isNewer('v0.3.4', 'v0.3.5')).toBe(false);
  });

  it('never announces to dev builds or with unreadable versions', () => {
    expect(isNewer('v0.3.6', 'v0.3.4-2-gabc')).toBe(false);
    expect(isNewer('x', 'v0.3.5')).toBe(false);
    expect(isNewer('v0.4.0', null)).toBe(false);
    expect(isNewer(undefined, 'v0.3.5')).toBe(false);
    expect(isNewer('v0.4.0-1-gabc', 'v0.3.5')).toBe(false);
  });
});
