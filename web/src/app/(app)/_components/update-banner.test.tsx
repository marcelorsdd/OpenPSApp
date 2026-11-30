import '@/i18n';
import type { AppLatest } from '@openpsapp/contract/app';
import type { DeviceInfo } from '@openpsapp/contract/pairing';
import { act, cleanup, fireEvent, render, screen } from '@testing-library/react';
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import i18n from '@/i18n';
import { UpdateBanner } from './update-banner';

const data = vi.hoisted(() => ({ devices: [] as DeviceInfo[], latest: null as AppLatest | null }));

vi.mock('@/hooks/use-devices', () => ({ useDevices: () => ({ data: data.devices }) }));
vi.mock('@/hooks/use-app-latest', () => ({ useAppLatest: () => ({ data: data.latest }) }));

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

beforeEach(async () => {
  window.localStorage.clear();
  await i18n.changeLanguage('en');
});

afterEach(cleanup);

describe('UpdateBanner', () => {
  it('stays hidden for a console on the newest version', () => {
    data.devices = [device('v0.3.6')];
    data.latest = latest;
    expect(render(<UpdateBanner />).container.textContent).toBe('');
  });

  it('links to the download and stays closed for that version once dismissed', () => {
    data.devices = [device('v0.3.5')];
    data.latest = latest;
    render(<UpdateBanner />);
    expect(screen.getByText(/Your PS5 has v0\.3\.5\. v0\.3\.6 is out\./)).toBeTruthy();
    expect(screen.getByRole('link', { name: 'Download v0.3.6' }).getAttribute('href')).toBe(latest.downloadUrl);
    act(() => {
      fireEvent.click(screen.getByRole('button', { name: 'Dismiss' }));
    });
    expect(screen.queryByRole('status')).toBeNull();
    cleanup();
    expect(render(<UpdateBanner />).container.textContent).toBe('');
    data.latest = { ...latest, version: 'v0.3.7' };
    cleanup();
    render(<UpdateBanner />);
    expect(screen.getByRole('status')).toBeTruthy();
  });

  it('asks consoles on an old app to update', () => {
    data.devices = [device(null, true)];
    data.latest = latest;
    render(<UpdateBanner />);
    expect(screen.getByText(/Your PS5 has an old version of OpenPSApp\. Update to v0\.3\.6\./)).toBeTruthy();
  });
});
