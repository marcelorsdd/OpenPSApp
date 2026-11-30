import { type NoteSpan, parseReleaseNotes } from '@openpsapp/core';
import { useTranslation } from 'react-i18next';

function Spans({ spans }: { spans: NoteSpan[] }) {
  return (
    <>
      {spans.map((span, i) =>
        span.kind === 'strong' ? (
          <strong key={i}>{span.text}</strong>
        ) : span.kind === 'code' ? (
          <code key={i} className="px-2 py-0.5 rounded-lg bg-raised font-mono text-[0.9em]">
            {span.text}
          </code>
        ) : (
          span.text
        ),
      )}
    </>
  );
}

export default function ReleaseNotes({ notes }: { notes: string }) {
  const { t } = useTranslation();
  const blocks = parseReleaseNotes(notes);
  if (blocks.length === 0) return <p className="text-muted">{t('update.noNotes')}</p>;
  return (
    <div>
      {blocks.map((block, i) =>
        block.kind === 'heading' ? (
          <h3 key={i} className="mt-6 first:mt-0 text-xl font-bold">
            <Spans spans={block.spans} />
          </h3>
        ) : block.kind === 'list' ? (
          <ul key={i} className="mt-3 pl-7 list-disc space-y-2 text-ink">
            {block.items.map((item, j) => (
              <li key={j}>
                <Spans spans={item} />
              </li>
            ))}
          </ul>
        ) : (
          <p key={i} className="mt-3 text-ink">
            <Spans spans={block.spans} />
          </p>
        ),
      )}
    </div>
  );
}
