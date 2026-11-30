import { type NoteSpan, parseReleaseNotes } from '@openpsapp/core';
import { useTranslation } from 'react-i18next';

function Spans({ spans }: { spans: NoteSpan[] }) {
  return (
    <>
      {spans.map((span, i) =>
        span.kind === 'strong' ? (
          <strong key={i} className="font-semibold text-foreground">
            {span.text}
          </strong>
        ) : span.kind === 'code' ? (
          <code key={i} className="rounded-md bg-muted px-1.5 py-0.5 font-mono text-[0.85em]">
            {span.text}
          </code>
        ) : (
          span.text
        ),
      )}
    </>
  );
}

export function ReleaseNotes({ notes }: { notes: string }) {
  const { t } = useTranslation();
  const blocks = parseReleaseNotes(notes);
  if (blocks.length === 0) return <p className="text-muted-foreground">{t('update.noNotes')}</p>;
  return (
    <div className="text-body text-muted-foreground">
      {blocks.map((block, i) =>
        block.kind === 'heading' ? (
          <h3 key={i} className="mt-4 font-semibold text-foreground first:mt-0">
            <Spans spans={block.spans} />
          </h3>
        ) : block.kind === 'list' ? (
          <ul key={i} className="mt-2 flex list-disc flex-col gap-1.5 pl-5">
            {block.items.map((item, j) => (
              <li key={j}>
                <Spans spans={item} />
              </li>
            ))}
          </ul>
        ) : (
          <p key={i} className="mt-2">
            <Spans spans={block.spans} />
          </p>
        ),
      )}
    </div>
  );
}
