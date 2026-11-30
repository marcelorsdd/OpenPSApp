export interface NoteSpan {
  kind: 'text' | 'strong' | 'code';
  text: string;
}

export type NoteBlock =
  { kind: 'heading'; level: number; spans: NoteSpan[] } | { kind: 'list'; items: NoteSpan[][] } | { kind: 'paragraph'; spans: NoteSpan[] };

const MAX_BLOCKS = 400;
const HEADING = /^(#{1,6})\s+(\S.*)$/;
const ITEM = /^[-*]\s+(\S.*)$/;
const INDENTED = /^\s{2,}/;

function parseSpans(text: string): NoteSpan[] {
  const spans: NoteSpan[] = [];
  const push = (kind: NoteSpan['kind'], value: string) => {
    const last = spans[spans.length - 1];
    if (kind === 'text' && last?.kind === 'text') last.text += value;
    else spans.push({ kind, text: value });
  };
  let i = 0;
  while (i < text.length) {
    if (text.startsWith('**', i)) {
      const end = text.indexOf('**', i + 2);
      if (end > i + 2) {
        push('strong', text.slice(i + 2, end));
        i = end + 2;
        continue;
      }
    }
    if (text[i] === '`') {
      const end = text.indexOf('`', i + 1);
      if (end > i + 1) {
        push('code', text.slice(i + 1, end));
        i = end + 1;
        continue;
      }
    }
    if (text[i] === '[') {
      const middle = text.indexOf('](', i + 1);
      const end = middle > i ? text.indexOf(')', middle + 2) : -1;
      if (end > middle) {
        push('text', text.slice(i + 1, middle));
        i = end + 1;
        continue;
      }
    }
    push('text', text[i]);
    i++;
  }
  return spans;
}

export function parseReleaseNotes(markdown: string): NoteBlock[] {
  const blocks: NoteBlock[] = [];
  let paragraph: string[] = [];
  let items: string[] = [];
  const flush = () => {
    if (paragraph.length) blocks.push({ kind: 'paragraph', spans: parseSpans(paragraph.join(' ')) });
    if (items.length) blocks.push({ kind: 'list', items: items.map(parseSpans) });
    paragraph = [];
    items = [];
  };
  for (const raw of markdown.split(/\r?\n/)) {
    if (blocks.length >= MAX_BLOCKS) break;
    const text = raw.trim();
    if (!text) {
      flush();
      continue;
    }
    const indented = INDENTED.test(raw);
    const heading = indented ? null : HEADING.exec(text);
    if (heading) {
      flush();
      blocks.push({ kind: 'heading', level: heading[1].length, spans: parseSpans(heading[2].trim()) });
      continue;
    }
    const item = indented ? null : ITEM.exec(text);
    if (item) {
      if (paragraph.length) flush();
      items.push(item[1].trim());
      continue;
    }
    if (items.length && indented) {
      items[items.length - 1] += ` ${text}`;
      continue;
    }
    if (items.length) flush();
    paragraph.push(text);
  }
  flush();
  return blocks.slice(0, MAX_BLOCKS);
}
