import '@/i18n';
import { cleanup, render, screen } from '@testing-library/react';
import { afterEach, describe, expect, it } from 'vitest';
import i18n from '@/i18n';
import { ReleaseNotes } from './release-notes';

afterEach(cleanup);

describe('ReleaseNotes', () => {
  it('renders headings, lists, bold and code, and never HTML or links', async () => {
    await i18n.changeLanguage('en');
    const { container } = render(
      <ReleaseNotes notes={'### Fixed\n\n- Trophies **earned** on `PSN` count\n- <b>not bold</b> [docs](https://example.com)'} />,
    );
    expect(screen.getByRole('heading', { name: 'Fixed' })).toBeTruthy();
    expect(container.querySelectorAll('li')).toHaveLength(2);
    expect(container.querySelector('strong')?.textContent).toBe('earned');
    expect(container.querySelector('code')?.textContent).toBe('PSN');
    expect(container.querySelector('b')).toBeNull();
    expect(container.querySelector('a')).toBeNull();
  });

  it('says when a release has no notes', async () => {
    await i18n.changeLanguage('en');
    render(<ReleaseNotes notes="" />);
    expect(screen.getByText('No notes for this version.')).toBeTruthy();
  });
});
