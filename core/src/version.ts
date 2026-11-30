export interface AppVersion {
  major: number;
  minor: number;
  patch: number;
  dev: boolean;
}

const VERSION = /^v(\d{1,6})\.(\d{1,6})\.(\d{1,6})(-[0-9A-Za-z.-]+)?$/;

export function parseAppVersion(value: string | null | undefined): AppVersion | null {
  const match = value ? VERSION.exec(value) : null;
  if (!match) return null;
  return { major: Number(match[1]), minor: Number(match[2]), patch: Number(match[3]), dev: match[4] !== undefined };
}

export function isNewer(latest: string | null | undefined, current: string | null | undefined): boolean {
  const a = parseAppVersion(latest);
  const b = parseAppVersion(current);
  if (!a || !b || a.dev || b.dev) return false;
  if (a.major !== b.major) return a.major > b.major;
  if (a.minor !== b.minor) return a.minor > b.minor;
  return a.patch > b.patch;
}
