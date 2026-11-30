import { act, cleanup, fireEvent, render, screen } from '@testing-library/react';
import { afterEach, beforeAll, describe, expect, it, vi } from 'vitest';
import i18n from '@/i18n';
import type { UpdateStatus } from '@/types/update';
import AboutPanel from './AboutPanel';
import ReleaseNotes from './ReleaseNotes';
import UpdateBanner from './UpdateBanner';

const status = (overrides: Partial<UpdateStatus> = {}): UpdateStatus => ({
  current: 'v0.3.5',
  host: 'openpsapp.com',
  enabled: true,
  available: true,
  checkedAt: '2026-12-05T19:00:00Z',
  latest: {
    version: 'v0.3.6',
    publishedAt: '2026-12-05T18:00:00.000Z',
    releaseUrl: 'https://github.com/marcelorsdd/OpenPSApp/releases/tag/v0.3.6',
    downloadUrl: 'https://github.com/marcelorsdd/OpenPSApp/releases/download/v0.3.6/openpsapp.elf',
    notes: '### Fixed\n\n- Trophies **earned** on `PSN` count\n- <b>not bold</b> [docs](https://example.com)',
  },
  ...overrides,
});

beforeAll(async () => {
  await i18n.changeLanguage('en');
});

afterEach(cleanup);

describe('ReleaseNotes', () => {
  it('renders headings, lists, bold and code, and never HTML or links', () => {
    const { container } = render(<ReleaseNotes notes={status().latest!.notes} />);
    expect(screen.getByRole('heading', { name: 'Fixed' })).toBeTruthy();
    expect(container.querySelectorAll('li')).toHaveLength(2);
    expect(container.querySelector('strong')?.textContent).toBe('earned');
    expect(container.querySelector('code')?.textContent).toBe('PSN');
    expect(container.querySelector('b')).toBeNull();
    expect(container.querySelector('a')).toBeNull();
    expect(screen.getByText('<b>not bold</b> docs')).toBeTruthy();
  });

  it('says when a release has no notes', () => {
    render(<ReleaseNotes notes="" />);
    expect(screen.getByText('No notes for this version.')).toBeTruthy();
  });
});

describe('UpdateBanner', () => {
  it('shows nothing when no newer version is out', () => {
    const { container } = render(<UpdateBanner status={status({ available: false })} />);
    expect(container.textContent).toBe('');
    expect(render(<UpdateBanner status={null} />).container.textContent).toBe('');
  });

  it('announces the new version and opens its notes', () => {
    render(<UpdateBanner status={status()} />);
    expect(screen.getByText('New version available: v0.3.6')).toBeTruthy();
    expect(screen.getByText(/You have v0\.3\.5\. Download openpsapp\.elf from openpsapp\.com\/download/)).toBeTruthy();
    const open = screen.getByRole('button', { name: "See what's new" });
    act(() => {
      fireEvent.click(open);
    });
    const dialog = screen.getByRole('dialog', { name: "What's new in v0.3.6" });
    expect(dialog.closest('[role="status"]')).toBeNull();
    const close = screen.getByRole('button', { name: 'Close' });
    expect(document.activeElement).toBe(close);
    act(() => {
      fireEvent.keyDown(dialog, { key: 'Tab' });
    });
    expect(document.activeElement).toBe(close);
    act(() => {
      fireEvent.keyDown(document.body, { key: 'Escape' });
    });
    expect(screen.queryByRole('dialog')).toBeNull();
    expect(document.activeElement).toBe(open);
  });
});

describe('AboutPanel', () => {
  it('shows the version, who made it and whether it is current', () => {
    const { rerender } = render(<AboutPanel status={status()} onToggle={vi.fn()} />);
    expect(screen.getByText('v0.3.5')).toBeTruthy();
    expect(screen.getByText('v0.3.6 available')).toBeTruthy();
    expect(screen.getByText('marcelorsdd')).toBeTruthy();
    rerender(<AboutPanel status={status({ available: false })} onToggle={vi.fn()} />);
    expect(screen.getByText('Up to date')).toBeTruthy();
    rerender(<AboutPanel status={status({ current: 'v0.3.5-2-gabc', available: false })} onToggle={vi.fn()} />);
    expect(screen.queryByText('Up to date')).toBeNull();
    rerender(<AboutPanel status={status({ available: false, enabled: false })} onToggle={vi.fn()} />);
    expect(screen.queryByText('Up to date')).toBeNull();
    expect(screen.queryByText('v0.3.6 available')).toBeNull();
  });

  it('turns the update check off and on', async () => {
    const onToggle = vi.fn((enabled: boolean) => Promise.resolve(status({ enabled })));
    render(<AboutPanel status={status()} onToggle={onToggle} />);
    const toggle = screen.getByRole('switch', { name: 'Tell me when a new version is out' });
    expect(toggle.getAttribute('aria-checked')).toBe('true');
    await act(async () => {
      fireEvent.click(toggle);
      await new Promise((resolve) => setTimeout(resolve, 0));
    });
    expect(onToggle).toHaveBeenCalledWith(false);
    expect(toggle.getAttribute('aria-checked')).toBe('false');
    await act(async () => {
      fireEvent.click(toggle);
      await new Promise((resolve) => setTimeout(resolve, 0));
    });
    expect(onToggle).toHaveBeenLastCalledWith(true);
  });

  it('says when the setting could not be saved', async () => {
    const onToggle = vi.fn(() => Promise.reject(new Error('HTTP 500')));
    render(<AboutPanel status={status()} onToggle={onToggle} />);
    const toggle = screen.getByRole('switch', { name: 'Tell me when a new version is out' });
    await act(async () => {
      fireEvent.click(toggle);
      await new Promise((resolve) => setTimeout(resolve, 0));
    });
    expect(screen.getByText('Could not save the setting. Try again.')).toBeTruthy();
    expect(toggle.getAttribute('aria-checked')).toBe('true');
  });
});
