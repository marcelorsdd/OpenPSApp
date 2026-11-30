import type { AppLatest } from '@openpsapp/contract/app';
import type { DeviceInfo } from '@openpsapp/contract/pairing';
import { isNewer } from '@openpsapp/core';

export type UpdateState = 'none' | 'current' | 'available' | 'legacy';

export function updateStatus(device: DeviceInfo | null | undefined, latest: AppLatest | null | undefined): UpdateState {
  if (!device || !latest) return 'none';
  if (device.appVersionLegacy) return 'legacy';
  if (!device.appVersion) return 'none';
  return isNewer(latest.version, device.appVersion) ? 'available' : 'current';
}

export function showUpdateBanner(state: UpdateState, version: string, dismissed: string | null): boolean {
  return (state === 'available' || state === 'legacy') && dismissed !== version;
}
