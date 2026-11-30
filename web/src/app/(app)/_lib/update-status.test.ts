import type { AppLatest } from '@openpsapp/contract/app';
import type { DeviceInfo } from '@openpsapp/contract/pairing';
import { describe, expect, it } from 'vitest';
import { showUpdateBanner, updateStatus } from './update-status';

const latest: AppLatest = {
  version: 'v0.3.6',
  publishedAt: '2026-12-05T18:00:00.000Z',
  releaseUrl: 'https://github.com/marcelorsdd/OpenPSApp/releases/tag/v0.3.6',
  downloadUrl: 'https://github.com/marcelorsdd/OpenPSApp/releases/download/v0.3.6/openpsapp.elf',
  notes: '',
};

const device = (appVersion: string | null, appVersionLegacy = false): DeviceInfo => ({
  id: '1',
  profileName: 'Marcelo',
  createdAt: '2026-11-14T10:00:00Z',
  lastSyncAt: '2026-11-30T10:00:00Z',
  appVersion,
  appVersionLegacy,
});

describe('updateStatus', () => {
  it('says nothing without a console, a release or a reported version', () => {
    expect(updateStatus(null, latest)).toBe('none');
    expect(updateStatus(device('v0.3.5'), null)).toBe('none');
    expect(updateStatus(device(null), latest)).toBe('none');
  });

  it('tells old, outdated and current consoles apart', () => {
    expect(updateStatus(device(null, true), latest)).toBe('legacy');
    expect(updateStatus(device('v0.3.5'), latest)).toBe('available');
    expect(updateStatus(device('v0.3.6'), latest)).toBe('current');
    expect(updateStatus(device('v0.3.6-2-gabc'), latest)).toBe('none');
    expect(updateStatus(device('garbage'), latest)).toBe('none');
  });
});

describe('showUpdateBanner', () => {
  it('shows for outdated consoles until that version is dismissed', () => {
    expect(showUpdateBanner('available', 'v0.3.6', null)).toBe(true);
    expect(showUpdateBanner('legacy', 'v0.3.6', 'v0.3.5')).toBe(true);
    expect(showUpdateBanner('available', 'v0.3.6', 'v0.3.6')).toBe(false);
    expect(showUpdateBanner('current', 'v0.3.6', null)).toBe(false);
    expect(showUpdateBanner('none', 'v0.3.6', null)).toBe(false);
  });
});
