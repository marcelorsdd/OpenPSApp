import { describe, expect, it } from 'vitest';
import { parseReleaseNotes } from './release-notes';

describe('parseReleaseNotes', () => {
  it('reads headings, lists, bold and code', () => {
    expect(parseReleaseNotes('### Added\n\n- one **bold** `code`\n- two')).toEqual([
      { kind: 'heading', level: 3, spans: [{ kind: 'text', text: 'Added' }] },
      {
        kind: 'list',
        items: [
          [
            { kind: 'text', text: 'one ' },
            { kind: 'strong', text: 'bold' },
            { kind: 'text', text: ' ' },
            { kind: 'code', text: 'code' },
          ],
          [{ kind: 'text', text: 'two' }],
        ],
      },
    ]);
  });

  it('keeps only the text of links and never reads HTML', () => {
    expect(parseReleaseNotes('See [the docs](https://example.com) <script>alert(1)</script>')).toEqual([
      { kind: 'paragraph', spans: [{ kind: 'text', text: 'See the docs <script>alert(1)</script>' }] },
    ]);
  });

  it('joins wrapped lines and continues list items', () => {
    expect(parseReleaseNotes('first line\nsecond line\n\n* item\n  continues')).toEqual([
      { kind: 'paragraph', spans: [{ kind: 'text', text: 'first line second line' }] },
      { kind: 'list', items: [[{ kind: 'text', text: 'item continues' }]] },
    ]);
  });

  it('treats unclosed markers as text and handles Windows line ends', () => {
    expect(parseReleaseNotes('## Fixed\r\n\r\n- a **b and `c')).toEqual([
      { kind: 'heading', level: 2, spans: [{ kind: 'text', text: 'Fixed' }] },
      { kind: 'list', items: [[{ kind: 'text', text: 'a **b and `c' }]] },
    ]);
  });

  it('returns nothing for empty notes and stops at 400 blocks', () => {
    expect(parseReleaseNotes('')).toEqual([]);
    expect(parseReleaseNotes('  \n\n')).toEqual([]);
    expect(parseReleaseNotes(Array.from({ length: 500 }, (_, i) => `# H${i}`).join('\n'))).toHaveLength(400);
  });

  it('reads markers followed by long runs of spaces', () => {
    const gap = ' '.repeat(20_000);
    expect(parseReleaseNotes(`#${gap}Title\n\n*${gap}item\n\n-${gap}\n`)).toEqual([
      { kind: 'heading', level: 1, spans: [{ kind: 'text', text: 'Title' }] },
      { kind: 'list', items: [[{ kind: 'text', text: 'item' }]] },
      { kind: 'paragraph', spans: [{ kind: 'text', text: '-' }] },
    ]);
  });
});
